#include "params.h"
#include "PatternLibrary.h"
#include <chrono>
#include <cstring>
#include <filesystem>
#include <map>
#include <sstream>
#include <iomanip>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

namespace {
constexpr char filename[]="pattern-bank.txt";
bool parseValue(std::istream& in,int index,float& value){
    const auto& p=PARAMS[index];std::string key;
    if(!(in>>key>>value)||key!=p.key||!std::isfinite(value))return false;
    return value>=(p.nopts?0:p.min)&&value<=(p.nopts?p.nopts-1:p.max)&&(!(p.nopts||p.int_display)||value==std::round(value));
}
void savePattern(std::ostream& out,const PatternData& p){
    for(int i=0;i<19;++i)out<<PARAMS[22+i].key<<' '<<p.base[i]<<'\n';
    for(int i=0;i<int(p.settings.size());++i)out<<PARAMS[seqparam::First+i].key<<' '<<p.settings[i]<<'\n';
    out<<"KEYSCALE "<<p.guide.root<<' '<<p.guide.kind<<'\n';
    for(int i=0;i<64;++i){const auto& s=p.steps[i];out<<i<<' '<<int(s.note)<<' '<<s.rest<<' '<<s.accent<<' '<<s.slide<<' '<<s.tie<<' '<<s.mute<<' '<<s.hammer<<' '<<s.reverse<<' '<<s.vibrato<<'\n';}
}
bool parsePattern(std::istream& in,PatternData& p){
    for(int i=0;i<19;++i)if(!parseValue(in,22+i,p.base[i]))return false;
    for(int i=0;i<int(p.settings.size());++i)if(!parseValue(in,seqparam::First+i,p.settings[i]))return false;
    std::string tag;
    if(!(in>>tag>>p.guide.root>>p.guide.kind)||tag!="KEYSCALE"||p.guide.root<0||p.guide.root>11||p.guide.kind<0||p.guide.kind>=ScaleGuide::Count)return false;
    for(int i=0;i<64;++i){int index,note,flags[8];if(!(in>>index>>note)||index!=i||note<0||note>127)return false;
        for(int& f:flags)if(!(in>>f)||f<0||f>1)return false;
        auto& s=p.steps[i];s.note=note;s.rest=flags[0];s.accent=flags[1];s.slide=flags[2];s.tie=flags[3];s.mute=flags[4];s.hammer=flags[5];s.reverse=flags[6];s.vibrato=flags[7];
        if((s.accent&&s.mute)||(s.slide&&s.hammer))return false;
    }
    return true;
}
}
std::shared_ptr<PatternLibrary> PatternLibrary::shared(const char* path){
    static std::mutex guard;static std::map<std::string,std::weak_ptr<PatternLibrary>> instances;
    const std::string directory=path&&*path?std::filesystem::weakly_canonical(path).string():"";
    std::lock_guard lock(guard);auto& weak=instances[directory];
    if(auto p=weak.lock())return p;
    auto p=std::make_shared<PatternLibrary>(directory);weak=p;return p;
}
PatternLibrary::PatternLibrary(std::string path):directory(std::move(path)){
    readFile();worker=std::thread([this]{run();});
}
PatternLibrary::~PatternLibrary(){stop=true;wake.notify_one();if(worker.joinable())worker.join();}
bool PatternLibrary::learnable(int cc){return cc>=0&&cc<120&&cc!=6&&cc!=38&&cc!=64&&(cc<96||cc>101);}
bool PatternLibrary::assign(int role,int value){
    if(loadError||mapGuard.test_and_set(std::memory_order_acquire))return false;
    bool changed=midiMap[role].exchange(value)!=value;
    // One physical control owns one role; relearning it moves the assignment.
    for(int i=0;i<MappingCount;++i)if(i!=role&&midiMap[i].load()==value){midiMap[i]=0;changed=true;}
    mapGuard.clear(std::memory_order_release);
    if(changed){++generation;wake.notify_one();}return true;
}
bool PatternLibrary::learn(int channel,int cc){
    if(channel<0||channel>15||!learnable(cc))return false;
    return assign(0,1+channel*128+cc);
}
bool PatternLibrary::learnButton(int role,int channel,int key,bool note){
    if(role<1||role>=MappingCount||channel<0||channel>15||key<0||key>127||(!note&&!learnable(key)))return false;
    return assign(role,1+channel*128+key+(note?2048:0));
}
bool PatternLibrary::forget(){
    if(loadError||mapGuard.test_and_set(std::memory_order_acquire))return false;
    bool changed=false;for(auto& map:midiMap)changed|=map.exchange(0)!=0;
    mapGuard.clear(std::memory_order_release);
    if(changed){++generation;wake.notify_one();}return true;
}
int PatternLibrary::recall(int slot,PatternData& pattern,uint64_t& version){
    if(slot<0||slot>=Count)return 0;
    auto& s=slots[slot];if(s.guard.test_and_set(std::memory_order_acquire))return -1;
    const bool valid=s.valid.load();if(valid){pattern=s.pattern;version=s.revision.load();}
    s.guard.clear(std::memory_order_release);return valid?1:0;
}
bool PatternLibrary::store(int slot,const PatternData& pattern,uint64_t* version){
    if(loadError||slot<0||slot>=Count)return false;
    auto& s=slots[slot];if(s.guard.test_and_set(std::memory_order_acquire))return false;
    s.pattern=pattern;s.valid=true;const auto revision=++s.revision;
    if(version)*version=revision;
    s.guard.clear(std::memory_order_release);++generation;wake.notify_one();return true;
}
int PatternLibrary::status()const{const auto g=generation.load();return loadError?2:saved.load()==g?0:failed.load()==g?2:1;}
void PatternLibrary::readFile(){
    if(directory.empty())return;
    const auto path=directory+"/"+filename;
    int fd=open(path.c_str(),O_RDONLY|O_NOFOLLOW|O_NONBLOCK|O_CLOEXEC);
    if(fd<0){struct stat st{};loadError=lstat(path.c_str(),&st)==0;return;}
    struct stat st{};if(fstat(fd,&st)!=0||!S_ISREG(st.st_mode)||st.st_size<0||st.st_size>262144){close(fd);loadError=true;return;}
    std::string text(st.st_size,'\0');size_t position=0;
    while(position<text.size()){ssize_t n=read(fd,text.data()+position,text.size()-position);if(n<=0)break;position+=n;}close(fd);
    std::istringstream in(text);std::string tag;std::array<int,MappingCount> mappings{};
    std::array<PatternData,Count> patterns{};std::array<bool,Count> valid{};
    bool ok=position==text.size()&&bool(in>>tag)&&((tag=="JC303-PATTERN-BANK-1")||(tag=="JC303-PATTERN-BANK-2")||(tag=="JC303-PATTERN-BANK-3"));
    const int mapCount=tag=="JC303-PATTERN-BANK-3"?MappingCount:tag=="JC303-PATTERN-BANK-2"?3:1;
    for(int role=0;ok&&role<mapCount;++role){
        int& mapping=mappings[role];ok=bool(in>>mapping)&&mapping>=0&&mapping<=(role?4096:2048);
        if(ok&&mapping&&mapping<=2048)ok=learnable((mapping-1)%128);
        for(int other=0;ok&&other<role;++other)if(mapping&&mapping==mappings[other])ok=false;
    }
    for(int i=0;ok&&i<Count;++i){int slot,present;ok=bool(in>>tag>>slot>>present)&&tag=="SLOT"&&slot==i+1&&(present==0||present==1);
        if(ok){valid[i]=present;if(present)ok=parsePattern(in,patterns[i]);}}
    std::string trailing;if(ok&&(in>>trailing))ok=false;
    if(!ok){loadError=true;return;}
    for(int i=0;i<MappingCount;++i)midiMap[i]=mappings[i];
    for(int i=0;i<Count;++i){slots[i].pattern=patterns[i];slots[i].valid=valid[i];slots[i].revision=valid[i]?1:0;}
}
bool PatternLibrary::writeFile(const std::array<PatternData,Count>& patterns,const std::array<bool,Count>& valid,const std::array<int,MappingCount>& mappings)const{
    if(directory.empty()||loadError)return false;
    bool direct=false;for(int role=3;role<MappingCount;++role)direct|=mappings[role]!=0;
    std::ostringstream stream;stream<<std::setprecision(9)<<(direct?"JC303-PATTERN-BANK-3":"JC303-PATTERN-BANK-2");
    for(int role=0;role<(direct?MappingCount:3);++role)stream<<' '<<mappings[role];stream<<'\n';
    for(int i=0;i<Count;++i){stream<<"SLOT "<<i+1<<' '<<valid[i]<<'\n';if(valid[i])savePattern(stream,patterns[i]);}
    const std::string text=stream.str(),target=directory+"/"+filename;
    struct stat st{};if(lstat(target.c_str(),&st)==0&&!S_ISREG(st.st_mode))return false;
    std::string temporary=directory+"/.jc303-pattern-XXXXXX";int fd=mkstemp(temporary.data());if(fd<0)return false;
    size_t position=0;while(position<text.size()){ssize_t n=write(fd,text.data()+position,text.size()-position);if(n<=0)break;position+=n;}
    bool ok=position==text.size()&&fsync(fd)==0;if(close(fd)!=0)ok=false;
    if(ok)ok=rename(temporary.c_str(),target.c_str())==0;
    if(!ok)unlink(temporary.c_str());
    return ok;
}
void PatternLibrary::run(){
    uint64_t attempted=0;
    for(;;){const auto current=generation.load();
        if(current!=attempted){
            std::array<PatternData,Count> patterns{};std::array<bool,Count> valid{};bool busy=false;
            for(int i=0;i<Count;++i){uint64_t version;int r=recall(i,patterns[i],version);if(r<0){busy=true;break;}valid[i]=r==1;}
            std::array<int,MappingCount> mappings{};
            if(!busy){
                if(mapGuard.test_and_set(std::memory_order_acquire))busy=true;
                else {for(int i=0;i<MappingCount;++i)mappings[i]=midiMap[i].load();mapGuard.clear(std::memory_order_release);}
            }
            if(!busy){if(writeFile(patterns,valid,mappings))saved=current;else failed=current;attempted=current;continue;}
        }
        if(stop.load()&&current==attempted)break;
        std::unique_lock lock(mutex);
        wake.wait_for(lock,std::chrono::milliseconds(100),[&]{return stop.load()||generation.load()!=attempted;});
    }
}
