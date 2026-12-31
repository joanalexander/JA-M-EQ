#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <initializer_list>
namespace ja {
enum Param { Sub, Low, Body, Mid, Presence, AirFreq, Air, Output, Smooth, Active,
 Analog, Drive, Harmonics, Headroom, Bias, Mix, Tolerance, Noise, Clip, Oversample,
 Input, AirOff, Air15, SmoothAmount, AutoGain, HighPass, LowPass, StereoMode, Width, MonoMaker,
 BandMode, BandQ, Calibration, NoiseDb, Count };
struct Spec {const char* id;const char* name;float lo,hi,step,init;};
inline constexpr Spec specs[Count]={
 {"sub","Sub 10 Hz",-5,5,.1f,0},{"low","40 Hz",-5,5,.1f,0},{"body","160 Hz",-5,5,.1f,0},
 {"mid","650 Hz",-5,5,.1f,0},{"presence","2.5 kHz",-5,5,.1f,0},{"airfreq","Air Frequency",0,5,1,3},
 {"air","Air Gain",0,10,.1f,0},{"output","Output dB",-12,12,.1f,0},{"smooth","Smooth",0,1,1,0},{"active","EQ In",0,1,1,1},
 {"analog","Analog Circuit",0,1,1,0},{"drive","Drive dB",0,18,.1f,0},{"harmonics","Harmonics",-100,100,1,0},
 {"headroom","Headroom dB",6,24,1,18},{"bias","Bias",-50,50,1,0},{"mix","Analog Mix",0,100,1,100},
 {"tolerance","Tolerance",0,10,.5f,0},{"noise","Analog Noise",0,1,1,0},{"softclip","Soft Clip",0,1,1,0},
 {"oversampling","Oversampling",0,3,1,1},{"inputtrim","Input Trim",-10,0,.1f,0},{"airbypass","Air Bypass",0,1,1,0},
 {"air15","Air 15 kHz",0,1,1,0},{"smoothamount","Smooth Amount",0,100,1,100},{"autogain","Auto Gain",0,1,1,0},
 {"highpass","High Pass",0,160,1,0},{"lowpass","Low Pass",0,20000,100,0},{"stereomode","Stereo Mode",0,2,1,0},
 {"stereowidth","Stereo Width",0,200,1,100},{"monomaker","Mono Maker",0,300,1,0},
 {"bandmode","Band Frequencies",0,1,1,0},{"bandq","Band Q",0,2,1,0},{"calibration","Calibration dBFS",-24,-12,1,-18},
 {"noisefloor","Noise Level dBFS",-110,-70,1,-90}
};
constexpr bool isBool(int i){return i==Smooth||i==Active||i==Analog||i==Noise||i==Clip||i==AirOff||i==Air15||i==AutoGain||i==BandMode;}
constexpr bool isChoice(int i){return i==AirFreq||i==Oversample||i==StereoMode||i==BandQ;}
struct Values:std::array<float,Count>{
 constexpr Values(std::initializer_list<float> old={}):std::array<float,Count>{}{
  for(int i=10;i<Count;++i)(*this)[i]=specs[i].init;
  int i=0;for(float x:old){if(i<Count)(*this)[i++]=x;}
 }
 bool operator==(const Values& b)const noexcept {for(int i=0;i<Count;i++)if((*this)[i]!=b[i])return false;return true;}
 bool operator!=(const Values& b)const noexcept {return !(*this==b);}
};
inline Values defaultValues(){Values a;for(int i=0;i<Count;++i)a[i]=specs[i].init;return a;}
inline Values sanitize(Values a){for(int i=0;i<Count;++i){auto s=specs[i];a[i]=std::isfinite(a[i])?std::clamp(a[i],s.lo,s.hi):s.init;if(isBool(i)||isChoice(i))a[i]=std::round(a[i]);}return a;}
}
