#pragma once
#include <algorithm>
#include <bit>
#include <cstdint>
#include <cmath>
#include "database.h"
using U=uint32_t;
using P=uintptr_t;
#include "rules.h"
constexpr int first[]={1,8,13,18,21},slot[]={0,3,5,7,8};
constexpr int group(int id){return id>20?(id>=49)+(id>=69)+(id>=89):(id>=8)+(id>=13)+(id>=18);}
// The co-save structs are a shipped MSVC x64 wire layout. Never insert
// runtime fields into them. Freeze old versions before changing array sizes.
struct Legacy {U slots[8];float cd[21];U depleted;};
static_assert(sizeof(Legacy)==120);
template<int N>struct Record {
 U slots[8]{};
 float cd[N]{};
 U depleted{};
 U presets[5][8]{},valid[5]{};
 wchar_t names[5][17]{};
 unsigned char fav[N]{};
};
using V3=Record<121>;using V2=Record<101>;
static_assert(sizeof(V2)==892);
#include "growth.h"
static_assert(sizeof(V3)==992 && sizeof(Save)==1272);
static_assert(std::size(card)==121&&std::size(rules)==121&&std::size(prices)==20);
struct Deck:Save {
 float active[121]{};
 U timers{};unsigned char ticking[121]{};
 struct List {int n{},ids[8]{};};
 List listeners[17]{};
 bool expanded{};
 // Rebuild at load or equipment change. Per-event dispatch only visits equipped IDs.
 void index(){
  expanded=false;for(auto& l:listeners)l.n=0;
  for(U i:slots)if(i>20){expanded=true;if(i>100)continue;auto& l=listeners[int(rules[i].event)];l.ids[l.n++]=i;}
 }
 float bonus(Pay b)const{
  float v=0;if(expanded)for(U i:slots)if(i>20&&active[i]>0&&rules[i].pay==b)v+=card[i].value;
  return std::min(200.f,v);
 }
 float cost(Pay b)const{
  int i=slots[7];if(i<89)return 0;
  constexpr Pay penalties[]={Pay::guard,Pay::speed,Pay::guard,Pay::speed,Pay::reload,Pay::rate,Pay::guard,Pay::power,Pay::guard,Pay::reload,Pay::speed,Pay::power,Pay::reload,Pay::none,Pay::power,Pay::speed,Pay::guard,Pay::none,Pay::none,Pay::guard,Pay::rate,Pay::speed,Pay::power,Pay::reload,Pay::none,Pay::power,Pay::guard,Pay::none,Pay::reload,Pay::rate,Pay::none,Pay::guard};
  return penalties[i-89]==b?std::min(80.f,card[i].extra):0;
 }
 bool preset(int k,bool store,bool blocked){
  if(blocked||k<0||k>=5)return false;
  if(store){std::copy_n(slots,8,presets[k]);valid[k]=1;return true;}
  if(!valid[k])return false;
  for(int j=0;j<8;j++){
   U i=presets[k][j];if(i&&(i>120||!growth.unlocked(i)||!card[i].enabled||j>=slot[group(i)]+options.capacity(group(i))||j<slot[group(i)]||j>=slot[group(i)+1]||std::find(presets[k],presets[k]+j,i)!=presets[k]+j))return false;
  }
  for(U i:slots)if(std::find(presets[k],presets[k]+8,i)==presets[k]+8)active[i]=0;
  std::copy_n(presets[k],8,slots);index();return true;
 }
 bool on(int i)const{return i>=1&&i<=120&&std::find(slots+slot[group(i)],slots+slot[group(i)+1],U(i))!=slots+slot[group(i)+1];}
 bool toggle(int i,bool locked=false){
  if(locked||i<1||i>120||!card[i].enabled)return false;
  int k=group(i),free=-1;
  for(int j=slot[k];j<slot[k+1];j++){
   if(slots[j]==U(i)){slots[j]=0;active[i]=0;index();return true;}
   if(j<slot[k]+options.capacity(k)&&!slots[j]&&free<0)free=j;
  }
  if(free<0||!growth.unlocked(i))return false;
  slots[free]=i;index();return true;
 }
 void restore(const Save&s){
  *this={};static_cast<Save&>(*this)=s;growth.sanitize();for(auto& name:names)name[16]=0;
  std::fill_n(slots,8,0);std::fill_n(cd,121,0.f);depleted=!!s.depleted;
  for(int j=0;j<8;j++){
   U i=s.slots[j];if(i&&i<=120&&growth.unlocked(i)&&card[i].enabled&&j>=slot[group(i)]&&j<slot[group(i)]+options.capacity(group(i))&&!on(i))slots[j]=i;
  }
  for(int i=1;i<=120;i++)if(std::isfinite(s.cd[i])){cd[i]=std::clamp(s.cd[i],0.f,86400.f);if(cd[i])ticking[timers++]=(unsigned char)i;}
  index();
 }
 void advance(float dt){
  for(U j=timers;j;){int i=ticking[--j];cd[i]=std::max(0.f,cd[i]-dt);if(!cd[i])ticking[j]=ticking[--timers];}
  for(U i:slots)if(active[i]>0)active[i]=std::max(0.f,active[i]-dt);
 }
 bool trigger(int i){
  if(!on(i)||!card[i].enabled||cd[i]>0)return false;
  active[i]=card[i].duration;cd[i]=card[i].cooldown;if(cd[i])ticking[timers++]=(unsigned char)i;return true;
 }
 float damage(float hp,float delta,bool& saved){
  saved=false;
  if(delta>=0||hp<=0)return delta;
  if(active[10]>0)return 0;
  if(expanded)delta*=(1+cost(Pay::guard)*.01f)*(1-std::min(80.f,bonus(Pay::guard))*.01f);
  if(on(20))delta*=1+incoming*.01f;
  if(hp+delta<=0&&trigger(10)){saved=true;return std::min(0.f,card[10].value-hp);}
  return delta;
 }
 float sprintCost(float ratio,bool combat)const{
  return on(11)&&ratio*100<card[11].value?0.f:on(16)&&!combat?std::max(0.f,1-card[16].value*.01f):1.f;
 }
 float healing(float hp,float maxhp,float rads)const{
  float pct=(on(9)?card[9].value:0)+(on(19)?card[19].value:0);
  return std::max(0.f,std::min(maxhp*pct*.01f,maxhp*(1-std::clamp(rads*.001f,0.f,1.f))-hp));
 }
 float slow(bool traveler)const{
  float pct=traveler?card[18].value:0;
  for(int i:{1,12})if(active[i]>0)pct=std::max(pct,card[i].value);
  pct=std::max(pct,bonus(Pay::slow));return 1-std::clamp(pct,0.f,95.f)*.01f;
 }
 static inline float incoming=25;
};
struct TimeScale {
 float before{},owned{};
 bool yielded{};
 template<class Write>void update(float factor,float cur,float goal,Write write){
  if(owned&&(owned!=cur||owned!=goal)){owned=0;yielded=true;}
  if(factor>=1){
   if(owned)write(before);
   owned=0;yielded=false;return;
  }
  if(yielded)return;
  if(!owned){
   if(cur!=goal||!(cur>=.1f&&cur<=3)){yielded=true;return;}
   before=cur;
  }
  float next=before*factor;
  if(next!=owned){write(next);owned=next;}
 }
};
