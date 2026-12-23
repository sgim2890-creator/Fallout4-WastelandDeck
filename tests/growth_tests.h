void growthTests(){
 options={};deck={};auto& g=deck.growth;
 CHECK(!deck.toggle(1)&&g.observe(1,81)&&!g.ready());
 CHECK(g.observe(5,23)&&g.credits==4&&!g.observe(5,45));
 CHECK(g.deal()&&g.sizeOffer()==3&&!g.deal(true));
 U a=g.offer[0],b=g.offer[1],c=g.offer[2];CHECK(a!=b&&a!=c&&b!=c);
 Serial ser{};ser.write=writeRec;ser.read=readRec;ser.next=nextRec;
 publish();save(&ser);reset();load(&ser);deck.restore(pending);
 CHECK(g.credits==4&&g.offer[0]==a&&g.offer[1]==b&&g.offer[2]==c);
 CHECK(g.take(0)&&!g.take(0)&&g.credits==3&&deck.toggle(a));
 options.free=true;CHECK(g.unlocked(b)&&!g.owned[b]);options.free=false;
 options.width=5;options.reroll=true;CHECK(g.deal()&&g.sizeOffer()==5&&g.deal(true)&&!g.deal(true));
 for(U i:g.offer)CHECK(i&&i!=a);
 g={};fill_n(g.owned+1,118,static_cast<unsigned char>(1));g.grant(10);CHECK(g.credits==2&&g.deal()&&g.sizeOffer()==2);
 CHECK(g.take(1)&&g.deal()&&g.sizeOffer()==1&&g.take(0)&&!g.ready()&&!g.deal());
 V3 legacy{};legacy.slots[7]=120;legacy.slots[0]=5;
 memcpy(&disk,&legacy,sizeof legacy);written=true;
 ser.next=[](U* t,U* v,U* n){*t=uid;*v=3;*n=sizeof(V3);return exchange(written,false);};
 load(&ser);deck.restore(pending);CHECK(deck.on(5)&&deck.on(120)&&g.collected()==2);
 CHECK(g.observe(10,23)&&g.credits==7&&!g.observe(10,23));
 options={};deck={};panel.resetSession();
}
