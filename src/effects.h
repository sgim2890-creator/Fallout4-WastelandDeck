#pragma once
#include "engine.h"
#include <deque>
Deck deck;
atomic_bool running{},acceptEvents{true},watching{};
bool playable,menu,locked;
struct Notification{wstring line; ULONGLONG start{};} toast;
void show(int i,wstring line){
 if(cfg.notify)toast={wstring(L"[ ")+card[i].name+L" ]   "+line,GetTickCount64()};
 if(cfg.debug)logLine(("effect "+to_string(i)).c_str());
}
struct Event{U type,victim{},race{},ammo{},limb{},flags{};};
mutex queueLock;
deque<Event> events;
void push(Event e){
 lock_guard l(queueLock);if(running&&acceptEvents&&events.size()<256)events.push_back(e);
}
// Event callbacks may arrive outside the timer thread. Only compact value
// records cross the queue. Never retain an actor or equipment pointer here.
struct Listener {
 U kind;
 explicit Listener(U k):kind(k){}
 virtual ~Listener()=default;
 virtual U process(const void* raw,P){
  if(!running||!acceptEvents||!raw||(kind!=1&&!watching))return 0;
  P e=P(raw),p=player();if(!p)return 0;
  if(kind==1){
   P v=at(e);if(v==p){running=false;return 0;}
   if(watching&&at(e,8)==p&&hostile(v,p))push({1,id(v),id(at(v,0x418))});
  }else if(kind==2){
   if(!at<BYTE>(e,0x100))return 0;
   P t=at(e,0xe0),a=at(e,0xe8);
   if(t==p&&at<float>(e,0x90)>0&&hostile(a,p))push({6});
   if(a==p&&hostile(t,p))push({2,id(t),id(at(t,0x418)),id(at(e,0x80)),at<U>(e,0xd0),at<U>(e,0xc4)});
  }else if(kind==3&&at(e)==p&&at<U>(e,8)==0x23736&&at<BYTE>(e,18))push({17});
  else if(kind==4)push({4});
  return 0;
 }
} death(1),hit(2),equip(3),shot(4);
struct State {
 float hp=1,prevAP=-1,prevHP=-1,sprint=0,window=0;
 bool combat{},aim{},travel{},scope{},last{},hurt{};
 P cell{},weapon{};Gun gun{};
 double t{},lastStim=-1;
 struct Record{Event event;double stamp;};
 deque<Record> hits,kills,paid;
 double damageAt=-100,killAt=-100,entry=-100,runAt=-100,stimAt=-100,hitAt=-100,burstAt=-100,shotAt=-100;
 float pauseSlow{},slowTime{},fraction{},run{},finished{};U target{},remaining{};int burstCount{};bool previousGun{};
} state;
mt19937 rng;
int roll(int l,int h){return uniform_int_distribution<int>(l,max(l,h))(rng);}
bool chance(float n){return roll(1,100)<=n;}
void stagger(P a){
 static P name{},magnitude{};
 if(!name)call<void>(0x167dd20,&name,"staggerStart",false);
 if(!magnitude)call<void>(0x167dd20,&magnitude,"staggerMagnitude",false);
 if(name&&magnitude&&call<bool>(0x8190f0,a+0x48,&magnitude,.6f)&&virt<bool>(a+0x48,1,&name))show(5,L"돌격 명중");
}
void frighten(P p){
 P c=at(p,0xb8);if(!c)return;
 auto& a=at<Array>(c,0x70);if(!a.valid())return;
 int count=0;
 for(U i=0;i<a.size&&count<24;i++){
  P v=a.data[i];if(!v||v==p||at<BYTE>(v,26)!=65||at(v,0xb8)!=c||((at<U>(v,0x130)>>17)&15))continue;
  float d=0;for(int k:{0xd0,0xd4,0xd8}){float x=at<float>(p,k)-at<float>(v,k);d+=x*x;}
  if(d>card[7].value*card[7].value||!hostile(v,p)||at(at(v),8*0xf8)!=resolve(0xc80680))continue;
  virt<void>(v,0xf8,p,true,true,true,P(0),P(0),card[7].value,card[7].value*1.5f);count++;
 }
 if(count)show(7,L"적 도주  "+to_wstring(count));
}
#include "dispatch.h"
void reward(P p,const Event& kill,const Event& last,float hpMax){
 auto grant=[&](int i,U form,int n,const wchar_t* label){
  if(support.items&&give(p,form,n))show(i,wstring(label)+L" +"+to_wstring(n));
 };
 if(deck.expanded)dispatch(p,Signal::kill,hpMax,last,kill.race);
 bool melee=(last.flags&((1<<18)|(1<<15)))!=0;
 bool gun=last.ammo&&!melee&&!(last.flags&(1<<20));
 if(gun&&deck.on(3)&&(last.limb==1||last.limb==5))grant(3,last.ammo,int(card[3].value),L"탄약");
 if(deck.trigger(4))show(4,L"재장전 가속");
 if(support.flee&&melee&&deck.trigger(7))frighten(p);
 if(deck.on(9)||deck.on(19)){
  float h=readAV(p,0xd8),n=deck.healing(h,hpMax,readAV(p,0x1d0));
  heal(p,0xd8,n);
  if(n>0)show(deck.on(19)?19:9,L"HP +"+to_wstring(int(round(readAV(p,0xd8)-h))));
 }
 if(deck.on(13)&&human(kill.race))grant(13,15,roll(int(card[13].value),int(card[13].extra)),L"병뚜껑");
 if(deck.on(14)&&robot(kill.race)){
  U scrap[]={0x731a4,0x6907c,0x6907a};grant(14,scrap[roll(0,2)],int(card[14].value),L"재료");
 }
 if(deck.on(15)&&gun&&ordinary(last.ammo)&&chance(card[15].extra))grant(15,last.ammo,int(card[15].value),L"탄약");
}
void processEvents(P p,float maximumHP){
 auto& s=state;
 static deque<Event> q;
 {lock_guard l(queueLock);if(events.empty()&&s.kills.empty()&&s.hits.empty()&&s.paid.empty())return;q.swap(events);}
 auto expire=[&](auto& a,float limit){while(!a.empty()&&(a.size()>256||s.t-a.front().stamp>limit))a.pop_front();};
 expire(s.hits,.65f);expire(s.paid,15);
 for(auto e:q){
  if(e.type==1){
   if(none_of(s.paid.begin(),s.paid.end(),[&](auto& r){return r.event.victim==e.victim;})){
    s.kills.push_back({e,s.t});s.paid.push_back({e,s.t});
   }
  }else if(e.type==2){
   if(deck.expanded)dispatch(p,Signal::hit,maximumHP,e);
   s.hits.push_back({e,s.t});
   if(e.ammo&&!(e.flags&((1<<18)|(1<<15)|(1<<20)))&&s.window>0){
    s.window=0;
    if(support.anim&&human(e.race)&&deck.trigger(5)){
     P a=call<P>(0x311b80,e.victim);
     if(hostile(a,p)&&at(a,0xb8)==s.cell&&!((at<U>(a,0x130)>>17)&15))stagger(a);
    }
   }
  }else if(e.type==4){if(deck.expanded)dispatch(p,Signal::shot,maximumHP);if(s.last)show(2,L"마지막 탄환 강화");s.last=false;}
  else if(e.type==6){if(deck.expanded)dispatch(p,Signal::hurt,maximumHP);if(deck.trigger(6))show(6,L"이동 가속");}
  else if(e.type==17&&s.t-s.lastStim>.25){
   s.lastStim=s.t;if(deck.expanded)dispatch(p,Signal::stim,maximumHP);if(!deck.on(17)||!chance(card[17].value))continue;
   for(int off:{0x118,0x1f8,0x128,0x208}){
    float d=maximum(p,off)-readAV(p,off);if(d>0){heal(p,off,d);show(17,L"사지 회복");break;}
   }
  }
 }
 q.clear();
 while(!s.kills.empty()&&s.t-s.kills.front().stamp>=.06f){
  auto k=s.kills.front();s.kills.pop_front();Event last{};
  for(auto i=s.hits.rbegin();i!=s.hits.rend();++i)if(i->event.victim==k.event.victim){last=i->event;break;}
  reward(p,k.event,last,maximumHP);
 }
}
bool mainGame(){return running&&GetCurrentThreadId()==threadId&&playable&&values&&!menu;}
float originalRead(P o,P info){return call<float>(virtuals[1].rva,o,info);}
float shotMultiplier(Gun w,Gun previous){
 if(!w.instance||w.instance!=previous.instance)return 1;
 if(w.count!=1&&!(w.count==0&&previous.count==1))return 1;
 return w.capacity<=1?card[2].extra:card[2].value;
}
float valueHook(P o,P info){
 float v=originalRead(o,info);
 if(!mainGame()||!info||o!=player()+88)return v;
 if(deck.expanded){
  auto factor=[](Pay b){return (1+deck.bonus(b)*.01f)*(1-deck.cost(b)*.01f);};
  if(info==av(0x238))v*=factor(Pay::speed);
  if(info==av(0x298))v*=factor(Pay::reload);
  if(info==av(0x2b0))v*=factor(Pay::regen);
  if(info==av(0x290)||info==av(0x130)){float f=factor(Pay::rate);if(f!=1)v=(v>0?v:1.f)*f;}
  if(support.shot&&info==av(0x48)&&P(_ReturnAddress())==base+0x6cd80d)v*=factor(Pay::power);
 }
 if(info==av(0x2b0)&&deck.active[8]>0)return v*(1+card[8].value*.01f);
 if(info==av(0x298)&&deck.active[4]>0)return v*(1+card[4].value*.01f);
 if(support.shot&&info==av(0x48)&&deck.on(2)&&P(_ReturnAddress())==base+0x6cd80d){
  float mult=shotMultiplier(equipment(o-88),state.gun);
  if(mult>1)state.last=true;
  return v*mult;
 }
 float b=deck.on(20)?clamp((1-state.hp)/.8f,0.f,1.f):0;
 if(info==av(0x238))return v*(1+(b*card[20].value+(deck.active[6]>0?card[6].value:0))*.01f);
 if(b&&(info==av(0x290)||info==av(0x130)))return (v>0?v:1.f)*(1+b*card[20].extra*.01f);
 return v;
}
float damageHook(P p,P info,float delta){
 float v=call<float>(virtuals[0].rva,p,info,delta);
 if(v<0&&mainGame()&&p==player()&&info==av(0xd8)&&(deck.expanded||deck.on(10)||deck.on(20))){
  bool saved=false;v=deck.damage(originalRead(p+88,info),v,saved);
  if(saved)state.hurt=true;
 }
 return v;
}
void modHook(P o,int mode,P info,float delta){
 if(P(_ReturnAddress())==base+0xcb177a&&mode==2&&delta<0&&mainGame()&&o==player()+88&&info==av(8))
  delta*=deck.sprintCost(state.hp,state.combat);
 call<void>(virtuals[2].rva,o,mode,info,delta);
}
void effectHook(P target,P effect){
 if(running&&GetCurrentThreadId()==threadId&&playable&&values&&target==player()+0x110&&effect&&(deck.expanded||deck.on(19)||deck.on(17))){
  P item=at(effect,0x50);
  if(item&&id(at(item,16))==0x21ddb8&&id(at(effect,0x48))==0x23736){
   if(deck.expanded||deck.on(17))push({17});
   if(deck.on(19))at<float>(effect,0x80)*=1-min(card[19].extra,100.f)*.01f;
  }
 }
 call<void>(virtuals[3].rva,target,effect);
}
bool bindHooks(){
 if(!support.hook[1])support.hook[0]=false;
 P fn[]={P(damageHook),P(valueHook),P(modHook),P(effectHook)};
 for(int i=0;i<4;i++){
  auto a=virtuals[i];auto ptr=(void**)(base+a.id);DWORD old{},unused{};
  if(!support.hook[i])continue;
  if(!VirtualProtect(ptr,8,PAGE_READWRITE,&old)){
   trace("[COMPAT] hook=%d protection error=%lu",i,GetLastError());support.hook[i]=false;continue;
  }
  auto prev=InterlockedCompareExchangePointer(ptr,(void*)fn[i],(void*)(base+a.rva));
  VirtualProtect(ptr,8,old,&unused);
  if(P(prev)!=base+a.rva){trace("[COMPAT] slot changed during load index=%d",i);support.hook[i]=false;}
 }
 return true;
}
