#pragma once
#include <windows.h>
#include <shlobj.h>
#include <intrin.h>
#include <atomic>
#include <mutex>
#include <cstdio>
#include <string>
#include <random>
#include "deck.h"
#include "abi.h"
#include "addresses.h"
using namespace std;
P base,values;
DWORD threadId;
template<class T=P>T& at(P a,P off=0){return *reinterpret_cast<T*>(a+off);}
#ifdef WD_TEST
P resolve(P r);
#else
P resolve(P r){return base+r;}
#endif
template<class R,class... A> R call(P r,A... args){return reinterpret_cast<R(*)(A...)>(resolve(r))(args...);}
template<class R,class... A> R virt(P obj,int i,A... args){return at<R(*)(P,A...)>(at(obj),8*i)(obj,args...);}
P player(){return at(base+0x32dd370);}
P ui(){return at(base+0x30e8930);}
U id(P form){return form?at<U>(form,0x14):0;}
P av(int offset){return at(values,offset);}
float readAV(P p,int offset){return virt<float>(p+88,1,av(offset));}
float maximum(P p,int off){return readAV(p,off)-virt<float>(p+88,7,2,av(off));}
void heal(P p,int off,float n){if(n>0)virt<void>(p+88,8,av(off),n);}
bool hostile(P a,P p){return a&&a!=p&&at<BYTE>(a,26)==65&&!(at<U>(a,0x2d0)&(1u<<26))&&call<bool>(0xc7bba0,a,p);}
bool human(U r){return r==0x13746||r==0xeafb6;}
bool robot(U r){return r==0xdfb33||r==0xd8417||r==0xae0b7||r==0xa563a||r==0x359f4;}
bool ordinary(U a){
 for(U i:{0xc1897,0x9221c,0x4ce87,0x1f66b,0x1f66a,0x1f279,0x1f278,0x1f276,0x1f673})if(i==a)return true;
 return false;
}
bool give(P p,U form,int count){
 P item=call<P>(0x311b80,form),empty=0;
 if(!item||id(item)!=form||count<=0)return false;
 // Nontrivial BSTSmartPointer passed indirectly on MS x64.
 virt<void>(p,0x7a,item,&empty,count,P(0),0);return true;
}
struct Array{P* data;U capacity,pad,size,pad2;
 bool valid()const{return size<=capacity&&capacity<100000&&(!capacity||data);}
};
struct Gun {P instance{};U ammo{},count{},capacity{};bool scope{};};
Gun equipment(P p){
 P proc=at(p,0x300),high=proc?at(proc,8):0;
 if(!high||at(high,0x280))return {};
 auto& list=at<Array>(high,0x288);
 if(!list.valid()||list.size>16)return {};
 for(U i=0;i<list.size;i++){
  P elem=P(list.data)+40*i,f=at(elem);
  if(!f||at<BYTE>(f,26)!=0x2b)continue;
  P w=at(elem,8);if(!w)w=f+0x198;
  if(at<BYTE>(w,0x137)!=9)continue;
  P data=at(elem,32),z=at(w,0x90);
  return {w,id(data?at(data,16):at(w,0x68)),data?at<U>(data,24):0,at<WORD>(w,0x130),
    z&&(at<U>(z,0x24)||at<float>(z,0x20)>=2)};
 }
 return {};
}
struct Config {
 int opacity=97;bool enabled=true;
 int key,scale,resume,pingKey,forceKey;
 COLORREF color;
 bool notify,debug,combat,diagnostics;
 bool load(const char* path=".\\Data\\F4SE\\Plugins\\WastelandDeck.ini"){
  auto get=[&](const char* s,const char*k,int v,int limit=1){return clamp(int(GetPrivateProfileIntA(s,k,v,path)),0,limit);};
  const char* g="General";
  key=get(g,"Hotkey",75,254);if(!key)key=75;
  scale=max(50,get(g,"Scale",100,130));resume=get(g,"TravelerResume",30,100);
  Deck::incoming=float(get(g,"BerserkerDamage",25,500));
  pingKey=get(g,"PingKey",VK_F8,254);forceKey=get(g,"ForceKey",VK_F9,254);
  diagnostics=get(g,"DiagnosticKeys",0)!=0;
  notify=get(g,"Notifications",1);debug=get(g,"Debug",0);combat=get(g,"AllowCombat",0);
  char buf[32];GetPrivateProfileStringA(g,"Color","74FFAC",buf,32,path);
  U rgb=strtoul(buf,nullptr,16);color=RGB(rgb>>16,rgb>>8,rgb);
  for(int i=1;i<=120;i++){
   char s[16];sprintf_s(s,"Card%d",i);auto& c=card[i];
   c.enabled=get(s,"Enabled",1);
   c.value=float(get(s,"Value",int(c.value),i==7?4096:500));
   c.extra=float(get(s,"Extra",int(c.extra),500));
   c.duration=float(get(s,"Duration",int(c.duration),3600));
   c.cooldown=float(get(s,"Cooldown",int(c.cooldown),86400));
   if(i>20){c.duration=min(60.f,c.duration);c.cooldown=max(c.duration+1,c.cooldown);}
   if(i==10||i==12||i==1)c.cooldown=max(c.cooldown,c.duration+1);
   if(i==18)c.extra=max(1.f,c.extra);
  }
  return get(g,"Enabled",1)!=0;
 }
} cfg;
void logLine(const char* msg){
#ifdef WD_TEST
 puts(msg);
#else
 wchar_t path[MAX_PATH]{};
 if(SHGetFolderPathW(nullptr,CSIDL_PERSONAL,nullptr,0,path)!=S_OK)return;
 FILE* f{};
 wchar_t file[MAX_PATH+64]{};
 if(swprintf_s(file,L"%ls\\My Games\\Fallout4\\F4SE\\WastelandDeck.log",path)<0)return;
 if(!_wfopen_s(&f,file,L"a")){
  fprintf(f,"%llu %s\n",GetTickCount64(),msg);fclose(f);
 }
#endif
}
template<typename... Args>void trace(const char* fmt,Args... args){
 char line[512];sprintf_s(line,fmt,args...);logLine(line);
}
struct Support{
 unsigned unavailable{}; // one bit per event source in connect()
 bool level=true,input=true,notice=true,combat=true,stats=true,events=true,heap=true,shot=true,anim=true,flee=true,items=true;
 bool hook[4]{true,true,true,true};
 void mismatch(P r){
  switch(r){
  case 0x531490:unavailable|=1;break;
  case 0x533fa0:unavailable|=2;break;
  case 0x5318a0:unavailable|=4;break;
  case 0x530110:unavailable|=8;break;
  case 0xc633e0:level=false;break;
  case 0xa37270:notice=false;break;
  case 0x16688c0:case 0x166a620:case 0x166a7b0:case 0x166ad20:input=false;break;
  case 0x263440:case 0xceb350:case 0xcc9ab0:case 0xcc9e00:stats=false;break;
  case 0xd8a8e0:combat=false;break;
  case 0xc7aa20:items=false;break;
  case 0x311b80:items=anim=false;break;
  case 0xc80680:flee=false;break;
  case 0x167dd20:case 0x8190f0:anim=false;break;
  case 0x1e02a0:case 0x1657de0:case 0x1658240:heap=false;break;
  case 0xcb1550:case 0xcb1777:hook[2]=false;break;
  case 0x6cd730:case 0x6cd805:shot=false;break;
  default:events=false;break;
  }
 }
} support;
bool validate(const wchar_t* path=L"Data/F4SE/Plugins/version-1-11-240-0.bin"){
 support={};
 FILE* f{};int err=_wfopen_s(&f,path,L"rb");
 if(err){trace("[INIT] DB open failed errno=%d",err);return false;}
 P n{},pair[2];bool ok=fread(&n,8,1,f)&&n>0&&n<2000000;
 bool seen[size(addresses)]{};
 for(P i=0;ok&&i<n;i++){
  if(fread(pair,16,1,f)!=1){ok=false;break;}
  for(size_t j=0;j<size(addresses);j++){
   auto a=addresses[j];if(a.id!=pair[0])continue;
   if(seen[j]||a.rva!=pair[1]){
    trace("[INIT] DB mismatch ID=%llu expected=%llX got=%llX duplicate=%d",a.id,a.rva,pair[1],int(seen[j]));ok=false;
   }
   seen[j]=true;break;
  }
 }
 fclose(f);
 if(!ok){trace("[INIT] invalid DB code=13 count=%llu",n);return false;}
 for(size_t i=0;i<size(addresses);i++){
  auto a=addresses[i];
  if(!seen[i]){trace("[INIT] missing ID=%llu code=1168",a.id);return false;}
  if(a.signature&&fingerprint(base+a.rva)!=a.signature){
   trace("[COMPAT] function ID=%llu RVA=%llX expected=%llX actual=%llX feature isolated",a.id,a.rva,a.signature,fingerprint(base+a.rva));
   support.mismatch(a.rva);
  }
 }
 for(size_t i=0;i<size(virtuals);i++){
  auto a=virtuals[i];
  if(at(base+a.id)!=base+a.rva||fingerprint(base+a.rva)!=a.signature){
   trace("[COMPAT] slot=%llX expected=%llX actual=%llX signature=%llX expectedSig=%llX",a.id,base+a.rva,at(base+a.id),fingerprint(base+a.rva),a.signature);
   if(i<4)support.hook[i]=false;else support.mismatch(a.rva);
  }
 }
 if(fingerprint(base+0x6cd805)!=0x46256fe900ff5370ULL){trace("[COMPAT] shot RVA=6CD805 fingerprint=%llX",fingerprint(base+0x6cd805));support.shot=false;}
 if(fingerprint(base+0xcb1777,3)!=0xf87df91be38bc21eULL){trace("[COMPAT] sprint RVA=CB1777 fingerprint=%llX",fingerprint(base+0xcb1777,3));support.hook[2]=false;}
 trace("[INIT] DB matched %zu IDs input=%d notice=%d stats=%d combat=%d events=%d heap=%d",size(addresses),support.input,support.notice,support.stats,support.combat,support.events,support.heap);
 return true;
}
// Release input only while this exact layer is still owned by the current manager.
struct Layer {
 P manager{},layer{};U flags{},other{};
 bool owns(){
  if(!layer||!manager||manager!=at(base+0x30e88b0))return false;
  auto& a=at<Array>(manager,0x148);
  if(a.valid())for(U i=0;i<a.size;i++)if(a.data[i]==layer)return at<U>(layer)==i;
  return false;
 }
 void release(){
  if(owns()){
   U k=at<U>(layer);
   if(flags)call<bool>(0x166a620,manager,k,flags,true,3);
   if(other)call<bool>(0x166a7b0,manager,k,other,true,3);
   call<U>(0x166ad20,layer);
  }
  *this={};
 }
 bool set(U f,U o){
  if(owns()&&flags==f&&other==o)return true;
  release();manager=at(base+0x30e88b0);
  if(!manager||at<BYTE>(manager,0x178))return false;
  if(!call<bool>(0x16688c0,manager,&layer,"WastelandDeck")||!owns()){release();return false;}
  flags=f;other=o;U k=at<U>(layer);
  call<bool>(0x166a620,manager,k,f,false,3);
  call<bool>(0x166a7b0,manager,k,o,false,3);
  auto& layers=at<Array>(manager,0x130);
  if(!layers.valid()||k>=layers.size||(U(layers.data[k])&f)||(U(layers.data[k]>>32)&o)){
   release();return false;
  }
  return true;
 }
} menuLayer,vatsLayer;
TimeScale clockScale;
void speed(float factor){
 if(factor>=1&&!clockScale.owned){clockScale.yielded=false;return;}
 auto& cur=at<float>(base+0x2f4ba38);auto& goal=at<float>(base+0x2f4ba3c);
 clockScale.update(factor,cur,goal,[&](float v){cur=goal=v;});
}
bool subscribe(P rva,void* sink){
 P src=call<P>(rva);if(!src)return false;
 auto& lock=at<LONG>(src,4);
 if(InterlockedCompareExchange(&lock,1,0))return false;
 at<U>(src)=GetCurrentThreadId();
 auto& a=at<Array>(src,8);bool done=false;
 if(!at<BYTE>(src,0x50)&&a.valid()){
  for(U i=0;i<a.size;i++)if(a.data[i]==P(sink))done=true;
  if(support.heap&&!done&&a.size==a.capacity){
   P heap=call<P>(0x1e02a0);
   P* data=heap?call<P*>(0x1657de0,heap,P(a.size+8)*8,0u,false):nullptr;
   if(data){
    if(a.size)memcpy(data,a.data,a.size*8ull);
    auto old=a.data;a.data=data;a.capacity+=8;
    if(old)call<void>(0x1658240,heap,old,false);
   }
  }
  if(!done&&a.size<a.capacity){a.data[a.size++]=P(sink);done=true;}
 }
 at<U>(src)=0;InterlockedExchange(&lock,0);return done;
}
