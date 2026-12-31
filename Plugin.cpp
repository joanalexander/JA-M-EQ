#include <juce_audio_processors/juce_audio_processors.h>
#include <BinaryData.h>
#include "CircuitEngine.h"
#include "PresetStore.h"
using namespace juce;
using State=AudioProcessorValueTreeState;
const StringArray airNames{"OFF","2.5 kHz","5 kHz","10 kHz","20 kHz","40 kHz"};
const StringArray airDisplay{"OFF","2.5 kHz","5 kHz","10 kHz","15 kHz","20 kHz","40 kHz"};
State::ParameterLayout layoutEQ(){
 State::ParameterLayout l;
 for(int i=0;i<ja::Count;++i){
  const auto p=ja::specs[i];ParameterID id{p.id,i<10?1:2};
  if(ja::isBool(i))l.add(std::make_unique<AudioParameterBool>(id,p.name,p.init>.5f));
  else if(ja::isChoice(i)){
   StringArray choices=i==ja::AirFreq?airNames:i==ja::Oversample?StringArray{"1x","2x","4x","8x"}:
       i==ja::StereoMode?StringArray{"Stereo","Mid","Side"}:StringArray{"Classic","Wide","Focus"};
   l.add(std::make_unique<AudioParameterChoice>(id,p.name,choices,int(p.init)));
  }else l.add(std::make_unique<AudioParameterFloat>(id,p.name,NormalisableRange<float>(p.lo,p.hi,p.step),p.init));
 }
 return l;
}
class EQ final:public AudioProcessor {
 ja::CircuitEngine engine;
 std::array<std::atomic<float>*,ja::Count> raw{};
 ja::Values values()const{
  ja::Values a{};for(int i=0;i<ja::Count;i++)a[i]=raw[i]->load();return a;
 }
public:
 std::atomic<float> meter{0};
 State state{*this,nullptr,"JAMEQ",layoutEQ()};
 EQ():AudioProcessor(BusesProperties().withInput("Input",AudioChannelSet::stereo(),true).withOutput("Output",AudioChannelSet::stereo(),true)){
  for(int i=0;i<ja::Count;i++)raw[i]=state.getRawParameterValue(ja::specs[i].id);
  setLatencySamples(ja::CircuitEngine::latency);
 }
 bool isBusesLayoutSupported(const BusesLayout& b)const override{
  auto a=b.getMainInputChannelSet();
  return a==b.getMainOutputChannelSet()&&(a==AudioChannelSet::mono()||a==AudioChannelSet::stereo());
 }
 void prepareToPlay(double fs,int)override{engine.prepare(fs,values());setLatencySamples(ja::CircuitEngine::latency);}
 void releaseResources()override{}
 void processBlock(AudioBuffer<float>& b,MidiBuffer&)override{
  ScopedNoDenormals guard;engine.set(values());
  const float peak=engine.process(b.getArrayOfWritePointers(),b.getNumChannels(),b.getNumSamples());
  float prev=meter.load(std::memory_order_relaxed);
  while(peak>prev && !meter.compare_exchange_weak(prev,peak,std::memory_order_relaxed)){}
 }
 void processBlockBypassed(AudioBuffer<float>& b,MidiBuffer&)override{
  ScopedNoDenormals guard;auto v=values();v[ja::Active]=0;engine.set(v);engine.process(b.getArrayOfWritePointers(),b.getNumChannels(),b.getNumSamples());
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
  if(auto x=getXmlFromBinary(d,n))if(x->hasTagName("JAMEQ")){
   auto incoming=ValueTree::fromXml(*x);
   // A legacy state has no advanced PARAM children: restore neutral defaults rather than retain stale values.
   auto complete=state.copyState();
   for(int i=0;i<ja::Count;++i){
    auto id=String(ja::specs[i].id);auto src=incoming.getChildWithProperty("id",id);
    auto dst=complete.getChildWithProperty("id",id);
    if(dst.isValid()){
     double rawValue=src.isValid()?double(src.getProperty("value",ja::specs[i].init)):ja::specs[i].init;
     auto sp=ja::specs[i];if(!std::isfinite(rawValue))rawValue=sp.init;
     dst.setProperty("value",jlimit(double(sp.lo),double(sp.hi),rawValue),nullptr);
    }
   }
   state.replaceState(complete);
  }
 }
};
class Face final:public AudioProcessorEditor,private Timer {
 struct Knob {int id,x,y,top;};
 static constexpr Knob knobs[]={{5,225,337,259},{6,495,581,500},{4,225,862,778},
 {3,497,1086,1005},{2,225,1316,1235},{1,497,1543,1462},{0,225,1783,1702}};
 EQ& eq;
 static Image faceplate(){
  static const auto plate=[](){
   Image img=ImageCache::getFromMemory(BinaryData::panel_png,BinaryData::panel_pngSize).createCopy();
   // Only brighten blue anodised material. Leave the painted caps and glass intact.
   {
    Image::BitmapData data(img,Image::BitmapData::readWrite);
    for(int y=0;y<data.height;++y)for(int x=0;x<data.width;++x){
     auto c=data.getPixelColour(x,y);
     int r=c.getRed(),g=c.getGreen(),b=c.getBlue();
     if(b-g<20||g-r<18||b<57)continue;
     if((x-497)*(x-497)+(y-1543)*(y-1543)<95*95)continue;
     float mix=jlimit(0.f,1.f,(b-g-20)/30.f)*jlimit(0.f,1.f,(g-r-18)/35.f)*jlimit(0.f,1.f,(b-57)/60.f);
     data.setPixelColour(x,y,Colour::fromRGBA(uint8(jmin(255,r+roundToInt(5*mix))),uint8(jmin(255,g+roundToInt(13*mix))),uint8(jmin(255,b+roundToInt(16*mix))),c.getAlpha()));
    }
   }
   // The rim and the reflection of each screw stay stationary. Only turn the recess.
   const Image original=img.createCopy();
   struct Mount{int x,y,u,v;};
   const Mount screws[]={{63,50,44,39},{663,50,680,39},{64,2115,51,2124},{662,2115,673,2124}};
   Random random(0x4d345142);float phase=random.nextFloat()*16.f+3.f;
   int order[]={0,2,3,1};
   for(int n=0;n<4;++n){
    auto m=screws[n];float angle=degreesToRadians(phase+22.5f*order[n]+random.nextFloat()*4.f);
    for(int j=-37;j<=43;++j)for(int i=-36;i<=36;++i){
     float amount=jlimit(0.f,1.f,(37.f-std::hypot(float(i),float(j-3)))/5.f);
     auto c=original.getPixelAt(m.x+i,m.y+j);
     img.setPixelAt(m.x+i,m.y+j,c.interpolatedWith(original.getPixelAt((n==3?340+i:m.x+i+(n%2?-83:83)),m.y+j),amount));
    }
    for(int j=-28;j<=34;++j)for(int i=-28;i<=28;++i){
     float xx=i/.84f,yy=j/.84f,rad=std::hypot(xx,yy);
     float alpha=jlimit(0.f,1.f,(33.f-std::hypot(xx,yy-2.f))/5.f);
     if(alpha<=0)continue;
     float t=angle*jlimit(0.f,1.f,(21.f-rad)/4.f);
     float sx=m.x+xx*std::cos(t)+yy*std::sin(t),sy=m.y+yy*std::cos(t)-xx*std::sin(t);
     int u=int(sx),v=int(sy);
     auto sample=[&](int row){return original.getPixelAt(u,row).interpolatedWith(original.getPixelAt(u+1,row),sx-u);};
     auto c=sample(v).interpolatedWith(sample(v+1),sy-v);
     auto bg=img.getPixelAt(m.u+i,m.v+j);
     img.setPixelAt(m.u+i,m.v+j,bg.interpolatedWith(c,alpha));
    }
   }
   return img;
  }();
  return plate.createCopy();
 }
 Image panel=faceplate();
 Image bluePanel,blackPanel;
 Image pcb=ImageCache::getFromMemory(BinaryData::circuit_jpg,BinaryData::circuit_jpgSize);
 bool black=false,ready=false,resizingInternally=false;
 int preferredHeight=540,saveCountdown=0,sidePage=0,view=0,targetView=0;
 float rotation=0.f,rotationStart=0.f,rotationEnd=0.f;int turnFrame=0;
 static constexpr int turnFrames=16;
 bool comparingB=false;ja::Values compareA{},compareB{};
 std::vector<ja::Values> undoStack,redoStack;
 int airStart=0;bool rotateGesture=false;
 static constexpr int boardW=1240,faceW=724,faceH=2172;
 static constexpr int groups[2][14]={
  {ja::Analog,ja::Drive,ja::Harmonics,ja::Headroom,ja::Bias,ja::Mix,ja::Tolerance,ja::Noise,ja::Clip,ja::Oversample,ja::Calibration,ja::SmoothAmount,ja::Smooth,ja::NoiseDb},
  {ja::Input,ja::Output,ja::AirOff,ja::Air15,ja::HighPass,ja::LowPass,ja::AutoGain,ja::StereoMode,ja::Width,ja::MonoMaker,ja::BandMode,ja::BandQ,ja::Active,-1}
 };
 static File preferencesFile(){
  if(auto* path=std::getenv("JA_M4EQ_TEST_UI_PATH"))return File(String::fromUTF8(path));
  return File::getSpecialLocation(File::userApplicationDataDirectory).getChildFile("JA Beats").getChildFile("JA M4-EQ").getChildFile("Interface.xml");
 }
 void loadPreferences(){
  auto f=preferencesFile();if(f.existsAsFile()&&f.getSize()<65536)if(auto xml=XmlDocument::parse(f);xml&&xml->hasTagName("JA_M4_UI")){
   preferredHeight=jlimit(540,2172,xml->getIntAttribute("height",540));black=xml->getBoolAttribute("black",false);
  }
  // Fit small laptop displays on first opening, never change the saved preference silently.
  if(auto* display=Desktop::getInstance().getDisplays().getPrimaryDisplay())
   preferredHeight=jlimit(540,jmax(540,jmin(2172,display->userArea.getHeight()-100)),preferredHeight);
 }
 void savePreferences(){
  if(!ready)return;
  auto f=preferencesFile();if(!f.getParentDirectory().createDirectory().wasOk())return;
  XmlElement xml("JA_M4_UI");xml.setAttribute("height",preferredHeight);xml.setAttribute("black",black);
  TemporaryFile t(f);if(t.getFile().replaceWithText(xml.toString()))t.overwriteTargetFileWithTemporary();
 }
 void fitView(int w){
  resizingInternally=true;
  getConstrainer()->setFixedAspectRatio(double(w)/faceH);
  setResizeLimits(roundToInt(w*540.f/faceH),540,w,2172);
  setSize(roundToInt(w*preferredHeight/float(faceH)),preferredHeight);
  resizingInternally=false;
 }
 int currentViewWidth()const{return (view%2)?boardW:faceW;}
 void turnTo(int v){
  if(turnFrame>0)return;
  stopDrag();closeBrowser();hover=-1;
  v=(v+4)%4;if(v==view)return;
  targetView=v;rotationStart=float(view*90);float delta=float((v-view)*90);
  if(delta>180)delta-=360;if(delta<-180)delta+=360;rotationEnd=rotationStart+delta;
  turnFrame=1;fitView(1436);repaint();
 }
 void updateTurn(){
  if(!turnFrame)return;
  float t=jlimit(0.f,1.f,float(turnFrame)/turnFrames);t=t*t*(3.f-2.f*t);
  rotation=rotationStart+(rotationEnd-rotationStart)*t;
  if(++turnFrame>turnFrames){view=targetView;rotation=float(view*90);turnFrame=0;fitView(currentViewWidth());}
  repaint();
 }
 void recordUndo(){
  auto a=actual();if(undoStack.empty()||undoStack.back()!=a)undoStack.push_back(a);
  if(undoStack.size()>48)undoStack.erase(undoStack.begin());redoStack.clear();
 }
 void applyValues(const ja::Values& a){
  for(int i=0;i<ja::Count;++i)change(i,params[i]->convertTo0to1(a[i]));
  updateMatch();repaint();
 }
 void history(bool redo){
  auto& from=redo?redoStack:undoStack;auto& to=redo?undoStack:redoStack;
  if(from.empty())return;to.push_back(actual());auto a=from.back();from.pop_back();applyValues(a);
 }
 void compare(bool b){
  if(b==comparingB)return;
  recordUndo();(comparingB?compareB:compareA)=actual();comparingB=b;applyValues(b?compareB:compareA);
 }
 void preferenceMenu(){
  PopupMenu menu;menu.addSectionHeader("Appearance");
  menu.addItem(1,"Blue",true,!black);menu.addItem(2,"Black",true,black);
  menu.addSeparator();menu.addSectionHeader("Window size");
  for(int i=0;i<4;++i){const int percent[]={50,65,80,100};int h=roundToInt(1080.f*percent[i]/100.f);
   menu.addItem(10+i,String(percent[i])+"%",true,std::abs(preferredHeight-h)<10);}
  menu.addSeparator();menu.addItem(20,"Circuit Lab");menu.addItem(21,"Front panel");menu.addItem(22,"Rear / connector");
  Component::SafePointer<Face> self(this);
  menu.showMenuAsync(PopupMenu::Options().withTargetComponent(this),[self](int id){
   if(self==nullptr||id==0)return;
   if(id==1||id==2){self->black=id==2;self->panel=self->black?self->blackPanel:self->bluePanel;self->savePreferences();self->repaint();}
   if(id>=10&&id<=13){int size[]={540,702,864,1080};self->preferredHeight=size[id-10];
    if(auto* d=Desktop::getInstance().getDisplays().getPrimaryDisplay())self->preferredHeight=jmin(self->preferredHeight,jmax(540,d->userArea.getHeight()-100));
    self->fitView(self->currentViewWidth());self->savePreferences();self->repaint();}
   if(id==20)self->turnTo(1);if(id==21)self->turnTo(0);if(id==22)self->turnTo(2);
  });
 }
 static void patch(Image& img,Rectangle<int> r){
  const auto& copy=img;
  for(int y=0;y<r.getHeight();++y)for(int x=0;x<r.getWidth();++x){
   auto src=copy.getPixelAt(30+(x%300),1960+(y%88));
   auto dst=copy.getPixelAt(r.getX()+x,r.getY()+y);
   float a=jlimit(0.f,1.f,float(jmin(jmin(x,r.getWidth()-1-x),jmin(y,r.getHeight()-1-y)))/4.f);
   img.setPixelAt(r.getX()+x,r.getY()+y,dst.interpolatedWith(src,a));
  }
 }
 static Image darkVariant(Image source){
  Image out=source.createCopy();Image::BitmapData d(out,Image::BitmapData::readWrite);
  for(int y=0;y<d.height;++y)for(int x=0;x<d.width;++x){
   auto c=d.getPixelColour(x,y);int r=c.getRed(),g=c.getGreen(),b=c.getBlue();if(!(b>r*1.35&&g>r*1.12&&b>g*.95&&b>40))continue;bool cap=false;
   for(auto k:knobs)if((x-k.x)*(x-k.x)+(y-k.y)*(y-k.y)<90*90)cap=true;
   if(!cap&&b>r*1.35&&g>r*1.12&&b>g*.95&&b>40){
    auto v=uint8(jlimit(0,255,roundToInt(13+.42*(.21*r+.57*g+.22*b))));
    d.setPixelColour(x,y,Colour::fromRGBA(v,uint8(jmin(255,int(v)+2)),uint8(jmin(255,int(v)+4)),c.getAlpha()));
   }
  }
  return out;
 }
 int visualAir()const{
  if(params[ja::Air15]->getValue()>.5f)return 4;
  int old=roundToInt(params[ja::AirFreq]->convertFrom0to1(params[ja::AirFreq]->getValue()));
  return old>=4?old+1:old;
 }
 void writeAir(int i,bool gesture){
  i=jlimit(0,6,i);auto* a=params[ja::AirFreq];auto* extra=params[ja::Air15];
  if(gesture){a->beginChangeGesture();extra->beginChangeGesture();}
  if(i==4){a->setValueNotifyingHost(a->convertTo0to1(3.f));extra->setValueNotifyingHost(1);}
  else {a->setValueNotifyingHost(a->convertTo0to1(float(i>4?i-1:i)));extra->setValueNotifyingHost(0);}
  if(gesture){extra->endChangeGesture();a->endChangeGesture();}
 }
 static Point<float> trimmerPosition(int i){return {155.f+310.f*(i%4),425.f+420.f*(i/4)};}
 int boardHit(float x,float y)const{
  for(int i=0;i<14;++i){if(groups[sidePage][i]<0)continue;auto c=trimmerPosition(i);if(std::abs(x-c.x)<137&&std::abs(y-c.y)<162)return groups[sidePage][i];}return -1;
 }
 String displayValue(int i)const{
  if(i==ja::AirFreq)return airDisplay[visualAir()];
  float v=params[i]->convertFrom0to1(params[i]->getValue());
  if(ja::isBool(i))return v>.5f?"ON":"OFF";
  if(ja::isChoice(i))return params[i]->getCurrentValueAsText();
  if(i==ja::Mix||i==ja::Tolerance||i==ja::Width||i==ja::SmoothAmount||i==ja::Bias||i==ja::Harmonics)return String(v,i==ja::Tolerance?1:0)+"%";
  if(i==ja::HighPass||i==ja::LowPass||i==ja::MonoMaker)return v<.5f?"OFF":String(v,0)+" Hz";
  return (v>0.049f&&(i==ja::Input||i==ja::Output)?"+":"")+String(v,1)+" dB";
 }
 void metalScrew(Graphics& g,float x,float y,float radius,float angle){
  g.setColour(Colour(0x98000000));g.fillEllipse(x-radius+2,y-radius+4,radius*2,radius*2);
  ColourGradient rim(Colour(0xffa9aa9f),x-radius*.7f,y-radius,Colour(0xff1c2021),x+radius,y+radius,false);
  rim.addColour(.4,Colour(0xff45494a));rim.addColour(.75,Colour(0xff141718));
  g.setGradientFill(rim);g.fillEllipse(x-radius,y-radius,2*radius,2*radius);
  g.setColour(Colour(0xff838883));g.drawEllipse(x-radius+1,y-radius+1,radius*2-2,radius*2-2,1.4f);
  Path groove;groove.addRoundedRectangle(-radius*.67f,-radius*.16f,radius*1.34f,radius*.32f,radius*.07f);
  auto a=AffineTransform::rotation(angle).translated(x,y);
  g.setColour(Colour(0xff090d0f));g.fillPath(groove,a);
  g.setColour(Colour(0x99babfb3));g.strokePath(groove,PathStrokeType(1.3f),a.translated(0,1.2f));
 }
 void frontScrew(Graphics& g,float x,float y,float angle){
  float r=19;metalScrew(g,x,y,r,angle);
  Path p;p.addRoundedRectangle(-r*.12f,-r*.57f,r*.24f,r*1.14f,1.f);
  g.setColour(Colour(0xff0b1012));g.fillPath(p,AffineTransform::rotation(angle).translated(x,y));
 }
 void bandSymbol(Graphics& g,int x,int y,bool shelf){
  Path p;p.startNewSubPath(float(x-41),float(y));p.lineTo(float(x-22),float(y));
  if(shelf)p.cubicTo(float(x-4),float(y),float(x-2),float(y-19),float(x+18),float(y-19));
  else p.cubicTo(float(x-12),float(y),float(x-11),float(y-22),float(x),float(y-22)),p.cubicTo(float(x+11),float(y-22),float(x+12),float(y),float(x+24),float(y));
  p.lineTo(float(x+41),float(y-(shelf?19:0)));
  Path p2=p;auto mirror=AffineTransform::scale(1.f,-1.f,0.f,float(y));
  g.setColour(Colour(0xffdfedf0));g.strokePath(p,PathStrokeType(4.5f,PathStrokeType::curved,PathStrokeType::rounded));
  g.strokePath(p2,PathStrokeType(4.5f,PathStrokeType::curved,PathStrokeType::rounded),mirror);
 }
 void microButton(Graphics& g,String label,Rectangle<float> r,bool on=false){
  g.setGradientFill(ColourGradient(on?Colour(0xff264d55):Colour(0xff323a3e),r.getX(),r.getY(),Colour(0xff0d1519),r.getRight(),r.getBottom(),false));
  g.fillRoundedRectangle(r,7);g.setColour(on?Colour(0xff90c6bd):Colour(0xff65737b));g.drawRoundedRectangle(r,7,1.5f);
  text(g,label,25,Colour(0xffe2e8e5),r.toNearestInt());
 }
 void drawTrimmer(Graphics& g,int i,int param){
  auto c=trimmerPosition(i);float x=c.x,y=c.y;auto norm=params[param]->getValue();
  bool on=ja::isBool(param)&&norm>.5f,focus=hover==param||drag==param;
  // Copper pads and pin solder, with a physically separate molded trimmer and a brass slot.
  for(int j=0;j<3;++j){float px=x-53+j*53;g.setColour(Colour(0xff927448));g.fillEllipse(px-17,y+69,34,29);
   g.setGradientFill(ColourGradient(Colour(0xffdadecf),px-7,y+70,Colour(0xff555c54),px+10,y+94,true));g.fillEllipse(px-11,y+73,22,19);}
  g.setColour(Colour(0xa9000000));g.fillRoundedRectangle(x-81,y-68,170,163,12);
  ColourGradient housing(Colour(0xff365e6d),x-75,y-76,Colour(0xff0c242c),x+85,y+84,false);
  housing.addColour(.52,Colour(0xff1b4656));g.setGradientFill(housing);g.fillRoundedRectangle(x-78,y-80,156,156,12);
  g.setColour(Colour(0xff6d8992));g.drawRoundedRectangle(x-77,y-79,154,154,11,2);
  g.setColour(Colour(0xff0e2b35));g.drawRoundedRectangle(x-67,y-69,134,134,8,2);
  if(ja::isBool(param)){
   g.setGradientFill(ColourGradient(Colour(0xff888e8a),x-25,y-42,Colour(0xff161b1e),x+30,y+42,false));
   g.fillRoundedRectangle(x-26,y-43,52,86,5);
   float sy=y+(on?-26.f:26.f);g.setGradientFill(ColourGradient(Colour(0xffcad1bd),x-18,sy-13,Colour(0xff575b53),x+18,sy+13,false));g.fillRoundedRectangle(x-19,sy-16,38,32,4);
   g.setColour(on?Colour(0xff55db79):Colour(0xff313b35));g.fillEllipse(x+45,y-63,13,13);
  }else{
   g.setColour(Colour(0xff131c1d));g.fillEllipse(x-54,y-54,108,108);
   const float a=(-135.f+270.f*norm)*float(ja::pi/180);
   metalScrew(g,x,y,48.f,a);
   g.setColour(Colour(0xfff1d58e));g.fillEllipse(x+38.f*std::cos(a)-4,y+38.f*std::sin(a)-4,8,8);
  }
  String label=ja::specs[param].name;
  if(param==ja::Analog)label="ANALOG";if(param==ja::Oversample)label="OVERSAMPLE";if(param==ja::AirOff)label="AIR BYPASS";
  if(param==ja::SmoothAmount)label="SMOOTH AMT";if(param==ja::NoiseDb)label="NOISE LEVEL";if(param==ja::Input)label="INPUT TRIM";
  if(param==ja::BandMode)label="FREQUENCIES";if(param==ja::Calibration)label="CALIBRATION";
  g.setColour(Colour(0xbf111913));g.fillRoundedRectangle(x-139,y-141,278,47,5);
  text(g,label.toUpperCase(),31,Colour(0xffe4ddbf),{int(x)-139,int(y)-141,278,47});
  g.setColour(Colour(focus?0xd9112523:0xb50a1410));g.fillRoundedRectangle(x-120,y+111,240,46,6);
  text(g,displayValue(param),33,focus?Colour(0xffe9fff2):Colour(0xffb7d7b7),{int(x)-120,int(y)+111,240,46});
  if(focus){g.setColour(Colour(0xaaabebbf));g.drawRoundedRectangle(x-79,y-81,158,158,12,2);}
 }
 void paintBoard(Graphics& g){
  g.drawImage(pcb,0,0,boardW,faceH,0,0,pcb.getWidth(),pcb.getHeight());
  g.setColour(Colour(0x26000000));g.fillRect(0,0,boardW,faceH);
  g.setColour(Colour(0xc60c1516));g.fillRect(0,0,boardW,234);g.fillRect(0,1932,boardW,240);
  text(g,"JA M4-EQ  /  CIRCUIT LAB",42,Colour(0xffe2d4a7),{30,18,1180,70});
  microButton(g,"< FRONT",{40,121,250,76});microButton(g,"COLOR",{313,121,286,76},sidePage==0);
  microButton(g,"SIGNAL",{627,121,286,76},sidePage==1);microButton(g,"REAR >",{935,121,260,76});
  for(int i=0;i<14;++i)if(groups[sidePage][i]>=0)drawTrimmer(g,i,groups[sidePage][i]);
  microButton(g,"A",{45,1960,170,74},!comparingB);microButton(g,"B",{230,1960,170,74},comparingB);
  microButton(g,"UNDO",{455,1960,210,74});microButton(g,"REDO",{680,1960,210,74});microButton(g,"SETUP",{905,1960,290,74});
  text(g,"JA BEATS   •   ANALOG MODEL",29,Colour(0xffc0c6aa),{0,2074,boardW,65});
 }
 void paintRear(Graphics& g,bool other){
  int w=other?boardW:faceW;
  g.setGradientFill(ColourGradient(Colour(0xff4a5356),0,0,Colour(0xff1b2022),float(w),faceH,false));g.fillRect(0,0,w,faceH);
  for(int y=0;y<faceH;y+=4){g.setColour(Colour((y%12==0)?0x126d7779:0x0e000000));g.drawHorizontalLine(y,0.f,float(w));}
  for(float x:{36.f,float(w-36)})for(float y:{37.f,float(faceH-37)})metalScrew(g,x,y,20.f,.4f+x*.003f+y*.004f);
  text(g,other?"JA • M4-EQ":"JA M4-EQ",56,Colour(0xffd4d8d3),{20,150,w-40,100});
  if(!other){
   text(g,"BALANCED INPUT",31,Colour(0xffb8c0c0),{0,480,w,72});
   text(g,"BALANCED OUTPUT",31,Colour(0xffb8c0c0),{0,1170,w,72});
   for(float y:{720.f,1410.f}){float x=w*.5f;
    g.setColour(Colour(0xff080e10));g.fillEllipse(x-145,y-145,290,290);
    g.setColour(Colour(0xffa4aba8));g.drawEllipse(x-145,y-145,290,290,10);
    g.setColour(Colour(0xff282f30));g.fillEllipse(x-119,y-119,238,238);
    for(auto pt:{Point<float>(x-55,y-33),Point<float>(x+55,y-33),Point<float>(x,y+54)}){
     g.setColour(Colour(0xff0b0e0f));g.fillEllipse(pt.x-23,pt.y-23,46,46);
     g.setColour(Colour(0xffb9a46a));g.fillEllipse(pt.x-8,pt.y-8,16,16);}
   }
  }else text(g,"BRUSHED ALUMINUM CHASSIS",38,Colour(0xffb8c0c0),{20,1020,w-40,100});
  microButton(g,other?"< REAR":"< CIRCUIT",{34,1980,float(w*.43f),90});microButton(g,other?"FRONT >":"CHASSIS >",{w*.53f,1980,w*.43f,90});
 }
 std::array<RangedAudioParameter*,ja::Count> params{};
 ja::Values last{};
 int drag=-1,hover=-1,clip=0;
 float signal=0.f, shownSignal=0.f;
 static std::shared_ptr<ja::PresetBook> sharedBook(){
  static auto book=std::make_shared<ja::PresetBook>(ja::PresetBook::location());return book;
 }
 std::shared_ptr<ja::PresetBook> book=sharedBook();
 String filter="ALL",selected,matched,notice,editId;
 bool browser=false,confirmDelete=false;
 int scroll=0;
 unsigned seenRev=0;
 TextEditor input;
 static constexpr int menuX=48,menuY=187,menuW=628,menuH=850,rowY=334,rowH=66,visibleRows=7;
 static const StringArray& filters(){
  static const StringArray list{"ALL","VOX","INST","DRM","BASS","BUS","FAV","USER"};return list;
 }
 ja::Values actual()const{
  ja::Values a{};for(int i=0;i<ja::Count;i++)a[i]=params[i]->convertFrom0to1(params[i]->getValue());return a;
 }
 void updateMatch(){matched=book->matching(actual(),selected);if(matched.isNotEmpty())selected=matched;}
 void closeBrowser(){browser=false;input.setVisible(false);editId.clear();notice.clear();confirmDelete=false;repaint();}
 void toggleBrowser(){if(browser){closeBrowser();return;}browser=true;scroll=0;notice.clear();confirmDelete=false;input.setVisible(false);updateMatch();grabKeyboardFocus();repaint();}
 void loadPreset(const ja::PresetEntry& e){
  if(e.id.isEmpty())return;
  recordUndo();for(int i=0;i<ja::Count;i++)change(i,params[i]->convertTo0to1(e.values[i]));
  selected=e.id;updateMatch();closeBrowser();
 }
 void nextPreset(int delta){
  auto list=book->all();if(list.empty())return;
  int n=-1;for(int i=0;i<(int)list.size();i++)if(list[size_t(i)].id==selected){n=i;break;}
  n=n<0?(delta>0?0:int(list.size())-1):(n+delta+int(list.size()))%int(list.size());loadPreset(list[size_t(n)]);
 }
 int maxScroll()const{return jmax(0,int(book->filtered(filter).size())-visibleRows);}
 void beginEdit(bool rename){
  auto u=book->find(selected);editId=rename&&u.user?u.id:String{};notice.clear();confirmDelete=false;
  input.setText(editId.isNotEmpty()?u.name:String{},false);input.setVisible(true);input.grabKeyboardFocus();repaint();
 }
 void commitEdit(){
  if(!input.isVisible())return;
  String id=editId;bool ok=id.isNotEmpty()?book->rename(id,input.getText()):book->add(input.getText(),actual(),id);
  if(!ok){notice="Name used, invalid, or cannot save";repaint();return;}
  selected=id;updateMatch();input.setVisible(false);editId.clear();filter="USER";scroll=maxScroll();notice="Saved";repaint();
 }
 void deleteUser(){
  auto e=book->find(selected);
  if(!e.user){notice="Select a user preset";repaint();return;}
  if(!confirmDelete){confirmDelete=true;notice="Press Delete again to confirm";repaint();return;}
  if(!book->remove(e.id)){notice="Unable to delete";repaint();return;}
  selected.clear();updateMatch();scroll=jmin(scroll,maxScroll());confirmDelete=false;notice="Deleted";repaint();
 }
 bool browserClick(float x,float y){
  if(!browser)return false;
  if(y>=78&&y<=180&&x>=59&&x<=665){closeBrowser();return true;}
  if(x<menuX||x>menuX+menuW||y<menuY||y>menuY+menuH){closeBrowser();return true;}
  if(y>=207&&y<319){
   int row=y<263?0:1, col=jlimit(0,3,int((x-menuX-14)/150));
   filter=filters()[row*4+col];scroll=0;notice.clear();confirmDelete=false;repaint();return true;
  }
  if(y>=rowY&&y<rowY+visibleRows*rowH){
   const auto list=book->filtered(filter);int n=scroll+int((y-rowY)/rowH);
   if(n>=0&&n<(int)list.size()){
    auto& e=list[size_t(n)];
    if(x>=menuX+menuW-80){
     notice=book->toggle(e.id)?String{}:"Unable to save favourite";scroll=jmin(scroll,maxScroll());repaint();
    }else loadPreset(e);
   }
   return true;
  }
  if(y>=807&&y<864){
   if(x<menuX+160)scroll=jmax(0,scroll-1);
   else if(x>menuX+menuW-160)scroll=jmin(maxScroll(),scroll+1);
   repaint();return true;
  }
  if(y>=871&&y<934){
   if(input.isVisible()){if(x>menuX+menuW-155)commitEdit();return true;}
   if(x<menuX+menuW/3)beginEdit(false);
   else if(x<menuX+menuW*2/3){if(book->find(selected).user)beginEdit(true);else{notice="Select a user preset";repaint();}}
   else deleteUser();
   return true;
  }
  return true;
 }
 void resized()override{
  if(ready&&!resizingInternally&&turnFrame==0){preferredHeight=getHeight();saveCountdown=15;}
  input.setBounds(roundToInt(getWidth()*66.f/724),roundToInt(getHeight()*880.f/2172),
                  roundToInt(getWidth()*435.f/724),roundToInt(getHeight()*48.f/2172));
  input.setFont(Font(FontOptions(jmax(10.f,getWidth()*27.f/724))));
 }

 float start=0;
 void timerCallback()override{
  updateTurn();if(saveCountdown>0&&--saveCountdown==0)savePreferences();
  const auto pk=eq.meter.exchange(0.f);
  const bool oldClip=clip>0;
  clip=pk>=1.f?20:jmax(0,clip-1);
  float target=pk<.01f?0.f:jlimit(.22f,1.f,(20.f*std::log10(pk)+40.f)/40.f);
  signal=target>signal?target:jmax(target,signal*.78f);
  if(signal<.025f)signal=0.f;
  bool changed=oldClip!=(clip>0)||std::abs(shownSignal-signal)>.027f||(signal==0&&shownSignal!=0);
  if(changed)shownSignal=signal;
  bool paramsChanged=false;
  for(int i=0;i<ja::Count;i++)if(last[i]!=params[i]->getValue()){
   last[i]=params[i]->getValue();paramsChanged=true;
  }
  if(paramsChanged||seenRev!=book->version()){
   seenRev=book->version();updateMatch();scroll=jmin(scroll,maxScroll());changed=true;
  }
  if(changed)repaint();
 }
 void stopDrag(){if(drag>=0){params[drag]->endChangeGesture();if(drag==ja::AirFreq&&view==0)params[ja::Air15]->endChangeGesture();}drag=-1;}
 int hit(const MouseEvent& e)const{
  float x=e.position.x*724/getWidth(),y=e.position.y*2172/getHeight();
  if(x>40&&x<360&&y>=1925&&y<2077)return -1;
  if(x>395 && x<630 && y>1875 && y<2065)return y<1970?8:9;
  if(y>2068 && x>125 && x<599)return 7;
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
 void lamp(Graphics& g,float x,float y,float level,bool red=false,float size=15.f){
  level=jlimit(0.f,1.f,level);
  auto c=red?Colour(0xffff1910):Colour(0xff30ee35);
  if(level>0.f){
   ColourGradient halo(c.withAlpha(.50f*level),x,y,c.withAlpha(0.f),x+52,y,true);
   halo.addColour(.30,c.withAlpha(.24f*level));halo.addColour(.66,c.withAlpha(.075f*level));
   g.setGradientFill(halo);g.fillEllipse(x-52,y-52,104,104);
  }
  // Leave the photographic mounting ring; replace just the convex glass lens.
  float r=size;
  Colour base=red?Colour(0xff390808):Colour(0xff073314);
  Colour bright=base.interpolatedWith(c,level);
  ColourGradient lens(bright,x-4,y-5,base.darker(.68f),x+r,y+7,true);
  lens.addColour(.44,bright.darker(.12f));lens.addColour(.86,base.interpolatedWith(c.darker(.55f),level));
  g.setGradientFill(lens);g.fillEllipse(x-r,y-r,2*r,2*r);
  if(level>0){
   ColourGradient core(Colour(0xfffffff4).withAlpha(.97f*level),x-3,y-4,c.withAlpha(0.f),x+10,y+5,true);
   core.addColour(.35,c.brighter(.7f).withAlpha(level));g.setGradientFill(core);g.fillEllipse(x-r*.86f,y-r*.86f,r*1.72f,r*1.72f);
  }
  g.setColour(Colours::white.withAlpha(.52f+.40f*level));g.fillEllipse(x-r*.53f,y-r*.67f,r*.53f,r*.4f);
  g.setColour(c.withAlpha(.31f+.35f*level));g.drawEllipse(x-r+.9f,y-r+.9f,2*r-1.8f,2*r-1.8f,1.3f);
 }
 void arrow(Graphics& g,float x,float y,bool right){
  Path p;const float d=right?1.f:-1.f;
  p.startNewSubPath(x-6*d,y-13);p.lineTo(x+6*d,y);p.lineTo(x-6*d,y+13);
  g.setColour(Colour(0xffe6ecee));g.strokePath(p,PathStrokeType(3.7f,PathStrokeType::curved,PathStrokeType::rounded));
 }
 void text(Graphics& g,String str,float size,Colour c,Rectangle<int> r,Justification j=Justification::centred){
  g.setFont(Font(FontOptions(size,Font::bold)));g.setColour(c);g.drawFittedText(str,r,j,1,.78f);
 }
 void star(Graphics& g,float x,float y,bool fav){
  Path p;for(int k=0;k<10;k++){float a=float(-ja::pi/2+k*ja::pi/5),r=k%2?8.f:17.f;
   float xx=x+std::cos(a)*r,yy=y+std::sin(a)*r;if(k==0)p.startNewSubPath(xx,yy);else p.lineTo(xx,yy);}
  p.closeSubPath();g.setColour(fav?Colour(0xffffc352):Colour(0xff7e8b93));
  if(fav)g.fillPath(p);else g.strokePath(p,PathStrokeType(2.3f));
 }
 void paintSelector(Graphics& g){
  auto e=book->find(matched);
  String cat=e.id.isEmpty()?"EDIT":e.category=="ALL"?"INIT":e.category;
  String name=e.id.isEmpty()?"Custom":e.name;
  g.setColour(Colour(0xff080d13));g.fillRoundedRectangle(59,78,606,102,8);
  g.setColour(Colour(0x9c59839b));g.drawRoundedRectangle(60,79,604,100,7,1.7f);
  g.setGradientFill(ColourGradient(Colour(0xff172027),0,78,Colour(0xff080d12),0,177,false));
  g.fillRoundedRectangle(62,81,600,96,6);
  arrow(g,94,129,false);arrow(g,629,129,true);
  g.setColour(Colour(0xff092c3c));g.fillRoundedRectangle(131,99,109,60,5);
  text(g,cat,29,Colour(0xff8be7f1),{133,99,105,60});
  g.setColour(Colour(0xff53616a));g.drawVerticalLine(259,102,156);
  text(g,name,37,Colour(0xfff5f3ed),{270,88,305,82});
  Path p;p.addTriangle(576,124,592,124,584,134);g.setColour(Colour(0xffe5e9e9));g.fillPath(p);
 }
 void paintBrowser(Graphics& g){
  g.setColour(Colour(0xff10191f));g.fillRoundedRectangle(menuX,menuY,menuW,menuH,12);
  g.setColour(Colour(0xff394b56));g.drawRoundedRectangle(menuX+.8f,menuY+.8f,menuW-1.6f,menuH-1.6f,12,2.f);
  for(int i=0;i<8;i++){
   int x=menuX+15+(i%4)*150,y=213+(i/4)*56;
   g.setColour(filters()[i]==filter?Colour(0xff164f60):Colour(0xff1d2a32));g.fillRoundedRectangle(float(x),float(y),140,46,4);
   text(g,filters()[i],26,filters()[i]==filter?Colour(0xff8be7f1):Colour(0xffd4dce1),{x,y,140,46});
  }
  const auto list=book->filtered(filter);int end=jmin(int(list.size()),scroll+visibleRows);
  if(list.empty())text(g,"No presets",30,Colour(0xffa4b4bd),{menuX, rowY,menuW,160});
  for(int n=scroll;n<end;n++){
   auto& e=list[size_t(n)];int y=rowY+(n-scroll)*rowH;
   if(e.id==matched){g.setColour(Colour(0xff16434f));g.fillRect(menuX+9,y,menuW-18,rowH-1);}
   g.setColour(Colour(0xff293940));g.drawHorizontalLine(y+rowH-1,float(menuX+15),float(menuX+menuW-15));
   if(e.id==matched)text(g,String::charToString(0x2713),32,Colour(0xff68e1e8),{menuX+15,y,40,rowH});
   text(g,e.name,31,Colour(0xffe9edf0),{menuX+62,y,menuW-156,rowH},Justification::centredLeft);
   star(g,float(menuX+menuW-42),float(y+rowH/2),book->favourite(e.id));
  }
  text(g,"-",30,Colour(0xffc7d2d8),{menuX+10,807,140,55});
  text(g,String(int(list.size()))+" presets",27,Colour(0xff97b2bd),{menuX+160,807,menuW-320,55});
  text(g,"+",30,Colour(0xffc7d2d8),{menuX+menuW-150,807,140,55});
  if(input.isVisible()){
   g.setColour(Colour(0xff186070));g.fillRoundedRectangle(float(menuX+menuW-150),878,135,52,6);
   text(g,"Save",26,Colours::white,{menuX+menuW-150,878,135,52});
  }else{
   for(int i=0;i<3;i++){
    String label=i==0?"Save as":i==1?"Rename":"Delete";
    g.setColour(Colour(0xff22353e));g.fillRoundedRectangle(float(menuX+15+i*201),878,192,52,4);
    text(g,label,26,(i==0||book->find(selected).user)?Colours::white:Colour(0xff74818a),{menuX+15+i*201,878,192,52});
   }
  }
  text(g,notice.isEmpty()?"Select a preset or mark a favourite":notice,25,Colour(0xff9eafb6),{menuX+15,946,menuW-30,58});
 }
public:
 explicit Face(EQ& processor):AudioProcessorEditor(processor),eq(processor){
  for(int i=0;i<ja::Count;i++)params[i]=eq.state.getParameter(ja::specs[i].id);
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
  for(auto r:{Rectangle<int>(59,475,180,122),Rectangle<int>(422,795,163,104),Rectangle<int>(146,1048,150,92),
   Rectangle<int>(426,1275,151,101),Rectangle<int>(155,1505,130,92),Rectangle<int>(427,1712,158,126)})
   patch(panel,r);
  for(auto centre:{Point<int>(44,39),Point<int>(680,39),Point<int>(51,2124),Point<int>(673,2124)})
   patch(panel,{centre.x-33,centre.y-33,66,66});
  Graphics art(panel);
  art.setFont(Font(FontOptions(65.f,Font::bold)).withHorizontalScale(.87f));
  art.setColour(Colour(0x74062037));art.drawText("JA M4-EQ",117,2091,490,73,Justification::centred);
  art.setColour(Colour(0xfff6f5ed));art.drawText("JA M4-EQ",117,2088,490,73,Justification::centred);
  // Fixed optical layers over the caps. Keep the molded texture and grip.
  for(auto k:knobs){
   float x=float(k.x),y=float(k.y),r=float(k.y-k.top)-2;
   ColourGradient shading(Colour(0x10ffffff),x-r*.54f,y-r*.78f,
                         Colour(0x1307070a),x+r*.5f,y+r*.68f,false);
   shading.addColour(.41,Colour(0x05ffffff));
   shading.addColour(.58,Colour(0x03080809));
   art.setGradientFill(shading);art.fillEllipse(x-r,y-r,2*r,2*r);
   ColourGradient edge(Colour(0x00000000),x,y,Colour(0x25000000),x+r,y,true);
   edge.addColour(.84,Colour(0x00000000));edge.addColour(.96,Colour(0x0c000000));
   art.setGradientFill(edge);art.fillEllipse(x-r,y-r,2*r,2*r);
   Path rim;rim.addCentredArc(x,y,r-3,r-3,0,-1.38f,-.16f,true);
   art.setColour(Colour(0x33ffffff));art.strokePath(rim,PathStrokeType(2.f));
  }
  // Shallow, machined corners. Keep the original face, lettering and lens.
  for(float y:{1919.f,2020.f}){
   art.setColour(Colour(0xff070c11));art.drawRoundedRectangle(400.f,y-39.f,226.f,78.f,9.f,3.f);
   art.setColour(Colour(0x955e6871));art.drawRoundedRectangle(404.f,y-36.f,218.f,71.f,7.f,1.5f);
  }
  bluePanel=panel;blackPanel=darkVariant(panel);loadPreferences();panel=black?blackPanel:bluePanel;
  addChildComponent(input);input.setColour(TextEditor::backgroundColourId,Colour(0xff0c151a));
  input.setColour(TextEditor::textColourId,Colours::white);input.setColour(TextEditor::outlineColourId,Colour(0xff56727d));input.setInputRestrictions(48);
  input.setTextToShowWhenEmpty("Preset name",Colour(0xff8fa1ac));
  input.onReturnKey=[this]{commitEdit();};input.onEscapeKey=[this]{input.setVisible(false);editId.clear();repaint();};
  setWantsKeyboardFocus(true);updateMatch();seenRev=book->version();
  setResizable(true,true);fitView(faceW);compareA=compareB=actual();ready=true;startTimerHz(40);
 }
 ~Face()override{stopTimer();stopDrag();if(saveCountdown>0)savePreferences();}
 void mouseMove(const MouseEvent& e)override{
  if(turnFrame)return;
  if(browser){hover=-1;setMouseCursor(MouseCursor::PointingHandCursor);return;}
  float x=e.position.x*currentViewWidth()/getWidth(),y=e.position.y*faceH/getHeight();
  int i=view==1?boardHit(x,y):view==0?hit(e):-1;
  if(i!=hover){hover=i;setMouseCursor(i<0?MouseCursor::NormalCursor:ja::isBool(i)?MouseCursor::PointingHandCursor:MouseCursor::UpDownResizeCursor);repaint();}
 }
 void mouseExit(const MouseEvent&)override{hover=-1;repaint();}
 void mouseDown(const MouseEvent& e)override{
  if(turnFrame)return;stopDrag();rotateGesture=false;
  if(e.mods.isPopupMenu()){preferenceMenu();return;}
  float x=e.position.x*currentViewWidth()/getWidth(),y=e.position.y*faceH/getHeight();
  if(view==1){
   if(y>100&&y<219){if(x<305)turnTo(0);else if(x<615){sidePage=0;hover=-1;repaint();}else if(x<930){sidePage=1;hover=-1;repaint();}else turnTo(2);return;}
   if(y>1940&&y<2050){if(x<222)compare(false);else if(x<425)compare(true);else if(x<675)history(false);else if(x<900)history(true);else preferenceMenu();return;}
   int i=boardHit(x,y);if(i<0){rotateGesture=true;return;}recordUndo();
   if(ja::isBool(i)){change(i,1-params[i]->getValue());return;}
   if(e.getNumberOfClicks()>1){change(i,params[i]->getDefaultValue());return;}
   drag=i;start=params[i]->getValue();params[i]->beginChangeGesture();repaint();return;
  }
  if(view!=0){if(y>1950){if(x<currentViewWidth()*.5)turnTo(view==2?1:2);else turnTo(view==2?3:0);}else rotateGesture=true;return;}
  if(browserClick(x,y))return;
  if(x>=59&&x<=665&&y>=78&&y<=180){if(x<129)nextPreset(-1);else if(x>595)nextPreset(1);else toggleBrowser();return;}
  if(x<360&&x>40&&y>=1925&&y<2000){turnTo(1);return;}
  if(x<360&&x>40&&y>=2000&&y<2077){preferenceMenu();return;}
  int i=hit(e);if(i<0){rotateGesture=true;return;}recordUndo();
  if(ja::isBool(i)){change(i,1-params[i]->getValue());return;}
  if(e.getNumberOfClicks()>1){if(i==ja::AirFreq)writeAir(3,true);else change(i,params[i]->getDefaultValue());return;}
  drag=i;start=params[i]->getValue();params[i]->beginChangeGesture();
  if(i==ja::AirFreq){airStart=visualAir();params[ja::Air15]->beginChangeGesture();}repaint();
 }
 void mouseDrag(const MouseEvent& e)override{
  if(drag<0){if(rotateGesture&&std::abs(e.getDistanceFromDragStartX())>55){rotateGesture=false;turnTo(view+(e.getDistanceFromDragStartX()>0?-1:1));}return;}
  float delta=e.getDistanceFromDragStartY()/(e.mods.isShiftDown()?1200.f:180.f);
  if(drag==ja::AirFreq&&view==0)writeAir(jlimit(0,6,roundToInt(airStart-delta*6)),false);
  else params[drag]->setValueNotifyingHost(jlimit(0.f,1.f,start-delta));repaint();
 }
 void mouseUp(const MouseEvent&)override{rotateGesture=false;stopDrag();repaint();}
 void mouseWheelMove(const MouseEvent& e,const MouseWheelDetails& w)override{
  if(turnFrame)return;
  if(browser){if(w.deltaY!=0)scroll=jlimit(0,maxScroll(),scroll+(w.deltaY<0?1:-1));repaint();return;}
  float x=e.position.x*currentViewWidth()/getWidth(),y=e.position.y*faceH/getHeight();
  int i=view==1?boardHit(x,y):view==0?hit(e):-1;
  if(i<0||ja::isBool(i)||drag>=0||w.deltaY==0)return;
  recordUndo();
  if(i==ja::AirFreq&&view==0){writeAir(visualAir()+(w.deltaY>0?1:-1),true);return;}
  auto sp=ja::specs[i];float step=sp.step/(sp.hi-sp.lo);change(i,params[i]->getValue()+(w.deltaY>0?1.f:-1.f)*step);
 }
 bool keyPressed(const KeyPress& k)override{
  if(k==KeyPress::escapeKey&&browser){closeBrowser();return true;}
  if(k==KeyPress::escapeKey&&view!=0){turnTo(0);return true;}
  if(browser&&(k==KeyPress::upKey||k==KeyPress::downKey)){scroll=jlimit(0,maxScroll(),scroll+(k==KeyPress::downKey?1:-1));repaint();return true;}
  return false;
 }
 void paintFront(Graphics& g){
  g.setImageResamplingQuality(Graphics::highResamplingQuality);
  g.drawImageAt(panel,0,0);
  for(auto k:knobs){
   float rotation=k.id==ja::AirFreq?float(std::array<float,7>{-137,-79,-35,0,24,46,99}[visualAir()]*ja::pi/180):angle(k.id,params[k.id]->getValue());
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
  frontScrew(g,44,39,.19f);frontScrew(g,680,39,.92f);frontScrew(g,51,2124,1.24f);frontScrew(g,673,2124,.47f);
  g.setColour(Colour(0xff9bafb1));g.fillEllipse(79,489,26,26);g.fillEllipse(79,558,26,26);
  lamp(g,92,502,clip>0?1.f:0.f,true,11.f);lamp(g,92,571,shownSignal,false,11.f);
  text(g,"PEAK",25,Colour(0xfff1f4ec),{121,480,120,45},Justification::centredLeft);
  text(g,"SIGNAL",25,Colour(0xfff1f4ec),{121,549,143,45},Justification::centredLeft);
  // New printed 15 kHz detent; host legacy Air frequencies keep their original normalized map.
  text(g,"15",19,Colour(0xffecf2ed),{264,201,40,30});
  const bool extended=params[ja::BandMode]->getValue()>.5f;
  auto bc=Colour(0xffe8f0ed);
  text(g,extended?"3.2 kHz":"2.5 kHz",34,bc,{426,798,160,45});bandSymbol(g,506,870,true);
  text(g,extended?"800 Hz":"650 Hz",34,bc,{146,1049,150,45});bandSymbol(g,221,1120,false);
  text(g,extended?"220 Hz":"160 Hz",34,bc,{426,1278,151,45});bandSymbol(g,502,1349,false);
  text(g,extended?"60 Hz":"40 Hz",34,bc,{155,1506,130,45});bandSymbol(g,220,1579,false);
  text(g,"SUB",32,bc,{426,1714,158,40},Justification::centredLeft);
  text(g,extended?"15 Hz":"10 Hz",27,bc,{426,1752,158,35},Justification::centredLeft);bandSymbol(g,506,1810,false);
  microButton(g,"CIRCUIT LAB >",{48,1928,298,67});
  microButton(g,(black?String("BLACK"):String("BLUE"))+"  "+String(roundToInt(preferredHeight*100.f/1080.f))+"%",{48,2004,298,62});

  lamp(g,442,1919,params[8]->getValue()>.5f);lamp(g,442,2020,params[9]->getValue()>.5f);
  paintSelector(g);
  int i=drag>=0?drag:hover;
  if(!browser&&i>=0&&i<8){
   float v=params[i]->convertFrom0to1(params[i]->getValue());
   String value=i==5?airDisplay[visualAir()]:String(v,1)+(i==7?" dB":"");
   if(i!=5 && v>0.049f && i!=6)value="+"+value;
   if(i!=5 && std::abs(v)<.049f)value=i==7?"0.0 dB":"0.0";
   int cx=362,cy=2078;
   for(auto k:knobs)if(k.id==i){cx=k.x;cy=k.y+(i==6||i==0?181:165);}
   if(i==5){cx=263;cy=497;}
   if(i==7){cx=218;cy=2051;value="OUT  "+value;}
   Rectangle<int> bounds(cx-116,cy-21,232,42);
   // Feather the backing only inside the active readout. No offscreen blur pass.
   const auto font=Font(FontOptions(35.f,Font::bold));
   const float w=jlimit(76.f,256.f,GlyphArrangement::getStringWidth(font,value)+24.f);
   g.setColour(Colour(0xff001122).withAlpha(.095f));
   for(int layer=0;layer<10;++layer){
    const float spread=float(layer)-4.5f;
    g.fillRoundedRectangle(float(cx)-w*.5f-spread,float(cy)-18.f-spread*.85f,
                           w+2.f*spread,38.f+spread*1.7f,7.f+spread*.55f);
   }
   text(g,value,35,Colour(0xd0001121),bounds.translated(1,3));
   text(g,value,35,Colour(0xfffff7d6),bounds);
  }
  if(browser)paintBrowser(g);
 }
 void paint(Graphics& g)override{
  g.fillAll(Colour(0xff11191c));g.setImageResamplingQuality(Graphics::highResamplingQuality);
  if(!turnFrame){
   Graphics::ScopedSaveState hold(g);g.addTransform(AffineTransform::scale(getWidth()/float(currentViewWidth()),getHeight()/float(faceH)));
   if(view==0)paintFront(g);else if(view==1)paintBoard(g);else paintRear(g,view==3);return;
  }
  float radians=rotation*float(ja::pi/180),c=std::cos(radians),ss=std::sin(radians);
  float fw=std::abs(c)*faceW,bw=std::abs(ss)*boardW,total=jmax(1.f,fw+bw);
  float scale=jmin(getWidth()/total,getHeight()/float(faceH));float top=(getHeight()-faceH*scale)*.5f,left=(getWidth()-total*scale)*.5f;
  auto draw=[&](int surface,float projected,float x){
   if(projected<.2f)return;int logical=(surface%2)?boardW:faceW;
   Graphics::ScopedSaveState hold(g);g.addTransform(AffineTransform::scale(projected*scale/logical,scale).translated(x,top));
   if(surface==0)paintFront(g);else if(surface==1)paintBoard(g);else paintRear(g,surface==3);
   g.setColour(Colour(0xff000000).withAlpha(.25f*(1.f-projected/logical)));g.fillRect(0,0,logical,faceH);
  };
  int f=c>=0?0:2,b=ss>=0?1:3;
  if(c*ss>=0){draw(f,fw,left);draw(b,bw,left+fw*scale);}else{draw(b,bw,left);draw(f,fw,left+bw*scale);}
 }

};
AudioProcessorEditor* EQ::createEditor(){return new Face(*this);}
AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new EQ();}
