#pragma once
// Compare span inference with the unchanged scalar Drive API. No shared
// inference oracle: both instances retain independent worker/network/DC state.
void driveBlockChecks(){
    GuitarDrive scalar,blocked;
    auto readyBypassed=[&]{
        const auto until=std::chrono::steady_clock::now()+std::chrono::seconds(30);
        for(;;){
            int ready=0;
            for(auto* d:{&scalar,&blocked}){
                d->beginRender();d->set(GuitarDrive::Enable,1);
                const int status=static_cast<int>(d->get(GuitarDrive::Status));
                d->set(GuitarDrive::Enable,0);
                require(status!=3,"block oracle model preparation failed");
                ready+=status==2;
            }
            if(ready==2)return;
            require(std::chrono::steady_clock::now()<until,"block oracle model preparation timeout");
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
    };
    int clock=0,currentModel=-1;
    auto compare=[&](int count){
        std::vector<float>a(count),b(count);
        for(int i=0;i<count;++i){const int t=clock+i;a[i]=.17f*std::sin(.037*t)+.06f*std::cos(.131*t)+(t%191==0?.33f:0);}
        b=a;scalar.beginRender();blocked.beginRender();
        for(auto& x:a)x=scalar.process(x);
        blocked.processBlock(b.data(),count);
        if(std::memcmp(a.data(),b.data(),a.size()*sizeof(float))!=0){
            for(int i=0;i<count;++i)if(std::memcmp(&a[i],&b[i],sizeof(float))!=0){
                std::fprintf(stderr,"Drive block mismatch model%d clock%d span%d sample%d scalar%.9g block%.9g\n",currentModel,clock,count,i,a[i],b[i]);break;
            }
            require(false,"Drive scalar/block audio or state differs");
        }
        for(float x:b)require(std::isfinite(x),"non-finite block Drive output");
        clock+=count;
    };
    readyBypassed();
    for(int model=0;model<jc303drive::modelCount;++model){
        currentModel=model;
        const float level=.15f+.3f*(model%3);
        for(auto*d:{&scalar,&blocked}){d->set(GuitarDrive::Level,level);d->set(GuitarDrive::Model,float(model));}
        readyBypassed();
        for(auto*d:{&scalar,&blocked})d->set(GuitarDrive::Enable,1);
        // First model can have a level ramp; later ones start at their exact
        // worker warmup level. Compare the transition into the block path.
        for(int b=0;b<4;++b)compare(128);
        require(blocked.canProcessBlock(),"steady ready model never enters block path");
        for(int n:{1,7,16,31,64,127,128,129,257})compare(n);
        // A scalar continuation detects a hidden-state/DC mismatch even if a
        // particular mix or waveform happens to hide an earlier output error.
        compare(9);compare(128);
        for(auto*d:{&scalar,&blocked})d->set(GuitarDrive::Enable,0);
        compare(512);
        require(!blocked.canProcessBlock(),"disabled model entered block path");
    }
    for(auto*d:{&scalar,&blocked})d->set(GuitarDrive::Enable,1);
    compare(512);require(blocked.canProcessBlock(),"re-enabled steady model not ready");
    for(float mix:{0.f,1.f,.82f}){
        for(auto*d:{&scalar,&blocked})d->set(GuitarDrive::Mix,mix);
        require(!blocked.canProcessBlock(),"mix ramp entered block path");
        for(int b=0;b<18;++b)compare(128);
        require(blocked.canProcessBlock(),"settled mix failed to enter block path");compare(257);
    }
    for(float mod:{.38f,-.9f,0.f}){
        for(auto*d:{&scalar,&blocked})d->setMixModulation(mod);
        require(blocked.canProcessBlock(),"constant mix modulation rejected");compare(257);
    }
    for(auto*d:{&scalar,&blocked})d->set(GuitarDrive::Level,.93f);
    require(!blocked.canProcessBlock(),"level ramp entered block path");
    for(int b=0;b<36;++b)compare(128);
    require(blocked.canProcessBlock(),"settled level failed to enter block path");compare(257);
    for(float amount:{.4f,0.f,.7f,0.f}){
        for(auto*d:{&scalar,&blocked})d->setDisperse(amount);
        require(blocked.canProcessBlock()==(amount==0),"Disperse fallback selection incorrect");compare(384);
    }
    for(auto*d:{&scalar,&blocked})d->set(GuitarDrive::Model,0);
    require(!blocked.canProcessBlock(),"pending model request entered block path");
    std::puts("37-model exact scalar/block Drive: variable spans, hidden/DC state, zero/wet mix, modulation, ramps, Disperse restart and pending-model fallback PASS");
}
