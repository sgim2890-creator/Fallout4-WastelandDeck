#include <chrono>
template<class F>void measure(const char* name,int loops,F f){
 double times[5];
 for(auto& t:times){
  auto a=std::chrono::steady_clock::now();
  for(int j=0;j<loops;j++)f(j);
  t=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-a).count()/loops;
 }
 std::sort(times,times+5);printf("BENCH %s median %.1f ns\n",name,times[2]);
}
void benchmark(P p,P c,HDC dc){
 deck={};state={};at<U>(p,0x134)=0;
 for(int i:{1,2,4,8,9,13,14,20})deck.toggle(i);
 measure("tick8",100000,[&](int){tick(p,c,.016f,80,100);publish();});
 measure("draw",20,[&](int j){panel.choose(1+j%7);panel.draw(dc);GdiFlush();});
#ifdef WD_EXPANSION
 panel.choose(1);panel.compose(dc);
 measure("cursor",20,[&](int j){panel.x=680+j;panel.compose(dc);GdiFlush();});
 deck={};
 for(int i:{22,23,24,49,53,70,71,90})deck.toggle(i);
 measure("expanded8",100000,[&](int){tick(p,c,.016f,80,100);publish();});
#endif
}
