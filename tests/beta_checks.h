// Runs in the executable only. Engine event sources and co-saves are synthetic.
// Supply a minimal event sequence to each handcrafted special. The game
// must still be tested for real event ordering, AP writes and payout accuracy.
void specialChecks(P p){
 const Event firstHit{2,401,0x13746,0x1f673,1},secondHit{2,402,0x13746,0x1f673,1};
 const Event melee{2,404,0xdfb33,0,0,1u<<18};
 for(int i=101;i<=120;i++){
  options.free=true;deck={};state={};combo={};inventory.clear();
  CHECK(deck.toggle(i));
  avs[8]=limits[8]=100;avs[0xd8]=30;limits[0xd8]=100;avs[0x1d0]=250;
  state.hp=.3f;state.fraction=1;state.finished=4;
  state.gun={1,0x1f673,4,10,false};
  auto fire=[&](Signal ev,Event record={},U race=0){dispatch(p,ev,100,record,race);};
  switch(i){
   case 101:case 117:fire(Signal::hit,firstHit);fire(Signal::hit,secondHit);break;
   case 102:fire(Signal::critical);break;
   case 103:fire(Signal::hit,firstHit);fire(Signal::kill,melee);break;
   case 104:for(int n=0;n<3;n++)fire(Signal::hit,firstHit);break;
   case 105:fire(Signal::stim);fire(Signal::kill);break;
   case 106:fire(Signal::sprint);fire(Signal::hit,firstHit);break;
   case 107:fire(Signal::reload);break;
   case 108:fire(Signal::hurt);fire(Signal::hit,firstHit);break;
   case 109:for(int n=0;n<3;n++)fire(Signal::kill);break;
   case 110:fire(Signal::exhausted);break;
   case 111:state.gun={};fire(Signal::enter);fire(Signal::kill,melee);break;
   case 112:fire(Signal::kill,{},0xdfb33);fire(Signal::kill,{},0x13746);break;
   case 113:fire(Signal::kill,firstHit);break;
   case 114:state.remaining=2;fire(Signal::reload);fire(Signal::kill,firstHit);break;
   case 115:fire(Signal::hit,melee);break;
   case 116:fire(Signal::enter);fire(Signal::kill);fire(Signal::exit);state.t+=.3;fire(Signal::none);break;
   case 118:fire(Signal::hurt);fire(Signal::sprint);break;
   case 119:state.combat=true;fire(Signal::draw);fire(Signal::hit,firstHit);break;
   case 120:fire(Signal::kill);fire(Signal::kill);break;
  }
  CHECK(deck.cd[i]>0&&deck.cd[i]==card[i].cooldown);
  CHECK(deck.toggle(i)&&!deck.active[i]&&deck.toggle(i)&&!deck.trigger(i));
 }
 puts("PASS special card trigger and cooldown sequences 101-120");
}
void betaChecks(){
 options={};deck={};deck.growth.observe(9,47);CHECK(deck.growth.deal());
 Serial io{};io.write=writeRec;io.next=nextRec;io.read=readRec;
 publish();save(&io);const Save expected=disk;
 reset();load(&io);save(&io);
 CHECK(!memcmp(&expected,&disk,sizeof disk));
 // A co-save written in the same frame as a load must preserve the offer.
 frame(.016f);CHECK(!loaded&&deck.growth.offer[0]==expected.growth.offer[0]);
 Message failed{"F4SE",3,1,nullptr};resume=true;message(&failed);
 CHECK(!running&&!resume&&resetRequested);
 frame(.016f);CHECK(deck.growth.level==0&&!deck.growth.credits);
 Save bad{};bad.growth.level=UINT32_MAX;bad.growth.credits=UINT32_MAX;
 bad.growth.offer[0]=120;bad.growth.offer[1]=120;bad.growth.offer[2]=999;
 bad.slots[0]=200;bad.names[2][16]=L'X';bad.cd[42]=INFINITY;
 deck.restore(bad);CHECK(!deck.growth.level&&deck.growth.credits==120);
 CHECK(!deck.slots[0]&&!deck.names[2][16]&&!deck.cd[42]&&deck.growth.sizeOffer()==1);
 CHECK(!deck.on(0)&&!deck.on(-1)&&!deck.trigger(121));
 for(int width=3;width<=5;++width){
  options.width=width;deck={};auto& g=deck.growth;g.grant(120);
  for(int n=120;n;--n){
   CHECK(g.deal()&&g.sizeOffer()==min(n,width));
   for(int k=0;k<g.sizeOffer();k++)CHECK(g.eligible(g.offer[k])&&count(begin(g.offer),end(g.offer),g.offer[k])==1);
   CHECK(g.take(0)&&!g.take(0)&&int(g.credits)==n-1);
  }
  CHECK(!g.deal()&&g.collected()==120);
 }
 V2 old{};old.slots[0]=21;old.slots[7]=100;old.fav[21]=1;old.cd[100]=9;
 memcpy(&disk,&old,sizeof old);written=true;
 io.next=[](U* t,U* v,U* n){*t=uid;*v=2;*n=sizeof(V2);return exchange(written,false);};
 load(&io);frame(.016f);
 CHECK(deck.on(21)&&deck.on(100)&&deck.growth.collected()==2&&deck.fav[21]&&deck.cd[100]==9);
 CHECK(!deck.active[100]);options.free=true;
 deck={};CHECK(deck.toggle(10)&&deck.trigger(10)&&deck.toggle(10)&&!deck.active[10]&&deck.cd[10]>0);
 CHECK(deck.toggle(10)&&!deck.trigger(10));CHECK(deck.preset(1,true,false));
 deck.presets[1][4]=10;CHECK(!deck.preset(1,false,false)&&deck.on(10));
 // One full source and one busy source must not block the remaining sinks.
 P storage[4][2]{};
 support={};support.heap=false;attached=0;
 for(int i=0;i<4;i++){
  auto endpoint=mockSource(i);
  at<Array>(endpoint,8)={storage[i],2,0,0,0};
 }
 at<Array>(mockSource(0),8).size=2;at<LONG>(mockSource(1),4)=1;
 CHECK(!connect()&&attached==12);
 CHECK(!connect()&&at<Array>(mockSource(2),8).size==1&&at<Array>(mockSource(3),8).size==1);
 at<Array>(mockSource(0),8).size=0;at<LONG>(mockSource(1),4)=0;
 CHECK(connect()&&attached==15);CHECK(connect());
 for(int i=0;i<4;i++)CHECK(at<Array>(mockSource(i),8).size==1);
 support.mismatch(0x533fa0);CHECK(support.unavailable==2&&support.events);
 support={};running=true;watching=false;events.clear();U raw=0;
 shot.process(&raw,0);CHECK(events.empty());watching=true;shot.process(&raw,0);CHECK(events.size()==1);
 for(int n=0;n<500;++n)push({4});
 CHECK(events.size()==256);cleanup();CHECK(events.empty()&&!watching&&!menuLayer.layer&&!vatsLayer.layer);
 panel.releaseGraphics();CHECK(!panel.sheet&&!panel.source.handle&&!panel.toastDst.handle);
 specialChecks(player());options={};deck={};panel.resetSession();
 puts("PASS co-save transitions, v2 migration, bad input, 360 draws, cooldown, source isolation, deduplication and cleanup");
}
