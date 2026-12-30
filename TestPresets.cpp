#include "Presets.h"
#include <complex>
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace ja;
void check(bool b){if(!b)std::abort();}
int main(){
 puts("id,fs,min_db,max_db");
 for(int i=0;i<factoryCount;i++){
  auto& p=factory[i];for(int j=0;j<i;j++)check(std::strcmp(p.id,factory[j].id)!=0);
  for(int k=0;k<10;k++){
   float x=p.values[k];check(std::isfinite(x));
   check(x>=(k<5?-5:k==7?-12:0)&&x<=(k<6?5:k==6?10:k==7?12:1));
   check(std::abs(x*10-std::round(x*10))<.001);
  }
  for(int fs:{44100,48000,88200,96000,176400,192000}){
   Engine e;e.prepare(fs,p.values);double min=100,max=-100;
   for(int j=0;j<241;j++){
    double hz=10*std::pow(2000.,j/240.),dbGain;
    auto z=std::polar(1.,-2*pi*hz/fs);
    std::complex<double> H(1.,0.);
    for(int k=0;k<10;k++){
     const auto& c=e.filters[0][k];
     H+=e.now[k]*(c.b0+c.b1*z+c.b2*z*z)/(1.+c.a1*z+c.a2*z*z);
    }
    dbGain=20*std::log10(std::abs(H)*e.now[10]);check(std::isfinite(dbGain));min=std::min(min,dbGain);max=std::max(max,dbGain);
   }
   check(max<9 && min>-12);
   printf("%s,%d,%.3f,%.3f\n",p.id,fs,min,max);
  }
 }
}
