#pragma once
#include "Presets.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <cstdlib>
#include <vector>
namespace ja {
using namespace juce;
struct PresetEntry {
 String id,category,name;
 Values values{};
 bool user=false;
};
class PresetBook {
 File file;
 std::vector<PresetEntry> users;
 StringArray fav;
 unsigned revision=0;
 bool persist(){
  XmlElement xml("JA_M4_PRESETS");xml.setAttribute("version",1);
  for(auto& id:fav)xml.createNewChildElement("Favourite")->setAttribute("id",id);
  for(auto& u:users){
   auto* e=xml.createNewChildElement("Preset");
   e->setAttribute("id",u.id);e->setAttribute("name",u.name);
   for(int i=0;i<10;i++)e->setAttribute("p"+String(i),double(u.values[i]));
  }
  if(!file.getParentDirectory().createDirectory().wasOk())return false;
  TemporaryFile temp(file);
  if(!temp.getFile().replaceWithText(xml.toString()))return false;
  return temp.overwriteTargetFileWithTemporary();
 }
 static bool valid(Values v){
  for(int i=0;i<10;i++){
   float lo=i==7?-12.f:i<5?-5.f:0.f, hi=i<6?5.f:i==6?10.f:i==7?12.f:1.f;
   if(!std::isfinite(v[i])||v[i]<lo||v[i]>hi)return false;
   if(i==5||i>=8)if(std::abs(v[i]-std::round(v[i]))>.001f)return false;
  }
  return true;
 }
public:
 static File location(){
  if(auto* overridePath=std::getenv("JA_M4EQ_TEST_PRESETS_PATH"))return File(String::fromUTF8(overridePath));
  return File::getSpecialLocation(File::userApplicationDataDirectory).getChildFile("JA Beats").getChildFile("JA M4-EQ").getChildFile("Presets.xml");
 }
 explicit PresetBook(File path):file(std::move(path)){
  if(!file.existsAsFile()||file.getSize()>4*1024*1024)return;
  if(auto xml=XmlDocument::parse(file);xml&&xml->hasTagName("JA_M4_PRESETS")){
   for(auto* e:xml->getChildIterator()){
    if(e->hasTagName("Favourite")){
     auto id=e->getStringAttribute("id");
     if(id.isNotEmpty()&&id.length()<100&&fav.size()<1000)fav.addIfNotAlreadyThere(id);
    }else if(e->hasTagName("Preset")&&users.size()<500){
     PresetEntry p{e->getStringAttribute("id"),"USER",e->getStringAttribute("name").trim(),{},true};
     if(!p.id.startsWith("u_")||p.id.length()>100||p.name.isEmpty()||p.name.length()>48)continue;
     for(int i=0;i<10;i++)p.values[i]=float(e->getDoubleAttribute("p"+String(i),NAN));
     if(valid(p.values)&&!find(p.id).id.isNotEmpty())users.push_back(p);
    }
   }
  }
 }
 static PresetEntry factoryEntry(int i){auto& p=factory[i];return {p.id,p.category,p.name,p.values,false};}
 std::vector<PresetEntry> all()const{
  std::vector<PresetEntry> result;result.reserve(factoryCount+users.size());
  for(int i=0;i<factoryCount;i++)result.push_back(factoryEntry(i));
  result.insert(result.end(),users.begin(),users.end());return result;
 }
 PresetEntry find(const String& id)const{
  for(int i=0;i<factoryCount;i++)if(id==factory[i].id)return factoryEntry(i);
  for(auto& u:users)if(u.id==id)return u;
  return {};
 }
 bool favourite(const String& id)const{return fav.contains(id);}
 unsigned version()const{return revision;}
 bool toggle(const String& id){
  if(find(id).id.isEmpty())return false;
  auto before=fav;if(fav.contains(id))fav.removeString(id);else fav.add(id);
  if(!persist()){fav=before;return false;}++revision;return true;
 }
 bool add(String name,Values v,String& id){
  name=name.trim();if(name.isEmpty()||name.length()>48||!valid(v)||users.size()>=500)return false;
  for(auto& u:users)if(u.name.equalsIgnoreCase(name))return false;
  id="u_"+Uuid().toString();users.push_back({id,"USER",name,v,true});
  if(!persist()){users.pop_back();id.clear();return false;}++revision;return true;
 }
 bool remove(const String& id){
  auto p=find(id);if(!p.user)return false;
  auto before=users;auto oldFav=fav;
  users.erase(std::remove_if(users.begin(),users.end(),[&](auto& u){return u.id==id;}),users.end());fav.removeString(id);
  if(!persist()){users=std::move(before);fav=oldFav;return false;}++revision;return true;
 }
 bool rename(const String& id,String name){
  name=name.trim();if(name.isEmpty()||name.length()>48)return false;
  for(auto& u:users)if(u.id!=id&&u.name.equalsIgnoreCase(name))return false;
  for(auto& u:users)if(u.id==id){
   auto before=u.name;u.name=name;
   if(!persist()){u.name=before;return false;}++revision;return true;
  }
  return false;
 }
 String matching(Values v,const String& preferred={})const{
  auto equal=[&](const PresetEntry& p){
   if(p.id.isEmpty())return false;
   for(int i=0;i<10;i++)if(std::abs(v[i]-p.values[i])>.011f)return false;return true;};
  if(equal(find(preferred)))return preferred;
  for(auto& e:all())if(equal(e))return e.id;
  return {};
 }
 std::vector<PresetEntry> filtered(const String& category)const{
  auto result=all();
  result.erase(std::remove_if(result.begin(),result.end(),[&](auto& e){
   return category=="FAV"?!favourite(e.id):category!="ALL"&&e.category!=category;
  }),result.end());return result;
 }
};
}
