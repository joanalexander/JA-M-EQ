#pragma once
#include <array>
#include <cmath>
#include <algorithm>
namespace oldja {
using Values=std::array<float,10>;
constexpr double pi=3.141592653589793;
struct Filter {
 double b0=0,b1=0,b2=0,a1=0,a2=0,u=0,v=0;
 void bell(double fs,double f,double q){
  double w=2*pi*f/fs, a=std::sin(w)/(2*q);
  b0=a/(1+a); b2=-b0; a1=-2*std::cos(w)/(1+a); a2=(1-a)/(1+a);
 }
 // Fixed pole high-pass residual. Fit the inverse squared response of
 // (1 + G*s/w)/(1 + s/w) at two points. 1/y = A + B*cot^2(pi*f/fs).
 // A controls the Nyquist asymptote; coefficients stay fixed during automation.
 double inverseA=1;
 void high(double fs,double f){
  double lo=std::min(10000.,.225*fs),hi=std::min(18500.,.42*fs);
  double x1=1/std::pow(std::tan(pi*lo/fs),2), x2=1/std::pow(std::tan(pi*hi/fs),2);
  double y1=1+f*f/(lo*lo), y2=1+f*f/(hi*hi);
  double B=(y1-y2)/(x1-x2),A=y2-B*x2;
  inverseA=1/A;
  double k=std::sqrt(B/A);
  b0=1/(1+k); b1=-b0; a1=(k-1)/(k+1);
 }
 double shelfWeight(double G)const{
  return std::sqrt(1+(G*G-1)*inverseA)-1;
 }
 double run(double x){
  double y=b0*x+u; u=b1*x-a1*y+v; v=b2*x-a2*y; return y;
 }
};
inline double db(double x){return std::pow(10.,x/20.);}
inline double gain(double x){return x<0 ? .9*x : 1.5*x+.3*x*x;}
struct Engine {
 std::array<std::array<Filter,10>,2> filters{};
 std::array<double,12> now{},target{},step{};
 Values previous{};
 int remaining=0,length=1;
 void set(Values a,bool initial=false){
  if(!initial && a==previous)return;
  previous=a;
  auto t=target;
  for(int i=0;i<4;i++) t[i]=db(gain(a[i]))-1;
  double soft=a[8];
  t[4]=filters[0][4].shelfWeight(db(gain(a[4])*(a[4]>0?1-.08*soft:1)));
  for(int i=1;i<=5;i++) t[4+i]= i==int(a[5]) ? filters[0][4+i].shelfWeight(db(a[6]*2*(1-.18*soft))) : 0;
  t[10]=db(a[7]); t[11]=a[9];
  if(initial){now=target=t; remaining=0;return;}
  if(t==target)return;
  target=t;remaining=length;
  for(int i=0;i<12;i++)step[i]=(target[i]-now[i])/length;
 }
 void prepare(double fs,Values a){
  filters={};length=int(fs*.02);
  for(auto& c:filters){
   c[0].bell(fs,10,.68); c[1].bell(fs,40,.73); c[2].bell(fs,160,.73); c[3].bell(fs,650,.73);
   c[4].high(fs,2500);
   for(int i=0;i<5;i++)c[5+i].high(fs,2500*(1<<i));
  }
  set(a,true);
 }
 float process(float* const* data,int channels,int samples){
  float peak=0;
  for(int n=0;n<samples;n++){
   if(remaining>0){
    if(--remaining==0)now=target;
    else for(int i=0;i<12;i++)now[i]+=step[i];
   }
   for(int ch=0;ch<channels;ch++){
    double x=data[ch][n], y=x;
    for(int i=0;i<10;i++)y+=now[i]*filters[ch][i].run(x);
    float z=float(x+now[11]*(y*now[10]-x));
    peak=std::max(peak,std::abs(z));data[ch][n]=z;
   }
  }
  return peak;
 }
};
}
