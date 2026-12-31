#pragma once
#include "Parameters.h"
#include <cmath>
#include <algorithm>
namespace ja {
constexpr double pi=3.141592653589793;
inline double db(double x){return std::pow(10.,x/20.);}
inline double gain(double x){return x<0?.9*x:1.5*x+.3*x*x;}
struct Filter {
 double b0=0,b1=0,b2=0,a1=0,a2=0,u=0,v=0,inverseA=1;
 void bell(double fs,double f,double q){
  double w=2*pi*std::min(f,.45*fs)/fs,a=std::sin(w)/(2*q);
  b0=a/(1+a);b1=0;b2=-b0;a1=-2*std::cos(w)/(1+a);a2=(1-a)/(1+a);
 }
 void high(double fs,double f){
  double lo=std::min(10000.,.225*fs),hi=std::min(18500.,.42*fs);
  double x1=1/std::pow(std::tan(pi*lo/fs),2),x2=1/std::pow(std::tan(pi*hi/fs),2);
  double y1=1+f*f/(lo*lo),y2=1+f*f/(hi*hi);
  double B=(y1-y2)/(x1-x2),A=std::max(.0001,y2-B*x2);inverseA=1/A;
  double k=std::sqrt(std::max(0.,B/A));b0=1/(1+k);b1=-b0;b2=a2=0;a1=(k-1)/(k+1);
 }
 double shelfWeight(double G)const{return std::sqrt(std::max(0.,1+(G*G-1)*inverseA))-1;}
 double run(double x){double y=b0*x+u;u=b1*x-a1*y+v;v=b2*x-a2*y;return y;}
};
struct Engine {
 // Original indices retained: 0..9 filters; 10 output, 11 legacy bypass.
 // Additional filters: 15 kHz, alternative 3.2 kHz shelf, fixed Q/frequency banks.
 std::array<std::array<Filter,34>,2> filters{};
 std::array<double,36> now{},target{},step{};
 Values previous{};
 int remaining=0,length=1;
 static constexpr int extraIndex(int mode,int band){return 14+(mode-1)*4+band;}
 static int weightIndex(int filter){return filter<10?filter:filter+2;}
 static constexpr double center[2][4]={{10,40,160,650},{15,60,220,800}};
 void set(Values a,bool initial=false){
  a=sanitize(a);
  if(!initial&&a==previous)return;previous=a;
  std::array<double,36> t{};
  const int mode=int(a[BandMode])*3+int(a[BandQ]);
  for(int i=0;i<4;i++){int fi=mode?extraIndex(mode,i):i;t[weightIndex(fi)]=db(gain(a[i]))-1;}
  const double soft=a[Smooth]*a[SmoothAmount]/100.;
  int pr=a[BandMode]>.5?11:4;
  t[weightIndex(pr)]=filters[0][pr].shelfWeight(db(gain(a[Presence])*(a[Presence]>0?1-.08*soft:1)));
  int f=a[Air15]>.5?10:4+int(a[AirFreq]);
  if(a[AirOff]<.5&&(a[Air15]>.5||a[AirFreq]>0)){
   t[weightIndex(f)]=filters[0][f].shelfWeight(db(a[Air]*2*(1-.18*soft)));
  }
  t[10]=db(a[Output]);t[11]=a[Active];
  if(initial){now=target=t;remaining=0;return;}
  if(t==target)return;target=t;remaining=length;
  for(size_t i=0;i<t.size();++i)step[i]=(target[i]-now[i])/length;
 }
 void prepare(double fs,Values a){
  fs=std::clamp(fs,8000.,384000.);filters={};length=std::max(1,int(fs*.02));
  for(auto& c:filters){
   c[0].bell(fs,10,.68);c[1].bell(fs,40,.73);c[2].bell(fs,160,.73);c[3].bell(fs,650,.73);
   c[4].high(fs,2500);for(int i=0;i<5;i++)c[5+i].high(fs,2500*(1<<i));
   c[10].high(fs,15000);c[11].high(fs,3200);
   for(int mode=1;mode<6;++mode)for(int i=0;i<4;++i){
    const double q=(i==0?.68:.73)*(mode%3==1?.62:mode%3==2?1.6:1.);
    c[extraIndex(mode,i)].bell(fs,center[mode/3][i],q);
   }
  }
  set(a,true);
 }
 void advance(){if(remaining>0){if(--remaining==0)now=target;else for(size_t i=0;i<now.size();i++)now[i]+=step[i];}}
 double sample(double x,int ch){
  double y=x;
  for(int i=0;i<12;++i)y+=now[weightIndex(i)]*filters[ch][i].run(x);
  // Banks remain warm across mode automation, never replace poles mid-stream.
  for(int i=14;i<34&&i<int(filters[ch].size());++i)y+=now[weightIndex(i)]*filters[ch][i].run(x);
  return x+now[11]*(y*now[10]-x);
 }
 float process(float* const* data,int channels,int samples){
  float peak=0;for(int n=0;n<samples;n++){advance();for(int ch=0;ch<channels;++ch){
   float z=float(sample(data[ch][n],ch));peak=std::max(peak,std::abs(z));data[ch][n]=z;
  }}return peak;
 }
};
}
