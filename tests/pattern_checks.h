#pragma once
#include "PatternLibrary.h"
#include <filesystem>
#include <fstream>
#include <iterator>
#include <unistd.h>
static PatternData patternFixture(int note){
    PatternData p;
    auto initial=[](int i){const auto& q=PARAMS[i];float value=q.nopts?q.def*(q.nopts-1):q.min+(q.max-q.min)*q.def;return (q.nopts||q.int_display)?std::round(value):value;};
    for(int i=0;i<19;++i)p.base[i]=initial(22+i);
    for(int i=0;i<int(p.settings.size());++i)p.settings[i]=initial(seqparam::First+i);
    p.settings[seqparam::seqTiming-seqparam::First]=1;
    p.settings[seqparam::seqLength64-seqparam::First]=64;
    for(int i=0;i<64;++i){p.steps[i].note=note+i%12;p.steps[i].rest=i%7==0;p.steps[i].slide=i%3==0;p.steps[i].accent=i%4==0;p.steps[i].vibrato=i%5==0;p.steps[i].tie=i%11==0;if(p.steps[i].tie)p.steps[i].rest=true;p.steps[i].mute=i%4==1;p.steps[i].hammer=i%3==1;p.steps[i].reverse=i%6==0;}
    p.guide.root=9;p.guide.kind=2;return p;
}
static void patternLibraryChecks(){
    char path[]="/tmp/jc303-pattern-test-XXXXXX";require(mkdtemp(path),"pattern library temporary directory");
    const std::string directory=path;const auto file=std::filesystem::path(directory)/"pattern-bank.txt";
    auto wait=[](const auto& p){for(int i=0;i<400&&p->status()==1;++i)std::this_thread::sleep_for(std::chrono::milliseconds(5));require(p->status()==0,"pattern library persistence");};
    auto first=patternFixture(36),last=patternFixture(60);
    {
        auto a=PatternLibrary::shared(path),b=PatternLibrary::shared(path);
        require(a==b&&a->mapping()==0,"shared library without predefined MIDI assignment");
        require(!std::filesystem::exists(file),"opening creates no library file");
        for(int i=0;i<16;++i)require(!a->present(i),"fresh bank must be empty");
        require(a->store(0,first)&&a->store(15,last),"store independent first/last patterns");
        require(a->learn(3,20),"learn CC overlapping wrapper's default mapping");wait(a);
        PatternData unchanged=last;uint64_t revision=0;
        require(b->recall(1,unchanged,revision)==0&&unchanged.steps[0].note==60,"empty slot must preserve current pattern");
        require(!a->learn(3,64)&&!a->learn(3,123)&&!a->learn(3,99),"sustain/panic/NRPN cannot be learned");
        first.steps[63].note=85;require(a->store(0,first),"store last edit before close");
    }
    std::string legacyBank;
    {std::ifstream input(file);legacyBank.assign(std::istreambuf_iterator<char>(input),{});}
    require(legacyBank.find("JC303-PATTERN-BANK-2 ")==0,"new banks must carry version2");
    legacyBank="JC303-PATTERN-BANK-1 405\n"+legacyBank.substr(legacyBank.find('\n')+1);
    {std::ofstream output(file);output<<legacyBank;}
    {
        auto a=PatternLibrary::shared(path);PatternData restored;uint64_t revision=0;
        require(!a->invalid()&&a->mapping()==1+3*128+20,"MIDI learn persists across instance lifetimes");
        require(a->recall(0,restored,revision)==1&&restored.base==first.base&&restored.settings==first.settings,"pattern timing/settings persistence");
        for(int i=0;i<64;++i)require(restored.steps[i].note==first.steps[i].note&&restored.steps[i].slide==first.steps[i].slide&&restored.steps[i].vibrato==first.steps[i].vibrato&&restored.steps[i].rest==first.steps[i].rest&&restored.steps[i].accent==first.steps[i].accent&&restored.steps[i].tie==first.steps[i].tie&&restored.steps[i].mute==first.steps[i].mute&&restored.steps[i].hammer==first.steps[i].hammer&&restored.steps[i].reverse==first.steps[i].reverse,"all 64 notes/articulations persist");
        require(restored.guide.root==9&&restored.guide.kind==2,"pattern key/scale persistence");
        require(a->recall(15,restored,revision)==1&&restored.steps[0].note==60,"slot16 survives reopen");
        {std::ifstream input(file);std::string unchanged((std::istreambuf_iterator<char>(input)),{});require(unchanged==legacyBank,"opening a legacy bank must not rewrite it");}
        require(a->learnButton(1,3,21,false)&&a->learnButton(2,3,62,true),"independent NEXT/PREV assignments");wait(a);
    }
    {auto a=PatternLibrary::shared(path);
        require(a->mapping()==405&&a->mapping(1)==406&&a->mapping(2)==2049+3*128+62,"all three MIDI assignments persist independently");
        require(a->learnButton(1,3,20,false)&&a->mapping()==0&&a->mapping(1)==405,"relearning one controller must move its role");
        require(a->forget(),"clear all learned MIDI roles");wait(a);}
    {auto a=PatternLibrary::shared(path);require(a->mapping()==0&&a->mapping(1)==0&&a->mapping(2)==0&&a->present(0),"forget preserves sounds/patterns");}
    {
        auto a=PatternLibrary::shared(path);
        require(a->learnButton(3,5,10,true)&&a->learnButton(18,5,20,false),"direct slot1/16 mappings accepted");wait(a);
    }
    {std::ifstream input(file);std::string header;input>>header;require(header=="JC303-PATTERN-BANK-3","direct mappings need version3");}
    {
        auto a=PatternLibrary::shared(path);PatternData restored;uint64_t revision=0;
        require(!a->invalid()&&a->mapping(3)==2049+5*128+10&&a->mapping(18)==1+5*128+20,"direct mappings survive full reopen");
        require(a->recall(0,restored,revision)==1&&restored.steps[63].note==85,"V3 retains original patterns");
        require(a->learnButton(1,5,10,true)&&a->mapping(3)==0,"duplicate moves direct assignment to NEXT");
        require(a->learnButton(5,5,10,true)&&a->mapping(1)==0,"duplicate moves NEXT assignment to direct slot");
        require(!a->learnButton(PatternLibrary::MappingCount,0,10,true),"reject out-of-range role");
        require(a->forget(),"clear all19 roles");wait(a);
    }
    {std::ifstream input(file);std::string header;input>>header;require(header=="JC303-PATTERN-BANK-2","clearing direct mappings restores compatibleV2");}
    {std::ofstream stream(file);stream<<"JC303-PATTERN-BANK-1 0\nSLOT 1 1\ntruncated";}
    {
        auto a=PatternLibrary::shared(path);require(a->invalid()&&!a->present(0)&&a->status()==2,"malformed bank must load transactionally");
        require(!a->store(0,first)&&!a->learn(0,74),"never overwrite a corrupt user's bank");
    }
    std::filesystem::remove(file);const auto original=std::filesystem::path(directory)/"original";
    {std::ofstream stream(original);stream<<"keep";}
    std::filesystem::create_symlink(original,file);
    {auto a=PatternLibrary::shared(path);require(a->invalid()&&!a->store(0,first),"symlink bank must not be read/overwritten");}
    std::ifstream in(original);std::string value;in>>value;require(value=="keep","bank symlink target changed");
    std::filesystem::remove_all(directory);
    std::puts("Pattern library: 16 slots, all64 data/timing/key persistence, sharing, MIDI learn/clear, empty/corrupt/symlink safety PASS");
}
static void patternChecks(){
    patternLibraryChecks();
    Plugin p(false);p.units("engine014",1);p.units("seqTiming",1);p.units("seqLength64",64);p.units("seqSelected64",1);p.units("seqNote",36);p.units("seqRest",0);
    p.set("patternForget",1);p.render(64);
    auto store=[&](int slot){p.units("patternStoreTarget",slot);p.set("patternStore",1);p.render(64);std::this_thread::sleep_for(std::chrono::milliseconds(375));};
    const auto original=chunk(p);store(1);require(chunk(p)==original,"storing must not change sound/project state");
    p.units("seqNote",72);p.units("seqSwing",23);p.units("seqKeyRoot",2);p.units("seqKeyScale",1);store(16);
    std::array<float,NPARAMS> sound{};
    auto soundIndex=[](int i){return i<22||(i>=59&&i<=85)||(i>=588&&i<=599)||(i>=603&&i<=619);};
    for(int i=0;i<NPARAMS;++i)if(soundIndex(i))sound[i]=p.fx->get(p.fx,i);
    p.units("seqLength64",16);p.units("patternSlot",1);
    require(p.fx->get(p.fx,index("seqLength64"))==1,"bank must restore full64 length");
    require(p.fx->get(p.fx,index("seqNote"))==36.f/127,"Q-Link/automation slot recall failed");
    for(int i=0;i<NPARAMS;++i)if(soundIndex(i))require(p.fx->get(p.fx,i)==sound[i],"pattern recall altered a sound/UI control");
    p.units("seqNote",55);p.set("patternLearn",1);
    require(p.fx->dispatch(p.fx,26,index("patternLearn"),0,nullptr,0)==0,"MIDI learn should not be automatable");
    const float wave=p.fx->get(p.fx,index("waveform"));
    p.note(0xb3,20,127,17);p.render(64);
    require(p.fx->get(p.fx,index("patternLearn"))==0&&p.fx->get(p.fx,index("seqNote"))==55.f/127,"learning must not also recall");
    require(p.fx->get(p.fx,index("waveform"))==wave,"learning CC20 leaked into existing synth mapping");
    p.note(0xb3,20,127);p.render(64);
    require(p.fx->get(p.fx,index("seqNote"))==72.f/127&&p.fx->get(p.fx,index("waveform"))==wave,"learned CC must recall slot16 without changing sound");
    p.units("seqNote",51);p.note(0xb3,20,127);p.render(64);
    require(p.fx->get(p.fx,index("seqNote"))==51.f/127,"repeated controller value destroyed live edits/retriggered pattern");
    p.set("patternReload",1);p.render(64);require(p.fx->get(p.fx,index("seqNote"))==72.f/127,"explicit reload must restore edited pattern");
    p.note(0xb2,20,0);p.render(64);require(p.fx->get(p.fx,index("seqNote"))==72.f/127,"wrong MIDI channel switched pattern");
    p.note(0xb3,20,0);p.render(64);require(p.fx->get(p.fx,index("seqNote"))==36.f/127,"MIDI slot1 boundary failed");
    // Force the idle notifier to run between successive raw Q-Link positions.
    // Its redundant self-notification must not erase the gesture direction.
    p.units("patternSlot",1);std::this_thread::sleep_for(std::chrono::milliseconds(30));
    float previous=0;
    for(int k=1;k<=50;++k){p.set("patternSlot",.3f*k/15);std::this_thread::sleep_for(std::chrono::milliseconds(12));float now=p.fx->get(p.fx,index("patternSlot"));require(now>=previous,"idle UI feedback reversed pattern Q-Link sweep");previous=now;}
    require(previous==1,"pattern Q-Link sweep missed slot16");
    p.units("patternSlot",1);
    const auto saved=chunk(p);require(saved.find("patternSlot")==std::string::npos,"user library must be independent of sound chunks");
    p.fx->dispatch(p.fx,2,0,1,nullptr,0);p.set("patternRecall16",1);p.render(64);
    require(p.fx->get(p.fx,index("seqNote"))==72.f/127,"bank disappeared after sound program change");
    p.set("patternLearn",1);loadChunk(p,saved);require(p.fx->get(p.fx,index("patternLearn"))==0,"project restoration must cancel unfinished learning");p.note(0xb3,20,127);p.render(64);require(p.fx->get(p.fx,index("seqNote"))==72.f/127,"project restoration reset learned controller/library");
    {
        Plugin a(false),b(false);a.units("engine014",1);a.units("seqTiming",1);a.units("seqLength64",1);a.units("seqNote",36);a.units("seqRest",0);a.units("seqStartMode",2);a.units("seqEnabled",1);
        loadChunk(b,chunk(a));TimeInfo time;time.flags=(1<<9)|(1<<10);activeTime=&time;
        a.note(0x90,60,100);b.note(0x90,60,100);require(a.render(128)==b.render(128),"pattern timing control voices differ before MIDI");
        a.note(0xb3,20,127,37);auto changed=a.render(128),reference=b.render(128);activeTime=nullptr;
        require(std::equal(changed.begin(),changed.begin()+37,reference.begin()),"pattern switched before MIDI sample offset");
        require(changed!=reference,"sample-timed pattern switch had no effect");
    }
    // NEXT CC button: learn does not advance; release is inert; each high
    // pulse advances to the next STORED slot, wrapping over empty positions.
    const float tuningBeforeButton=p.fx->get(p.fx,index("tuning"));
    p.set("patternLearnNext",1);p.note(0xb3,21,127);p.render(64);
    require(p.fx->get(p.fx,index("patternLearnNext"))==0,"NEXT learn indicator did not switch off");
    p.note(0xb3,21,0);p.render(64);std::this_thread::sleep_for(std::chrono::milliseconds(170));
    p.note(0xb3,21,127);p.render(64);require(p.fx->get(p.fx,index("patternSlot"))==0,"NEXT must wrap from16 to1 and skip empty slots");
    p.note(0xb3,21,0);p.render(64);require(p.fx->get(p.fx,index("patternSlot"))==0,"CC release advanced twice");
    std::this_thread::sleep_for(std::chrono::milliseconds(170));p.note(0xb3,21,127);p.render(64);require(p.fx->get(p.fx,index("patternSlot"))==1,"second NEXT press did not select16");
    require(p.fx->get(p.fx,index("tuning"))==tuningBeforeButton,"NEXT CC button leaked into a synth control");
    // PREV note button must never play a synth note, even while learning.
    p.note(0xb0,120,0);p.render(64);p.set("patternLearnPrev",1);
    p.note(0x93,62,100);auto learningSilence=p.render(256);
    require(std::all_of(learningSilence.begin(),learningSilence.end(),[](float x){return x==0;}),"learning a MIDI note button played a synth note");
    require(p.fx->get(p.fx,index("patternLearnPrev"))==0,"PREV learn indicator did not switch off");
    p.note(0x83,62,0);p.render(64);p.note(0x93,62,100);p.render(64);
    require(p.fx->get(p.fx,index("patternSlot"))==0,"PREV must select previous stored slot");
    p.note(0x93,62,100);p.render(64);require(p.fx->get(p.fx,index("patternSlot"))==0,"held note button repeated without release");
    p.note(0x83,62,0);p.render(64);p.note(0x93,62,100);p.render(64);require(p.fx->get(p.fx,index("patternSlot"))==1,"PREV wrap from1 to16 failed");
    {
        Plugin a(false),b(false);a.units("engine014",1);a.units("seqEnabled",0);loadChunk(b,chunk(a));
        a.note(0x92,62,100);b.note(0x92,62,100);require(a.render(256)==b.render(256),"release-test control voices differ");
        a.note(0x83,62,0); // mapped controller release without a tracked down
        require(a.render(128)==b.render(128),"controller release cut a musical note on another channel");
    }
    p.note(0xb0,123,0);p.render(64);p.note(0x93,62,100);p.render(64);
    require(p.fx->get(p.fx,index("patternSlot"))==0,"hardware Stop did not rearm the note controller");
    p.set("patternLearnNext",1);p.set("patternLearn",1);p.set("patternLearnNext",0);
    require(p.fx->get(p.fx,index("patternLearn"))==1,"inactive learn button OFF echo cancelled a different role");
    p.set("patternLearn",0);p.set("patternForget",1);p.render(64);
    p.note(0x83,62,0);p.render(64); // consumes release even after Clear MIDI

    // Symmetric touch actions, independent from absolute automation/MIDI recall.
    auto touch=[&](int slot){std::string key="patternTouch"+std::to_string(slot);p.set(key.c_str(),1);p.render(64);std::this_thread::sleep_for(std::chrono::milliseconds(225));};
    p.units("seqNote",55);const auto beforeTouchStore=chunk(p);
    p.units("patternMode",1);touch(2);
    require(p.fx->get(p.fx,index("patternMode"))==0,"touch Store must disarm after success");
    require(chunk(p)==beforeTouchStore,"touch Store changed sound/current sequence");
    p.units("seqNote",61);p.units("patternMode",0);touch(2);
    require(p.fx->get(p.fx,index("seqNote"))==55.f/127,"Recall then slot did not restore stored sequence");
    require(p.fx->dispatch(p.fx,26,index("patternSlot"),0,nullptr,0)==1,"absolute recall must support host automation");
    require(p.fx->dispatch(p.fx,26,index("patternMode"),0,nullptr,0)==0&&p.fx->dispatch(p.fx,26,index("patternTouch1"),0,nullptr,0)==0,"touch Store/Learn mode must never be an automation target");
    p.units("patternMode",2);require(p.fx->get(p.fx,index("patternLearningSlot"))==0,"learn must wait for a target");
    touch(1);require(p.fx->get(p.fx,index("patternLearningSlot"))==1.f/16,"first learning slot marker missing");
    touch(16);require(p.fx->get(p.fx,index("patternLearningSlot"))==1,"learning target did not move to slot16");
    p.note(0x95,10,127);p.render(64);
    require(p.fx->get(p.fx,index("patternLearningSlot"))==0,"successful learn left its target marker on");
    require(p.fx->get(p.fx,index("seqNote"))==55.f/127&&p.fx->get(p.fx,index("patternMode"))==0,"slot learning must not also recall and must exit listening");
    p.note(0x85,10,0);p.note(0x95,10,127);p.render(64);
    require(p.fx->get(p.fx,index("seqNote"))==72.f/127,"direct note button did not recall slot16");
    p.units("seqNote",52);p.note(0x95,10,127);p.render(64);
    require(p.fx->get(p.fx,index("seqNote"))==52.f/127,"held direct note must not repeat");
    p.note(0x85,10,0);p.note(0x95,10,127);p.render(64);
    require(p.fx->get(p.fx,index("seqNote"))==72.f/127,"released direct button must rearm/reload same slot");
    p.note(0x85,10,0);p.units("patternMode",2);touch(1);const float waveDirect=p.fx->get(p.fx,index("waveform"));
    p.note(0xb5,20,127);p.render(64);std::this_thread::sleep_for(std::chrono::milliseconds(170));
    p.note(0xb5,20,127);p.render(64);
    require(p.fx->get(p.fx,index("seqNote"))==36.f/127&&p.fx->get(p.fx,index("waveform"))==waveDirect,"direct CC recall/default-CC capture isolation failed");
    p.note(0xb5,20,0);p.render(64);require(p.fx->get(p.fx,index("seqNote"))==36.f/127,"direct CC release recalled again");
    p.units("patternMode",2);touch(3);p.note(0x95,11,127);p.render(64);p.note(0x85,11,0);p.note(0x95,11,127);p.render(64);
    require(p.fx->get(p.fx,index("seqNote"))==36.f/127,"empty direct slot must preserve current sequence");
    p.note(0x85,11,0);p.units("patternSlot",16);
    require(p.fx->get(p.fx,index("seqNote"))==72.f/127,"absolute automation affected by touch mode/empty recall");
    {
        Plugin a(false),b(false);a.units("engine014",1);a.units("seqTiming",1);a.units("seqLength64",1);a.units("seqNote",36);a.units("seqRest",0);a.units("seqStartMode",2);a.units("seqEnabled",1);
        loadChunk(b,chunk(a));TimeInfo time;time.flags=(1<<9)|(1<<10);activeTime=&time;
        a.note(0x90,60,100);b.note(0x90,60,100);require(a.render(128)==b.render(128),"direct timing reference mismatch");
        a.note(0x95,10,127,37);auto changed=a.render(128),reference=b.render(128);activeTime=nullptr;
        require(std::equal(changed.begin(),changed.begin()+37,reference.begin())&&changed!=reference,"direct note recall ignored MIDI sample offset");
    }
    p.units("patternMode",2);touch(16);p.units("patternMode",0);
    require(p.fx->get(p.fx,index("patternLearningSlot"))==0,"cancelled learn left its target marker on");
    p.units("patternMode",2);touch(1);const auto markerProject=chunk(p);loadChunk(p,markerProject);
    require(p.fx->get(p.fx,index("patternLearningSlot"))==0,"project load left learning marker armed");
    p.units("patternMode",2);touch(1);p.set("patternForget",1);p.render(64);
    require(p.fx->get(p.fx,index("patternLearningSlot"))==0,"Clear MIDI left learning marker armed");
    require(p.fx->dispatch(p.fx,26,index("patternLearningSlot"),0,nullptr,0)==0,"learning marker must be readonly/nonautomatable");
    p.units("seqNote",49);p.note(0x95,12,127);p.render(64);
    require(p.fx->get(p.fx,index("seqNote"))==49.f/127,"cancelled learn still captured input");
    p.set("patternForget",1);p.render(64);
    std::puts("Symmetric Store/Recall, direct slot note/CC Learn, V1/V2/V3, automation flags and sample-timed song events PASS");

    // Gate and latched Trigger must survive changing only the pattern.
    auto core=std::make_unique<rosic::Open303>();MpcSequence seq(*core);seq.set(seqparam::seqTiming,1);seq.set(MpcSequence::Enable,1);
    auto pattern=patternFixture(48);pattern.settings[seqparam::seqLength64-seqparam::First]=1;pattern.steps[0].rest=false;
    for(int mode:{1,2}){
        seq.set(runparam::Mode,mode);seq.begin(0,120,false,1024);seq.inputNote(60,100);seq.sample();require(seq.active(),"pattern test trigger did not start");
        seq.recallBankPattern(pattern);seq.sample();require(seq.active()&&seq.get(runparam::Mode)==mode&&seq.get(MpcSequence::Enable)==1,"pattern recall cleared held/latched transport");
        seq.inputNote(60,0);seq.sample();require(seq.active()==(mode==2),"pattern recall changed Gate/Trigger release semantics");seq.stop();
    }
    std::puts("Pattern VST: separate sound state, two rotary targets, MIDI learn priority/channel/boundaries/repeats/clear, program/project recall and Gate/Trigger preservation PASS");
}
