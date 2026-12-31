#include "Legacy_0_2_3.h"
#include "CircuitEngine.h"
#include <cstdio>
#include <random>
int main(){
 std::mt19937 r(71);double error=0;
 for(int fs:{44100,48000,88200,96000,176400,192000}){
  for(int j=0;j<30;j++){
   oldja::Values av{};ja::Values bv=ja::defaultValues();
   for(int i=0;i<10;i++){
    float v=i<5?float(int(r()%101)-50)/10:i==5?float(r()%6):i==6?float(r()%101)/10:i==7?float(int(r()%25)-12):float(r()%2);
    av[i]=bv[i]=v;
   }
   oldja::Engine legacy;ja::CircuitEngine modern;legacy.prepare(fs,av);modern.prepare(fs,bv);
   float ref[16]{};
   for(int k=0;k<2000;k++){
    float a=float(int(r()%2001)-1000)/1000,b=a;float* pa=&a,*pb=&b;
    legacy.process(&pa,1,1);modern.process(&pb,1,1);
    error=std::max(error,std::abs(double(b)-ref[k%16]));ref[k%16]=a;
   }
  }
 }
 printf("Legacy comparison: 180 states, 360000 samples, max absolute deviation %.9g (aligned by 16 samples)\n",error);
 return error>2e-5;
}
