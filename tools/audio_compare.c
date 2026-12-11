/* Exact old/new VST audio regression: setters and cached DSP coefficients.
 * Usage: audio_compare OLD.so NEW.so [--pin | --drive-models | --state RAW_STATE_FILE | --state-edits RAW_STATE_FILE]. Runs locally unless --pin is
 * explicitly requested on the device; never modifies settings or plugin files. */
#define main unused_generic_main
#include "../../mpc-vst-plugins-release-tools/tools/bench.c"
#undef main
#include "params.h"
#include <sched.h>
#include <sys/resource.h>
static unsigned random_state=1234567;
static float random_value(void){random_state=random_state*1664525u+1013904223u;return (random_state>>8)/16777216.f;}
static void units(AEffect*f,const char*key,float x){
 for(int i=0;i<NPARAMS;++i)if(!strcmp(PARAMS[i].key,key)){const param_t*p=&PARAMS[i];f->setParameter(f,i,p->nopts?x/(p->nopts-1):(x-p->min)/(p->max-p->min));return;}
 fprintf(stderr,"unknown %s\n",key);exit(2);
}
static AEffect*open_fx(const char*path,void**handle){
 *handle=dlopen(path,RTLD_NOW|RTLD_LOCAL);if(!*handle){fprintf(stderr,"%s\n",dlerror());exit(2);}AEffect*(*entry)(hostcb)=dlsym(*handle,"VSTPluginMain");AEffect*f=entry?entry(host):NULL;if(!f)exit(2);
 f->dispatcher(f,effOpen,0,0,0,0);f->dispatcher(f,effSetSampleRate,0,0,0,SR);f->dispatcher(f,effSetBlockSize,0,BLOCK,0,0);f->dispatcher(f,effMainsChanged,0,1,0,0);return f;
}
/* Optional private fixture: raw engine state, e.g. decoded from a native XPL.
 * State files are inputs only; no fixture sound or user data is embedded here.
 * Compare at synthetic 120 BPM. This is audio regression, not a CPU benchmark. */
static float normalized(AEffect*f,const char*key){
 for(int i=0;i<NPARAMS;++i)if(!strcmp(PARAMS[i].key,key))return f->getParameter(f,i);
 fprintf(stderr,"unknown parameter %s\n",key);exit(2);
}
static int wait_models(AEffect**f,float*outs[2][2]){
 int attempt;
 for(attempt=0;attempt<30000;++attempt){
  for(int j=0;j<2;++j)f[j]->processReplacing(f[j],ins,outs[j],BLOCK);
  int ready=0;
  for(int j=0;j<2;++j){
   // Drive reports OFF while bypassed. Briefly query with the switch enabled,
   // then restore bypass before the next audio call: neither network advances.
   units(f[j],"driveEnabled",1);
   float status=normalized(f[j],"driveStatus");
   units(f[j],"driveEnabled",0);
   if(status>.9f){fprintf(stderr,"fixture model failed to prepare\n");return 0;}
   if(status>=.6f)++ready;
  }
  if(ready==2)break;
  struct timespec delay={0,1000000};nanosleep(&delay,NULL);
 }
 if(attempt==30000){fprintf(stderr,"fixture model preparation timed out\n");return 0;}
 return 1;
}
static void fixture_midi(AEffect*f,int status,int note,int velocity,int frame){
 memset(&mev[0],0,sizeof mev[0]);mev[0].type=1;mev[0].byteSize=sizeof mev[0];mev[0].deltaFrames=frame;
 mev[0].midi[0]=status;mev[0].midi[1]=note;mev[0].midi[2]=velocity;
 evs.num=1;evs.ev[0]=&mev[0];f->dispatcher(f,effProcessEvents,0,0,&evs,0);
}
static int compare_state(const char*old,const char*next,const char*path,int edits){
 FILE*file=fopen(path,"rb");if(!file){perror("state file");return 2;}
 if(fseek(file,0,SEEK_END)){fclose(file);return 2;}
 long n=ftell(file);if(n<1 || n>1048576){fclose(file);return 2;}
 rewind(file);char*state=calloc((size_t)n+1,1);if(!state){fclose(file);return 2;}
 if(fread(state,1,(size_t)n,file)!=(size_t)n){fclose(file);free(state);return 2;}fclose(file);
 if(strncmp(state,"JC303-MPC-10\n",13)){fprintf(stderr,"expected JC303-MPC-10 state\n");free(state);return 2;}
 memset(&ti,0,sizeof ti);ti.sampleRate=SR;ti.tempo=120;ti.tsNum=4;ti.tsDen=4;ti.flags=1<<9|1<<10;
 void*h[2];AEffect*f[2]={open_fx(old,&h[0]),open_fx(next,&h[1])};
 float saved_drive[2];float output[2][2][BLOCK];float*outs[2][2]={{output[0][0],output[0][1]},{output[1][0],output[1][1]}};
 if(!wait_models(f,outs))return 2; // synchronize default-model initialization first
 for(int j=0;j<2;++j){
  f[j]->dispatcher(f[j],24,0,n,state,0);
  void*actual=NULL;f[j]->dispatcher(f[j],23,0,0,&actual,0);
  if(!actual || strcmp(actual,state)){fprintf(stderr,"fixture did not restore exactly in binary %d\n",j);return 1;}
  saved_drive[j]=normalized(f[j],"driveEnabled");units(f[j],"driveEnabled",0);
 }
 // Waiting for asynchronous model preparation must not advance one network
 // more than the other. Keep Drive bypassed and transport stopped until ready.
 if(!wait_models(f,outs))return 2;
 for(int j=0;j<2;++j)units(f[j],"driveEnabled",saved_drive[j]);
 for(int b=0;b<64;++b)for(int j=0;j<2;++j)f[j]->processReplacing(f[j],ins,outs[j],BLOCK);
 ti.samplePos=0;ti.ppqPos=0;ti.flags|=2;
 double energy=0;long samples=0;
 const int blocks=edits?1024:4096;
 for(int b=0;b<blocks;++b){
  if(edits){
   if(b==784)ti.flags&=~2;
   if(b==800)ti.flags|=2;
   for(int j=0;j<2;++j){
    if(b==64)units(f[j],"driveLevel",.72f);
    if(b==128)units(f[j],"driveMix",1);
    if(b==192)units(f[j],"driveMix",0);
    if(b==256)units(f[j],"driveMix",.35f);
    if(b==320)units(f[j],"drivePreVca",1);
    if(b==384)units(f[j],"drivePreVca",0);
    if(b==448)units(f[j],"driveDisperse",.4f);
    if(b==512)units(f[j],"driveDisperse",0);
    if(b==576)units(f[j],"matrixDest1",5); // block-rate Overdrive modulation
    if(b==640)units(f[j],"driveEnabled",0);
    if(b==704)units(f[j],"driveEnabled",1);
    if(b==768)fixture_midi(f[j],0xb0,120,0,0);
    if(b==896)units(f[j],"seqEnabled",0);
    if(b==900)fixture_midi(f[j],0x90,60,110,7);
    if(b==904)fixture_midi(f[j],0x80,60,0,11);
   }
  }
  for(int j=0;j<2;++j)f[j]->processReplacing(f[j],ins,outs[j],BLOCK);
  for(int i=0;i<BLOCK;++i){
   float a=output[0][0][i],bb=output[1][0][i];
   if(memcmp(&a,&bb,sizeof a) || a!=output[0][1][i] || bb!=output[1][1][i] || !isfinite(a)){
    fprintf(stderr,"fixture mismatch block%d sample%d old%.9g new%.9g\n",b,i,a,bb);return 1;
   }
   energy+=(double)a*a;++samples;
  }
  ti.samplePos+=BLOCK;ti.ppqPos+=BLOCK*120./(60*SR);
 }
 if(energy<1e-8){fprintf(stderr,"silent fixture\n");return 2;}
 for(int j=0;j<2;++j){f[j]->dispatcher(f[j],effClose,0,0,0,0);dlclose(h[j]);}
 free(state);printf("Private state fixture: %ld samples bit-identical at 120 BPM with synchronized neural-model preparation%s PASS\n",samples,edits?" and ramp/routing/Disperse/Overdrive/panic/transport/MIDI edits":"");return 0;
}
/* Compare all neural models through both real plugin binaries. Model loading
 * is synchronized with Drive bypassed so worker scheduling cannot skew history. */
static int compare_drive_models(const char* old,const char* next){
 long samples=0;
 for(int model=0;model<37;++model){
  memset(&ti,0,sizeof ti);ti.sampleRate=SR;ti.tempo=120;ti.tsNum=4;ti.tsDen=4;ti.flags=1<<9|1<<10;
  void*h[2];AEffect*f[2]={open_fx(old,&h[0]),open_fx(next,&h[1])};
  float output[2][2][BLOCK];float* outs[2][2]={{output[0][0],output[0][1]},{output[1][0],output[1][1]}};
  if(!wait_models(f,outs))return 2;
  for(int j=0;j<2;++j){units(f[j],"engine014",1);units(f[j],"seqEnabled",0);units(f[j],"driveLevel",.31f);units(f[j],"driveModel",model);}
  if(!wait_models(f,outs))return 2;
  for(int j=0;j<2;++j)units(f[j],"driveEnabled",1);
  for(int b=0;b<8;++b)for(int j=0;j<2;++j)f[j]->processReplacing(f[j],ins,outs[j],BLOCK);
  double energy=0;
  for(int b=0;b<256;++b){
   for(int j=0;j<2;++j){
    if(b==0)fixture_midi(f[j],0x90,48,100,0);
    if(b==32)units(f[j],"driveLevel",.73f);
    if(b==40)fixture_midi(f[j],0x90,72,110,7);
    if(b==64)units(f[j],"drivePreVca",1);
    if(b==80)fixture_midi(f[j],0x80,48,0,11);
    if(b==96)units(f[j],"driveMix",0);
    if(b==112)units(f[j],"driveMix",.6f);
    if(b==120)fixture_midi(f[j],0x80,72,0,0);
    if(b==128){units(f[j],"driveDisperse",.4f);fixture_midi(f[j],0x90,36,100,0);}
    if(b==160)units(f[j],"driveDisperse",0);
    if(b==192)units(f[j],"drivePreVca",0);
    if(b==200)fixture_midi(f[j],0xb0,120,0,0);
    if(b==208)fixture_midi(f[j],0x90,60,100,7);
    if(b==224)units(f[j],"driveEnabled",0);
    if(b==240)units(f[j],"driveEnabled",1);
    f[j]->processReplacing(f[j],ins,outs[j],BLOCK);
   }
   for(int n=0;n<BLOCK;++n){float a=output[0][0][n],v=output[1][0][n];
    if(memcmp(&a,&v,sizeof a)||!isfinite(a)||a!=output[0][1][n]||v!=output[1][1][n]){fprintf(stderr,"model%d block%d sample%d old%.9g new%.9g\n",model,b,n,a,v);return 1;}
    energy+=(double)a*a;++samples;
   }
  }
  if(energy<1e-8){fprintf(stderr,"model%d silent regression fixture\n",model);return 2;}
  for(int j=0;j<2;++j){f[j]->dispatcher(f[j],effClose,0,0,0,0);dlclose(h[j]);}
  printf("model %d exact old/new scalar/span, pre/post, ramps, zero/wet mix, Disperse, panic and MIDI PASS\n",model);fflush(stdout);
 }
 printf("All 37 models: %ld old/new VST samples bit-identical PASS\n",samples);return 0;
}
int main(int argc,char**argv){
 if(argc==4 && !strcmp(argv[3],"--drive-models"))return compare_drive_models(argv[1],argv[2]);
 if(argc==5 && !strcmp(argv[3],"--state"))return compare_state(argv[1],argv[2],argv[4],0);
 if(argc==5 && !strcmp(argv[3],"--state-edits"))return compare_state(argv[1],argv[2],argv[4],1);
 if(argc!=3 && argc!=4)return 2;
 if(argc==4){cpu_set_t cpus;CPU_ZERO(&cpus);CPU_SET(4,&cpus);if(strcmp(argv[3],"--pin") || sched_setaffinity(0,sizeof(cpus),&cpus) || setpriority(PRIO_PROCESS,0,19))return 2;}
 long samples=0;
 for(int test=0;test<49;++test){
  void*h[2];AEffect*f[2]={open_fx(argv[1],&h[0]),open_fx(argv[2],&h[1])};
  for(int j=0;j<2;++j){f[j]->dispatcher(f[j],2,0,10,0,0);units(f[j],"engine014",test>=2);units(f[j],"switchModState",1);units(f[j],"squareModel014",test==3);units(f[j],"waveform",1);units(f[j],"seqTiming",1);units(f[j],"seqLength64",64);units(f[j],"seqEnabled",test>=4);if(test>=6){units(f[j],"seqEnabled",0);units(f[j],"filterModel014",(test-6)%8);units(f[j],"filterBias014",0.4);units(f[j],"resonance",0.75);units(f[j],"filterQuality014",test>=14);units(f[j],"filterFm014",test>=14?0.3:0);units(f[j],"filterSaturation014",test>=14?4:0);}}
  if(test>=22)for(int j=0;j<2;++j){
   units(f[j],"oscModel014",(test-22)/8);
   units(f[j],"filterModel014",(test-22)%8);
   units(f[j],"filterQuality014",(test-22)%2);
   units(f[j],"superDetune014",.35);
   units(f[j],"slideTime",1);
   units(f[j],"subGain014",.2);
   units(f[j],"matrixSource3",7); // keytrack follows actual slewed pitch
   units(f[j],"matrixDest3",0);
   units(f[j],"matrixAmount3",.2);
  }
  if(test>=46)for(int j=0;j<2;++j){
   units(f[j],"engine014",0);
   units(f[j],"filterType",test-46);
  }
  memset(&ti,0,sizeof(ti));ti.sampleRate=SR;ti.tempo=120;ti.tsNum=4;ti.tsDen=4;ti.flags=2|1<<9|1<<10;
  double energy=0;
  const int blocks=test<6?512:256;
  for(int b=0;b<blocks;++b){
   float drive[5];for(int n=0;n<5;++n)drive[n]=random_value();
   for(int j=0;j<2;++j){
    for(int n=0;n<(test<6?5:0);++n){units(f[j],"sqrDriver",drive[n]);units(f[j],"switchModState",n%2);units(f[j],"circuitEnabled",n%2);units(f[j],"oscModsEnabled",n%2);units(f[j],"filterModsEnabled",n%2);}
    units(f[j],"switchModState",1);units(f[j],"circuitEnabled",1);units(f[j],"oscModsEnabled",1);units(f[j],"filterModsEnabled",1);
    units(f[j],"seqSelected64",1+b%64);units(f[j],"seqNote",36+b%25);units(f[j],"seqGridAccent1",b%2);units(f[j],"seqGridSlide2",b%2);units(f[j],"seqKeyRoot",b%12);units(f[j],"seqKeyScale",b%20);
    if(test>=14 && test<22 && b%32==0)units(f[j],"filterModel014",(b/32+test)%8);
    if(test>=6 && (test<22 || b>=128)){units(f[j],"cutoff",0.1+((b*137)%800)*0.001);units(f[j],"filterBias014",(b%10)*0.08);}
    if(test>=6 && test<22 && b%128==64){fx=f[j];send_notes(0,1,36);}
    if((test<4 && b%64==0) || (test>=6 && test<22 && b%128==0)){fx=f[j];send_notes(0,1,36);send_notes(1,1,36);}
    if(test>=22){
     if(test>=46 && b%16==0){
      units(f[j],"filterType",(b/16+test)%3);
      units(f[j],"resonance",(b/16%5)*.24);
      units(f[j],"filterDrive",(b/16%4)*.3);
     }
     fx=f[j];
     if(b==0 || b==16 || b==64 || b==96 || b==160 || b==224)
      send_notes(1,1,b==0?36:b==16?60:b==64?96:b==96?24:b==160?48:72);
     if(b==32 || b==48 || b==80 || b==128)
      send_notes(0,1,b==32?60:b==48?36:b==80?96:24);
     if(b%32==0){units(f[j],"feedbackFilter",.2+(b/32%3)*.3);units(f[j],"superDetune014",(b/32%3)*.5);units(f[j],"tuning",.1+(b/32%3)*.4);}
     if(b%64==0)units(f[j],"reverseGate014",b/64%2);
     if(b==128 || b==192){
      // Host sample-rate reconfiguration must retain the envelope cache and
      // update phase increments. No device/host settings are touched.
      f[j]->dispatcher(f[j],effSetSampleRate,0,0,0,b==128?48000:44100);
     }
    }
   }
   float a[BLOCK],ar[BLOCK],bb[BLOCK],br[BLOCK];float*oa[]={a,ar},*ob[]={bb,br};f[0]->processReplacing(f[0],ins,oa,BLOCK);f[1]->processReplacing(f[1],ins,ob,BLOCK);
   for(int i=0;i<BLOCK;++i){if(memcmp(&a[i],&bb[i],sizeof(float)) || a[i]!=ar[i] || bb[i]!=br[i] || !isfinite(a[i])){fprintf(stderr,"audio mismatch test%d block%d sample%d old%.9g new%.9g\n",test,b,i,a[i],bb[i]);return 1;}energy+=a[i]*a[i];++samples;}
   ti.samplePos+=BLOCK;ti.ppqPos+=BLOCK*120./(60*SR);
  }
  if(energy<1e-8){fprintf(stderr,"silent comparison\n");return 2;}
  for(int j=0;j<2;++j){f[j]->dispatcher(f[j],effClose,0,0,0,0);dlclose(h[j]);}
  printf("test%d: %d samples bit-identical under drive/bypass/step/scale/filter edits\n",test,blocks*BLOCK);fflush(stdout);
 }
 printf("%ld samples compared; exact old/new audio PASS (49 scenarios: 24 modern oscillator/filter combinations, 3 legacy switching cases)\n",samples);return 0;
}
