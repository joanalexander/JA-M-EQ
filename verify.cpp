#include "Engine.h"
#include <complex>
#include <cstdio>
#include <cstdlib>
#include <random>
using namespace ja;
void require(bool ok){if(!ok)std::abort();}
int main(){
 std::mt19937 rng(91);
 puts("fs,air_hz,gain_position,hz,db,phase_deg,ideal_db,error_db");
 for(int fs:{44100,48000,88200,96000,176400,192000}){
  Values a{};a[9]=1;Engine e;
  for(int i=1;i<=5;i++)for(float pos:{2.f,5.f,10.f}){
   a[5]=float(i);a[6]=pos;e.prepare(fs,a);const double f=2500*(1<<(i-1));
   auto c=e.filters[0][4+i];
   for(double hz:{100.,500.,1000.,2500.,5000.,8000.,10000.,12000.,15000.,18500.,20000.}){
    auto z=std::polar(1.,-2*pi*hz/fs);
    auto H=1.+e.now[4+i]*(c.b0+c.b1*z)/(1.+c.a1*z);
    double g=20*std::log10(std::abs(H)),ideal=10*std::log10(1+(db(4*pos)-1)*hz*hz/(f*f+hz*hz));
    require(std::isfinite(g)&&g>=0&&g<2*pos);
    if(hz==10000||hz==18500)require(std::abs(g-ideal)<.015);
    printf("%d,%.0f,%.0f,%.0f,%.6f,%.6f,%.6f,%.6f\n",fs,f,pos,hz,g,std::arg(H)*180/pi,ideal,g-ideal);
   }
  }
  Engine b;e.prepare(fs,a);b.prepare(fs,a);
  for(int n=0;n<150;n++){
   float x[513],y[513];int count=1+int(rng()%513);
   for(int k=0;k<count;k++)y[k]=x[k]=float(int(rng()%2001)-1000)/1000.f;
   for(int j=0;j<5;j++)a[j]=float(int(rng()%101)-50)/10;
   a[5]=float(rng()%6);a[6]=float(rng()%101)/10;a[7]=float(int(rng()%25)-12);
   a[8]=float(rng()%2);a[9]=float(rng()%2);e.set(a);b.set(a);
   float *p=x;e.process(&p,1,count);
   for(int k=0;k<count;k++){p=y+k;b.process(&p,1,1);require(std::isfinite(x[k])&&std::abs(x[k]-y[k])<1.e-5);}
  }
  // Settle bypass, check bit-for-bit equality and both channels.
  a[9]=0;e.set(a);
  for(int n=0;n<fs/10;n++){
   float x=.1123f,y=-.777f;float* p[]={&x,&y};e.process(p,2,1);
   if(n>fs/40)require(x==.1123f&&y==-.777f);
  }
 }
}
