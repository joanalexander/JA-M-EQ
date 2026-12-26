#include "Engine.h"
#include <cstdio>
#include <complex>
#include <cstdlib>
using namespace ja;
void check(bool x){if(!x) std::abort();}
double measure(int fs,Values a,double hz){
 Engine e;e.prepare(fs,a);std::complex<double> sum{};
 float x=1;float* p=&x;
 for(int i=0;i<fs;i++){
  e.process(&p,1,1);sum+=double(x)*std::polar(1.,-2*pi*i*hz/fs);x=0;
 }
 return 20*std::log10(abs(sum));
}
int main(){
 puts("fs,air40_gain5_at_10k_db,smooth_at_10k_db");
 for(int fs:{44100,48000,88200,96000,176400,192000}){
  Values a{};a[9]=1;
  for(int j=0;j<4;j++) for(float s:{-5.f,5.f}){
   a[j]=s;check(std::abs(measure(fs,a,std::array<int,4>{10,40,160,650}[j])-gain(s))<.001);a[j]=0;
  }
  a[6]=5;check(measure(fs,a,1000)==0);
  a[5]=5;double bright=measure(fs,a,10000);a[8]=1;double smooth=measure(fs,a,10000);
  check(bright>smooth && smooth>0);printf("%d,%.4f,%.4f\n",fs,bright,smooth);
  Engine e; a[9]=0;e.prepare(fs,a);
  for(int i=0;i<4000;i++){
   float x=std::sin(i*.31f),z=x,r=0;float* p[]={&x,&r};
   if(i%200==100){a[9]=1;for(int j=0;j<5;j++)a[j]=i%400==100?5:-5;a[5]=float((i/200)%6);a[6]=10;e.set(a);}
   check(e.process(p,2,1)<100 && r==0 && (i>=100||x==z));
  }
 }
}
