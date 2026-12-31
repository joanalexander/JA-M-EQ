#pragma once
#include "Engine.h"
#include <complex>
#include <cstdint>
namespace ja {
// 17-tap-per-phase windowed-sinc interpolation and matched downsampling.
// Each FIR contributes 8 base-rate samples of delay. The nonlinear residual
// (not the dry signal) is filtered; a common 16-sample dry delay aligns all modes.
struct OversamplingPath {
 static constexpr int baseTaps=17, maxTaps=129, latency=16;
 int rate=1,nTaps=17,ip=0,hp=0,dp=0;
 std::array<double,baseTaps> in{};
 std::array<double,maxTaps> high{},dec{};
 std::array<std::array<double,baseTaps>,8> interp{};
 std::array<double,latency> delay{};
 static double kernel(double x,double cutoff){
  return std::abs(x)<1.e-12?2*cutoff:std::sin(2*pi*cutoff*x)/(pi*x);
 }
 static double window(double v){return std::abs(v)>1?0.:.42+.5*std::cos(pi*v)+.08*std::cos(2*pi*v);}
 void prepare(int r){
  *this=OversamplingPath{};rate=r;nTaps=16*r+1;
  if(r==1)return;
  for(int p=0;p<r;++p){
   double sum=0;for(int k=0;k<baseTaps;++k){double t=k+double(p)/r-8;sum+=(interp[p][k]=kernel(t,.44)*window(t/8.));}
   for(double& v:interp[p])v/=sum;
  }
  double sum=0;for(int k=0;k<nTaps;++k){double t=k-8*r;sum+=(dec[k]=kernel(t,.44/r)*window(t/(8*r)));}
  for(int k=0;k<nTaps;++k)dec[k]/=sum;
 }
 void clear(){in.fill(0);high.fill(0);delay.fill(0);ip=hp=dp=0;}
 template<class F> double run(double x,F&& nonlinear){
  if(rate==1){double y=delay[dp];delay[dp]=nonlinear(x)-x;if(++dp==latency)dp=0;return y;}
  in[ip]=x;double y=0;
  for(int p=0;p<rate;++p){
   double u=0;int idx=ip;
   for(int k=0;k<baseTaps;++k){u+=interp[p][k]*in[idx];if(--idx<0)idx=baseTaps-1;}
   high[hp]=nonlinear(u)-u;
   if(p==0){idx=hp;for(int k=0;k<nTaps;++k){y+=dec[k]*high[idx];if(--idx<0)idx=nTaps-1;}}
   if(++hp==nTaps)hp=0;
  }
  if(++ip==baseTaps)ip=0;return y;
 }
};
struct ZdfFilter{
 double ic1=0,ic2=0;
 double run(double x,double g,bool high){
  constexpr double k=1.4142135623730951;
  const double a1=1/(1+g*(g+k)),a2=g*a1,a3=g*a2;
  const double v3=x-ic2,v1=a1*ic1+a2*v3,v2=ic2+a2*ic1+a3*v3;
  ic1=2*v1-ic1;ic2=2*v2-ic2;
  return high?x-k*v1-v2:v2;
 }
};
struct CircuitEngine{
 static constexpr int latency=OversamplingPath::latency;
 Engine core;
 Values previous{};
 double fs=48000.,slew=0;
 enum Co { In, Out, Enable, Circuit, Intensity, Asym, BiasC, Threshold, Wet, Tol, NoiseLevel, SoftClip,
           HpAlpha,HpMix,LpAlpha,LpMix,MidMix,SideMix,WidthC,MonoAlpha,MonoMix,Auto,Path0,Path1,Path2,Path3, NC };
 std::array<double,NC> n{},t{};
 std::array<std::array<OversamplingPath,4>,2> os{};
 std::array<std::array<double,latency>,2> dry{},wet{};
 std::array<ZdfFilter,2> hpState{},lpState{};
 std::array<std::uint32_t,2> rng{{0x12345678u,0x98765431u}};
 double monoState=0;int delayPos=0;
 bool wasAnalog=false;
 std::array<std::array<bool,4>,2> running{};
 static double alpha(double fs,double hz){return std::tan(pi*std::clamp(hz,1.,.44*fs)/fs);}
 double getAutoGain()const{
  double avg=0;
  for(int k=0;k<16;++k){
   double f=35*std::pow(16000./35,k/15.),w=-2*pi*std::min(f,.44*fs)/fs;
   auto z=std::polar(1.,w);std::complex<double> H(1,0);
   for(int j=0;j<int(core.filters[0].size());++j){
    double g=core.target[Engine::weightIndex(j)];if(g==0)continue;
    auto c=core.filters[0][j];H+=g*(c.b0+c.b1*z+c.b2*z*z)/(1.+c.a1*z+c.a2*z*z);
   }
   avg+=20*std::log10(std::max(.0001,std::abs(H)));
  }
  return db(std::clamp(-avg/16.,-6.,6.));
 }
 void set(Values v,bool initial=false){
  v=sanitize(v);if(!initial&&v==previous)return;previous=v;
  Values eq=v;eq[Output]=0;eq[Active]=1;core.set(eq,initial);
  t[In]=db(v[Input]);t[Out]=db(v[Output]);t[Enable]=v[Active];t[Circuit]=v[Analog];
  t[Intensity]=db(v[Drive]);t[Asym]=v[Harmonics]*.0025;t[BiasC]=v[Bias]*.004;
  t[Threshold]=db(v[Calibration]+v[Headroom]);t[Wet]=v[Mix]/100.;t[Tol]=v[Tolerance]/100.;
  t[NoiseLevel]=v[Noise]*db(v[NoiseDb]);t[SoftClip]=v[Clip];
  t[HpAlpha]=alpha(fs,std::max(1.f,v[HighPass]));t[HpMix]=v[HighPass]>0;
  t[LpAlpha]=alpha(fs,v[LowPass]>0?std::max(100.f,v[LowPass]):std::min(20000.,.44*fs));t[LpMix]=v[LowPass]>0;
  t[MidMix]=v[StereoMode]!=2;t[SideMix]=v[StereoMode]!=1;t[WidthC]=v[Width]/100.;
  t[MonoAlpha]=alpha(fs,std::max(1.f,v[MonoMaker]));t[MonoMix]=v[MonoMaker]>0;
  t[Auto]=v[AutoGain]>.5?getAutoGain():1.;
  for(int i=0;i<4;++i)t[Path0+i]=i==int(v[Oversample]);
  if(initial)n=t;
 }
 void prepare(double sampleRate,Values v){
  fs=std::clamp(sampleRate,8000.,384000.);slew=1-std::exp(-1/(.008*fs));
  dry={};wet={};hpState={};lpState={};monoState=0;delayPos=0;wasAnalog=false;running={};rng={0x12345678u,0x98765431u};
  for(auto& paths:os)for(int i=0;i<4;i++)paths[i].prepare(1<<i);
  auto eq=v;eq[Output]=0;eq[Active]=1;core.prepare(fs,eq);set(v,true);
 }
 double noise(int ch){auto& a=rng[ch];a^=a<<13;a^=a>>17;a^=a<<5;return double(a)/2147483648.-1.;}
 double shape(double x,double drive,double b,double offset,double norm)const{
  // Smooth op-amp-like static transfer, with independent asymmetric operating point,
  // nominal small-signal gain normalization and adjustable onset. Not a measured circuit.
  double z=(std::tanh(drive*x+b)-offset)*norm;
  if(n[Asym]<0){const double odd=std::tanh(drive*x)/drive;z+=(odd-z)*std::min(1.,-n[Asym]*3);}
  if(n[SoftClip]>1.e-6){
   double c=z;
   if(std::abs(z)>.8)c=std::copysign(.8+.2*std::tanh((std::abs(z)-.8)/.2),z);
   z+=(c-z)*n[SoftClip];
  }
  return z;
 }
 float process(float* const* data,int channels,int samples){
  channels=std::clamp(channels,0,2);if(channels==0)return 0;
  float peak=0;
  for(int k=0;k<samples;++k){
   for(int i=0;i<NC;++i){double d=t[i]-n[i];n[i]=std::abs(d)<1.e-7?t[i]:n[i]+d*slew;}
   core.advance();
   double x[2]{},a[2]{},v[2]{};
   for(int ch=0;ch<channels;++ch){
    x[ch]=std::isfinite(data[ch][k])?data[ch][k]:0.;
    a[ch]=x[ch]*n[In];v[ch]=core.sample(a[ch],ch);
   }
   if(channels==2){
    double r0=v[0]-a[0],r1=v[1]-a[1];
    double m=.5*(r0+r1)*n[MidMix],s=.5*(r0-r1)*n[SideMix];
    v[0]=a[0]+m+s;v[1]=a[1]+m-s;
   }
   for(int ch=0;ch<channels;++ch){
    v[ch]*=n[Auto];
    double h=hpState[ch].run(v[ch],n[HpAlpha],true);v[ch]+=(h-v[ch])*n[HpMix];
    double l=lpState[ch].run(v[ch],n[LpAlpha],false);v[ch]+=(l-v[ch])*n[LpMix];
   }
   if(channels==2){
    double m=.5*(v[0]+v[1]),s=.5*(v[0]-v[1]);
    const double d=(s-monoState)*n[MonoAlpha]/(1+n[MonoAlpha]);
    const double low=monoState+d;monoState=low+d;s=(s-low*n[MonoMix])*n[WidthC];
    v[0]=m+s;v[1]=m-s;
   }
   const bool analog=n[Circuit]>0||t[Circuit]>0;
   if(!analog&&wasAnalog){for(auto& p:os)for(auto& path:p)path.clear();running={};wasAnalog=false;}
   for(int ch=0;ch<channels;++ch){
    double delayedDry=dry[ch][delayPos],delayedWet=wet[ch][delayPos];
    dry[ch][delayPos]=x[ch];wet[ch][delayPos]=v[ch];
    double residual=0;
    if(analog){
     // Only the chosen path and outgoing crossfade run. Histories are cleared
     // when an inactive factor re-enters, and fade-in is longer than FIR delay.
     const double drive=n[Intensity]/std::max(.05,n[Threshold]*(1+(ch==0?-1.:1.)*n[Tol]*.5));
     const double b=n[Asym]+n[BiasC],offset=std::tanh(b),norm=1/(drive*(1-offset*offset));
     for(int i=0;i<4;++i){
      const bool use=n[Path0+i]>1.e-7||t[Path0+i]>0;
      if(use){if(!running[ch][i])os[ch][i].clear();residual+=n[Path0+i]*os[ch][i].run(v[ch],[&](double u){return shape(u,drive,b,offset,norm);});}
      running[ch][i]=use;
     }
     wasAnalog=true;
    }
    double y=(delayedWet+(residual+(n[NoiseLevel]>0?noise(ch)*n[NoiseLevel]:0))*n[Wet]*n[Circuit])*n[Out];
    y=delayedDry+n[Enable]*(y-delayedDry);
    if(!std::isfinite(y))y=0.;else y=std::clamp(y,-1.e20,1.e20);
    data[ch][k]=float(y);peak=std::max(peak,float(std::abs(y)));
   }
   if(++delayPos==latency)delayPos=0;
  }
  return peak;
 }
};
}
