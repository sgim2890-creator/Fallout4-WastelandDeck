#pragma once
struct GrowthOptions {
 bool enabled=true,free=false,retro=true,automatic=true,reroll=false,motion=true;
 int per=1,width=3,special=25,initial=0,rerolls=1,limit[4]={3,2,2,1};
 int font=100,position=0,seconds=2,grant=1;
 int capacity(int g)const{return limit[g];}
 int total()const{return limit[0]+limit[1]+limit[2]+limit[3];}
} options;
// high-water level plus a saved offer and PRNG. Only take() consumes a
// credit. Free access deliberately never writes to the ownership array.
struct Growth {
 U level{},credits{},offer[5]{},spent{},seed{};
 unsigned char owned[121]{},fresh[121]{};
 int collected()const{return int(std::count(owned+1,owned+121,1));}
 bool unlocked(U i)const{return i&&i<=120&&(owned[i]||options.free);}
 bool eligible(U i)const{return i&&i<=120&&!owned[i]&&card[i].enabled;}
 int sizeOffer()const{int n=0;while(n<5&&offer[n])++n;return n;}
 void clear(){std::fill_n(offer,5,0u);}
 void sanitize(){
  if(level>65535)level=0; // outside the range of the engine level query
  for(int i=1;i<=120;i++){owned[i]=!!owned[i];fresh[i]=owned[i]&&fresh[i];}
  credits=std::min(credits,U(120-collected()));spent=credits?std::min(spent,20u):0;
  int n=0;
  for(U i:offer)if(eligible(i)&&std::find(offer,offer+n,i)==offer+n&&credits)offer[n++]=i;
  std::fill(offer+n,offer+5,0u);
 }
 void grant(U n){credits=std::min(U(120-collected()),credits+std::min(n,120u));}
 bool observe(U current,U entropy){
  if(!current||current>65535||current<=level)return false;
  if(!seed)seed=entropy?entropy:13;
  U old=level;level=current;
  if(options.enabled){
   U earned=old?(current-old)*options.per:options.initial+(options.retro?(current-1)*options.per:0);
   if(!old)earned-=std::min(earned,U(collected()));
   grant(earned);
  }
  return true;
 }
 U random(U n){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed%n;}
 bool ready()const{return options.enabled&&!options.free&&credits;}
 bool deal(bool again=false){
  if(!ready())return false;
  if(again&&(!options.reroll||spent>=U(options.rerolls)))return false;
  if(!again&&offer[0])return true;
  U pool[2][120]{},counts[2]{},old[5];std::copy_n(offer,5,old);
  for(U i=1;i<=120;i++)if(eligible(i)){
   int t=group(i)==3;pool[t][counts[t]++]=i;
  }
  if(!counts[0]&&!counts[1])return false;
  if(again&&counts[0]+counts[1]<=U(sizeOffer()))return false;
  clear();if(!seed)seed=13;
  for(int j=0;j<options.width&&(counts[0]||counts[1]);j++){
   int t=random(100)<U(options.special);
   if(!counts[t])t=1-t;
   U k=random(counts[t]);offer[j]=pool[t][k];pool[t][k]=pool[t][--counts[t]];
  }
  if(again){
   ++spent;
   bool same=true;for(U i:offer)if(i&&std::find(old,old+5,i)==old+5)same=false;
   if(same)for(int t=0;t<2;t++)if(counts[t]){offer[0]=pool[t][random(counts[t])];break;}
  }
  return true;
 }
 bool take(int j){
  if(!ready()||j<0||j>=5||!eligible(offer[j]))return false;
  owned[offer[j]]=fresh[offer[j]]=1;--credits;spent=0;clear();return true;
 }
};
struct Save:V3 { Growth growth{}; };
