#include <juce_audio_processors/juce_audio_processors.h>
#include <cstdio>
using namespace juce;
static void verify(bool b){if(!b)std::abort();}
int main(){
 ScopedJuceInitialiser_GUI init;
 std::unique_ptr<AudioProcessor> fx(createPluginFilter());
 auto& p=fx->getParameters();
 verify(p.size()==10);
 AudioBuffer<float> a(2,512);MidiBuffer midi;
 fx->prepareToPlay(48000,512);
 a.clear();a.setSample(0,0,1.f);fx->processBlock(a,midi);
 verify(a.getSample(0,0)==1.f && a.getMagnitude(1,0,512)==0.f);
 auto snap=[&](String name){
  std::unique_ptr<AudioProcessorEditor> ed(fx->createEditorIfNeeded());
  verify(ed!=nullptr);
  ed->setSize(362,1086);
  auto image=ed->createComponentSnapshot(ed->getLocalBounds());
  FileOutputStream f(File::getCurrentWorkingDirectory().getChildFile(name));
  f.setPosition(0);f.truncate();verify(PNGImageFormat().writeImageToStream(image,f));
 };
 snap("Neutral.png");
 p[6]->setValueNotifyingHost(.5f);
 p[8]->setValueNotifyingHost(1);
 MemoryBlock data;fx->getStateInformation(data);
 p[6]->setValueNotifyingHost(0);p[8]->setValueNotifyingHost(0);
 fx->setStateInformation(data.getData(),int(data.getSize()));
 verify(std::abs(p[6]->getValue()-.5f)<.0001f && p[8]->getValue()==1.f);
 for(int k=0;k<10;k++){
  a.clear();a.setSample(1,0,.5f);fx->processBlock(a,midi);
  verify(std::isfinite(a.getMagnitude(0,512)) && a.getMagnitude(0,0,512)==0);
 }
 verify(a.getSample(1,0)>.5f);
 snap("Smooth.png");
 verify(p[8]->getValue()>.5f);
 verify(fx->getName()=="JA M4-EQ");
 p[0]->setValueNotifyingHost(.23f);
 for(int i=1;i<=4;++i)p[i]->setValueNotifyingHost(0);
 p[5]->setValueNotifyingHost(.2f);p[6]->setValueNotifyingHost(1);
 snap("Prueba.png");
 for(int rate:{44100,48000,96000}){
  for(int hz:{100,2500,5000,10000,16000}){
   double levels[2]{};
   for(int active=0;active<2;++active){
    p[8]->setValueNotifyingHost(float(active));fx->prepareToPlay(rate,512);
    double power=0,in=0;
    for(int n=0;n<rate;){
     int len=jmin(512,rate-n);a.setSize(2,len,false,false,true);a.clear();
     for(int j=0;j<len;++j){
      float x=.01f*float(std::sin(MathConstants<double>::twoPi*hz*(n+j)/rate));
      a.setSample(0,j,x);if(n+j>=rate/2)in+=double(x)*x;
     }
     fx->processBlock(a,midi);
     for(int j=0;j<len;++j)if(n+j>=rate/2){double x=a.getSample(0,j);power+=x*x;}
     n+=len;
    }
    levels[active]=10*std::log10(power/in);
   }
   printf("%d,%d,%.4f,%.4f,%.4f\n",rate,hz,levels[0],levels[1],levels[1]-levels[0]);
   if(hz>=2500)verify(levels[1]<levels[0]);
  }
 }
 for(int j=0;j<=4;j++)p[j]->setValueNotifyingHost(.5f);
 p[6]->setValueNotifyingHost(0);
 for(int j=0;j<2;j++){
  p[8]->setValueNotifyingHost(float(j));fx->prepareToPlay(48000,512);
  a.clear();a.setSample(0,0,.25f);fx->processBlock(a,midi);
  verify(a.getSample(0,0)==.25f && a.getMagnitude(0,1,a.getNumSamples()-1)==0.f);
 }
 fx->releaseResources();
 puts("PASS: editor, stereo, processing, state, reopen");
}
