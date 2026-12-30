#include <juce_audio_processors/juce_audio_processors.h>
#include <BinaryData.h>
#include "Engine.h"
#include "PresetStore.h"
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
  float prev=meter.load(std::memory_order_relaxed);
  while(peak>prev && !meter.compare_exchange_weak(prev,peak,std::memory_order_relaxed)){}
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
 static constexpr int menuX=48,menuY=173,menuW=628,menuH=850,rowY=334,rowH=66,visibleRows=7;
 static const StringArray& filters(){
  static const StringArray list{"ALL","VOX","INST","DRM","BASS","BUS","FAV","USER"};return list;
 }
 ja::Values actual()const{
  ja::Values a{};for(int i=0;i<10;i++)a[i]=params[i]->convertFrom0to1(params[i]->getValue());return a;
 }
 void updateMatch(){matched=book->matching(actual(),selected);if(matched.isNotEmpty())selected=matched;}
 void closeBrowser(){browser=false;input.setVisible(false);editId.clear();notice.clear();confirmDelete=false;repaint();}
 void toggleBrowser(){if(browser){closeBrowser();return;}browser=true;scroll=0;notice.clear();confirmDelete=false;input.setVisible(false);updateMatch();grabKeyboardFocus();repaint();}
 void loadPreset(const ja::PresetEntry& e){
  if(e.id.isEmpty())return;
  for(int i=0;i<10;i++)change(i,params[i]->convertTo0to1(e.values[i]));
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
  if(y>=70&&y<=163&&x>=77&&x<=647){closeBrowser();return true;}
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
  input.setBounds(roundToInt(getWidth()*66.f/724),roundToInt(getHeight()*880.f/2172),
                  roundToInt(getWidth()*435.f/724),roundToInt(getHeight()*48.f/2172));
  input.setFont(Font(FontOptions(jmax(10.f,getWidth()*27.f/724))));
 }

 float start=0;
 void timerCallback()override{
  const auto pk=eq.meter.exchange(0.f);
  const bool oldClip=clip>0;
  clip=pk>=1.f?20:jmax(0,clip-1);
  float target=pk<.01f?0.f:jlimit(.22f,1.f,(20.f*std::log10(pk)+40.f)/40.f);
  signal=target>signal?target:jmax(target,signal*.78f);
  if(signal<.025f)signal=0.f;
  bool changed=oldClip!=(clip>0)||std::abs(shownSignal-signal)>.027f||(signal==0&&shownSignal!=0);
  if(changed)shownSignal=signal;
  bool paramsChanged=false;
  for(int i=0;i<10;i++)if(last[i]!=params[i]->getValue()){
   last[i]=params[i]->getValue();paramsChanged=true;
  }
  if(paramsChanged||seenRev!=book->version()){
   seenRev=book->version();updateMatch();scroll=jmin(scroll,maxScroll());changed=true;
  }
  if(changed)repaint();
 }
 void stopDrag(){if(drag>=0)params[drag]->endChangeGesture();drag=-1;}
 int hit(const MouseEvent& e)const{
  float x=e.position.x*724/getWidth(),y=e.position.y*2172/getHeight();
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
 void lamp(Graphics& g,float x,float y,float level,bool red=false){
  level=jlimit(0.f,1.f,level);
  auto c=red?Colour(0xffff1910):Colour(0xff30ee35);
  if(level>0.f){
   ColourGradient halo(c.withAlpha(.50f*level),x,y,c.withAlpha(0.f),x+52,y,true);
   halo.addColour(.30,c.withAlpha(.24f*level));halo.addColour(.66,c.withAlpha(.075f*level));
   g.setGradientFill(halo);g.fillEllipse(x-52,y-52,104,104);
  }
  // Leave the photographic mounting ring; replace just the convex glass lens.
  float r=15.f;
  Colour base=red?Colour(0xff390808):Colour(0xff073314);
  Colour bright=base.interpolatedWith(c,level);
  ColourGradient lens(bright,x-4,y-5,base.darker(.68f),x+r,y+7,true);
  lens.addColour(.44,bright.darker(.12f));lens.addColour(.86,base.interpolatedWith(c.darker(.55f),level));
  g.setGradientFill(lens);g.fillEllipse(x-r,y-r,2*r,2*r);
  if(level>0){
   ColourGradient core(Colour(0xfffffff4).withAlpha(.97f*level),x-3,y-4,c.withAlpha(0.f),x+10,y+5,true);
   core.addColour(.35,c.brighter(.7f).withAlpha(level));g.setGradientFill(core);g.fillEllipse(x-13,y-13,26,26);
  }
  g.setColour(Colours::white.withAlpha(.52f+.40f*level));g.fillEllipse(x-8,y-10,8,6);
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
  g.setColour(Colour(0xff080d13));g.fillRoundedRectangle(77,74,570,86,11);
  g.setColour(Colour(0x9c59839b));g.drawRoundedRectangle(78,75,568,84,10,1.7f);
  g.setGradientFill(ColourGradient(Colour(0xff172027),0,78,Colour(0xff080d12),0,156,false));
  g.fillRoundedRectangle(80,77,564,80,9);
  arrow(g,112,117,false);arrow(g,611,117,true);
  g.setColour(Colour(0xff092c3c));g.fillRoundedRectangle(149,91,109,52,8);
  text(g,cat,27,Colour(0xff8be7f1),{151,91,105,52});
  g.setColour(Colour(0xff53616a));g.drawVerticalLine(277,94,140);
  text(g,name,35,Colour(0xfff5f3ed),{290,80,270,74});
  Path p;p.addTriangle(563,112,579,112,571,122);g.setColour(Colour(0xffe5e9e9));g.fillPath(p);
 }
 void paintBrowser(Graphics& g){
  g.setColour(Colour(0xff10191f));g.fillRoundedRectangle(menuX,menuY,menuW,menuH,12);
  g.setColour(Colour(0xff394b56));g.drawRoundedRectangle(menuX+.8f,menuY+.8f,menuW-1.6f,menuH-1.6f,12,2.f);
  for(int i=0;i<8;i++){
   int x=menuX+15+(i%4)*150,y=213+(i/4)*56;
   g.setColour(filters()[i]==filter?Colour(0xff164f60):Colour(0xff1d2a32));g.fillRoundedRectangle(float(x),float(y),140,46,7);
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
    g.setColour(Colour(0xff22353e));g.fillRoundedRectangle(float(menuX+15+i*201),878,192,52,6);
    text(g,label,26,(i==0||book->find(selected).user)?Colours::white:Colour(0xff74818a),{menuX+15+i*201,878,192,52});
   }
  }
  text(g,notice.isEmpty()?"Select a preset or mark a favourite":notice,25,Colour(0xff9eafb6),{menuX+15,946,menuW-30,58});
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
  art.setFont(Font(FontOptions(65.f,Font::bold)).withHorizontalScale(.87f));
  art.setColour(Colour(0x74062037));art.drawText("JA M4-EQ",117,2091,490,73,Justification::centred);
  art.setColour(Colour(0xfff6f5ed));art.drawText("JA M4-EQ",117,2088,490,73,Justification::centred);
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
  addChildComponent(input);input.setColour(TextEditor::backgroundColourId,Colour(0xff0c151a));
  input.setColour(TextEditor::textColourId,Colours::white);input.setColour(TextEditor::outlineColourId,Colour(0xff56727d));input.setInputRestrictions(48);
  input.setTextToShowWhenEmpty("Preset name",Colour(0xff8fa1ac));
  input.onReturnKey=[this]{commitEdit();};input.onEscapeKey=[this]{input.setVisible(false);editId.clear();repaint();};
  setWantsKeyboardFocus(true);updateMatch();seenRev=book->version();
  setResizable(true,true);setResizeLimits(180,540,724,2172);
  getConstrainer()->setFixedAspectRatio(1./3.);setSize(264,792);startTimerHz(40);
 }
 ~Face()override{stopTimer();stopDrag();}
 void mouseMove(const MouseEvent& e)override{
  if(browser){hover=-1;setMouseCursor(MouseCursor::PointingHandCursor);return;}
  float x=e.position.x*724/getWidth(),y=e.position.y*2172/getHeight();
  if(x>77&&x<647&&y>74&&y<160){hover=-1;setMouseCursor(MouseCursor::PointingHandCursor);repaint();return;}
  int i=hit(e);if(i!=hover){hover=i;setMouseCursor(i<0?MouseCursor::NormalCursor:i>=8?MouseCursor::PointingHandCursor:MouseCursor::UpDownResizeCursor);repaint();}
 }
 void mouseExit(const MouseEvent&)override{hover=-1;repaint();}
 void mouseDown(const MouseEvent& e)override{
  stopDrag();
  float x=e.position.x*724/getWidth(),y=e.position.y*2172/getHeight();
  if(browserClick(x,y))return;
  if(x>=77&&x<=647&&y>=74&&y<=160){
   if(x<143)nextPreset(-1);else if(x>581)nextPreset(1);else toggleBrowser();
   return;
  }
  int i=hit(e);if(i<0)return;
  if(i>=8){change(i,1-params[i]->getValue());return;}
  if(e.getNumberOfClicks()>1){change(i,params[i]->getDefaultValue());return;}
  drag=i;start=params[i]->getValue();params[i]->beginChangeGesture();repaint();
 }
 void mouseDrag(const MouseEvent& e)override{
  if(drag>=0)params[drag]->setValueNotifyingHost(jlimit(0.f,1.f,start-e.getDistanceFromDragStartY()/(e.mods.isShiftDown()?1200.f:180.f)));
 }
 void mouseUp(const MouseEvent&)override{stopDrag();repaint();}
 void mouseWheelMove(const MouseEvent& e,const MouseWheelDetails& w)override{
  if(browser){if(w.deltaY!=0)scroll=jlimit(0,maxScroll(),scroll+(w.deltaY<0?1:-1));repaint();return;}
  int i=hit(e);if(i<0||i>=8||drag>=0||w.deltaY==0)return;
  change(i,params[i]->getValue()+(w.deltaY>0?1.f:-1.f)*(i==5?.2f:i==7?1.f/240:.01f));
 }
 bool keyPressed(const KeyPress& k)override{
  if(k==KeyPress::escapeKey&&browser){closeBrowser();return true;}
  if(browser&&(k==KeyPress::upKey||k==KeyPress::downKey)){scroll=jlimit(0,maxScroll(),scroll+(k==KeyPress::downKey?1:-1));repaint();return true;}
  return false;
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
  lamp(g,95,512,clip>0?1.f:0.f,true);lamp(g,95,563,shownSignal);
  lamp(g,442,1919,params[8]->getValue()>.5f);lamp(g,442,2020,params[9]->getValue()>.5f);
  paintSelector(g);
  int i=drag>=0?drag:hover;
  if(!browser&&i>=0&&i<8){
   float v=params[i]->convertFrom0to1(params[i]->getValue());
   String value=i==5?airNames[roundToInt(v)]:String(v,1)+(i==7?" dB":"");
   g.setColour(Colour(0xef071621));g.fillRoundedRectangle(88.f,1990.f,296.f,57.f,9.f);
   g.setColour(Colours::white);g.setFont(Font(FontOptions(29.f,Font::bold)));
   g.drawFittedText((i==7?String("Output"):String(names[i]))+"  "+value,88,1990,296,57,Justification::centred,1,.75f);
  }
  if(browser)paintBrowser(g);
 }
};
AudioProcessorEditor* EQ::createEditor(){return new Face(*this);}
AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new EQ();}
