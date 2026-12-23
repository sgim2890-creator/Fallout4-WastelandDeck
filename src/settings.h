#pragma once
// MCM writes per-profile overrides in Data/MCM/Settings. Keep the legacy INI as fallback.
void syncSettings(bool initial){
#ifdef WD_TEST
 if(!initial)return;
#endif
 static ULONGLONG next{};
 auto now=GetTickCount64();if(!initial&&now<next)return;next=now+1200;
 constexpr auto path=".\\Data\\MCM\\Settings\\WastelandDeck.ini";
 WIN32_FILE_ATTRIBUTE_DATA attr{};GetFileAttributesExA(path,GetFileExInfoStandard,&attr);
 static FILETIME stamp{};
 if(!initial&&!CompareFileTime(&stamp,&attr.ftLastWriteTime))return;
 stamp=attr.ftLastWriteTime;
 static Card factory[121];if(initial)copy_n(card,121,factory);
 if(!initial){acceptEvents=false;cleanup();}
 copy_n(factory,121,card);
 cfg=Config{}; // A removed MCM override must not survive a new settings snapshot.
 auto get=[&](const char* key,int fallback,int lo=0,int hi=1,const char* section="General"){
  char buf[64]{};
  if(!GetPrivateProfileStringA(section,key,"",buf,64,path))return fallback;
  if(!_stricmp(buf,"true"))return 1;
  if(!_stricmp(buf,"false"))return 0;
  return clamp(atoi(buf),lo,hi);
 };
 bool defaults=get("bDefaults",0)!=0&&get("iWidth",-1)<0;
 cfg.enabled=cfg.load(defaults?".\\Data\\MCM\\Config\\WastelandDeck\\settings.ini":".\\Data\\F4SE\\Plugins\\WastelandDeck.ini");
 if(!defaults&&attr.nFileSizeLow){
  cfg.enabled=get("bEnabled",cfg.enabled)!=0;
  cfg.notify=get("bNotify",cfg.notify)!=0;cfg.combat=get("bCombat",cfg.combat)!=0;
  cfg.scale=get("iScale",cfg.scale,50,100);cfg.opacity=get("iOpacity",97,40,100);
  int k=get("iKey",0,0,38);if(k)cfg.key=k<=26?'A'+k-1:VK_F1+k-27;
  Deck::incoming=float(get("iRisk",int(Deck::incoming),1,100));
  card[18].value=float(get("iSlow",int(card[18].value),1,90));
  card[18].extra=float(get("iDrain",int(card[18].extra),1,35));
  card[19].value=float(get("iBlood",int(card[19].value),1,50));
  card[2].value=float(get("iLast",int(card[2].value),1,10));
  int cool=get("iCool",100,25,200);
  for(int i=1;i<=120;i++){
   char key[24];sprintf_s(key,"bCard%d",i);
   card[i].enabled=get(key,card[i].enabled,0,1,"Cards")!=0;
   if(i>100)card[i].cooldown=max(card[i].duration+1,roundf(card[i].cooldown*cool*.01f));
  }
 }
 options={};
 static int previousActions[5]{};
 constexpr const char* flags[]={"bDoUnlock","bDoAdd","bDoReset","bDoStrip","bDoFactory"};
 for(int j=0;j<5;++j){
  int flag=get(flags[j],0);
  if(!initial&&running&&!panel.resetting&&flag!=previousActions[j])panel.command=j+2;
  previousActions[j]=flag;
 }
 panel.resetting=false;
 if(!defaults){
  options.enabled=get("bGrowth",1)!=0;options.free=get("bFree",0)!=0;
  options.retro=get("bRetro",1)!=0;options.automatic=get("bAuto",1)!=0;
  options.per=get("iPer",1,1,10);options.width=get("iWidth",3,3,5);
  options.special=get("iChance",25,0,100);options.initial=get("iInitial",0,0,20);
  options.reroll=get("bRoll",0)!=0;options.rerolls=get("iRoll",1,0,20);
  options.font=get("iFont",100,85,115);options.motion=get("bMotion",1)!=0;
  options.position=get("iPosition",0,0,3);options.seconds=get("iSeconds",2,1,10);
  options.grant=get("iGrant",1,1,120);
  for(int j=0;j<4;++j)options.limit[j]=get(("iSlot"+to_string(j)).c_str(),slot[j+1]-slot[j],0,slot[j+1]-slot[j]);
  float power=get("iPower",100,25,200)*.01f,delay=get("iDelay",100,25,200)*.01f,duration=get("iTime",100,25,200)*.01f;
  for(int i=1;i<=120;++i){
   auto& c=card[i];
   if(i!=5&&i!=11&&i!=10){
    c.value*=power;
    if(i==2)c.value=max(1.f,c.value);
    if(i==13||i==20)c.extra*=power;
    if(i==1||i==12||i==18||rules[i].pay==Pay::slow)c.value=min(95.f,c.value);
    if(i==3||i==13||i==14||i==15||rules[i].pay==Pay::caps||rules[i].pay==Pay::ammo||rules[i].pay==Pay::scrap)c.value=max(1.f,roundf(c.value));
   }
   c.duration*=duration;c.cooldown*=delay;
   if(i>20||i==1||i==10||i==12)c.cooldown=max(c.duration+1,c.cooldown);
  }
 }
 if(!options.automatic||options.free||!options.enabled)panel.pendingPick=false;

 if(!initial){Save copy=deck;deck.restore(copy);publish();}
 acceptEvents=cfg.enabled;
}
