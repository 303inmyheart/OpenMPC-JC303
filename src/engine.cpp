// JC303 voice adapter. Audio stays in float; the vendored voice computes in double.
// The wrapper serialises all calls per instance. Sequencer timing uses MPC's
// transport; GuitarML remains a separate upcoming milestone.
#include "params.h"
extern "C" {
#include "engine.h"
}
#include "dsp/open303/rosic_Open303.h"
#include "sequencer/MpcSequence.h"
#include "drive/Drive.h"
#include "ModernVoice.h"
#include "MatrixParams.h"
#include "ModSettings.h"
#include "DriveFxParams.h"
#include "UiParams.h"
#include "UiPreferences.h"
#include "PatternLibrary.h"
#include "PatternParams.h"
#include "factory_sounds.h"
#include <array>
#include <bitset>
#include <chrono>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <sstream>
#include <string>

namespace {
constexpr int voiceParams = 22;
enum Index { Wave, Tune, Cutoff, Resonance, EnvMod, Decay, Accent, Volume,
    Mod, NormalDecay, AccentDecay, Feedback, Attack, Slide, Shaper, Filter,
    FilterDrive, Bass, LfoWave, LfoRate, LfoDepth, LfoDest };
static_assert(ENGINE_FLOAT32 == 1, "JC303 requires the float engine ABI");

double linear(double x, double a, double b) { return a + x * (b - a); }
double exponential(double x, double a, double b) { return a * std::pow(b / a, x); }

struct Voice {
    rosic::Open303 core;
    ModernVoice modern;
    std::array<float,ModernVoice::Count> extra{};
    std::array<float,matrixparam::Count> matrix{};
    std::array<float,pageparam::Count> pages{};
    std::array<float,extmod::Count> extensions{};
    std::array<float,drivefx::Count> driveFx{};
    int lastRoutingStatus=-1,route=0,routeTarget=0;
    float routeGain=1;
    int lastMatrixStatus=-1;
    MpcSequence sequence{core};
    GuitarDrive drive;
    static constexpr int presetParam=64, legacyPresetCount=12, presetCount=12+factorySoundCount;
    static_assert(presetCount==ENGINE_PROGRAM_COUNT);
    int preset=0,lastDriveStatus=0;
    std::array<bool,NPARAMS> dirty{};
    std::array<float, voiceParams> values{};
    std::array<bool, 128> held{};
    double lastPitchMod=0;
    double legacyShaperDesired=36.9,legacyShaperApplied=36.9;
    bool silenced = false;
    bool sustainArmed = true;

    std::shared_ptr<UiPreferences> ui;
    std::shared_ptr<PatternLibrary> patterns;
    int patternSlot=0,storeTarget=0,activePattern=-1,patternMessage=0,lastPatternStatus=-1;
    uint64_t activePatternVersion=0,lastBankRevision=UINT64_MAX;
    int patternLearning=0,patternMode=0; // 0 idle, 1 knob, 2 next, 3 previous, 4..19 direct slots
    std::array<std::bitset<128>,16> patternButtonNotes{};
    std::array<std::chrono::steady_clock::time_point,PatternLibrary::MappingCount> buttonPressTime{};
    void patternChanged(){
        dirty[patternparam::Slot]=dirty[patternparam::Target]=dirty[patternparam::Learn]=true;
        dirty[patternparam::Info]=dirty[patternparam::MidiInfo]=dirty[patternparam::LearningSlot]=true;
        dirty[patternparam::LearnNext]=dirty[patternparam::LearnPrev]=dirty[patternparam::Mode]=true;
        for(int i=0;i<16;++i)dirty[patternparam::ViewFirst+i]=true;
    }
    void recallPattern(int slot,bool force){
        if(slot<0||slot>=16)return;
        patternSlot=slot;
        if(!force&&activePattern==slot&&activePatternVersion==patterns->slotVersion(slot)){patternChanged();return;}
        PatternData pattern;uint64_t version=0;int result=patterns->recall(slot,pattern,version);
        if(result==1){sequence.recallBankPattern(pattern);activePattern=slot;activePatternVersion=version;patternMessage=1;}
        else patternMessage=result<0?4:2; // busy / empty: keep the current sequence
        patternChanged();
    }
    void adjacentPattern(int direction){
        for(int offset=1;offset<=16;++offset){int slot=(patternSlot+direction*offset+32)%16;
            if(patterns->present(slot)){recallPattern(slot,false);return;}}
        patternMessage=2;patternChanged();
    }
    bool ownsCc(const uint8_t* message)const{
        if((message[0]&0xf0)!=0xb0)return false;
        const int cc=message[1]&127,channel=message[0]&15,control=1+channel*128+cc;
        if(patternLearning&&PatternLibrary::learnable(cc))return true;
        for(int role=0;role<PatternLibrary::MappingCount;++role)if(patterns->mapping(role)==control)return true;
        return false;
    }
    bool patternMidi(const uint8_t* message){
        const int status=message[0]&0xf0,key=message[1]&127,channel=message[0]&15,velocity=message[2]&127;
        const bool note=status==0x90||status==0x80;
        const bool press=note&&status==0x90&&velocity>0;
        if(note&&patternButtonNotes[channel].test(key)){
            if(!press)patternButtonNotes[channel].reset(key);
            return true; // also consume a learned button's release after Clear/relearn
        }
        const bool cc=status==0xb0;
        if(patternLearning&&((cc&&PatternLibrary::learnable(key))||(press&&patternLearning>1))){
            // Low CC is a button release, not its learn/advance gesture.
            if(patternLearning>1&&cc&&velocity<64)return true;
            const int role=patternLearning-1;
            const bool learned=role?patterns->learnButton(role,channel,key,note):patterns->learn(channel,key);
            if(note)patternButtonNotes[channel].set(key);
            if(role)buttonPressTime[role]=std::chrono::steady_clock::now();
            patternLearning=0;patternMode=0;patternMessage=learned?5:6;patternChanged();return true;
        }
        if(cc){
            const int control=1+channel*128+key;
            if(patterns->mapping()==control){recallPattern(velocity/8,false);return true;}
            for(int role=1;role<PatternLibrary::MappingCount;++role)if(patterns->mapping(role)==control){
                if(velocity>=64){auto now=std::chrono::steady_clock::now();
                    if(now-buttonPressTime[role]>=std::chrono::milliseconds(150)){buttonPressTime[role]=now;if(role<3)adjacentPattern(role==1?1:-1);else recallPattern(role-3,true);}}
                return true;
            }
        }
        if(note){
            const int control=2049+channel*128+key;
            for(int role=1;role<PatternLibrary::MappingCount;++role)if(patterns->mapping(role)==control){
                if(press){patternButtonNotes[channel].set(key);if(role<3)adjacentPattern(role==1?1:-1);else recallPattern(role-3,true);}
                return true; // also consume a release received after startup/Stop
            }
        }
        return false;
    }
    bool storePattern(int slot){
        storeTarget=slot;const auto pattern=sequence.bankPattern();uint64_t version=0;
        if(patterns->store(slot,pattern,&version)){
            activePattern=slot;activePatternVersion=version;patternSlot=slot;patternMessage=3;return true;
        }
        patternMessage=patterns->invalid()?6:4;return false;
    }
    void setPattern(int index,float value){
        if(index==patternparam::Mode){patternMode=int(value);patternLearning=0;patternChanged();return;}
        if(index>=patternparam::TouchFirst&&index<patternparam::TouchFirst+16){
            if(value<.5f)return;
            const int slot=index-patternparam::TouchFirst;
            if(patternMode==1){if(storePattern(slot))patternMode=0;patternChanged();}
            else if(patternMode==2){patternLearning=4+slot;patternChanged();}
            else recallPattern(slot,true);
            return;
        }
        if(index==patternparam::Slot){if(int(value)-1!=patternSlot)recallPattern(int(value)-1,false);return;}
        if(index==patternparam::Target){storeTarget=int(value)-1;return;}
        if(index==patternparam::Learn||index==patternparam::LearnNext||index==patternparam::LearnPrev){
            const int mode=index==patternparam::Learn?1:index==patternparam::LearnNext?2:3;
            const int before=patternLearning;
            if(value>.5f){patternLearning=mode;patternMode=0;}else if(patternLearning==mode)patternLearning=0;
            if(before!=patternLearning)patternChanged();
            return;
        }
        if(value<.5f)return;
        if(index==patternparam::Store){
            storePattern(storeTarget);
        }else if(index==patternparam::Forget){patterns->forget();patternLearning=false;patternMode=0;patternMessage=7;}
        else if(index==patternparam::Reload){recallPattern(patternSlot,true);return;}
        else if(index>=patternparam::RecallFirst&&index<patternparam::RecallFirst+16){recallPattern(index-patternparam::RecallFirst,true);return;}
        patternChanged();
    }
    int patternText(int index,char* out,int size)const{
        if(index==patternparam::LearningSlot)return std::snprintf(out,size,"%d",patternLearning>=4?patternLearning-3:0);
        if(index==patternparam::Mode)return std::snprintf(out,size,"%d",patternMode);
        if(index==patternparam::Slot)return std::snprintf(out,size,"%d",patternSlot+1);
        if(index==patternparam::Target)return std::snprintf(out,size,"%d",storeTarget+1);
        if(index==patternparam::Learn)return std::snprintf(out,size,"%d",patternLearning==1);
        if(index==patternparam::LearnNext)return std::snprintf(out,size,"%d",patternLearning==2);
        if(index==patternparam::LearnPrev)return std::snprintf(out,size,"%d",patternLearning==3);
        if(index==patternparam::SaveStatus)return std::snprintf(out,size,"%d",patterns->status());
        if(index==patternparam::MidiInfo){
            if(patternLearning>=4)return std::snprintf(out,size,"PATTERN %02d: press MIDI note or CC button; RECALL cancels",patternLearning-3);
            if(patternMode==2)return std::snprintf(out,size,"Choose a slot, then press its MIDI button; RECALL cancels");
            if(patternLearning)return std::snprintf(out,size,patternLearning==1?"Move MIDI knob - tap LEARN KNOB to cancel":patternLearning==2?"Press NEXT MIDI button (CC or note)":"Press PREV MIDI button (CC or note)");
            const int direct=patterns->mapping(3+patternSlot);
            if(direct){const int v=(direct-1)%2048;return std::snprintf(out,size,"PATTERN %02d: %s %d / CH %d",patternSlot+1,direct>2048?"NOTE":"CC",v%128,v/128+1);}
            char labels[3][20]{};
            for(int role=0;role<3;++role){const int mapping=patterns->mapping(role);
                if(!mapping)std::snprintf(labels[role],sizeof labels[role],"-");
                else {const bool note=mapping>2048;const int value=(mapping-1)%2048;
                    std::snprintf(labels[role],sizeof labels[role],"%s%d/%d",note?"NOTE":"CC",value%128,value/128+1);}}
            return std::snprintf(out,size,"KNOB %s | NEXT %s | PREV %s",labels[0],labels[1],labels[2]);
        }
        if(index==patternparam::Info){
            if(patternMode==1)return std::snprintf(out,size,"STORE: tap destination slot to save; RECALL cancels");
            if(patterns->invalid())return std::snprintf(out,size,"Bank file invalid - original kept; storage disabled");
            if(patterns->status()==2)return std::snprintf(out,size,"Could not save bank - patterns only in memory");
            static const char* messages[]{"Store patterns separately from sounds","Pattern recalled - sound unchanged","Empty slot - current pattern kept","Stored current pattern","Bank busy - please try again","MIDI learned - ready for next input","Could not save assignment","All MIDI assignments cleared"};
            return std::snprintf(out,size,"%s",messages[patternMessage]);
        }
        if(index>=patternparam::ViewFirst&&index<patternparam::ViewFirst+16){const int slot=index-patternparam::ViewFirst;
            return std::snprintf(out,size,"%d",activePattern==slot?2:patterns->present(slot)?1:0);
        }
        return std::snprintf(out,size,"0");
    }
    int lastUiBanner=-1,lastUiStatus=-1;
    explicit Voice(std::shared_ptr<UiPreferences> preferences,std::shared_ptr<PatternLibrary> library):ui(std::move(preferences)),patterns(std::move(library)) {
        core.setSampleRate(44100);
        resetExtra(true);
        resetMatrix();
        sequence.routeVoice([this](int n,int v){noteOn(n,v);},[this]{core.allNotesOff();modern.allNotesOff();});
        sequence.routeExtended([this](int n,int v,bool m,bool h,bool r,double gate){if(isModern())modern.noteOn(n,v,m,h,r,gate);else core.noteOn(n,v,0);});
        for (int i = 0; i < voiceParams; ++i) values[i] = PARAMS[i].def;
        sequence.onVoiceNote([this]{silenced=false;});
        applyAll();
        lastBankRevision=patterns->revision();lastPatternStatus=patterns->status();
    }
    bool isModern() const {return extra[0]>.5f;}
    void noteOn(int n,int velocity){if(isModern())modern.noteOn(n,velocity);else core.noteOn(n,velocity,0);}
    void resetExtra(bool enabled){
        for(int j=0;j<ModernVoice::Count;++j){const auto& p=PARAMS[ModernVoice::First+j];extra[j]=p.nopts?p.def*(p.nopts-1):p.min+(p.max-p.min)*p.def;}
        extra[0]=enabled?1:0;
    }
    void resetMatrix(){
        for(int j=0;j<matrixparam::Count;++j){const auto&p=PARAMS[matrixparam::First+j];matrix[j]=p.nopts?p.def*(p.nopts-1):p.min+(p.max-p.min)*p.def;}
    }
    int routingStatus()const{return drive.get(GuitarDrive::Enable)<.5f?3:driveFx[0]<.5f?0:isModern()?1:2;}
    float advanceRoute(){
        constexpr float step=1.0f/441;
        if(route!=routeTarget){routeGain=std::max(0.f,routeGain-step);if(routeGain==0)route=routeTarget;}
        else if(routeGain<1)routeGain=std::min(1.f,routeGain+step);
        return routeGain;
    }
    int matrixStatus()const{return !isModern()?0:values[Mod]<.5f?1:2;}
    void apply(int i) {
        const double x = values[i];
        const bool mod = values[Mod] >= 0.5f && pages[0]>.5f;
        switch (i) {
        case Wave: core.setWaveform(x); break;
        case Tune: core.setTuning(linear(x, 400, 480)); break;
        case Cutoff: core.setCutoff(exponential(x, 314, 2394)); break;
        case Resonance: core.setResonance(100 * x); break;
        case EnvMod: core.setEnvMod(100 * x); break;
        case Decay: core.setDecay(exponential(x, mod ? 30 : 200, mod ? 3000 : 2000)); break;
        case Accent: core.setAccent(100 * x); break;
        case Volume: core.setVolume(linear(x, -60, 0)); break;
        case NormalDecay: core.setAmpDecay(mod ? linear(x, 30, 3000) : 1230); break;
        case AccentDecay: core.setAccentDecay(mod ? linear(x, 30, 3000) : 200); break;
        case Feedback: core.setFeedbackHighpass(mod ? exponential(x, 350, 100) : 150); break;
        case Attack: core.setNormalAttack(mod ? exponential(x, 0.3, 3000) : 3); break;
        case Slide: core.setSlideTime(mod ? linear(x, 2, 1000) : 60); break;
        case Shaper: legacyShaperDesired=mod ? linear(x,25,80) : 36.9; break;
        case Filter: core.setFilterType(mod ? static_cast<rosic::FilterType>(static_cast<int>(x)) : rosic::FILTER_TEEBEE); break;
        case FilterDrive: core.setFilterDrive(mod ? 9 * x : 0); break;
        case Bass: core.setPassbandCompensation(mod ? x : 0.1); break;
        case LfoWave: core.setLfoWaveform(static_cast<int>(x)); break;
        case LfoRate: core.setLfoRate(exponential(x, 0.1, 20)); break;
        case LfoDepth: core.setLfoDepth(x); break;
        case LfoDest: core.setLfoDestination(x); break;
        case Mod:
            core.setLfoOn(values[Mod]>=.5f && pages[3]>.5f);
            apply(Decay);
            for (int j = NormalDecay; j <= Bass; ++j) apply(j);
            break;
        }
    }
    void applyAll() {
        for (int i = 0; i < voiceParams; ++i) if (i != Mod) apply(i);
        core.setLfoOn(values[Mod] >= 0.5f && pages[3]>.5f);
        modern.configure(values.data(),extra.data(),pages.data(),extensions.data());
        modern.configureMatrix(matrix.data(),pages.data());
        drive.setDisperse(driveFx[1]);
    }
    void stop(bool immediate = false) {
        core.allNotesOff();modern.allNotesOff();
        core.setPitchBend(0);modern.pitchBend(0);lastPitchMod=0;
        held.fill(false);
        silenced = immediate;
    }
    void loadPreset(int index) {
        if(index<0 || index>=presetCount || index==preset) return;
        patternLearning=false;patternMode=0;activePattern=-1;patternMessage=0;patternChanged();
        if(index>=legacyPresetCount) {
            // Original factory sounds leave the user's sequence and tuning intact.
            stop();
            const auto& sound=factorySounds[index-legacyPresetCount];
            GuitarDrive::Settings driveSettings;
            for(unsigned j=0;j<sound.count;++j) {
                const auto [i,x]=sound.values[j];
                if(i<voiceParams) values[i]=x;
                else if(i>=ModernVoice::First && i<ModernVoice::First+ModernVoice::Count) extra[i-ModernVoice::First]=x;
                else if(i>=matrixparam::First && i<matrixparam::First+matrixparam::Count) matrix[i-matrixparam::First]=x;
                else if(i>=pageparam::First && i<pageparam::End) pages[i-pageparam::First]=x;
                else if(i>=extmod::First && i<extmod::End) extensions[i-extmod::First]=x;
                else if(i>=drivefx::First && i<drivefx::First+drivefx::Count) driveFx[i-drivefx::First]=x;
                else if(i==GuitarDrive::Enable) driveSettings.enabled=x;
                else if(i==GuitarDrive::Model) driveSettings.model=static_cast<int>(x);
                else if(i==GuitarDrive::Level) driveSettings.level=x;
                else if(i==GuitarDrive::Mix) driveSettings.mix=x;
            }
            drive.load(driveSettings);preset=index;applyAll();
            routeTarget=isModern()&&driveFx[0]>.5f;
            for(int i=0;i<NPARAMS;++i)
                if(!PARAMS[i].string_display && !PARAMS[i].momentary)dirty[i]=true;
            return;
        }
        stop();sequence.legacyReset();drive.load({});resetExtra(false);resetMatrix();pages.fill(index==0?0.f:1.f);extensions.fill(0);driveFx.fill(0);
        for(int i=0;i<voiceParams;++i) values[i]=PARAMS[i].def;
        switch(index) {
        case 1: values[Wave]=0;values[Cutoff]=.35f;values[EnvMod]=.6f;values[Decay]=.45f;break;
        case 2: values[Wave]=1;values[Cutoff]=.25f;values[Resonance]=.65f;values[EnvMod]=.65f;break;
        case 3: values[Wave]=1;values[Cutoff]=0;values[Resonance]=.12f;values[EnvMod]=0;values[Volume]=.8f;break;
        case 4: values[Wave]=0;values[Decay]=0;values[EnvMod]=.8f;values[Resonance]=.7f;break;
        case 5: values[Wave]=0;values[Cutoff]=.65f;values[Resonance]=.97f;values[EnvMod]=.65f;break;
        case 6: values[Mod]=1;values[Filter]=1;values[FilterDrive]=.8f;values[Cutoff]=.4f;values[Resonance]=.8f;break;
        case 7: values[Mod]=1;values[LfoDepth]=.8f;values[LfoRate]=.45f;values[Cutoff]=.4f;break;
        case 8: values[Wave]=0;values[Cutoff]=.4f;values[EnvMod]=.5f;drive.set(GuitarDrive::Enable,1);break;
        case 9: values[Wave]=1;values[Cutoff]=.3f;values[Resonance]=.65f;
            drive.set(GuitarDrive::Model,4);drive.set(GuitarDrive::Level,.45f);
            drive.set(GuitarDrive::Mix,.5f);drive.set(GuitarDrive::Enable,1);break;
        case 10:case 11:
            values[Wave]=0;values[Cutoff]=.25f;values[EnvMod]=.65f;values[Resonance]=.85f;
            sequence.set(MpcSequence::Length,16);
            for(int i=0;i<16;++i) {
                sequence.set(MpcSequence::Selected,static_cast<float>(i+1));
                const int notes[]{36,36,43,36,48,36,46,43,36,39,43,46,48,43,39,36};
                sequence.set(MpcSequence::Note,static_cast<float>(notes[i]));
                sequence.set(MpcSequence::Rest,(i%4==3 && index==10) ? 1 : 0);
                sequence.set(MpcSequence::Accent,i%4==0 ? 1 : 0);
                sequence.set(MpcSequence::Slide,index==11 && i%2==0 ? 1 : 0);
            }
            sequence.set(MpcSequence::Selected,1);sequence.set(MpcSequence::Enable,1);break;
        default:break;
        }
        applyAll();preset=index;
        for(int j=pageparam::First;j<drivefx::End;++j)dirty[j]=true;
        for(int j=matrixparam::First;j<matrixparam::First+matrixparam::Count;++j)dirty[j]=true;
        for(int j=ModernVoice::First;j<ModernVoice::First+ModernVoice::Count;++j)dirty[j]=true;
        for(int i=0;i<=presetParam;++i)
            if(!PARAMS[i].string_display && !PARAMS[i].momentary && i!=GuitarDrive::Status) dirty[i]=true;
    }
    int changed(char* key,int size) {
        const auto bankRevision=patterns->revision();const int bankStatus=patterns->status();
        if(bankRevision!=lastBankRevision){lastBankRevision=bankRevision;patternChanged();}
        if(bankStatus!=lastPatternStatus){lastPatternStatus=bankStatus;dirty[patternparam::SaveStatus]=dirty[patternparam::Info]=true;}
        const int banner=ui->banner(), preferenceStatus=ui->status();
        if(banner!=lastUiBanner){lastUiBanner=banner;dirty[uiparam::Banner]=true;}
        if(preferenceStatus!=lastUiStatus){lastUiStatus=preferenceStatus;dirty[uiparam::Status]=true;}
        const int rs=routingStatus();if(rs!=lastRoutingStatus){lastRoutingStatus=rs;dirty[drivefx::Status]=true;}
        const int ms=matrixStatus();if(ms!=lastMatrixStatus){lastMatrixStatus=ms;dirty[matrixparam::matrixStatus]=true;}
        const int status=static_cast<int>(drive.get(GuitarDrive::Status));
        if(status!=lastDriveStatus) {lastDriveStatus=status;dirty[GuitarDrive::Status]=true;}
        for(int i=0;i<NPARAMS;++i) if(dirty[i]) {
            dirty[i]=false;std::snprintf(key,size,"%s",PARAMS[i].key);return 1;
        }
        return sequence.changed(key,size);
    }
    void restore(const char* text) {
        // Parse into a separate array so a malformed/truncated chunk changes nothing.
        std::istringstream input(text);
        std::string version;
        input >> version;
        if (version != "JC303-MPC-1" && version != "JC303-MPC-2" && version != "JC303-MPC-3" && version != "JC303-MPC-4" && version != "JC303-MPC-5" && version != "JC303-MPC-6" && version != "JC303-MPC-7" && version != "JC303-MPC-8" && version != "JC303-MPC-9" && version != "JC303-MPC-10") return;
        const int stateVersion=version=="JC303-MPC-10"?10:version.back()-'0';
        auto restored = values;
        for (int i = 0; i < voiceParams; ++i) {
            std::string key;
            float value;
            if (!(input >> key >> value) || key != PARAMS[i].key || !valid(i, value)) return;
            restored[i] = value;
        }
        MpcSequence::Snapshot pattern;
        const bool hasSequence=stateVersion>=3;
        if(hasSequence && !MpcSequence::parse(input,pattern)) return;
        GuitarDrive::Settings driveSettings;
        int restoredPreset=0;
        if(stateVersion>=4) {
            std::string tag;
            if(!GuitarDrive::parse(input,driveSettings) || !(input>>tag>>restoredPreset) ||
               tag!="preset" || restoredPreset<0 || restoredPreset>=presetCount) return;
        }
        std::array<float,ModernVoice::Count> restoredExtra{};
        for(int j=0;j<ModernVoice::Count;++j){const auto& p=PARAMS[ModernVoice::First+j];restoredExtra[j]=p.nopts?p.def*(p.nopts-1):p.min+(p.max-p.min)*p.def;}
        restoredExtra[0]=0; // Old chunks select the unchanged legacy engine.
        if(stateVersion>=5) {
            std::string key;for(int j=0;j<ModernVoice::Count;++j)
                if(!(input>>key>>restoredExtra[j]) || key!=PARAMS[ModernVoice::First+j].key || !valid(ModernVoice::First+j,restoredExtra[j]))return;
        }
        MpcSequence::Extended extended;
        if(stateVersion>=6 && !MpcSequence::parseExtended(input,extended))return;
        if(stateVersion>=7 && !MpcSequence::parseGuide(input,extended))return;
        std::array<float,matrixparam::Count> restoredMatrix{};
        restoredMatrix[0]=restored[LfoDest];
        int startMode=0;
        if(stateVersion>=8){
            std::string tag,key;if(!(input>>tag)||tag!="MATRIX")return;
            for(int j=0;j<matrixparam::Count;++j)if(!(input>>key>>restoredMatrix[j]) || key!=PARAMS[matrixparam::First+j].key || !valid(matrixparam::First+j,restoredMatrix[j]))return;
            if(!(input>>tag>>startMode)||tag!="RUNMODE"||startMode<0||startMode>2)return;
            if(startMode>0 && extended.settings[0]<.5f)return;
        }
        std::array<float,pageparam::Count> restoredPages{1,1,1,1,1,1,1};
        std::array<float,extmod::Count> restoredExtensions{};
        if(stateVersion>=9){
            std::string tag,key;if(!(input>>tag)||tag!="SUBMODS")return;
            for(int j=0;j<pageparam::Count;++j)if(!(input>>key>>restoredPages[j])||key!=PARAMS[pageparam::First+j].key||!valid(pageparam::First+j,restoredPages[j]))return;
            if(!(input>>tag)||tag!="EXTMODS")return;
            for(int j=0;j<extmod::Count;++j)if(!(input>>key>>restoredExtensions[j])||key!=PARAMS[extmod::First+j].key||!valid(extmod::First+j,restoredExtensions[j]))return;
        }
        std::array<float,drivefx::Count> restoredDriveFx{};
        if(stateVersion>=10){
            std::string tag,key;if(!(input>>tag)||tag!="DRIVEFX")return;
            for(int j=0;j<drivefx::Count;++j)if(!(input>>key>>restoredDriveFx[j])||key!=PARAMS[drivefx::First+j].key||!valid(drivefx::First+j,restoredDriveFx[j]))return;
        }
        std::string trailing;
        if (input >> trailing) return;
        if (version == "JC303-MPC-1") restored[Slide] *= 358.0f/998.0f;
        patternLearning=false;patternMode=0;activePattern=-1;patternMessage=0;patternChanged();
        stop();
        if(hasSequence) sequence.load(pattern); else sequence.legacyReset();
        if(stateVersion>=6)sequence.loadExtended(extended);
        drive.load(driveSettings);preset=restoredPreset;
        values = restored;extra=restoredExtra;matrix=restoredMatrix;pages=restoredPages;extensions=restoredExtensions;driveFx=restoredDriveFx;route=routeTarget=isModern()&&driveFx[0]>.5f;routeGain=1;
        sequence.set(runparam::Mode,startMode);
        applyAll();
    }
    static bool valid(int i, float x) {
        const auto& p = PARAMS[i];
        return std::isfinite(x) && x >= (p.nopts ? 0 : p.min) && x <= (p.nopts ? p.nopts - 1 : p.max) &&
               (!p.nopts || x == std::round(x));
    }
};

// Immutable, allocation-free lookup. The wrapper supplies string keys for
// every numeric read/write; a linear scan multiplied the cost of large edits.
constexpr unsigned keySlots=2048;
unsigned keyHash(const char* key){unsigned h=2166136261u;for(;*key;++key){h^=static_cast<unsigned char>(*key);h*=16777619u;}return h;}
const std::array<int,keySlots>& parameterIndex(){
    static const auto table=[](){
        std::array<int,keySlots> result{};result.fill(-1);
        for(int i=0;i<NPARAMS;++i){unsigned slot=keyHash(PARAMS[i].key)&(keySlots-1);while(result[slot]>=0)slot=(slot+1)&(keySlots-1);result[slot]=i;}
        return result;
    }();
    return table;
}
int indexOf(const char* key) {
    const auto& table=parameterIndex();unsigned slot=keyHash(key)&(keySlots-1);
    for(unsigned probe=0;probe<keySlots;++probe){int i=table[slot];if(i<0)return -1;if(!std::strcmp(key,PARAMS[i].key))return i;slot=(slot+1)&(keySlots-1);}
    return -1;
}
void* create(const char* directory) {
    (void)parameterIndex(); // construct lookup before any real-time call
    try { return new Voice(UiPreferences::shared(directory),PatternLibrary::shared(directory)); } catch (...) { return nullptr; }
}
void destroy(void* instance) { delete static_cast<Voice*>(instance); }
void midi(void* instance, const uint8_t* msg, int length) {
    if (!instance || !msg || length < 3) return;
    auto& v = *static_cast<Voice*>(instance);
    if(v.patternMidi(msg))return;
    const int status = msg[0] & 0xf0, note = msg[1] & 127, velocity = msg[2] & 127;
    if (status == 0x90 && velocity) {
        const bool legato=std::any_of(v.held.begin(),v.held.end(),[](bool x){return x;});
        v.sequence.recordNote(note,velocity,legato);
        if(v.sequence.inputNote(note,velocity) || v.sequence.active()) { v.held[note]=true; return; }
        // Repeated note-ons replace their old stack entry, avoiding stuck duplicates.
        if (v.held[note]) v.noteOn(note, 0);
        v.held[note] = true;
        v.silenced = false;
        v.noteOn(note, velocity); // third argument is detune, NOT a slide flag
    } else if (status == 0x80 || (status == 0x90 && !velocity)) {
        v.held[note] = false;
        if(v.sequence.inputNote(note,0) || v.sequence.active()) return;
        v.noteOn(note, 0);
    } else if (status == 0xb0 && (note == 120 || note == 123)) {
        v.sequence.stop();
        v.stop(note == 120);
        for(auto& held:v.patternButtonNotes)held.reset();
        v.buttonPressTime.fill({});
    } else if(status==0xb0 && note==64) {
        if(velocity>=64 && v.sustainArmed) { v.sequence.recordRest(); v.sustainArmed=false; }
        if(velocity<64) v.sustainArmed=true;
    }
}
void set(void* instance, const char* key, const char* text) {
    auto& v = *static_cast<Voice*>(instance);
    if(!std::strcmp(key,"__program_load")) {
        char* end=nullptr;long index=std::strtol(text,&end,10);
        if(end!=text && !*end && index>=0 && index<Voice::presetCount)v.loadPreset(static_cast<int>(index));
        return;
    }
    if (!std::strcmp(key, "state")) { v.restore(text); return; }
    if (!std::strcmp(key, "transport")) { if (text[0] == '0') {v.sequence.stop();v.stop();} return; }
    const int i = indexOf(key);
    if (i < 0) return;
    char* end = nullptr;
    float x = std::strtof(text, &end);
    if (end == text || *end || !std::isfinite(x)) return;
    x = std::max(PARAMS[i].nopts ? 0.0f : PARAMS[i].min,
                 std::min(PARAMS[i].nopts ? static_cast<float>(PARAMS[i].nopts - 1) : PARAMS[i].max, x));
    if (PARAMS[i].nopts) x = std::round(x);
    if (PARAMS[i].int_display) x=std::round(x);
    if(i>=patternparam::Slot&&i<patternparam::End){v.setPattern(i,x);v.dirty[i]=false;return;}
    if(i==uiparam::Banner){v.ui->banner(x>.5f);return;}
    if(i==uiparam::Status)return;
    if(i>=drivefx::First && i<drivefx::First+drivefx::Count){v.driveFx[i-drivefx::First]=x;if(i==drivefx::Disperse)v.drive.setDisperse(x);return;}
    if(i==drivefx::Status)return;
    if(i>=pageparam::First && i<pageparam::End){if(v.pages[i-pageparam::First]!=x){v.pages[i-pageparam::First]=x;v.applyAll();}return;}
    if(i>=extmod::First && i<extmod::End){v.extensions[i-extmod::First]=x;v.modern.configure(v.values.data(),v.extra.data(),v.pages.data(),v.extensions.data());return;}
    if(i>=matrixparam::First && i<matrixparam::First+matrixparam::Count){
        if(v.matrix[i-matrixparam::First]==x)return;
        v.matrix[i-matrixparam::First]=x;
        if(i==matrixparam::matrixDest1 && x<=2){v.values[LfoDest]=x;v.apply(LfoDest);v.dirty[LfoDest]=true;}
        v.modern.configureMatrix(v.matrix.data(),v.pages.data());return;
    }
    if(i>=matrixparam::matrixStatus && i<matrixparam::End && i!=runparam::Mode)return;
    if(i==runparam::Mode){if(x!=v.sequence.get(i)){v.sequence.set(i,x);v.sequence.acknowledge(i);v.stop(true);}return;}
    if(i>=ModernVoice::First && i<ModernVoice::First+ModernVoice::Count){
        if(i==ModernVoice::Engine && x!=v.extra[0]){v.sequence.stop();v.stop(true);}
        v.extra[i-ModernVoice::First]=x;v.modern.configure(v.values.data(),v.extra.data(),v.pages.data(),v.extensions.data());return;
    }
    if(i==Voice::presetParam) {v.loadPreset(static_cast<int>(x));return;}
    if(i>=GuitarDrive::First && i<=GuitarDrive::Status) {v.drive.set(i,x);return;}
    if(i>=voiceParams) { v.sequence.set(i,x);v.sequence.acknowledge(i); return; }
    if(i==LfoDest){
        if(x==v.values[i] && x==v.matrix[0])return;
        v.values[i]=x;v.matrix[0]=x;v.apply(i);v.dirty[matrixparam::matrixDest1]=true;
        v.modern.configure(v.values.data(),v.extra.data(),v.pages.data(),v.extensions.data());v.modern.configureMatrix(v.matrix.data(),v.pages.data());return;
    }
    if (x == v.values[i]) return;
    v.values[i] = x;
    v.apply(i);
    v.modern.configure(v.values.data(),v.extra.data(),v.pages.data(),v.extensions.data());
}
int get(void* instance, const char* key, char* out, int size) {
    if (!out || size < 1) return 0;
    auto& v = *static_cast<Voice*>(instance);
    if(!std::strcmp(key,"__program_index"))return std::snprintf(out,size,"%d",v.preset);
    if(!std::strncmp(key,"__program_name:",15)) {
        char* end=nullptr;long index=std::strtol(key+15,&end,10);
        if(end==key+15 || *end || index<0 || index>=Voice::presetCount)return 0;
        return std::snprintf(out,size,"%s",index<Voice::legacyPresetCount?PARAMS[Voice::presetParam].opts[index]:factorySounds[index-Voice::legacyPresetCount].name);
    }
    if (!std::strcmp(key, "state")) {
        std::ostringstream state;
        state.precision(9);
        state << "JC303-MPC-10\n";
        for (int i = 0; i < voiceParams; ++i) state << PARAMS[i].key << ' ' << v.values[i] << '\n';
        v.sequence.save(state);
        v.drive.save(state);
        state<<"preset "<<v.preset<<'\n';
        for(int j=0;j<ModernVoice::Count;++j)state<<PARAMS[ModernVoice::First+j].key<<' '<<v.extra[j]<<'\n';
        v.sequence.saveExtended(state);
        v.sequence.saveGuide(state);
        state<<"MATRIX\n";
        for(int j=0;j<matrixparam::Count;++j)state<<PARAMS[matrixparam::First+j].key<<' '<<v.matrix[j]<<'\n';
        state<<"RUNMODE "<<v.sequence.get(runparam::Mode)<<'\n';
        state<<"SUBMODS\n";
        for(int j=0;j<pageparam::Count;++j)state<<PARAMS[pageparam::First+j].key<<' '<<v.pages[j]<<'\n';
        state<<"EXTMODS\n";
        for(int j=0;j<extmod::Count;++j)state<<PARAMS[extmod::First+j].key<<' '<<v.extensions[j]<<'\n';
        state<<"DRIVEFX\n";
        for(int j=0;j<drivefx::Count;++j)state<<PARAMS[drivefx::First+j].key<<' '<<v.driveFx[j]<<'\n';
        const auto text = state.str();
        if (text.size() >= static_cast<size_t>(size)) return 0;
        std::memcpy(out, text.c_str(), text.size() + 1);
        return static_cast<int>(text.size());
    }
    const int i = indexOf(key);
    if(i>=patternparam::Slot&&i<patternparam::End)return v.patternText(i,out,size);
    if(i==uiparam::Banner)return std::snprintf(out,size,"%d",v.ui->banner());
    if(i==uiparam::Status)return std::snprintf(out,size,"%d",v.ui->status());
    if(i>=drivefx::First && i<drivefx::First+drivefx::Count)return std::snprintf(out,size,"%.9g",v.driveFx[i-drivefx::First]);
    if(i==drivefx::Status)return std::snprintf(out,size,"%d",v.routingStatus());
    if(i>=pageparam::First && i<pageparam::End)return std::snprintf(out,size,"%.9g",v.pages[i-pageparam::First]);
    if(i>=extmod::First && i<extmod::End)return std::snprintf(out,size,"%.9g",v.extensions[i-extmod::First]);
    if(i>=matrixparam::First && i<matrixparam::First+matrixparam::Count)return std::snprintf(out,size,"%.9g",v.matrix[i-matrixparam::First]);
    if(i==matrixparam::matrixStatus)return std::snprintf(out,size,"%d",v.matrixStatus());
    if(i==matrixparam::matrixSource1)return std::snprintf(out,size,"LFO (fixed)");
    if(i==matrixparam::matrixSource2)return std::snprintf(out,size,"Env (fixed)");
    if(i>=ModernVoice::First && i<ModernVoice::First+ModernVoice::Count)return std::snprintf(out,size,"%.9g",v.extra[i-ModernVoice::First]);
    if(i==Voice::presetParam) return std::snprintf(out,size,"%d",v.preset<Voice::legacyPresetCount?v.preset:0);
    if(i>=GuitarDrive::First && i<=GuitarDrive::Status) return std::snprintf(out,size,"%.9g",v.drive.get(i));
    if (i >= voiceParams) return v.sequence.text(i,out,size);
    if (i >= 0) return std::snprintf(out, size, "%.9g", v.values[i]);
    const std::string name(key);
    if(name.size()>3 && name.substr(name.size()-3)=="_on") {
        const int j=indexOf(name.substr(0,name.size()-3).c_str());
        if(j>=MpcSequence::TileFirst) return std::snprintf(out,size,"%d",v.sequence.tileOn(j));
    }
    if (name.size() > 8 && name.substr(name.size() - 8) == "_display") {
        const int j = indexOf(name.substr(0, name.size() - 8).c_str());
        if (j < 0) return 0;
        if(j==drivefx::Disperse)return v.driveFx[1]<=0?std::snprintf(out,size,"Off"):std::snprintf(out,size,"%.0f Hz",150.0*std::pow(20.0,v.driveFx[1]));
        if(j>=extmod::First && j<extmod::End){
            float x=v.extensions[j-extmod::First];
            if(j==extmod::First)return std::snprintf(out,size,"%.1f deg",x*360);
            if(j==extmod::First+3)return std::snprintf(out,size,"%.1f ms",15.0*std::pow(2000.0/15.0,x));
            return std::snprintf(out,size,"%+.1f %%",100*x);
        }
        if(j>=matrixparam::First && j<matrixparam::First+matrixparam::Count)return std::snprintf(out,size,"%+.1f %%",100*v.matrix[j-matrixparam::First]);
        if(j>=ModernVoice::First && j<ModernVoice::First+ModernVoice::Count){
            float x=v.extra[j-ModernVoice::First];
            if(j==ModernVoice::Saturation)return std::snprintf(out,size,"+%.1f dB",x);
            if(j==ModernVoice::Trim)return std::snprintf(out,size,"%.2f x",x);
            return std::snprintf(out,size,"%.1f %%",100*x);
        }
        if(j>=GuitarDrive::First && j<=GuitarDrive::Status) return v.drive.display(j,out,size);
        if(j>=voiceParams) return v.sequence.display(j,out,size);
        const double x = v.values[j];
        switch (j) {
        case Wave: return std::snprintf(out, size, "%.0f %%", 100*x);
        case Tune: return std::snprintf(out, size, "%.1f Hz", linear(x, 400, 480));
        case Cutoff: return std::snprintf(out, size, "%.0f Hz", exponential(x, 314, 2394));
        case Decay: return std::snprintf(out, size, "%.0f ms", exponential(x, v.values[Mod] >= .5 && v.pages[0]>.5 ? 30 : 200, v.values[Mod] >= .5 && v.pages[0]>.5 ? 3000 : 2000));
        case Volume: return std::snprintf(out, size, "%.1f dB", linear(x, -60, 0));
        case NormalDecay: case AccentDecay: return std::snprintf(out, size, "%.0f ms", linear(x, 30, 3000));
        case Feedback: return std::snprintf(out, size, "%.0f Hz", exponential(x, 350, 100));
        case Attack: return std::snprintf(out, size, "%.1f ms", exponential(x, .3, 3000));
        case Slide: return std::snprintf(out, size, "%.0f ms", linear(x, 2, 1000));
        case Shaper: return std::snprintf(out, size, "%.1f dB", linear(x, 25, 80));
        case FilterDrive:
            if (v.values[Mod] < .5f) return std::snprintf(out, size, "Mods off");
            if (static_cast<int>(v.values[Filter]) == rosic::FILTER_TEEBEE) return std::snprintf(out, size, "Diode only");
            return std::snprintf(out, size, "%.1f dB", 9*x);
        case LfoRate: return std::snprintf(out, size, "%.2f Hz", exponential(x, .1, 20));
        default: return std::snprintf(out, size, "%.0f %%", 100*x);
        }
    }
    return 0;
}
void render(void* instance, mpc_sample_t* out, int frames) {
    auto& v = *static_cast<Voice*>(instance);
    v.drive.setMixModulation(v.isModern()&&v.values[Mod]>=.5f?static_cast<float>(v.modern.driveModulation()):0.0f);
    // Only the active voice's final table is needed. All intermediate parameter
    // writes before this block remain visible through the unchanged saved values.
    if(!v.isModern() && v.legacyShaperDesired!=v.legacyShaperApplied){v.core.setTanhShaperDrive(v.legacyShaperDesired);v.legacyShaperApplied=v.legacyShaperDesired;}
    if(v.isModern())v.modern.prepareRender();
    v.drive.beginRender();
    v.routeTarget=v.isModern()&&v.driveFx[0]>.5f;
    if(!v.drive.processing() || v.silenced){v.route=v.routeTarget;v.routeGain=1;}
    // Post-VCA has no feedback from Drive into the voice. Under stable
    // routing, generate bounded dry chunks and run the same recurrent network
    // over a span. Wrapper MIDI splits and per-sample sequencer/pitch stay exact.
    // Only onVoiceNote runs inside sequence.sample(), and it clears silenced;
    // immediate panic and all parameter/routing changes are serialized outside.
    if(frames>=GuitarDrive::MinBlockFrames && !v.silenced &&
       v.route==0 && v.routeTarget==0 && v.routeGain==1 && v.drive.canProcessBlock()) {
        alignas(16) float mono[GuitarDrive::BlockCapacity];
        for(int offset=0;offset<frames;) {
            const int count=std::min(frames-offset,GuitarDrive::BlockCapacity);
            for(int i=0;i<count;++i) {
                v.sequence.sample();
                double pitch=v.sequence.pitchMod();
                if(pitch!=v.lastPitchMod){if(v.isModern())v.modern.pitchBend(pitch);else v.core.setPitchBend(pitch);v.lastPitchMod=pitch;}
                mono[i]=static_cast<float>(v.isModern()?v.modern.sample():v.core.getSample());
            }
            v.drive.processBlock(mono,count);
            for(int i=0;i<count;++i)out[2*(offset+i)]=out[2*(offset+i)+1]=mono[i];
            offset+=count;
        }
        return;
    }
    for (int i = 0; i < frames; ++i) {
        v.sequence.sample();
        double pitch=v.sequence.pitchMod();
        if(pitch!=v.lastPitchMod){if(v.isModern())v.modern.pitchBend(pitch);else v.core.setPitchBend(pitch);v.lastPitchMod=pitch;}
        const float routeGain=v.advanceRoute();
        const bool pre=v.isModern() && v.route==1 && v.drive.processing();
        const float dry = static_cast<float>(v.isModern()?v.modern.sample(pre?&v.drive:nullptr):v.core.getSample());
        const float x=(pre?dry:v.drive.process(v.silenced ? 0.0f : dry))*routeGain;
        out[2*i] = out[2*i+1] = v.silenced ? 0.0f : x;
    }
}
void position(void* instance,double ppq,double bpm,int playing,int frames) {
    auto& v=*static_cast<Voice*>(instance);
    if(std::isfinite(bpm)&&bpm>0)v.modern.tempo(bpm);
    v.sequence.begin(ppq,bpm,playing!=0,frames);
}
const mpc_engine_t api {create, destroy, midi, set, get, render, nullptr, position};
} // namespace

extern "C" const mpc_engine_t* mpc_engine() { return &api; }
extern "C" void mpc_engine_cycle(void* instance,double start,double end,int active) {
    static_cast<Voice*>(instance)->sequence.cycle(start,end,active!=0);
}
extern "C" int mpc_engine_changed(void* instance,char* key,int size) {
    return static_cast<Voice*>(instance)->changed(key,size);
}

extern "C" int mpc_engine_ui_only_input(const char* key) { return !std::strcmp(key,"patternMode")||!std::strncmp(key,"patternTouch",12)||!std::strcmp(key,"presetInfoBanner")||!std::strcmp(key,"patternLearn")||!std::strcmp(key,"patternForget")||!std::strcmp(key,"patternStore")||!std::strcmp(key,"patternLearnNext")||!std::strcmp(key,"patternLearnPrev"); }

extern "C" int mpc_engine_owns_cc(void* instance,const uint8_t* message){return static_cast<Voice*>(instance)->ownsCc(message);}
