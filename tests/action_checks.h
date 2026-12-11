#pragma once
// Reproduce down/up high pulses against a host-side native button cache. A
// rejected/debounced second high must still get an OFF update without audio.
static void actionChecks(){
    Plugin p(false);p.units("seqTiming",1);
    HostUi ui;ui.echo=true;
    struct ResetUi {~ResetUi(){activeUi=nullptr;}} resetUi;
    activeUi=&ui;
    auto waitOff=[&](int i){
        for(int n=0;n<100&&ui.cached[i]>.5f;++n)std::this_thread::sleep_for(std::chrono::milliseconds(5));
        require(ui.cached[i]==0&&ui.reports[i]>0,"one-shot button stayed latched in host cache");
    };
    const char* keys[]={"seqGenerate","seqClear","seqUndo","seqRedo","seqCopy","seqPaste","seqShiftLeft","seqShiftRight","seqTriggerStop","seqCopyPage","seqPastePage","seqClearPage","seqTransDown","seqTransUp","patternStore","patternReload","patternForget","patternRecall1","patternRecall16","seqCell1_0","seqOctCell1_0"};
    for(const char* key:keys){const int i=index(key);require(PARAMS[i].momentary,"action key lost its one-shot flag");
        ui.cached[i]=1;ui.reports[i]=0;HostUi::inWrite=true;p.fx->set(p.fx,i,1);HostUi::inWrite=false;waitOff(i);
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
        ui.cached[i]=1;ui.reports[i]=0;HostUi::inWrite=true;p.fx->set(p.fx,i,1);HostUi::inWrite=false;waitOff(i);
        require(p.fx->get(p.fx,i)==0,"action getter must spring back to zero");
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(300));
    p.units("seqSelected64",1);p.units("seqNote",36);p.units("seqRest",0);
    const int up=index("seqTransUp");
    auto press=[&]{ui.cached[up]=1;ui.reports[up]=0;p.fx->set(p.fx,up,1);waitOff(up);};
    press();require(std::abs(p.fx->get(p.fx,index("seqNote"))-37.f/127)<1e-6,"first one-shot action did not run");
    std::this_thread::sleep_for(std::chrono::milliseconds(20));press();
    require(std::abs(p.fx->get(p.fx,index("seqNote"))-37.f/127)<1e-6,"debounced mouse-up ran action twice");
    std::this_thread::sleep_for(std::chrono::milliseconds(300));press();
    require(std::abs(p.fx->get(p.fx,index("seqNote"))-38.f/127)<1e-6,"next independent tap required a manual OFF tap");
    activeUi=nullptr;
    std::puts("All visible one-shot actions: idle OFF feedback incldebounced high-up pulses, repeat taps act once and zero echoes inert PASS");
}
