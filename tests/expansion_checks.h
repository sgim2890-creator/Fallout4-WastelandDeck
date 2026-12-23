#define WD_EXPANSION
#include "bench.h"
void expansionChecks(P p){
 CHECK(cfg.load(".\\WastelandDeck.ini")&&!cfg.diagnostics);
 CHECK(GetFileAttributesA("WastelandDeck.ini")!=INVALID_FILE_ATTRIBUTES);
 CHECK(card[100].value==75&&card[100].extra==50);
 FILE* testIni=nullptr;CHECK(!fopen_s(&testIni,"override.ini","w"));
 fputs("[General]\nDiagnosticKeys=1\n[Card100]\nEnabled=0\nValue=58\n",testIni);fclose(testIni);
 CHECK(cfg.load(".\\override.ini")&&cfg.diagnostics&&!card[100].enabled&&card[100].value==58);
 deck={};CHECK(!deck.toggle(100));CHECK(cfg.load(".\\WastelandDeck.ini")&&card[100].enabled&&card[100].value==75);
 deck={};state={};deck.toggle(101);avs[8]=5;
 dispatch(p,Signal::hit,100,{2,1,0,0x1f673,1});
 dispatch(p,Signal::hit,100,{2,2,0,0x1f673,2});
 CHECK(deck.active[101]>0&&avs[8]==50);
 deck={};deck.toggle(120);state.hp=.2f;
 dispatch(p,Signal::kill,100);dispatch(p,Signal::kill,100);CHECK(deck.active[120]>0);
 rng.seed(83);
 for(int i=21;i<=100;i++){
  state={};deck={};inventory.clear();CHECK(deck.toggle(i));
  auto r=rules[i];auto& s=state;
  s.combat=r.test!=When::safe;s.hp=.2f;s.aim=r.test!=When::hip;s.scope=true;
  s.gun={1,0x1f673,1,6,true};s.finished=4;s.target=r.test==When::swap?2:1;
  s.entry=s.runAt=s.killAt=s.hitAt=s.damageAt=s.stimAt=s.burstAt=0;
  s.previousGun=true;s.burstCount=3;
  if(r.test==When::big)s.gun.capacity=40;
  if(r.test==When::full)s.gun.count=6;
  if(r.test==When::tactical)s.remaining=1;
  if(r.test==When::fresh)s.fraction=1;
  if(r.test==When::bare)s.gun={};
  U race=r.test==When::bot?0xdfb33:0x13746;
  Event e{2,1,race,r.test==When::exotic?123u:0x1f673,1,(r.test==When::melee||r.test==When::cross)?1u<<18:0};
  avs[8]=avs[0xd8]=avs[0x118]=10;limits[0x118]=100;avs[0x1d0]=250;
  dispatch(p,Signal::none,100);CHECK(!deck.cd[i]);
  for(int n=0;n<100&&!deck.cd[i];n++)dispatch(p,r.event,100,e,race);
  CHECK(deck.cd[i]==card[i].cooldown);
  auto old=inventory;float h=avs[0xd8]+avs[8]+avs[0x118];
  dispatch(p,r.event,100,e,race);
  CHECK(old==inventory&&h==avs[0xd8]+avs[8]+avs[0x118]);
  switch(r.pay){
  case Pay::ammo:case Pay::caps:case Pay::scrap:CHECK(!inventory.empty()&&inventory.begin()->second==int(card[i].value));break;
  case Pay::ap:case Pay::hp:case Pay::limb:CHECK(h>30);break;
  default:CHECK(deck.bonus(r.pay)==card[i].value);break;
  }
  if(i>=89)CHECK(deck.cost(Pay::guard)+deck.cost(Pay::rate)+deck.cost(Pay::reload)+deck.cost(Pay::speed)+deck.cost(Pay::power)>0);
  deck.advance(100);CHECK(!deck.active[i]&&!deck.cd[i]);
 }
 deck={};deck.toggle(100);deck.fav[100]=1;
 for(int j=0;j<5;j++){CHECK(deck.preset(j,true,false));CHECK(!deck.preset(j,false,true));}
 deck.trigger(100);Save saved=deck;deck.restore(saved);
 CHECK(deck.on(100)&&deck.fav[100]&&deck.cd[100]&&!deck.active[100]);
 wcscpy_s(deck.names[4],L"휴가");publish();Serial ser{};ser.write=writeRec;ser.read=readRec;ser.next=nextRec;
 save(&ser);reset();load(&ser);CHECK(loaded&&pending.valid[4]&&pending.fav[100]&&!wcscmp(pending.names[4],L"휴가"));
 deck.toggle(100);deck.toggle(18);CHECK(deck.preset(4,false,false)&&deck.on(100)&&!deck.on(18)&&!deck.trigger(100));
 panel.filter=2;panel.choose(100);CHECK(panel.count==1);
 panel.filter=0;panel.query=L"보험";panel.choose(22);CHECK(panel.selected==22);
 panel.query.clear();panel.choose(48);CHECK(panel.count==35&&panel.start==26);
 panel.choose(69);CHECK(panel.count==25);panel.choose(49);CHECK(panel.count==25);
 panel.choose(89);CHECK(panel.count==35);
 Legacy legacy{};legacy.slots[0]=1;legacy.cd[1]=8;legacy.depleted=1;
 memcpy(&disk,&legacy,sizeof legacy);written=true;Serial a{};
 a.next=[](U* t,U* v,U* n){*t=uid;*v=1;*n=sizeof(Legacy);return exchange(written,false);};a.read=readRec;
 load(&a);CHECK(loaded&&pending.slots[0]==1&&pending.cd[1]==8&&pending.depleted&&!pending.cd[100]);
 deck={};state={};deck.toggle(27);state.prevHP=1;state.gun={1,99,3,6};
 sample(p,.1f,100,10,100,false,false,{2,99,0,6},false,false);CHECK(!deck.active[27]);
 sample(p,.1f,100,10,100,false,false,{1,99,0,6},false,false);CHECK(deck.active[27]);
 deck={};state={};deck.toggle(12);deck.active[12]=35;
 for(int n=0;n<61;n++)tick(p,p+0x2000,.25f,80,100);
 CHECK(!clockScale.owned&&state.pauseSlow>0);
 cleanup();CHECK(!deck.active[12]);CHECK(!playable&&events.empty()&&!clockScale.owned);
}
