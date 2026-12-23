#pragma once
// Transient combo progress belongs to one equipped special, never to a save.
struct Combo {
 int owner{},hits{},kills{},kind{};
 U target{},rounds{},ammo{};
 P weapon{};
 double stamp=-100,settle=-1;
 bool injured{},contract{};
} combo;
void specialEvent(P p,Signal event,float hpMax,Event e,U race){
 int i=deck.slots[7];if(i<101)return;
 auto& s=state;auto& a=combo;if(a.owner!=i)a=Combo{i};
 bool struck=event==Signal::hit,kill=event==Signal::kill;
 bool melee=(e.flags&((1<<18)|(1<<15)))!=0;
 bool gun=e.ammo&&!melee&&!(e.flags&(1<<20)),head=gun&&(e.limb==1||e.limb==5);
 float v=card[i].value;
 auto start=[&](float price=0.f){
  if(deck.cd[i])return false;
  float cost=price>0?maximum(p,8)*price*.01f:0;
  if(price>0&&(!(cost>0)||readAV(p,8)<cost))return false;
  if(!deck.trigger(i))return false;
  if(cost>0)virt<void>(p+88,6,2,av(8),-cost);
  show(i,L"발동");return true;
 };
 auto restore=[&](int off,float pct){
  float m=off==0xd8?hpMax:maximum(p,off);
  float cap=off==0xd8?m*(1-clamp(readAV(p,0x1d0)*.001f,0.f,1.f)):m;
  heal(p,off,min(cap-readAV(p,off),m*pct*.01f));
 };
 auto hp=[&](float x){restore(0xd8,x);};
 auto ap=[&](float x){restore(8,x);};
 auto item=[&](U form,int n){if(form&&support.items)give(p,form,n);};
 auto mark=[&](){a.stamp=s.t;a.target=e.victim;};
 double age=s.t-a.stamp;
 switch(i){
 case 101:
  if(struck&&age<=4&&a.target!=e.victim&&start())ap(45);
  if(struck&&head)mark();break;
 case 102:
  if(event==Signal::critical){
   float left=readAV(p,8),m=maximum(p,8);
   if(left>0&&m>0&&start()){virt<void>(p+88,6,2,av(8),-left);hp(min(1.f,left/m)*v);}
  }break;
 case 103:
  if(struck&&gun)mark();
  if(kill&&melee&&age<=3&&start())hp(25);break;
 case 104:
  if(struck&&gun){a.hits=age<=3&&a.target==e.victim?a.hits+1:1;mark();
   if(a.hits>=3){if(start())item(e.ammo,5);a.hits=0;}
  }else if(struck)a.hits=0;break;
 case 105:
  if(event==Signal::stim)mark();
  if(kill&&age<=8&&start()){for(int k:{0x118,0x1f8,0x128,0x208})restore(k,v);ap(30);a.stamp=-100;}break;
 case 106:
  if(event==Signal::sprint&&s.finished>=3)mark();
  if(struck&&gun&&age<=4&&start(25))hp(15);break;
 case 107:
  if(event==Signal::reload&&!s.remaining&&s.fraction>=.5f&&start(40))item(s.gun.ammo,4);break;
 case 108:if(struck&&head&&s.t-s.damageAt<=3&&start())ap(30);break;
 case 109:
  if(kill){if(age>6){mark();a.kills=0;}if(++a.kills>=3){if(start()){item(15,int(v));hp(20);}a.stamp=-100;}}break;
 case 110:if(event==Signal::exhausted&&readAV(p,0x1d0)>=250&&start()){hp(12);ap(v);}break;
 case 111:
  if(event==Signal::enter&&!s.gun.instance)mark();
  if(kill&&melee&&age<=10&&start())hp(30);break;
 case 112:
  if(kill){int k=robot(race)?1:human(race)?2:0;
   if(k&&a.kind&&k!=a.kind&&age<=20&&start()){item(15,int(v));item(0x731a4,6);}
   a.kind=k;mark();
  }break;
 case 113:if(kill&&gun&&start(20)&&chance(50)){item(e.ammo,int(v));item(15,35);}break;
 case 114:
  if(event==Signal::reload){a.rounds=s.remaining;a.ammo=s.gun.ammo;mark();}
  if(kill&&gun&&a.rounds&&e.ammo==a.ammo&&age<=4&&start()){item(e.ammo,int(min(a.rounds,U(v))));ap(25);}break;
 case 115:if(struck&&melee&&robot(e.race)&&start())item(0x6907c,3);break;
 case 116:
  if(event==Signal::enter){a.settle=-1;a.injured=false;a.contract=true;a.kills=0;}
  if(event==Signal::hurt)a.injured=true;
  if(kill&&a.contract)a.kills=min(5,a.kills+1);
  if(event==Signal::exit&&a.contract)a.settle=s.t+.2;
  if(event==Signal::none&&a.settle>=0&&s.t>=a.settle){a.settle=-1;if(a.contract&&!a.injured&&a.kills&&start())item(15,15*a.kills);a.contract=false;}break;
 case 117:
  if(struck&&head){if(age<=3&&a.target!=e.victim&&start())ap(40);mark();}break;
 case 118:if(event==Signal::sprint&&s.finished>=1&&s.t-s.damageAt<=4&&start())hp(18);break;
 case 119:
  if(event==Signal::draw&&s.combat){mark();a.weapon=s.gun.instance;}
  if(struck&&gun&&age<=3&&s.gun.instance==a.weapon&&s.gun.ammo==e.ammo&&start(30))item(e.ammo,4);break;
 case 120:if(kill&&s.hp<=.35f&&s.t-s.killAt<=5&&start()){hp(45);ap(45);}break;
 }
}
