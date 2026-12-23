#define WD_TEST
#include "plugin.cpp"
#include <map>
#include <vector>
int assertions;
#define CHECK(x) do{++assertions;if(!(x)){fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);exit(1);}}while(false)
bool nearVal(float a,float b){return abs(a-b)<.0001f;}
map<P,float> avs,limits;
map<U,int> inventory;
P dummy[8]{};
P enemy{};int fled{},staggered{};
P lookup(U i){if(enemy&&i==300)return enemy;at<U>(P(dummy),20)=i;return P(dummy);}
void addItem(P,P item,P*,int n,P,int){inventory[id(item)]+=n;}
float getVal(P,P value){return avs[value];}
float getMod(P,int,P value){return avs[value]-limits[value];}
void restoreVal(P,P val,float n){avs[val]=min(limits[val],avs[val]+n);}
void modify(P,int,P val,float n){avs[val]+=n;}
bool no(P){return false;}
bool sprinting(P){return true;}
float dmg(P,P,float d){return d;}
void added(P,P){}
bool isEnemy(P a,P){return a==enemy;}
void fleeMock(P a,P,bool,bool,bool,P,P,float,float){CHECK(a==enemy);fled++;}
void intern(P* out,const char*,bool){*out=123;}
bool graph(P,P*,float){return true;}
bool animate(P,P*){staggered++;return true;}
#include "hotfix_checks.h"
P mockSource(int i){return base+0x30000+i*0x100;}
template<int I>P getSource(){return mockSource(I);}
P resolve(P r){
 switch(r){
 case 0x531490:return P(getSource<0>);
 case 0x533fa0:return P(getSource<1>);
 case 0x5318a0:return P(getSource<2>);
 case 0x530110:return P(getSource<3>);
 case 0x16688c0:return P(allocateMock);
 case 0x166a620:return P(inputMock);
 case 0x166a7b0:return P(otherMock);
 case 0x166ad20:return P(releaseMock);
 case 0x167dd20:return P(intern);
 case 0x8190f0:return P(graph);
 case 0xc7bba0:return P(isEnemy);
 case 0xc80680:return P(fleeMock);
 case 0x311b80:return P(lookup);
 case 0xcc93d0:return P(getVal);
 case 0xd75170:return P(dmg);
 case 0xd7ec40:return P(added);
 default:CHECK(false);return 0;
 }
}
Save disk;
bool written;
bool writeRec(U t,U v,const void* data,U n){CHECK(t==uid&&v==4&&n==sizeof disk);memcpy(&disk,data,n);return written=true;}
bool nextRec(U* t,U* v,U* n){*t=uid;*v=4;*n=sizeof disk;return exchange(written,false);}
U readRec(void* d,U n){memcpy(d,&disk,n);return n;}
#include "expansion_checks.h"
#include "growth_tests.h"
#include "beta_checks.h"
void preview(){
 HDC dc=CreateCompatibleDC(nullptr);BITMAPINFO info{};
 info.bmiHeader={sizeof(BITMAPINFOHEADER),1440,810,1,32,BI_RGB};
 void* pixels{};auto b=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&pixels,nullptr,0);
 CHECK(b&&pixels);auto old=SelectObject(dc,b);cfg.color=RGB(116,255,172);
 deck={};for(int i:{1,4,6,8,10,13,17,18})deck.toggle(i);
 for(int i=1;i<=120;i++){panel.choose(i);panel.draw(dc);}
 benchmark(base+4096,base+4096+0x2000,dc);
 deck={};for(int i:{1,4,6,8,10,13,17,18})deck.toggle(i);
 panel.choose(1);panel.draw(dc);GdiFlush();
 FILE* f{};fopen_s(&f,"preview.bmp","wb");CHECK(f);
 BITMAPFILEHEADER hdr{0x4d42,54+1440*810*4,0,0,54};
 fwrite(&hdr,1,14,f);fwrite(&info.bmiHeader,1,40,f);fwrite(pixels,4,1440*810,f);fclose(f);
 options.free=false;deck={};deck.growth.credits=3;deck.growth.offer[0]=23;deck.growth.offer[1]=119;deck.growth.offer[2]=51;
 panel.dialog=1;panel.pick=1;panel.draw(dc);GdiFlush();
 fopen_s(&f,"reward.bmp","wb");CHECK(f);
 fwrite(&hdr,1,14,f);fwrite(&info.bmiHeader,1,40,f);fwrite(pixels,4,1440*810,f);fclose(f);
 SelectObject(dc,old);DeleteObject(b);DeleteDC(dc);
}
int wmain(int argc,wchar_t** argv){options.free=true;
 SetErrorMode(SEM_NOGPFAULTERRORBOX);static vector<unsigned char> image(0x3400000);base=P(image.data());
 if(argc==2&&!wcscmp(argv[1],L"--settings")){
  syncSettings(true);
  CHECK(cfg.enabled&&!cfg.diagnostics&&cfg.key=='Z'&&cfg.opacity==72&&cfg.scale==85);
  CHECK(options.width==5&&options.capacity(0)==2&&options.per==2&&options.reroll);
  CHECK(!card[21].enabled&&card[22].value==90&&card[22].duration==3);
  CHECK(!options.free&&!deck.toggle(22));
  deck.growth.owned[21]=deck.growth.owned[22]=1;
  CHECK(!deck.toggle(21)&&deck.toggle(22));
  puts("PASS isolated MCM override, slot limits, disabled card and effect multiplier");
  return 0;
 }
 if(argc==4&&!wcscmp(argv[1],L"--verify")){
  localValidation(argv[2],argv[3]);return 0;
 }
 if(argc==2&&!wcscmp(argv[1],L"--window")){windowTest();return 0;}
 CHECK(argc==2);auto dll=LoadLibraryW(argv[1]);CHECK(dll);
 auto md=(Metadata*)GetProcAddress(dll,"F4SEPlugin_Version");
 CHECK(md&&md->versions[0]==runtime&&!strcmp(md->name,"WastelandDeck"));
 CHECK(md&&!strcmp(md->author,"sgim2890-creator"));
 auto init=(bool(*)(const API*))GetProcAddress(dll,"F4SEPlugin_Load");API wrong{};CHECK(init&&!init(&wrong));FreeLibrary(dll);
 for(int i=1;i<=120;i++){
  deck={};CHECK(!deck.toggle(i,true)&&deck.toggle(i)&&deck.on(i));
  CHECK(deck.slots[slot[group(i)]]==U(i));
  CHECK(deck.trigger(i));deck.advance(.2f);float rem=deck.cd[i];
  CHECK(deck.toggle(i)&&!deck.on(i)&&deck.toggle(i)&&deck.cd[i]==rem&&!deck.active[i]);
  if(rem)CHECK(!deck.trigger(i));
 }
 deck={};for(int i:{1,2,3,8,9,13,14,18})CHECK(deck.toggle(i));
 for(int i:{4,10,15,19,0,21})CHECK(!deck.toggle(i));
 deck.trigger(1);deck.advance(2);deck.depleted=1;publish();
 Serial serial{};serial.write=writeRec;serial.next=nextRec;serial.read=readRec;
 save(&serial);revert(&serial);frame(.01f);CHECK(!deck.on(1));
 load(&serial);frame(.01f);CHECK(deck.on(1)&&deck.on(18)&&deck.depleted&&deck.cd[1]==13&&!deck.active[1]);
 disk.slots[1]=1;disk.slots[2]=99;disk.slots[3]=13;disk.cd[1]=NAN;
 deck.restore(disk);CHECK(!deck.slots[1]&&!deck.slots[2]&&!deck.slots[3]&&!deck.cd[1]);
 threadId=GetCurrentThreadId();playable=running=true;
 P p=base+4096,c=p+0x2000,table=c+0x1000;
 at(base+0x32dd370)=p;at(p)=at(p,88)=at(p,0x128)=table;
 at(table,8)=P(getVal);at(table,56)=P(getMod);at(table,64)=P(restoreVal);at(table,48)=P(modify);
 at(table,0xfe*8)=P(no);at(table,0x7a*8)=P(addItem);at(table,31*8)=P(sprinting);
 values=table+0x2000;for(int i=0;i<0x400;i+=8)at(values,i)=i;
 avs[8]=limits[8]=100;avs[0xd8]=limits[0xd8]=100;
 auto& cur=at<float>(base+0x2f4ba38);auto& goal=at<float>(base+0x2f4ba3c);
 cur=goal=.85f;deck={};deck.toggle(1);deck.toggle(12);deck.trigger(1);deck.trigger(12);
 speed(deck.slow(true));CHECK(nearVal(cur,.255f));speed(1);CHECK(cur==.85f);
 speed(.3f);cur=goal=.55f;speed(1);CHECK(cur==.55f);
 Gun round{1,99,1,10};CHECK(shotMultiplier(round,round)==3);
 Gun prior=round;round.count=0;CHECK(shotMultiplier(round,prior)==3);
 round.count=2;CHECK(shotMultiplier(round,prior)==1);
 round.count=1;round.capacity=1;CHECK(shotMultiplier(round,prior)==1);
 round.capacity=10;round.instance=2;CHECK(shotMultiplier(round,prior)==1);
 deck={};deck.toggle(10);avs[0xd8]=15;
 CHECK(damageHook(p,0xd8,-20)==-14&&damageHook(p,0xd8,-9)==0);
 deck.advance(3);CHECK(damageHook(p,0xd8,-20)==-20);
 deck={};deck.toggle(11);deck.toggle(16);CHECK(deck.sprintCost(.24f,true)==0&&deck.sprintCost(.25f,true)==1&&deck.sprintCost(1,false)==.5f);
 deck={};deck.toggle(20);state.hp=.2f;avs[0x238]=100;avs[0x290]=1;
 CHECK(valueHook(p+88,0x238)==125&&nearVal(valueHook(p+88,0x290),1.4f)&&damageHook(p,0xd8,-8)==-10);
 deck={};for(int i:{3,4,6,9,8,13,15,19})deck.toggle(i);
 card[15].extra=100;avs[0x298]=1;avs[0x2b0]=100;
 push({1,99,0x13746});push({1,99,0x13746});push({2,99,0,0x1f276,1});push({6});
 tick(p,c,.01f,15,100);avs[8]=0;tick(p,c,.1f,15,100);
 CHECK(avs[0xd8]==35&&inventory[15]>=3&&inventory[15]<=10&&inventory[0x1f276]==5);
 CHECK(deck.healing(35,100,600)>4.99f&&deck.healing(40,100,600)==0);
 CHECK(valueHook(p+88,0x298)==1.5f&&nearVal(valueHook(p+88,0x238),120)&&valueHook(p+88,0x2b0)==300);
 tick(p,c,31,35,100);CHECK(!deck.active[8]&&!deck.cd[8]);
 P fx=values+0x500;at(fx,0x50)=fx+256;at(fx+256,16)=fx+512;at<U>(fx+512,20)=0x21ddb8;
 at(fx,0x48)=fx+640;at<U>(fx+640,20)=0x23736;at<float>(fx,128)=40;effectHook(p+0x110,fx);CHECK(at<float>(fx,128)==10);
 deck={};deck.toggle(14);deck.toggle(17);card[17].value=100;limits[0x118]=100;
 push({17});push({1,42,0xa563a});tick(p,c,.1f,35,100);tick(p,c,.1f,35,100);
 CHECK(avs[0x118]==100&&inventory[0x731a4]+inventory[0x6907c]+inventory[0x6907a]==1);
 CHECK(!ordinary(0x75fe4)&&!ordinary(0)&&ordinary(0x1f276));
 deck={};deck.toggle(5);deck.toggle(12);tick(p,c,2.1f,19,100);CHECK(state.window==3&&deck.active[12]==4);
 P cell=base+0x18000,npcTable=cell+0x1000;enemy=cell+0x2000;
 at(p,0xb8)=at(enemy,0xb8)=cell;at(enemy)=npcTable;at(npcTable,0xf8*8)=P(fleeMock);
 at<BYTE>(enemy,26)=65;at<U>(enemy,20)=300;at(enemy,0x48)=npcTable+0x900;at(npcTable,0x908)=P(animate);
 P refs[]{p,enemy};at<Array>(cell,0x70)={refs,2,0,2,0};
 deck.toggle(7);tick(p,c,2.1f,90,100);push({2,300,0x13746,0x1f276,0,0});tick(p,c,.1f,90,100);
 CHECK(staggered==1&&deck.cd[5]==10);
 reward(p,{1,50},{2,50,0,0,0,1<<18},100);CHECK(fled==1&&deck.cd[7]==20);
 frighten(p);CHECK(fled==2);at<U>(enemy,0x2d0)=1u<<26;frighten(p);CHECK(fled==2);
 deck={};deck.toggle(1);deck.toggle(18);cfg.resume=30;speed(1);
 P mgr=fx+1024,layer=mgr+1024;at(base+0x30e88b0)=mgr;at(layer,16)=layer;
 at<Array>(mgr,0x148)={(P*)(layer+16),1,0,1,0};vatsLayer={mgr,layer,2048,16};
 P proc=layer+512,high=proc+128,item=high+1024,w=item+128;
 at(p,0x300)=proc;at(proc,8)=high;at<Array>(high,0x288)={(P*)item,1,0,1,0};
 at(item)=w;at<BYTE>(w,26)=43;at(item,8)=w+128;at<BYTE>(w+128,0x137)=9;
 at<BYTE>(p,0xe01)=4;at<U>(p,0x134)=(6<<14)|6;avs[8]=100;
 tick(p,c,.25f,80,100);CHECK(deck.active[1]==3&&avs[8]==98&&nearVal(cur,.55f*.3f));
 avs[8]=1;tick(p,c,.25f,80,100);CHECK(deck.depleted&&avs[8]==0);
 avs[8]=29;tick(p,c,.25f,80,100);CHECK(avs[8]==29);avs[8]=30;tick(p,c,.25f,80,100);CHECK(avs[8]==28);
 at<U>(p,0x134)=0;tick(p,c,.1f,80,100);CHECK(cur==.55f&&!deck.active[1]);
 expansionChecks(p);growthTests();options.free=true;preview();betaChecks();printf("PASS %d checks\n",assertions);
}
