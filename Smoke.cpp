#include <juce_audio_processors/juce_audio_processors.h>
#include <cstdio>
#include "PresetStore.h"
#include "CircuitEngine.h"
using namespace juce;
struct XmlAccess:AudioProcessor {using AudioProcessor::copyXmlToBinary;using AudioProcessor::getXmlFromBinary;};
#define verify(b) do { if (!(b)) { std::fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#b); std::abort(); } } while(false)
int main(){
 ScopedJuceInitialiser_GUI init;
 const auto qa=File::createTempFile("xml");qa.deleteFile();
 const auto ui=File::createTempFile("xml");ui.deleteFile();
 juce::String qaPath=qa.getFullPathName();
 #if JUCE_WINDOWS
 _putenv_s("JA_M4EQ_TEST_PRESETS_PATH",qaPath.toRawUTF8());
 _putenv_s("JA_M4EQ_TEST_UI_PATH",ui.getFullPathName().toRawUTF8());
 #else
 setenv("JA_M4EQ_TEST_PRESETS_PATH",qaPath.toRawUTF8(),1);
 setenv("JA_M4EQ_TEST_UI_PATH",ui.getFullPathName().toRawUTF8(),1);
 #endif
 std::unique_ptr<AudioProcessor> fx(createPluginFilter());
 auto& p=fx->getParameters();
 verify(p.size()==ja::Count);
 AudioBuffer<float> a(2,512);MidiBuffer midi;
 fx->prepareToPlay(48000,512);
 a.clear();a.setSample(0,0,1.f);fx->processBlock(a,midi);
 verify(fx->getLatencySamples()==ja::CircuitEngine::latency);
 verify(a.getSample(0,ja::CircuitEngine::latency)==1.f && a.getMagnitude(1,0,512)==0.f);
 auto snap=[&](String name){
  std::unique_ptr<AudioProcessorEditor> ed(fx->createEditorIfNeeded());
  verify(ed!=nullptr);
  ed->setSize(362,1086);
  auto image=ed->createComponentSnapshot(ed->getLocalBounds());
  FileOutputStream f(File::getCurrentWorkingDirectory().getChildFile(name));
  f.setPosition(0);f.truncate();verify(PNGImageFormat().writeImageToStream(image,f));
 };
 // Test real UI hit regions and persistent preset library with an isolated file.
 {
  std::unique_ptr<AudioProcessorEditor> ed(fx->createEditorIfNeeded());ed->setSize(362,1086);
  auto hit=[&](float x,float y){
   auto pos=Point<float>{x*ed->getWidth()/724.f,y*ed->getHeight()/2172.f};
   auto t=Time::getCurrentTime();
   MouseEvent ev(Desktop::getInstance().getMainMouseSource(),pos,ModifierKeys::leftButtonModifier,
                 0,0,0,0,0,ed.get(),ed.get(),t,pos,t,1,false);
   ed->mouseDown(ev);ed->mouseUp(ev);
  };
  auto screenshot=[&](String name){
   auto img=ed->createComponentSnapshot(ed->getLocalBounds());
   FileOutputStream f(File::getCurrentWorkingDirectory().getChildFile(name));
   f.setPosition(0);f.truncate();verify(PNGImageFormat().writeImageToStream(img,f));
  };
  hit(340,116); // browser ALL
  hit(260,234); // VOX
  hit(630,367); // favourite first vocal preset
  ja::PresetBook disk(ja::PresetBook::location());verify(disk.favourite("v_air"));
  hit(345,367); // select Vocal Air
  auto e=ja::PresetBook::factoryEntry(1);
  for(int i=0;i<10;i++){
   auto* rp=dynamic_cast<RangedAudioParameter*>(p[i]);verify(rp!=nullptr);
   verify(std::abs(rp->convertFrom0to1(rp->getValue())-e.values[i])<.011f);
  }
  screenshot("B3_Vocal.png");
  int idx=0;
  for(auto point:{Point<int>(495,581),Point<int>(225,337),Point<int>(225,862),Point<int>(497,1086),Point<int>(225,1316),Point<int>(497,1543),Point<int>(225,1783),Point<int>(362,2120)}){
   auto pos=point.toFloat()*.5f;auto t=Time::getCurrentTime();
   MouseEvent ev(Desktop::getInstance().getMainMouseSource(),pos,ModifierKeys(),0,0,0,0,0,ed.get(),ed.get(),t,pos,t,1,false);
   ed->mouseMove(ev);
   screenshot("Value"+String(idx++)+".png");
   if(idx==1){ed->setSize(264,792);screenshot("DefaultSize.png");ed->setSize(362,1086);}
  }
  hit(345,116);screenshot("B3_Browser.png");
  hit(160,903);auto* input=(TextEditor*)nullptr;
  for(auto* c:ed->getChildren())if(auto* te=dynamic_cast<TextEditor*>(c))input=te;
  verify(input&&input->isVisible());input->setText("QA Vocal",false);
  hit(600,903);
  ja::PresetBook after(ja::PresetBook::location());auto user=after.filtered("USER");verify(user.size()==1&&user[0].name=="QA Vocal");
  hit(345,903);verify(input->isVisible());input->setText("QA Edited",false);hit(600,903);
  ja::PresetBook renamed(ja::PresetBook::location());verify(renamed.filtered("USER")[0].name=="QA Edited");
  hit(590,903);hit(590,903);
  ja::PresetBook deleted(ja::PresetBook::location());verify(deleted.filtered("USER").empty());
  hit(345,116); // close browser
  hit(611,116); // next preset
  verify(p[6]->getValue()>0.f);
  // Board animation, actual parameter manipulation, reverse rotation.
  hit(180,1960);
  for(int frame=0;frame<25;++frame){Thread::sleep(30);Timer::callPendingTimersSynchronously();}
  verify(ed->getWidth()>ed->getHeight()/2);
  auto boardHit=[&](float x,float y){
   auto pos=Point<float>{x*ed->getWidth()/1240.f,y*ed->getHeight()/2172.f};
   auto t=Time::getCurrentTime();
   MouseEvent ev(Desktop::getInstance().getMainMouseSource(),pos,ModifierKeys::leftButtonModifier,
                 0,0,0,0,0,ed.get(),ed.get(),t,pos,t,1,false);
   ed->mouseDown(ev);ed->mouseUp(ev);
  };
  boardHit(155,425);verify(p[ja::Analog]->getValue()>.5f);
  screenshot("CircuitLab.png");
  boardHit(800,156); // signal side
  boardHit(1085,425); // AIR 15 
  verify(p[ja::Air15]->getValue()>.5f);
  screenshot("CircuitSignal.png");
  boardHit(120,156);for(int frame=0;frame<25;++frame){Thread::sleep(30);Timer::callPendingTimersSynchronously();}
  verify(ed->getWidth()<ed->getHeight()/2);

 }
 // Reset to the default flat values before the existing DSP checks.
 for(auto* param:p)param->setValueNotifyingHost(param->getDefaultValue());
 fx->prepareToPlay(48000,512);
 snap("Neutral.png");
 p[6]->setValueNotifyingHost(.5f);
 p[8]->setValueNotifyingHost(1);p[ja::Analog]->setValueNotifyingHost(1);p[ja::Drive]->setValueNotifyingHost(.5f);
 MemoryBlock data;fx->getStateInformation(data);
 p[6]->setValueNotifyingHost(0);p[8]->setValueNotifyingHost(0);p[ja::Analog]->setValueNotifyingHost(0);p[ja::Drive]->setValueNotifyingHost(0);
 fx->setStateInformation(data.getData(),int(data.getSize()));
 verify(std::abs(p[6]->getValue()-.5f)<.0001f && p[8]->getValue()==1.f);
 verify(p[ja::Analog]->getValue()==1.f&&std::abs(p[ja::Drive]->getValue()-.5f)<.0001f);
 // A legacy project has only original PARAM children. New parameters return to neutral.
 if(auto xml=XmlAccess::getXmlFromBinary(data.getData(),int(data.getSize()))){
  auto old=ValueTree::fromXml(*xml);
  for(int i=10;i<ja::Count;i++){auto child=old.getChildWithProperty("id",String(ja::specs[i].id));if(child.isValid())old.removeChild(child,nullptr);}
  MemoryBlock legacy;auto x=old.createXml();XmlAccess::copyXmlToBinary(*x,legacy);fx->setStateInformation(legacy.getData(),int(legacy.getSize()));
  verify(p[ja::Analog]->getValue()==0.f&&p[ja::Drive]->getValue()==0.f&&std::abs(p[6]->getValue()-.5f)<.0001f);
 }else verify(false);
 for(int k=0;k<10;k++){
  a.clear();a.setSample(1,0,.5f);fx->processBlock(a,midi);
  verify(std::isfinite(a.getMagnitude(0,512)) && a.getMagnitude(0,0,512)==0);
 }
 verify(a.getSample(1,ja::CircuitEngine::latency)>.5f);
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
  verify(a.getSample(0,ja::CircuitEngine::latency)==.25f && a.getMagnitude(0,ja::CircuitEngine::latency+1,a.getNumSamples()-ja::CircuitEngine::latency-1)==0.f);
 }
 fx->releaseResources();
 qa.deleteFile();ui.deleteFile();
 puts("PASS: editor, stereo, processing, state, reopen, presets, favourites, save, rename, delete");
}
