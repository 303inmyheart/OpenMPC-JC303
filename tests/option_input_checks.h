// Issue #3: a reversed relative Q-Link tick must not look like an absolute
// drag just because the previous fractional request rounded to the next model.
void optionInputChecks() {
    for (int echoMode=0;echoMode<3;++echoMode) {
        Plugin p(false);
        HostUi ui; ui.echo=echoMode==1; activeUi=&ui;
        const int id=index("driveModel");
        auto write=[&](float value) {
            ui.cached[id]=value; // Native controls cache the value they send.
            p.set("driveModel",value);
            p.render(128);
            if(echoMode==2) p.set("driveModel",ui.cached[id]);
            return std::lround(p.fx->get(p.fx,id)*36);
        };
        for(float delta : {1.0f/128,0.01f}) {
            write(16.0f/36);
            for(int direction : {1,-1,1,-1}) {
                for(int k=0;k<4;++k) {
                    int before=std::lround(p.fx->get(p.fx,id)*36);
                    require(write(p.fx->get(p.fx,id)+direction*delta)==before+direction,
                            "Drive relative Q-Link tick stuck or reversed direction");
                }
            }
            for(int k=0;k<8;++k) {
                int direction=k%2?-1:1;
                int before=std::lround(p.fx->get(p.fx,id)*36);
                require(write(p.fx->get(p.fx,id)+direction*delta)==before+direction,
                        "Drive alternating slow ticks must move exactly one model");
            }
            write(0);
            for(int k=0;k<36;++k)
                require(write(p.fx->get(p.fx,id)+delta)==k+1,"Drive upward ticks skipped a model");
            require(write(1+delta)==36,"Drive maximum tick escaped range");
            for(int k=35;k>=0;--k)
                require(write(p.fx->get(p.fx,id)-delta)==k,"Drive downward ticks skipped a model");
            require(write(-delta)==0,"Drive minimum tick escaped range");
        }
        // A faster turn followed by a slow reversal uses a different quantum
        // from the previous event; it must not reintroduce the stuck value.
        for(float faster : {3.0f/128,0.02f,4.0f/128}) {
            for(float slower : {1.0f/128,0.01f}) {
                write(16.0f/36);
                int now=write(p.fx->get(p.fx,id)+faster);
                require(now>16,"Drive accelerated tick did not advance");
                require(write(p.fx->get(p.fx,id)-slower)==now-1,
                        "Drive fast-to-slow reversal stuck");
            }
        }
        write(16.0f/36);
        for(int k=0;k<12;++k) {
            int direction=k%2?-1:1;
            float delta=k%2?0.01f:1.0f/128;
            int before=std::lround(p.fx->get(p.fx,id)*36);
            require(write(p.fx->get(p.fx,id)+direction*delta)==before+direction,
                    "Drive mixed hardware tick sizes stuck");
        }
        // Absolute sweeps use the same normalized positions but must remain
        // monotonic, including the values just below an already rounded option.
        for(int count : {100,128}) {
            write(0);int previous=0;
            for(int k=1;k<=count;++k) {
                int now=write(float(k)/count);
                require(now>=previous && now-previous<=1,"Drive absolute upward sweep flickered or skipped");
                previous=now;
            }
            require(previous==36,"Drive absolute sweep missed last model");
            for(int k=count-1;k>=0;--k) {
                int now=write(float(k)/count);
                require(now<=previous && previous-now<=1,"Drive absolute downward sweep flickered or skipped");
                previous=now;
            }
            require(previous==0,"Drive absolute sweep missed first model");
        }
        for(int model : {17,0,36,4,25}) {
            require(write(float(model)/36)==model,"Drive exact touch/automation selected wrong model");
            for(int repeat=0;repeat<3;++repeat)
                require(write(float(model)/36)==model,"Drive repeated exact selection moved model");
        }
        // A held absolute fractional position is not repeated relative input.
        write(0);int held=write(.37f);
        for(int repeat=0;repeat<4;++repeat)
            require(write(.37f)==held,"Drive held absolute position drifted");
        activeUi=nullptr;
    }
    std::puts("Drive37: slow ticks/reversals/endpoints, absolute sweeps, exact touch/automation and held positions, no/immediate/delayed echoes PASS");
}
