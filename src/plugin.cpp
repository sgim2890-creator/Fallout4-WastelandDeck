#include "ui.h"
// F4SE callbacks exchange only value data under this lock. The timer thread
// owns gameplay, presentation and all writes to the live deck.
mutex serialLock;
Save snapshot{},pending{};
atomic_bool resetRequested{},resume{},saving{};
bool loaded{};
void publish(){
 lock_guard g(serialLock);snapshot=deck;
}
void reset(){
 running=false;resume=false;
 lock_guard g(serialLock);snapshot=pending={};loaded=false;resetRequested=true;
}
void revert(const Serial*){reset();}
void save(const Serial* s){
 Save copy;{lock_guard g(serialLock);copy=snapshot;}
 if(!s->write(uid,4,&copy,sizeof copy))logLine("Save failed");
}
void load(const Serial* s){
 U type,v,n;
 while(s->next(&type,&v,&n)){
  if(type!=uid)continue;
  // A short read must never seed a later record with half a character.
  Save data{};
  if(v==1&&n==sizeof(Legacy)){
   Legacy a{};if(s->read(&a,n)!=n)continue;
   copy_n(a.slots,8,data.slots);copy_n(a.cd,21,data.cd);data.depleted=a.depleted;
  }else if(v==2&&n==sizeof(V2)){
   V2 a{};if(s->read(&a,n)!=n)continue;
   copy_n(a.slots,8,data.slots);copy_n(a.cd,101,data.cd);copy_n(a.fav,101,data.fav);
   memcpy(data.names,a.names,sizeof a.names);memcpy(data.presets,a.presets,sizeof a.presets);
   copy_n(a.valid,5,data.valid);data.depleted=a.depleted;
  }else if(v==3&&n==sizeof(V3)){
   V3 a{};if(s->read(&a,n)!=n)continue;
   static_cast<V3&>(data)=a;
  }else if(v!=4||n!=sizeof data||s->read(&data,n)!=n)continue;
  {
   if(v<4)for(int j=0;j<8;j++){
    U i=data.slots[j];if(i&&i<=120&&j>=slot[group(i)]&&j<slot[group(i)+1])data.growth.owned[i]=1;
   }
   // A save can arrive before the next timer dispatch. The next publish
   // still takes precedence over this freshly read snapshot.
   lock_guard g(serialLock);snapshot=pending=data;loaded=true;resetRequested=true;break;
  }
 }
}
void suspendEffects(){
 playable=false;watching=false;speed(1);state.travel=false;
 if(vatsLayer.layer)vatsLayer.release();
}
void cleanup(){
 suspendEffects();panel.close();panel.releaseGraphics();state={};combo={};fill_n(deck.active,121,0.f);
 lock_guard l(queueLock);events.clear();
}
void message(Message* m){
 if(!m)return;
 if(m->type==2||m->type==8||((m->type==3||m->type==10)&&!m->data)){
  reset();saving=false;
  if(GetCurrentThreadId()==threadId)cleanup();
 }
 if((m->type==3&&m->data)||m->type==8||(m->type==10&&m->data))resume=true;
 if(m->type==4){
  saving=true;
  if(GetCurrentThreadId()==threadId){speed(1);publish();}
 }
 if(m->type==5)saving=false;
}
// A busy source must not starve unrelated subscriptions. Each bit stays
// registered for the lifetime of the F4SE process, across character loads.
unsigned attached{};
bool connect(){
 static Listener* list[]={&death,&hit,&equip,&shot};
 static P sources[]={0x531490,0x533fa0,0x5318a0,0x530110};
 for(unsigned i=0;i<4;++i){
  unsigned bit=1u<<i;
  if(!(bit&(attached|support.unavailable))&&subscribe(sources[i],list[i]))attached|=bit;
 }
 return (attached|support.unavailable)==15;
}
void tick(P p,P c,float dt,float hp,float maxHP){
 auto& s=state;
 s.t+=dt;deck.advance(dt);
 s.hp=hp/maxHP;
 bool was=s.combat;s.combat=!support.combat||virt<bool>(p,0xfe);
 float ap=readAV(p,8),maxAP=maximum(p,8);
 auto cell=at(p,0xb8);
 U action=at<U>(p,0x134),gun=(action>>14)&15;
 bool drawn=((action>>1)&7)==3;
 Gun w=drawn&&(deck.on(1)||deck.on(2)||deck.on(18)||deck.expanded)?equipment(p):Gun{};
 Gun prev=s.gun;bool changed=s.cell!=cell,oldScope=s.scope;
 if(s.cell!=cell||s.weapon!=w.instance){
  deck.active[1]=0;s.window=s.sprint=0;s.scope=false;s.last=false;
  if(s.cell!=cell){s.hits.clear();s.kills.clear();}
  s.cell=cell;s.weapon=w.instance;
 }
 if(w.count!=1&&s.gun.count!=1)s.last=false;
 s.gun=w;
 bool aim=w.instance&&(gun==6||gun==8)&&!(action&((3u<<18)|(1u<<21)));
 bool scope=aim&&(w.scope||(at<BYTE>(p,0xe01)&4)||at<BYTE>(c,0x1a5));
 if(scope&&!s.scope&&deck.trigger(1))show(1,L"시간 감속");
 if(!scope)deck.active[1]=0;
 s.scope=scope;
 if(s.prevAP>0&&ap<=0&&deck.trigger(8))show(8,L"AP 회복 가속");
 if(s.prevHP*100>card[12].extra&&s.hp*100<=card[12].extra&&deck.trigger(12))show(12,L"시간 감속");
 if(deck.expanded)sample(p,dt,maxHP,ap,maxAP,was,changed,prev,aim,oldScope);
 s.aim=aim;
 s.prevHP=s.hp;s.prevAP=ap;
 if(s.hurt){s.hurt=false;if(deck.on(10))show(10,L"피해 면역");}
 if(deck.on(5)){
  if(virt<bool>(p+0x128,31)){
   s.sprint+=dt;
   if(s.sprint>=card[5].value&&deck.cd[5]<=0)s.window=card[5].duration;
  }else{s.sprint=0;s.window=max(0.f,s.window-dt);}
 }else s.sprint=s.window=0;
 processEvents(p,maxHP);
 if(deck.slots[7]==116&&combo.settle>=0)specialEvent(p,Signal::none,maxHP,{},0);
 bool travel=false;
 if(support.input&&deck.on(18)&&maxAP>0){
  if(ap>=maxAP*cfg.resume*.01f)deck.depleted=0;
  if(ap<=0)deck.depleted=1;
  if(!s.pauseSlow&&aim&&!deck.depleted&&vatsLayer.owns()){
   float cost=min(ap,maxAP*card[18].extra*.01f*dt);
   if(cost>0)virt<void>(p+88,6,2,av(8),-cost);
   if(readAV(p,8)<=.001f)deck.depleted=1;
   else travel=true;
  }
 }
 float factor=deck.slow(travel);
 if(s.pauseSlow>0){s.pauseSlow=max(0.f,s.pauseSlow-dt);factor=1;}
 if(factor<1){
  s.slowTime+=dt;
  if(s.slowTime>=15){factor=1;s.pauseSlow=2;}
 }
 if(factor>=1){s.slowTime=0;travel=false;}
 speed(factor);
 if(travel&&!s.travel&&clockScale.owned)show(18,L"시간 감속 · AP 소모");
 s.travel=travel;
}
#include "settings.h"
void frame(float dt){
 if(resetRequested.exchange(false)){
  cleanup();panel.resetSession();
  lock_guard g(serialLock);deck.restore(loaded?pending:Save{});loaded=false;snapshot=deck;
 }
 if(resume.exchange(false)){
  values=support.stats?call<P>(0x263440):0;running=true;
  if(cfg.debug)trace("[INIT] session ready values=%p thread=%lu",(void*)values,GetCurrentThreadId());
 }
 syncSettings(false);if(!cfg.enabled)return;
 HWND h=GetForegroundWindow();DWORD pid{};GetWindowThreadProcessId(h,&pid);
 bool focused=pid==GetCurrentProcessId();
 bool normal=!panel.edit&&panel.key(cfg.key)&&focused;
 bool force=cfg.diagnostics&&cfg.forceKey&&cfg.key!=cfg.forceKey&&panel.key(cfg.forceKey)&&focused;
 bool ping=cfg.diagnostics&&cfg.pingKey&&cfg.key!=cfg.pingKey&&cfg.pingKey!=cfg.forceKey&&panel.key(cfg.pingKey)&&focused;
 if(normal&&cfg.debug){
  if(cfg.key=='K')logLine("[INPUT] K pressed");
  else trace("[INPUT] VK=%02X pressed",cfg.key);
 }
 if(force)trace("[INPUT] force VK=%02X pressed",cfg.forceKey);
 if(ping)trace("[INPUT] ping VK=%02X pressed",cfg.pingKey);
 if(menu&&(normal||force)){panel.close("toggle");publish();return;}
 bool request=normal||force;
 if(request&&cfg.debug)trace("[UI] Open requested key=%s",force?"force":"configured");
 auto reject=[&](const char* why){
  if(request||ping)trace("[UI] rejected reason=%s code=%d",why,ERROR_NOT_READY);
  suspendEffects();if(menu||toast.start)panel.close(why);
 };
 if(!running){if(request||ping)logLine("[UI] rejected no session code=21");if(menu||playable||vatsLayer.layer||toast.start)cleanup();return;}
 P p=player(),c=at(base+0x30e6e58),u=ui();
 if(!focused||saving||dt>.5f)return reject(!focused?"focus":saving?"saving":"timer gap");
 if(!p||!u||!c||!at(p,0xf0)||!at(p,0xb8)||!at(c,0x20))return reject("world not attached");
 if((at<U>(p,0x130)>>17)&15)return reject("player life state");
 if(menu){
  if(h!=panel.game||!panel.visible())return reject("hidden or game window changed");
  if(panel.previewOnly){
   if(GetTickCount64()-panel.openedAt>4000||panel.key(VK_ESCAPE))return reject("preview finished");
  }else{
   if(panel.paused!=u||at<U>(u,0x1e0)!=1||at<U>(u,0x1e4)||at<U>(u,0x1f0)||!menuLayer.owns())return reject("menu or layer changed");
   auto priorCard=deck.slots[7];panel.action();if(priorCard!=deck.slots[7])combo={};if(panel.dirty||!menu)publish();
  }
  if(menu&&!panel.render(h))panel.close("render failure");
  return;
 }
 if(at<U>(u,0x1e0)||at<U>(u,0x1e4)||at<U>(u,0x1f0)||at<BYTE>(c,0x1ab)){
  if(request||ping)trace("[UI] counters=%u/%u/%u pipboy=%d",at<U>(u,0x1e0),at<U>(u,0x1e4),at<U>(u,0x1f0),at<BYTE>(c,0x1ab));
  return reject("other game menu");
 }
 P vats=at(base+0x30f9fd0);
 if(vats&&at<U>(vats,0x40))return reject("VATS playback");
 if(ping){
  if(support.notice){
   call<void>(0xa37270,static_cast<const char*>("Wasteland Deck is running"),static_cast<const char*>(nullptr),false,false);
   logLine("[INPUT] native notification submitted");
  }else{
   toast={L"Wasteland Deck is running",GetTickCount64()};
   if(!panel.render(h))panel.close("ping failed");
  }
 }
 if(!force&&at<BYTE>(c,0x1aa))return reject("trailer camera");
 // Sample only during safe gameplay. The saved high-water mark also covers multi-level jumps.
 auto& g=deck.growth;
 auto now=GetTickCount64();
 if(support.level&&at(p,0xe0)&&(now>=panel.checkAt||request)){
  panel.checkAt=now+900;
  U current=call<unsigned short>(0xc633e0,p);
  if(g.observe(current,g.seed?g.seed:U(rng()))){
   panel.pendingPick=options.automatic&&g.ready();publish();
  }
 }
 if((panel.command||panel.pendingPick)&&!request&&!force&&support.input&&support.combat&&now>=panel.retryAt){
  panel.retryAt=now+700;
  if(!virt<bool>(p,0xfe)){
   panel.battle=false;locked=false;
   if(panel.command)panel.dialog=panel.command;
   else if(g.deal())panel.dialog=1;
   else panel.pendingPick=false;
   if(panel.dialog){
    suspendEffects();panel.open(h,false);
    if(menu&&!panel.previewOnly){panel.command=0;panel.pendingPick=false;publish();}
    else {panel.dialog=0;panel.pendingPick=false;panel.retryAt=now+15000;}
    return;
   }
  }
 }
 if(request){
  panel.battle=!support.combat||virt<bool>(p,0xfe);locked=panel.battle&&(!cfg.combat||!support.combat);
  if(panel.command&&!panel.battle)panel.dialog=panel.command;
  suspendEffects();panel.open(h,force);
  if(menu&&!panel.previewOnly){panel.pendingPick=false;if(panel.dialog)panel.command=0;}
  return;
 }
 if(!values||!support.stats){if(toast.start&&!panel.render(h))panel.close("toast failed");return;}
 static ULONGLONG retry{};
 if(support.events&&(attached|support.unavailable)!=15&&now>=retry&&!connect()){
  retry=GetTickCount64()+2000;static bool warned=false;
  if(!warned){trace("[COMPAT] busy or full event sources. Pending mask=%X. Retrying independently.",15u&~(attached|support.unavailable));warned=true;}
 }
 float hp=readAV(p,0xd8),maxHP=maximum(p,0xd8);
 if(!(hp>0&&maxHP>0)){suspendEffects();return;}
 if(support.input&&deck.on(18))vatsLayer.set(0x800,16);else if(vatsLayer.layer)vatsLayer.release();
 playable=true;
 bool equipped=any_of(begin(deck.slots),end(deck.slots),[](U n){return n!=0;});
 watching=equipped;
 if(!equipped&&!deck.timers){
  speed(1);if(state.prevHP>=0)state={};{lock_guard l(queueLock);events.clear();}if(!panel.render(h))panel.close("toast failed");return;
 }
 tick(p,c,dt,hp,maxHP);if(!panel.render(h))panel.close("toast failed");publish();
}
// F4SE does not support hot unloading this plugin. Retain the successful
// thread timer until thread exit, and cancel it on failed registration.
UINT_PTR pluginTimer{};
void CALLBACK pump(HWND,UINT,UINT_PTR timerID,DWORD){
 if(!pluginTimer||timerID!=pluginTimer)return;
 static bool busy=false;
 if(busy||GetCurrentThreadId()!=threadId)return;
 static ULONGLONG last=GetTickCount64();
 ULONGLONG now=GetTickCount64();float dt=float(now-last)*.001f;last=now;
 busy=true;
 static bool started=false;
 try{
  if(!started){started=true;if(cfg.debug)logLine("[INIT] main thread timer dispatched");}
  frame(dt);
 }catch(...){
  // Do not unwind a C++ exception through a USER32 callback.
  running=false;acceptEvents=false;KillTimer(nullptr,pluginTimer);pluginTimer=0;
  suspendEffects();panel.close("exception");panel.releaseGraphics();
  logLine("[ERROR] timer stopped after callback failure. Restart the game.");
 }
 busy=false;
}
extern "C" {
__declspec(dllexport) constinit Metadata F4SEPlugin_Version{1,0x40010,"WastelandDeck","sgim2890-creator"};
__declspec(dllexport) bool F4SEPlugin_Load(const API* api){
 if(!api||!api->runtime||pluginTimer)return false;
 try{
 trace("[INIT] Wasteland Deck v0.4.1-beta runtime=%08X F4SE=%08X",api->runtime,api->se);
 if(api->runtime!=runtime||api->editor||!api->query||!api->handle){logLine("[INIT] unsupported runtime/API code=1306");return false;}
 syncSettings(true);
 if(cfg.debug)trace("[INIT] diagnostic ping VK=%02X force VK=%02X",cfg.pingKey,cfg.forceKey);
 DWORD attr=GetFileAttributesA("Data\\F4SE\\Plugins\\WastelandDeck.ini");
 if(cfg.debug)trace("[INIT] INI=%s Enabled=%d VK=%02X scan=%02X DiagnosticKeys=%d scale=%d",attr==INVALID_FILE_ATTRIBUTES?"defaults":"present",int(cfg.enabled),cfg.key,MapVirtualKeyW(cfg.key,MAPVK_VK_TO_VSC),cfg.diagnostics,cfg.scale);
 threadId=GetCurrentThreadId();base=P(GetModuleHandleW(nullptr));rng.seed(U(GetTickCount64()));
 if(!validate())return false;
 auto msg=(Messages*)api->query(1);auto s=(Serial*)api->query(4);
 if(!msg||!msg->version||!s||!s->version||!msg->listen||!s->id||!s->revert||!s->save||!s->load||!s->write||!s->next||!s->read){logLine("[INIT] missing F4SE interfaces code=127");return false;}
 U h=api->handle();if(h==~U(0)){logLine("[INIT] invalid plugin handle");return false;}
 UINT_PTR timer=SetTimer(nullptr,0,16,pump);
 if(!timer){trace("[INIT] SetTimer failed code=%lu",GetLastError());return false;}
 if(!msg->listen(h,"F4SE",message)){KillTimer(nullptr,timer);logLine("[INIT] listener rejected code=1168");return false;}
 pluginTimer=timer;
 s->id(h,uid);s->save(h,save);s->load(h,load);s->revert(h,revert);
 if(support.stats)bindHooks();else for(auto& hook:support.hook)hook=false;
 trace("[COMPAT] damage=%d AV=%d sprint=%d stim=%d shot=%d",support.hook[0],support.hook[1],support.hook[2],support.hook[3],support.shot);
 if(cfg.debug)trace("[INIT] Input registered timer=%llu tid=%lu",timer,threadId);
 logLine("[INIT] Plugin loaded");return true;
 }catch(...){
  // A listener may already point into this module. Never report an unloadable
  // failure after registration or leave the frame pump processing partial state.
  running=false;acceptEvents=false;
  bool registered=pluginTimer!=0;
  if(registered){KillTimer(nullptr,pluginTimer);pluginTimer=0;}
  logLine("[ERROR] startup exception. Plugin inactive. Restart the game.");
  return registered;
 }
}
}
