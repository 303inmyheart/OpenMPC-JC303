#include "UiPreferences.h"
#include <chrono>
#include <cstring>
#include <filesystem>
#include <map>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

namespace {
constexpr char filename[]="ui-preferences.txt";
constexpr char enabled[]="JC303-UI-1\npresetInfoBanner 1\n";
constexpr char disabled[]="JC303-UI-1\npresetInfoBanner 0\n";
}
std::shared_ptr<UiPreferences> UiPreferences::shared(const char* path) {
    static std::mutex guard;
    static std::map<std::string,std::weak_ptr<UiPreferences>> instances;
    const std::string directory=path&&*path?std::filesystem::weakly_canonical(path).string():"";
    std::lock_guard lock(guard);
    auto& weak=instances[directory];
    if(auto existing=weak.lock())return existing;
    auto result=std::make_shared<UiPreferences>(directory);weak=result;return result;
}
UiPreferences::UiPreferences(std::string path):directory(std::move(path)) {
    if(!directory.empty()) {
        const int fd=open((directory+"/"+filename).c_str(),O_RDONLY|O_NOFOLLOW|O_NONBLOCK|O_CLOEXEC);
        if(fd>=0) {
            struct stat st{};char text[128]{};
            const ssize_t count=fstat(fd,&st)==0&&S_ISREG(st.st_mode)?read(fd,text,sizeof text):-1;
            if(count==static_cast<ssize_t>(sizeof disabled-1)&&!std::memcmp(text,disabled,sizeof disabled-1))token=0;
            close(fd);
        }
    }
    saved=token.load();
    worker=std::thread([this]{run();});
}
UiPreferences::~UiPreferences(){stop.store(true);wake.notify_one();if(worker.joinable())worker.join();}
void UiPreferences::banner(bool visible) {
    auto previous=token.load(std::memory_order_relaxed);
    do {if(bool(previous&1)==visible)return;}
    while(!token.compare_exchange_weak(previous,((previous+2)&~uint64_t(1))|uint64_t(visible),std::memory_order_release,std::memory_order_relaxed));
    wake.notify_one();
}
int UiPreferences::status() const {
    const auto current=token.load(std::memory_order_acquire);
    return saved.load(std::memory_order_acquire)==current?0:failed.load(std::memory_order_acquire)==current?2:1;
}
bool UiPreferences::save(bool visible) const {
    if(directory.empty())return false;
    const std::string target=directory+"/"+filename;
    struct stat st{};
    if(lstat(target.c_str(),&st)==0&&!S_ISREG(st.st_mode))return false;
    std::string temporary=directory+"/.jc303-ui-XXXXXX";
    const int fd=mkstemp(temporary.data());if(fd<0)return false;
    const char* text=visible?enabled:disabled;
    constexpr size_t length=sizeof enabled-1;
    bool ok=write(fd,text,length)==static_cast<ssize_t>(length)&&fsync(fd)==0;
    if(close(fd)!=0)ok=false;
    if(ok)ok=rename(temporary.c_str(),target.c_str())==0;
    if(!ok)unlink(temporary.c_str());
    return ok;
}
void UiPreferences::run() {
    uint64_t attempted=saved.load();
    for(;;) {
        const auto current=token.load(std::memory_order_acquire);
        if(current!=attempted) {
            if(save(current&1))saved.store(current,std::memory_order_release);
            else failed.store(current,std::memory_order_release);
            attempted=current;
            continue;
        }
        if(stop.load())break;
        std::unique_lock lock(mutex);
        // Timed predicate also covers a notification between the atomic load
        // and entering wait, without taking this mutex in the realtime setter.
        wake.wait_for(lock,std::chrono::milliseconds(100),[&]{return stop.load()||token.load()!=attempted;});
    }
}
