#include "CircuitEngine.h"
#include <cstdio>
#include <cstdlib>
#include <random>
#include <vector>
#include <chrono>
using namespace ja;
#define REQUIRE(x) do{if(!(x)){std::fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);std::abort();}}while(0)
constexpr int N=48000;
double tone(Values a,int hz,int detect,int channel=0,bool antiphase=false,int fs=48000,double amplitude=.25){
 CircuitEngine e;e.prepare(fs,a);double re=0,im=0;
 for(int i=0;i<fs*2;++i){
  float x=float(amplitude*std::sin(2*pi*hz*i/fs)),y=antiphase?-x:x;float* p[]={&x,&y};e.process(p,2,1);
  if(i>=fs){double sample=channel?y:x;re+=sample*std::cos(2*pi*detect*i/fs);im+=sample*std::sin(2*pi*detect*i/fs);}
 }
 return 2*std::hypot(re,im)/fs;
}
int main(){
 // First-run defaults, exact latency, delayed bypass, no channel leakage or zero-input noise.
 unsigned cases=0;
 for(int fs:{44100,48000,88200,96000,176400,192000}){
  auto a=defaultValues();CircuitEngine e;e.prepare(fs,a);
  for(int i=0;i<512;++i){float x=i==0?.5f:0,y=0;float* p[]={&x,&y};e.process(p,2,1);REQUIRE(x==(i==CircuitEngine::latency?.5f:0.f)&&y==0.f);}
  ++cases;a[Active]=0;a[Analog]=1;a[Drive]=18;a[Air]=10;a[Input]=-10;a[Noise]=1;e.prepare(fs,a);
  for(int i=0;i<128;++i){float x=i==0?.7f:0,y=0;float* p[]={&x,&y};e.process(p,2,1);REQUIRE(x==(i==CircuitEngine::latency?.7f:0.f)&&y==0.f);}
  ++cases;
  a=defaultValues();a[Air15]=1;a[Air]=5;
  double m=tone(a,10000,10000,0,false,fs),m15=m;
  a[Air15]=0;a[AirFreq]=3;double m10=tone(a,10000,10000,0,false,fs);
  a[AirFreq]=4;double m20=tone(a,10000,10000,0,false,fs);
  REQUIRE(m10>m15&&m15>m20);a[AirOff]=1;REQUIRE(std::abs(tone(a,10000,10000,0,false,fs)-.25)<1.e-5);++cases;
  // Block-size independence when automation is identical and stochastic noise enabled.
  std::mt19937 r(97);CircuitEngine one,two;a=defaultValues();a[Analog]=1;a[Noise]=1;one.prepare(fs,a);two.prepare(fs,a);
  for(int block=0;block<30;++block){
   float l[127],rr[127],ll[127],r2[127];
   for(int j=0;j<127;++j){l[j]=ll[j]=float(int(r()%2001)-1000)/1000;rr[j]=r2[j]=float(int(r()%2001)-1000)/1000;}
   for(int i=0;i<Count;++i){auto s=specs[i];a[i]=s.lo+(s.hi-s.lo)*float(r()%1001)/1000;}
   a[Active]=1;a[Analog]=1;one.set(a);two.set(a);
   float* p[]={l,rr};one.process(p,2,127);
   for(int j=0;j<127;++j){float* q[]={ll+j,r2+j};two.process(q,2,1);}
   for(int j=0;j<127;++j)REQUIRE(std::isfinite(l[j])&&std::isfinite(rr[j])&&l[j]==ll[j]&&rr[j]==r2[j]);
  }
  ++cases;
  printf("PASS rate %d: clean/bypass, Air 15, Air bypass, automation, stereo, block independence\n",fs);
 }
 auto a=defaultValues();a[Analog]=1;a[Drive]=18;a[Oversample]=0;
 double alias1=tone(a,10000,18000,0,false,48000,.75);double fundamental1=tone(a,10000,10000,0,false,48000,.75);a[Oversample]=3;
 double alias8=tone(a,10000,18000,0,false,48000,.75);
 printf("Alias 10 kHz -> 18 kHz: 1x %.2f dBFS, 8x %.2f dBFS, reduction %.2f dB\n",20*std::log10(alias1),20*std::log10(alias8),20*std::log10(alias1/alias8));
 double fundamental8=tone(a,10000,10000,0,false,48000,.75);REQUIRE(alias8<alias1*.65);REQUIRE(std::abs(20*std::log10(fundamental8/fundamental1))<1.0);++cases;
 a[Mix]=0;a[Noise]=1;REQUIRE(std::abs(tone(a,1000,1000)-.25)<1.e-5);++cases;
 a=defaultValues();a[Analog]=1;a[Oversample]=2;a[Drive]=12;
 double odd=tone(a,1000,3000),even=tone(a,1000,2000);REQUIRE(odd>1.e-4&&even<odd*.01);
 a[Harmonics]=100;double asymmetric=tone(a,1000,2000);REQUIRE(asymmetric>even+1.e-4);++cases;
 a[Headroom]=24;double high=tone(a,1000,1000);a[Headroom]=6;double low=tone(a,1000,1000);REQUIRE(high>low);++cases;
 a=defaultValues();a[Input]=-6;REQUIRE(std::abs(tone(a,1000,1000)-.25*db(-6))<1.e-5);++cases;
 a=defaultValues();a[HighPass]=100;REQUIRE(tone(a,40,40)<.12);a[HighPass]=0;a[LowPass]=1000;REQUIRE(tone(a,10000,10000)<.05);++cases;
 a=defaultValues();a[Width]=0;REQUIRE(tone(a,100,100,0,true)<1.e-6);a[Width]=100;a[MonoMaker]=150;REQUIRE(tone(a,30,30,0,true)<.1);++cases;
 a=defaultValues();a[Mid]=3;a[StereoMode]=1;REQUIRE(std::abs(tone(a,650,650,0,true)-.25)<1.e-5);a[StereoMode]=2;REQUIRE(tone(a,650,650,0,true)>.3);++cases;
 a=defaultValues();a[Low]=4;double classic=tone(a,40,40);a[BandMode]=1;REQUIRE(tone(a,40,40)<classic);a[BandMode]=0;double classicOff=tone(a,100,100);a[BandQ]=2;REQUIRE(tone(a,100,100)<classicOff);++cases;
 a=defaultValues();a[Mid]=3;a[Body]=3;a[Air]=3;a[AirFreq]=3;
 double boosted=tone(a,1000,1000);a[AutoGain]=1;REQUIRE(tone(a,1000,1000)<boosted);++cases;
 a=defaultValues();a[Smooth]=1;a[Air]=5;double soft=tone(a,10000,10000);a[SmoothAmount]=0;REQUIRE(tone(a,10000,10000)>soft);++cases;
 a=defaultValues();a[Analog]=1;a[Drive]=6;a[Oversample]=1;a[Tolerance]=10;REQUIRE(std::abs(tone(a,1000,1000,0)-tone(a,1000,1000,1))>1.e-5);++cases;
 printf("PASS %u scenario groups. Latency: %d samples.\n",cases,CircuitEngine::latency);
}
