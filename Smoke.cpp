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
 snap("Smooth.png");fx->releaseResources();
 puts("PASS: editor, stereo, processing, state, reopen");
}
