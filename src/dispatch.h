#pragma once
#include "special.h"
// Called on the game thread only. Match all listeners against the same sample.
void dispatch(P p,Signal event,float maximumHP,Event e={},U race=0){
 if(deck.slots[7]>100)specialEvent(p,event,maximumHP,e,race);
 auto& s=state;auto& list=deck.listeners[int(event)];
 bool melee=(e.flags&((1<<18)|(1<<15)))!=0;
 bool bullet=e.ammo&&!melee&&!(e.flags&(1<<20));
 if(event==Signal::hit){
  if(s.t-s.burstAt>1){s.burstAt=s.t;s.burstCount=0;}
  ++s.burstCount;
 }
 if(event==Signal::stim)s.stimAt=s.t;
 float radiation=-1;
 auto rads=[&](){if(radiation<0)radiation=readAV(p,0x1d0);return radiation;};
 auto match=[&](When w){
  auto g=s.gun;
  switch(w){
  case When::any:return true;
  case When::aimed:return bullet&&s.aim;
  case When::bare:return !g.instance;
  case When::battle:return s.combat;
  case When::big:return bullet&&g.capacity>=30;
  case When::bot:return robot(race?race:e.race);
  case When::burst:return s.burstCount>=4;
  case When::chain:return s.t-s.killAt<=5;
  case When::cross:return melee&&s.previousGun&&s.t-s.hitAt<=3;
  case When::distance:return s.finished>=3;
  case When::dosed:return s.t-s.stimAt<=8;
  case When::dry:return !s.remaining;
  case When::exotic:return bullet&&!ordinary(e.ammo);
  case When::first:return s.t-s.entry<=4;
  case When::fresh:return s.fraction>=.8f;
  case When::full:return g.capacity&&g.count==g.capacity;
  case When::gamble:return chance(25);
  case When::head:return bullet&&(e.limb==1||e.limb==5);
  case When::hip:return bullet&&!s.aim;
  case When::low:return bullet&&g.capacity&&g.count<=g.capacity/4;
  case When::melee:return melee;
  case When::moving:return s.t-s.runAt<=3;
  case When::panic:return s.hp<=.35f;
  case When::person:return human(race?race:e.race);
  case When::rad:return rads()>=200;
  case When::repeat:return s.target&&s.target==e.victim&&s.t-s.hitAt<=3;
  case When::revenge:return s.t-s.damageAt<=3;
  case When::safe:return !s.combat;
  case When::scoped:return s.scope&&(event==Signal::hurt||bullet);
  case When::shell:return bullet&&e.ammo==0x1f673;
  case When::compact:return g.capacity&&g.capacity<=6&&(event==Signal::aim||bullet);
  case When::swap:return s.target&&s.target!=e.victim&&s.t-s.hitAt<=3;
  case When::tactical:return s.remaining>0;
  case When::tired:return s.fraction<=.25f;
  case When::twice:return s.t-s.damageAt<=2;
  case When::wounded:return s.hp<.6f;
  default:return false;
  }
 };
 for(int j=0;j<list.n;j++){
  int i=list.ids[j];auto rule=rules[i];
  if(deck.cd[i]||!match(rule.test)||!deck.trigger(i))continue;
  float v=card[i].value;
  switch(rule.pay){
  case Pay::ap:case Pay::hp:{
   int off=rule.pay==Pay::ap?8:0xd8;
   float m=off==8?maximum(p,8):maximumHP;
   float cap=off==8?m:m*(1-clamp(rads()*.001f,0.f,1.f));
   heal(p,off,min(cap-readAV(p,off),m*v*.01f));break;}
  case Pay::limb:
   for(int off:{0x118,0x1f8,0x128,0x208}){
    float m=maximum(p,off),d=m-readAV(p,off);
    if(d>0){heal(p,off,min(d,m*v*.01f));break;}
   }break;
  case Pay::ammo:case Pay::scrap:case Pay::caps:{
   constexpr U parts[]={0x731a4,0x6907c,0x6907a};
   U item=rule.pay==Pay::ammo?e.ammo:rule.pay==Pay::caps?15:parts[roll(0,2)];
   if(!item||!support.items||!give(p,item,int(v)))continue;
   break;}
  default:break;
  }
  show(i,card[i].info);
 }
 if(event==Signal::hit){s.target=e.victim;s.hitAt=s.t;s.previousGun=bullet;}
 if(event==Signal::kill)s.killAt=s.t;
 if(event==Signal::hurt)s.damageAt=s.t;
}
void sample(P p,float dt,float m,float ap,float maxAP,bool was,bool changed,Gun prev,bool aim,bool oldScope){
 auto& s=state;auto g=s.gun;
 auto fire=[&](Signal e){if(deck.slots[7]>100||deck.listeners[int(e)].n)dispatch(p,e,m);};
 s.fraction=maxAP>0?ap/maxAP:1;
 if(changed){s.target=0;s.run=0;s.previousGun=false;}
 if(s.prevHP>=0){
  if(changed)fire(Signal::cell);
  if(s.combat&&!was){s.entry=s.t;fire(Signal::enter);}
  if(!s.combat&&was)fire(Signal::exit);
  if(s.prevHP>.25f&&s.hp<=.25f)fire(Signal::critical);
  if(s.prevAP>0&&ap<=0)fire(Signal::exhausted);
  if(g.instance&&!changed){
   if(prev.instance!=g.instance)fire(Signal::draw);
   else if(g.ammo==prev.ammo){
    s.remaining=prev.count;
    if(g.count>prev.count)fire(Signal::reload);
    if(!g.count&&prev.count)fire(Signal::empty);
   }
   if(aim&&!s.aim)fire(Signal::aim);
   if(s.scope&&!oldScope)fire(Signal::scope);
  }
 }
 if(deck.listeners[int(Signal::sprint)].n||deck.on(43)||deck.on(106)||deck.on(118)){
  if(virt<bool>(p+0x128,31))s.run+=dt;
  else if(s.run>0){s.finished=s.run;s.run=0;s.runAt=s.t;fire(Signal::sprint);}
 }
}
