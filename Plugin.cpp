#include <juce_audio_processors/juce_audio_processors.h>
#include <BinaryData.h>
#include "Engine.h"
using namespace juce;
using State=AudioProcessorValueTreeState;
constexpr const char* ids[]={"sub","low","body","mid","presence","airfreq","air","output","smooth","active"};
constexpr const char* names[]={"Sub 10 Hz","40 Hz","160 Hz","650 Hz","2.5 kHz","Air Frequency","Air Gain","Output dB","Smooth","EQ In"};
const StringArray airNames{"OFF","2.5 kHz","5 kHz","10 kHz","20 kHz","40 kHz"};
State::ParameterLayout layoutEQ(){
 State::ParameterLayout l;
 for(int i=0;i<10;i++){
  ParameterID id{ids[i],1};
  if(i>=8) l.add(std::make_unique<AudioParameterBool>(id,names[i],i==9));
  else if(i==5) l.add(std::make_unique<AudioParameterChoice>(id,names[i],airNames,3));
  else l.add(std::make_unique<AudioParameterFloat>(id,names[i],
   NormalisableRange<float>(i==6?0.f:i==7?-12.f:-5.f,i==6?10.f:i==7?12.f:5.f,.1f),0.f));
 }
 return l;
}
class EQ final:public AudioProcessor {
 ja::Engine engine;
 std::array<std::atomic<float>*,10> raw{};
 ja::Values values()const{
  ja::Values a{};for(int i=0;i<10;i++)a[i]=raw[i]->load();return a;
 }
public:
 std::atomic<float> meter{0};
 State state{*this,nullptr,"JAMEQ",layoutEQ()};
 EQ():AudioProcessor(BusesProperties().withInput("Input",AudioChannelSet::stereo(),true).withOutput("Output",AudioChannelSet::stereo(),true)){
  for(int i=0;i<10;i++)raw[i]=state.getRawParameterValue(ids[i]);
 }
 bool isBusesLayoutSupported(const BusesLayout& b)const override{
  auto a=b.getMainInputChannelSet();
  return a==b.getMainOutputChannelSet()&&(a==AudioChannelSet::mono()||a==AudioChannelSet::stereo());
 }
 void prepareToPlay(double fs,int)override{engine.prepare(fs,values());}
 void releaseResources()override{}
 void processBlock(AudioBuffer<float>& b,MidiBuffer&)override{
  ScopedNoDenormals guard;engine.set(values());
  const float peak=engine.process(b.getArrayOfWritePointers(),b.getNumChannels(),b.getNumSamples());
  if(peak>meter.load())meter.store(peak);
 }
 const String getName()const override{return "JA M4-EQ";}
 bool acceptsMidi()const override{return false;}
 bool producesMidi()const override{return false;}
 bool isMidiEffect()const override{return false;}
 double getTailLengthSeconds()const override{return .5;}
 int getNumPrograms()override{return 1;}
 int getCurrentProgram()override{return 0;}
 void setCurrentProgram(int)override{}
 const String getProgramName(int)override{return {};}
 void changeProgramName(int,const String&)override{}
 bool hasEditor()const override{return true;}
 AudioProcessorEditor* createEditor()override;
 void getStateInformation(MemoryBlock& b)override{
  if(auto x=state.copyState().createXml())copyXmlToBinary(*x,b);
 }
 void setStateInformation(const void* d,int n)override{
  if(auto x=getXmlFromBinary(d,n))if(x->hasTagName("JAMEQ"))state.replaceState(ValueTree::fromXml(*x));
 }
};
class Face final:public AudioProcessorEditor,private Timer {
 struct Knob {int id,x,y,top;};
 static constexpr Knob knobs[]={{5,225,337,259},{6,495,581,500},{4,225,862,778},
 {3,497,1086,1005},{2,225,1316,1235},{1,497,1543,1462},{0,225,1783,1702}};
 EQ& eq;
 Image panel=ImageCache::getFromMemory(BinaryData::panel_png,BinaryData::panel_pngSize).createCopy();
 std::array<RangedAudioParameter*,10> params{};
 ja::Values last{};
 int drag=-1,hover=-1,clip=0,signal=0;
 float start=0;
 void timerCallback()override{
  const auto pk=eq.meter.exchange(0.f);
  const bool oldClip=clip>0,oldSignal=signal>0;
  clip=pk>=1.f?20:jmax(0,clip-1);signal=pk>=.01f?5:jmax(0,signal-1);
  if(oldClip!=(clip>0)||oldSignal!=(signal>0))repaint();
  for(int i=0;i<10;i++)if(last[i]!=params[i]->getValue()){
   last[i]=params[i]->getValue();repaint();
  }
 }
 void stopDrag(){if(drag>=0)params[drag]->endChangeGesture();drag=-1;}
 int hit(const MouseEvent& e)const{
  float x=e.position.x*724/getWidth(),y=e.position.y*2172/getHeight();
  if(x>395 && x<630 && y>1875 && y<2065)return y<1970?8:9;
  if(y<165 && x>170 && x<550)return 7;
  for(auto k:knobs)if(std::hypot(x-k.x,y-k.y)<121)return k.id;
  return -1;
 }
 void change(int i,float v){
  auto* p=params[i];p->beginChangeGesture();p->setValueNotifyingHost(jlimit(0.f,1.f,v));p->endChangeGesture();
 }
 static float angle(int id,float norm){
  if(id==5){
   constexpr float deg[]={-137,-79,-35,0,46,99};
   return deg[jlimit(0,5,roundToInt(norm*5))]*float(ja::pi/180);
  }
  // Angular marks on the approved faceplate are not uniformly spaced.
  float d=norm-.5f, u=std::abs(d);
  float deg=u<=.2f?u*290.f:58.f+(u-.2f)*252.f;
  return std::copysign(deg*float(ja::pi/180),d);
 }
 void lamp(Graphics& g,float x,float y,bool on,bool red=false){
  auto c=red?Colour(0xffff2415):Colour(0xff2bff60);
  if(on){
   g.setGradientFill(ColourGradient(c.withAlpha(.85f),x,y,c.withAlpha(0.f),x+33,y,true));
   g.fillEllipse(x-33,y-33,66,66);
   g.setColour(c.brighter(.8f));g.fillEllipse(x-7,y-7,14,14);
  }else{
   g.setColour(Colours::black.withAlpha(.55f));g.fillEllipse(x-16,y-16,32,32);
   g.setColour(Colours::white.withAlpha(.43f));g.fillEllipse(x-9,y-10,6,5);
  }
 }
public:
 explicit Face(EQ& processor):AudioProcessorEditor(processor),eq(processor){
  for(int i=0;i<10;i++)params[i]=eq.state.getParameter(ids[i]);
  // Replace the printed pointer using same-radius pixels from either side.
  // The barrel, lighting and panel stay stationary when the index moves.
  for(auto k:knobs)for(int y=k.top-4;y<k.top+56;y++){
   auto l=panel.getPixelAt(k.x-10,y+1),r=panel.getPixelAt(k.x+10,y+1);
   for(int x=-8;x<=8;x++)panel.setPixelAt(k.x+x,y,l.interpolatedWith(r,(x+9)/18.f));
  }
  // Rebuild the top strip from unprinted aluminium at both sides.
  for(int y=25;y<167;++y)for(int x=205;x<=522;++x){
   const int offset=(x-205)%60;
   auto left=panel.getPixelAt(137+offset,y);
   auto right=panel.getPixelAt(530+offset,y);
   panel.setPixelAt(x,y,left.interpolatedWith(right,(x-205)/317.f));
  }
  Graphics art(panel);
  art.setFont(Font(FontOptions(78.f,Font::bold)).withHorizontalScale(.83f));
  art.setColour(Colour(0x70062037));
  art.drawText("JA M4-EQ",110,28,504,98,Justification::centred);
  art.setColour(Colour(0xfff6f5ed));
  art.drawText("JA M4-EQ",110,25,504,98,Justification::centred);
  // Fixed optical layers over the caps. Keep the molded texture and grip.
  for(auto k:knobs){
   float x=float(k.x),y=float(k.y),r=float(k.y-k.top)-2;
   ColourGradient shading(Colour(0x41ffffff),x-r*.54f,y-r*.78f,
                         Colour(0x5307070a),x+r*.5f,y+r*.68f,false);
   shading.addColour(.41,Colour(0x12ffffff));
   shading.addColour(.58,Colour(0x0d080809));
   art.setGradientFill(shading);art.fillEllipse(x-r,y-r,2*r,2*r);
   ColourGradient edge(Colour(0x00000000),x,y,Colour(0x50000000),x+r,y,true);
   edge.addColour(.84,Colour(0x00000000));edge.addColour(.96,Colour(0x22000000));
   art.setGradientFill(edge);art.fillEllipse(x-r,y-r,2*r,2*r);
   Path rim;rim.addCentredArc(x,y,r-3,r-3,0,-1.38f,-.16f,true);
   art.setColour(Colour(0x66ffffff));art.strokePath(rim,PathStrokeType(2.f));
  }
  setResizable(true,true);setResizeLimits(180,540,724,2172);
  getConstrainer()->setFixedAspectRatio(1./3.);setSize(264,792);startTimerHz(40);
 }
 ~Face()override{stopTimer();stopDrag();}
 void mouseMove(const MouseEvent& e)override{
  int i=hit(e);if(i!=hover){hover=i;setMouseCursor(i<0?MouseCursor::NormalCursor:i>=8?MouseCursor::PointingHandCursor:MouseCursor::UpDownResizeCursor);repaint();}
 }
 void mouseExit(const MouseEvent&)override{hover=-1;repaint();}
 void mouseDown(const MouseEvent& e)override{
  stopDrag();int i=hit(e);if(i<0)return;
  if(i>=8){change(i,1-params[i]->getValue());return;}
  if(e.getNumberOfClicks()>1){change(i,params[i]->getDefaultValue());return;}
  drag=i;start=params[i]->getValue();params[i]->beginChangeGesture();repaint();
 }
 void mouseDrag(const MouseEvent& e)override{
  if(drag>=0)params[drag]->setValueNotifyingHost(jlimit(0.f,1.f,start-e.getDistanceFromDragStartY()/(e.mods.isShiftDown()?1200.f:180.f)));
 }
 void mouseUp(const MouseEvent&)override{stopDrag();repaint();}
 void mouseWheelMove(const MouseEvent& e,const MouseWheelDetails& w)override{
  int i=hit(e);if(i<0||i>=8||drag>=0||w.deltaY==0)return;
  change(i,params[i]->getValue()+(w.deltaY>0?1.f:-1.f)*(i==5?.2f:i==7?1.f/240:.01f));
 }
 void paint(Graphics& g)override{
  g.addTransform(AffineTransform::scale(getWidth()/724.f,getHeight()/2172.f));
  g.setImageResamplingQuality(Graphics::highResamplingQuality);
  g.drawImageAt(panel,0,0);
  for(auto k:knobs){
   float rotation=angle(k.id,params[k.id]->getValue());
   auto a=AffineTransform::rotation(rotation).translated(float(k.x),float(k.y));
   float top=float(k.top-k.y)+2;
   Path p;p.addRoundedRectangle(-5.25f,top,10.5f,50.f,5.f);
   g.setColour(Colour(0x68090704));g.fillPath(p,a.translated(1.6f,2.4f));
   g.setColour(Colour(0x990f0b05));g.strokePath(p,PathStrokeType(2.3f),a);
   float x=float(k.x),y=float(k.y);
   g.setGradientFill(ColourGradient(Colour(0xfffffff9),x-39,y-50,Colour(0xffd8c9a2),x+46,y+51,false));
   g.fillPath(p,a);
   // Ridge highlights follow the dial, while the light stays at upper left.
   for(int j=0;j<56;++j){
    float t=rotation+j*float(2*ja::pi/56),sn=std::sin(t),cs=std::cos(t);
    if(cs>-.18f)continue;
    float r=-top+10.f,xx=x+r*sn,yy=y-r*cs*.95f;
    float len=18.f*(-cs);
    g.setColour(Colour(0x6605090d));g.drawLine(xx,yy,xx,yy+len,2.f);
    g.setColour(Colours::white.withAlpha(.115f-.073f*sn));
    g.drawLine(xx-2,yy+1,xx-2,yy+len,1.6f);
   }
  }
  lamp(g,95,522,clip>0,true);lamp(g,95,564,signal>0);
  lamp(g,442,1919,params[8]->getValue()>.5f);lamp(g,442,2020,params[9]->getValue()>.5f);
  int i=drag>=0?drag:hover;
  if(i>=0&&i<8){
   float v=params[i]->convertFrom0to1(params[i]->getValue());
   String value=i==5?airNames[roundToInt(v)]:String(v,1)+(i==7?" dB":"");
   g.setColour(Colour(0xef071621));g.fillRoundedRectangle(139.f,116.f,446.f,60.f,11.f);
   g.setColour(Colours::white);g.setFont(Font(FontOptions(35.f,Font::bold)));
   g.drawText((i==7?String("Output"):String(names[i]))+"   "+value,139,116,446,60,Justification::centred);
  }
 }
};
AudioProcessorEditor* EQ::createEditor(){return new Face(*this);}
AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new EQ();}
