#pragma once
#include "effects.h"
#include "icons.h"
#include <dwmapi.h>
#include <shellapi.h>
// All interactive work runs on the owning game thread. An invisible or
// unconfirmed overlay must never pause gameplay. The canvas is 1440 x 810.
struct Panel {
 HWND wnd{},game{};HHOOK hook{};
 int category=0,selected=1,x=680,y=345,dx{},dy{},wheel{};
 bool previous[256]{},dirty=true;
 P paused{};POINT last{};bool raw{},have{};ULONGLONG rawWheel{};
 wstring hint;
 RECT bounds{};
 COLORREF ink{},dark=RGB(5,20,18),muted=RGB(136,179,158);
 const wchar_t* categories[4]={L"전투",L"생존",L"보조",L"특수"};
 COLORREF colors[4]={RGB(255,185,105),RGB(119,241,175),RGB(111,214,243),RGB(215,173,255)};
 bool edge(int k,bool down){bool pressed=down&&!previous[k];previous[k]=down;return pressed;}
 bool key(int k){return edge(k,GetAsyncKeyState(k)<0);}
 bool previewOnly{},forced{},renderError{};
 ULONGLONG openedAt{};
 static LRESULT CALLBACK mouse(int code,WPARAM w,LPARAM l);
 bool fail(const char* op,DWORD code){
  trace("[UI] failed op=%s code=%lu",op,code);return false;
 }
 bool init(){
  if(wnd&&IsWindow(wnd))return true;
  WNDCLASSW wc{};wc.lpfnWndProc=DefWindowProcW;wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=L"WD_011_GDI";
  if(!RegisterClassW(&wc)&&GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)return fail("RegisterClass",GetLastError());
  wnd=CreateWindowExW(WS_EX_LAYERED|WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW|WS_EX_TRANSPARENT,wc.lpszClassName,L"",WS_POPUP,
     0,0,1,1,nullptr,nullptr,wc.hInstance,nullptr);
  if(!wnd)return fail("CreateWindowEx",GetLastError());
  if(cfg.debug)trace("[INIT] UI initialized hwnd=%p thread=%lu",wnd,GetCurrentThreadId());return true;
 }
 bool create(HWND h){
  if(!init())return false;
  if(!IsWindowVisible(h)||IsIconic(h))return fail("game hidden",ERROR_INVALID_WINDOW_HANDLE);
  game=h;
  RECT r{};POINT p{};
  if(!GetClientRect(h,&r)||!ClientToScreen(h,&p))return fail("client bounds",GetLastError());
  float f=min(r.right/1440.f,r.bottom/810.f)*min(cfg.scale,100)*.01f;
  int width=int(1440*f),height=int(810*f);
  int left=p.x+(r.right-width)/2,top=p.y+(r.bottom-height)/2;
  bounds={left,top,left+width,top+height};
  if(width<360||height<200||!MonitorFromRect(&bounds,MONITOR_DEFAULTTONULL))return fail("offscreen/size",ERROR_INVALID_DATA);
  return true;
 }
 void close(const char* reason="key"){
  if(hook){UnhookWindowsHookEx(hook);hook=nullptr;}
  if(wnd)ShowWindow(wnd,SW_HIDE);
  if(paused&&paused==ui()&&at<U>(paused,0x1e0))--at<U>(paused,0x1e0);
  paused=0;menuLayer.release();
  if(menu&&cfg.debug)trace("[UI] Menu closed reason=%s elapsed=%llu ms",reason,GetTickCount64()-openedAt);
  pick=-1;dialog=won=0;edit=0;buffer.clear();menu=false;previewOnly=forced=false;hint.clear();toast={};
 }
 bool visible(){
  RECT r{};return IsWindowVisible(wnd)&&GetWindowRect(wnd,&r)&&EqualRect(&bounds,&r)&&
    MonitorFromRect(&r,MONITOR_DEFAULTTONULL)&&IsWindowVisible(game)&&!IsIconic(game);
 }
 bool composited(){
  DWORD cloaked=0;
  HRESULT hr=DwmFlush();
  if(FAILED(hr))return fail("DwmFlush",DWORD(hr));
  hr=DwmGetWindowAttribute(wnd,DWMWA_CLOAKED,&cloaked,sizeof(cloaked));
  if(FAILED(hr)||cloaked)return fail("DWM cloaked/unavailable",FAILED(hr)?DWORD(hr):ERROR_NOT_READY);
  if(!visible()||!(GetWindowLongPtrW(wnd,GWL_EXSTYLE)&WS_EX_TOPMOST))return fail("layer not visible/topmost",ERROR_NOT_READY);
  return true;
 }
 bool focused(HWND h){
#ifdef WD_TEST
  return IsWindow(h);
#else
  return GetForegroundWindow()==h;
#endif
 }
 void open(HWND h,bool force){
  if(menu)return;
  refresh();
  if(GetCurrentThreadId()!=threadId||!focused(h)){fail("thread/focus",ERROR_INVALID_STATE);return;}
  forced=force;cached=false;dirty=true;toast={};hint.clear();previewOnly=!support.input;
  if(!render(h,true)){close("first frame failed");return;}
  QUERY_USER_NOTIFICATION_STATE mode{};
  if(SUCCEEDED(SHQueryUserNotificationState(&mode))&&mode==QUNS_RUNNING_D3D_FULL_SCREEN){
   logLine("[UI] exclusive D3D mode; preview only code=50");previewOnly=true;
  }
  if(!previewOnly){
   if(!menuLayer.set(0xfff,0x7ff)){fail("input layer",ERROR_NOT_READY);previewOnly=true;}
   else if((at<U>(menuLayer.manager,0x120)&0x841)||(at<U>(menuLayer.manager,0x124)&0x30)){
    trace("[UI] forced controls user=%X other=%X code=170",at<U>(menuLayer.manager,0x120),at<U>(menuLayer.manager,0x124));previewOnly=true;
   }
  }
  if(previewOnly){
   menuLayer.release();
   if(!force)fail("unsafe input lock; nonblocking preview",ERROR_BUSY);
   locked=true;hint=L"입력 잠금 불가 · 미리보기 · 4초 후 종료";cached=false;dirty=true;
  }else{
   P u=ui();
   if(!u||at<U>(u,0x1e0)||!visible()||!focused(h)){fail("state changed",ERROR_CANCELLED);close("state");return;}
   hook=SetWindowsHookExW(WH_GETMESSAGE,mouse,nullptr,GetCurrentThreadId());
   if(!hook)trace("[UI] mouse hook failed code=%lu keyboard active",GetLastError());
   paused=u;++at<U>(paused,0x1e0);
  }
  menu=true;openedAt=GetTickCount64();
  if(cfg.debug)trace("[UI] Menu opened mode=%s",previewOnly?"preview":"interactive");
  dx=dy=wheel=0;raw=have=false;
  for(int i=1;i<256;i++)previous[i]=GetAsyncKeyState(i)<0;
 }
 int cursorX{},cursorY{};
 bool cached{};HDC sheet{};HBITMAP bitmap{};HGDIOBJ prior{};
 bool battle{},sorted{};
 int filter{},bank{},edit{},ids[120]{},count{},pos{},start{};
 wstring query,buffer;
 HFONT fonts[2][2][64]{};
 void releaseGraphics(){
  if(sheet){if(prior&&prior!=HGDI_ERROR)SelectObject(sheet,prior);DeleteDC(sheet);}
  if(bitmap)DeleteObject(bitmap);
  sheet=nullptr;bitmap=nullptr;prior=nullptr;dc=nullptr;
  for(auto s:{&source,&target,&scaled,&toastSrc,&toastDst})s->release();
  for(auto& f:fonts)for(auto& b:f)for(auto& h:b)if(h){DeleteObject(h);h=nullptr;}
  partial=cached=false;dirty=true;
 }
 ~Panel(){releaseGraphics();}
 void refresh(){
  partial=false;count=0;pos=0;
  for(int i=1;i<=120;i++){
   if(group(i)!=category||(filter==1&&!deck.on(i))||(filter==2&&!deck.fav[i])||(filter==3&&!deck.growth.owned[i]))continue;
   if(!query.empty()&&to_wstring(i).find(query)==wstring::npos&&!wcsstr(card[i].name,query.c_str())&&!wcsstr(card[i].info,query.c_str())&&!StrMatch(card[i].english))continue;
   ids[count++]=i;
  }
  if(sorted)sort(ids,ids+count,[](int a,int b){return wcscmp(card[a].name,card[b].name)<0;});
  for(int j=0;j<count;j++)if(ids[j]==selected)pos=j;
  selected=count?ids[pos]:0;start=min(pos/9*9,max(0,count-9));cached=false;dirty=true;
 }
 bool StrMatch(const wchar_t* t){return FindStringOrdinal(FIND_FROMSTART,t,-1,query.c_str(),-1,TRUE)>=0;}
 void choose(int n){selected=n;category=group(n);hint.clear();refresh();}
 void toggle(){
  if(!selected)return;
  if(!deck.growth.unlocked(selected)){hint=L"카드를 먼저 획득하세요";invalidate();return;}
  deck.growth.fresh[selected]=0;
  hint=deck.toggle(selected,locked)?L"":locked?L"전투 중 교체 불가":!card[selected].enabled?L"설정에서 비활성화됨":L"같은 계열의 빈 슬롯이 없습니다";
  refresh();
 }
 void input(){
  cached=false;dirty=true;
  if(key(VK_ESCAPE)){edit=0;return;}
  if(key(VK_RETURN)){
   if(edit==1){query=buffer;refresh();}
   else wcscpy_s(deck.names[bank],buffer.c_str());
   edit=0;return;
  }
  if(key(VK_BACK)&&!buffer.empty())buffer.pop_back();
  if(key(VK_SPACE))buffer+=L" ";
  for(int k='0';k<='Z';k++)if((k<='9'||k>='A')&&key(k)){
   if(k=='V'&&GetAsyncKeyState(VK_CONTROL)<0){
    if(OpenClipboard(nullptr)){
     HANDLE h=GetClipboardData(CF_UNICODETEXT);
     if(h){auto t=(const wchar_t*)GlobalLock(h);if(t){buffer.assign(t,wcsnlen_s(t,min<size_t>(GlobalSize(h)/2,16)));GlobalUnlock(h);}}
     CloseClipboard();
    }
   }else buffer+=wchar_t(k);
  }
  if(buffer.size()>16)buffer.resize(16);
 }
 int dialog{},pick=-1,command{},won{};
 bool pendingPick{},resetting{};
 ULONGLONG checkAt{},retryAt{},flash{};
 void resetSession(){
  command=dialog=won=0;pick=-1;pendingPick=false;checkAt=retryAt=0;
  filter=0;bank=0;query.clear();hint.clear();wheel=0;
 }
 void invalidate(){partial=false;cached=false;dirty=true;}
 void beginDraft(){
  if(battle||locked)hint=L"전투 종료 후 사용할 수 있습니다";
  else if(deck.growth.deal()){dialog=1;pick=-1;pendingPick=false;hint.clear();}
  else hint=options.free?L"자유 모드 사용 중":L"기회 또는 획득 가능한 카드가 없습니다";
  invalidate();
 }
 wstring penaltyText(int i){
  if(i>100)return prices[i-101];
  if(i>=89){
   static constexpr const wchar_t* costs[]={L"받는 피해 +",L"이동 -",L"받는 피해 +",L"이동 -",L"재장전 -",L"공격 속도 -",L"받는 피해 +",L"총기 피해 -",L"받는 피해 +",L"재장전 -",L"이동 -",L"총기 피해 -"};
   return wstring(costs[i-89])+to_wstring(int(min(80.f,card[i].extra)))+L"%";
  }
  wstring v=card[i].info;auto j=v.find(L"대가");return j==wstring::npos?L"":v.substr(j+2);
 }
 void removeAll(){for(U i:deck.slots)if(i)deck.active[i]=0;fill_n(deck.slots,8,0u);deck.index();}
 void confirmCommand(){
  auto& g=deck.growth;
  if(dialog==2){fill_n(g.owned+1,120,static_cast<unsigned char>(1));g.credits=g.spent=0;g.clear();}
  if(dialog==3)g.grant(options.grant);
  if(dialog==4){U high=g.level;g={};g.level=high;removeAll();}
  if(dialog==5)removeAll();
  if(dialog==6){
   constexpr auto src=".\\Data\\MCM\\Config\\WastelandDeck\\settings.ini";
   constexpr auto dest=".\\Data\\MCM\\Settings\\WastelandDeck.ini";
   if(!CopyFileA(src,dest,FALSE)){hint=L"설정 저장 실패";invalidate();return;}
   resetting=true;
  }
  command=dialog=0;hint=L"요청을 처리했습니다";refresh();
 }
 void draftAction(){
  auto& g=deck.growth;
  if(won){
   if(GetTickCount64()<flash)return;
   int idWon=won;won=0;dialog=0;filter=0;query.clear();choose(idWon);hint=L"영구 해금 완료";return;
  }
  bool click=key(1),enter=key(VK_RETURN),esc=key(VK_ESCAPE);
  if(esc||(click&&x>=55&&x<300&&y>=691&&y<761)){
   if(dialog==1&&pick>=0){pick=-1;invalidate();return;}
   dialog=0;pick=-1;hint.clear();refresh();return;
  }
  bool confirm=enter||(click&&x>=955&&x<1385&&y>=691&&y<761);
  if(dialog!=1){if(confirm)confirmCommand();return;}
  int n=g.sizeOffer();if(!n){dialog=0;refresh();return;}
  int width=min(410,1350/n),left=(1440-width*n)/2;
  int choice=-1;
  for(int j=0;j<5;j++)if(key('1'+j)&&j<n)choice=j;
  if(click&&y>=155&&y<633&&x>=left&&x<left+n*width)choice=(x-left)/width;
  if(choice>=0){pick=choice;hint.clear();invalidate();return;}
  if((key('R')||(click&&x>=340&&x<830&&y>=691&&y<761))&&options.reroll){
   hint=g.deal(true)?L"새 후보를 뽑았습니다":L"재추첨할 수 없습니다";pick=-1;invalidate();return;
  }
  if(confirm&&pick>=0){
   int nWon=int(g.offer[pick]);
   if(g.take(pick)){
    won=nWon;pick=-1;flash=GetTickCount64()+(options.motion?420:0);invalidate();
   }
  }
 }
 void drawDraft(){
  auto& g=deck.growth;COLORREF orange=RGB(255,181,109),surface=RGB(14,39,32);
  box(0,0,1440,810,dark,ink);
  label(55,32,800,62,dialog==1?L"카드 보상    /    한 장 선택":L"캐릭터 관리    /    최종 확인",34,ink,false,true);
  label(890,40,490,48,L"수집 "+to_wstring(g.collected())+L" / 120      남은 기회 "+to_wstring(g.credits),23,ink,true);
  box(55,108,1330,2,ink);
  if(won){
   label(160,230,1120,100,L"★   영구 해금   ★",34,orange,true,true);
   label(120,350,1200,100,card[won].name,50,ink,true,true);return;
  }
  if(dialog>1){
   wstring prompts[]={L"모든 카드를 영구 해금할까요?",L"획득 기회 "+to_wstring(options.grant)+L"회를 추가할까요?",L"획득 기록과 기회, 후보를 초기화하고 모든 카드를 해제할까요?",L"장착 카드를 모두 해제할까요?",L"MCM 사용자 설정을 기본값으로 덮어쓸까요?"};
   label(50,277,1340,90,prompts[dialog-2],28,orange,true,true);
   label(130,385,1180,74,dialog==4?L"현재 레벨까지의 소급 기회는 다시 지급되지 않습니다.":L"확인하면 즉시 적용됩니다.",21,muted,true);
  }else{
   int n=g.sizeOffer(),width=min(410,1350/max(1,n)),left=(1440-width*n)/2;
   for(int j=0;j<n;j++){
    int i=g.offer[j],a=left+width*j+6,w=width-12,k=group(i);auto& c=card[i];
    bool focus=pick==j;COLORREF color=colors[k];
    if(focus)box(a-4,151,w+8,486,ink);
    box(a,155,w,478,k==3?RGB(39,28,52):surface,color);
    box(a,155,w,k==3?8:4,color);
    label(a+12,175,w-24,34,to_wstring(j+1)+L"   /   "+categories[k]+(k==3?L"   ★":L""),18,color,true,true);
    emblem(dc,a+w/2,245,1+(i-1)%20,color);
    label(a+6,280,w-12,44,c.name,n>3?21:25,ink,true,true);
    box(a+14,333,w-28,1,color);
    wstring body=c.info;auto cut=body.find(L"대가");if(cut!=wstring::npos)body.resize(cut);
    label(a+16,351,w-32,146,body,n>3?16:19,RGB(226,243,228),false,false,true);
    if(k==3)label(a+16,493,w-32,59,L"대가   "+penaltyText(i),16,orange,false,true,true);
    label(a+5,550,w-10,26,L"지속 "+to_wstring(int(ceil(c.duration)))+L"초   /   대기 "+to_wstring(int(ceil(c.cooldown)))+L"초",15,muted,true);
    label(a+5,578,w-10,38,focus?L"✓  선택됨":L"선택   ["+to_wstring(j+1)+L"]",17,focus?ink:color,true,true);
   }
   if(options.reroll)label(340,691,490,70,L"R   재추첨   "+to_wstring(max(0,options.rerolls-int(g.spent)))+L"회 남음",20,orange,true,true);
  }
  label(100,643,1240,40,hint,17,orange,true);
  box(55,691,245,70,surface,muted);label(55,691,245,70,L"Esc   돌아가기",19,ink,true);
  box(955,691,430,70,dialog==1&&pick<0?muted:ink);
  label(955,691,430,70,dialog!=1?L"Enter   실행 확인":pick<0?L"카드를 선택하세요":L"Enter   영구 해금 확정",21,dark,true,true);
 }

 void action(){
  if(dialog){if(dx||dy){x=clamp(x+dx,0,1439);y=clamp(y+dy,0,809);dx=dy=0;dirty=true;}draftAction();return;}
  if(!edit&&key('B')){beginDraft();return;}
  if(edit){auto before=buffer;bool valid=cached;input();if(edit&&before==buffer&&valid){cached=true;dirty=false;}return;}
  if(key(VK_ESCAPE)){if(!query.empty()||filter){query.clear();filter=0;refresh();return;}close();return;}
  if(dx||dy){x=clamp(x+dx,0,1439);y=clamp(y+dy,0,809);dx=dy=0;dirty=true;}
  bool search=key(VK_OEM_2),renameKey=key(VK_F2);if(search||renameKey){edit=renameKey?2:1;buffer.clear();cached=false;dirty=true;return;}
  if(key('F')&&selected){deck.fav[selected]=!deck.fav[selected];refresh();}
  if(key('G')){filter=(filter+1)%4;refresh();}
  if(key('S')){sorted=!sorted;refresh();}
  bool bankClick=x>=382&&x<652&&y>=611&&y<652&&key(1);
  for(int j=0;j<5;j++)if(key('1'+j)||(bankClick&&j==(x-382)/54)){
   bank=j;bool store=GetAsyncKeyState(VK_CONTROL)<0;
   bool ok=deck.preset(j,store,locked||battle);
   hint=ok?(store?L"덱 저장 완료":L"덱 적용 완료"):battle?L"전투 중 프리셋 잠금":L"빈 덱 또는 잠긴 카드·슬롯 포함";refresh();
  }
  int step=int(key(VK_RIGHT))-int(key(VK_LEFT))+int(key(VK_DOWN))-int(key(VK_UP))+9*(int(key(VK_NEXT))-int(key(VK_PRIOR)));
  if(abs(wheel)>=120){
   int n=clamp(-wheel/120,-9,9);wheel%=120;
   int old=start;start=clamp(start+n,0,max(0,count-9));if(start!=old){partial=false;cached=false;}
   step+=n;
  }
  if(step&&count)focusRow(pos+step);
  if(key(VK_TAB))choose(first[(category+(GetAsyncKeyState(VK_SHIFT)<0?3:1))%4]);
  if(key(VK_RETURN)||key(VK_SPACE))toggle();
  bool left=key(1),right=key(2);
  if(!left&&!right)return;
  if(x>=780&&x<1090&&y>=20&&y<=76){beginDraft();return;}
  if(x>=38&&x<220){
   if(y>=112&&y<368)choose(first[(y-112)/64]);
   if(y>=392&&y<446){edit=1;buffer.clear();refresh();}
   if(y>=446&&y<500){filter=(filter+1)%4;refresh();}
   if(y>=500&&y<554){sorted=!sorted;refresh();}
   if(y>=554&&y<600){filter=0;query.clear();refresh();}
  }else if(x>=240&&x<920&&y>=110&&y<596){
   int j=start+(y-110)/54;
   if(j<count){
    focusRow(j);
    if(x>=298&&x<344){deck.fav[selected]=!deck.fav[selected];refresh();}
    else if(right||x>=812)toggle();
   }
  }else if(x>=977&&x<1379&&y>=526&&y<576)toggle();
  if(x>=40&&x<1400&&y>=660&&y<738){
   int n=deck.slots[(x-40)/170];if(n){query.clear();filter=0;choose(n);if(right)toggle();}
  }
 }
 HDC dc{};
 void box(int a,int b,int w,int h,COLORREF color,int edge=-1){
  RECT r{a,b,a+w,b+h};HBRUSH br=CreateSolidBrush(color);FillRect(dc,&r,br);DeleteObject(br);
  if(edge!=-1){br=CreateSolidBrush(edge);FrameRect(dc,&r,br);DeleteObject(br);}
 }
 void label(int a,int b,int w,int h,wstring t,int size,COLORREF c,bool center=false,bool bold=false,bool wrap=false,const wchar_t* family=L"Malgun Gothic"){
  if(size<30)size=clamp((size*options.font+50)/100,13,34);
  auto& font=fonts[family[0]==L'C'][bold][size];if(!font)font=CreateFontW(-size,0,0,0,bold?700:400,0,0,0,DEFAULT_CHARSET,0,0,ANTIALIASED_QUALITY,0,family);
  if(!font){renderError=true;return;}
  auto old=SelectObject(dc,font);SetTextColor(dc,c);RECT r{a,b,a+w,b+h};
  DrawTextW(dc,t.c_str(),-1,&r,DT_NOPREFIX|(center?DT_CENTER:DT_LEFT)|(wrap?DT_WORDBREAK:DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS));
  SelectObject(dc,old);
 }
 bool partial{};
 int painted{},offset{-1};
 wstring number[121],summary[121];
 void focusRow(int j){
  if(!count)return;
  j=clamp(j,0,count-1);
  int old=start;
  if(j<start)start=j;
  if(j>=start+9)start=j-8;
  pos=j;selected=ids[j];hint.clear();
  partial=(cached||partial)&&old==start;cached=false;dirty=true;
 }
 bool freeSlot(int i){
  int g=group(i);return find(deck.slots+slot[g],deck.slots+slot[g]+options.capacity(g),0u)!=deck.slots+slot[g]+options.capacity(g);
 }
 void draw(HDC surface){
  dc=surface;ink=cfg.color;SetBkMode(dc,TRANSPARENT);
  COLORREF border=RGB(49,87,71),surfaceColor=RGB(12,35,30),accent=colors[category],gold=RGB(255,202,112);
  if(dialog){drawDraft();return;}
  bool patch=partial&&offset==start&&(dc==sheet||dc==source.handle);
  partial=false;
  if(!patch){
   box(0,0,1440,810,dark,ink);
   label(38,17,520,62,L"WASTELAND DECK",48,ink,false,true,false,L"Consolas");
   label(498,26,272,44,L"수집  "+to_wstring(deck.growth.collected())+L" / 120",21,muted,true);
   box(780,20,310,56,deck.growth.ready()?ink:surfaceColor,ink);
   label(780,20,310,56,options.free?L"자유 해금 모드":L"B   카드 획득   "+to_wstring(deck.growth.credits)+L"회",20,deck.growth.ready()?dark:ink,true,true);
   int used=int(count_if(begin(deck.slots),end(deck.slots),[](U k){return k!=0;}));
   label(1060,20,340,54,(locked?L"전투 잠금   ":wstring(L"장착   "))+to_wstring(used)+L" / "+to_wstring(options.total()),26,ink,true,true);
   box(38,87,1364,2,ink);
   for(int j=0;j<4;j++){
    int y0=112+64*j;bool sel=j==category;
    box(38,y0,182,54,sel?colors[j]:surfaceColor,colors[j]);
    label(42,y0,174,54,wstring(categories[j])+L"    "+to_wstring(j==0||j==3?35:25),21,sel?dark:colors[j],true,true);
   }
   wstring buttons[]={query.empty()?L"/  검색":L"검색  "+query,filter==0?L"전체 보기":filter==1?L"장착만":filter==2?L"★ 즐겨찾기":L"획득한 카드",sorted?L"가나다순":L"번호순"};
   for(int j=0;j<3;j++){box(38,392+54*j,182,46,surfaceColor,border);label(44,392+54*j,170,46,buttons[j],18,ink,true);}
   label(38,558,182,42,L"초기화  ·  ESC",17,muted,true);
   if(!count)label(250,300,660,50,L"일치하는 카드가 없습니다.  ESC  초기화",22,ink,true);
   box(932,110,4,484,border);
   if(count)box(932,110+484*start/count,4,484*min(9,count)/count,accent);
   label(38,612,350,40,L"현재 덱    ·    우클릭 해제",18,ink);
   for(int j=0;j<5;j++){
    box(382+54*j,611,49,41,bank==j?ink:surfaceColor,deck.valid[j]?ink:border);
    label(382+54*j,611,49,41,to_wstring(j+1),17,bank==j?dark:ink,true,true);
   }
   label(657,612,740,40,edit?(wstring(edit==1?L"검색   ":L"덱 이름   ")+buffer+L"_     Enter 확인"):L"프리셋 "+to_wstring(bank+1)+L"  "+deck.names[bank]+(deck.valid[bank]?L"  저장됨":L"  비어 있음")+L"    Ctrl+클릭 저장   클릭 적용   F2 이름",18,ink,true);
   for(int j=0;j<8;j++){
    int a=40+170*j,i=deck.slots[j],k=(j>=3)+(j>=5)+(j>=7);
    bool blocked=j>=slot[k]+options.capacity(k);box(a,660,162,78,surfaceColor,blocked?border:colors[k]);label(a,664,162,26,categories[k],16,colors[k],true);
    label(a+3,690,156,40,blocked?L"사용 안 함":i?card[i].name:L"＋",18,i?ink:muted,true,true);
   }
   label(40,749,1360,49,L"좌클릭 상세    우클릭 장착 · 해제    ★ 즐겨찾기    휠 스크롤    Tab 분류    G 필터    S 정렬    Esc 닫기",18,muted,true);
  }
  for(int j=start;j<min(count,start+9);j++){
   int i=ids[j],b=110+54*(j-start);
   if(patch&&i!=painted&&i!=selected)continue;
   auto& c=card[i];bool on=deck.on(i),sel=i==selected;
   if(number[i].empty()){number[i]=to_wstring(i);summary[i]=c.info;}
   box(240,b,680,50,sel?RGB(35,80,62):surfaceColor,sel?ink:border);
   if(sel)box(240,b,6,50,ink);
   label(250,b,46,50,deck.growth.fresh[i]?L"NEW":number[i],15,deck.growth.fresh[i]?gold:muted,true);
   label(298,b,44,50,deck.fav[i]?L"★":L"☆",23,deck.fav[i]?gold:muted,true);
   label(344,b,191,50,c.name,20,deck.growth.fresh[i]?gold:deck.growth.unlocked(i)&&c.enabled?ink:muted,false,true);
   label(536,b,270,50,summary[i],16,muted);
   bool obtained=deck.growth.unlocked(i);bool usable=obtained&&c.enabled&&!locked&&(on||freeSlot(i));
   box(812,b+7,98,36,on?ink:dark,usable?accent:border);
   label(812,b+7,98,36,!c.enabled?L"꺼짐":!obtained?L"미획득":on?L"장착 중":locked?L"잠김":usable?L"＋ 장착":L"가득 참",16,on?dark:usable?accent:muted,true,true);
  }
  painted=selected;offset=start;
  if(!count){label(970,270,410,90,hint,18,gold,true);return;}
  auto& c=card[selected];box(956,110,446,486,surfaceColor,border);
  label(976,124,400,32,wstring(categories[category])+L"   /   "+to_wstring(pos+1)+L" OF "+to_wstring(count),18,accent);
  label(977,163,350,52,c.name,29,ink,false,true);
  emblem(dc,1350,186,1+(selected-1)%20,accent);
  box(977,226,400,1,border);
  wstring info=c.info,penalty;
  auto split=info.find(L"대가");if(split!=wstring::npos){penalty=info.substr(split);info.resize(split);}
  if(selected>100)penalty=wstring(L"대가   ")+prices[selected-101];
  else if(selected>=89){
   const wchar_t* cost[]={L"받는 피해 +",L"이동 -",L"받는 피해 +",L"이동 -",L"재장전 -",L"공격 속도 -",L"받는 피해 +",L"총기 피해 -",L"받는 피해 +",L"재장전 -",L"이동 -",L"총기 피해 -"};
   penalty=wstring(L"대가   ")+cost[selected-89]+to_wstring(int(min(80.f,c.extra)))+L"%";
  }
  label(978,241,402,130,info,20,RGB(220,242,227),false,false,true);
  label(978,374,404,48,penalty,17,RGB(255,149,106),false,true,true);
  auto sec=[](float v){return v>0?to_wstring(int(ceil(v)))+L"초":wstring(L"—");};
  label(978,425,405,36,L"지속 "+sec(c.duration)+L"    쿨타임 "+sec(c.cooldown)+L"    남음 "+sec(deck.cd[selected]),17,accent);
  bool on=deck.on(selected);
  wstring reason=!deck.growth.unlocked(selected)?L"미획득   ·   효과 미리보기":!c.enabled?L"MCM에서 비활성화됨":locked?L"전투 또는 입력 잠금 중":!on&&!freeSlot(selected)?L"같은 분류의 카드를 먼저 해제하세요":L"";
  label(978,472,400,40,hint.empty()?reason:hint,17,gold);
  box(977,526,402,50,reason.empty()?ink:muted);
  label(977,526,402,50,!reason.empty()?L"변경 불가":on?L"장착 해제    Enter":L"카드 장착    Enter",21,dark,true,true);
 }
 void compose(HDC out){
  if(!sheet){
   sheet=CreateCompatibleDC(out);bitmap=CreateCompatibleBitmap(out,1440,810);
   if(sheet&&bitmap)prior=SelectObject(sheet,bitmap);
  }
  if(prior&&prior!=HGDI_ERROR){
   if(!cached){draw(sheet);cached=!renderError;}
   if(!BitBlt(out,0,0,1440,810,sheet,0,0,SRCCOPY))renderError=true;
  }else draw(out);
  dc=out;
  box(x-10,y-1,21,3,RGB(255,250,197));box(x-1,y-10,3,21,RGB(255,250,197));
 }
  struct Surface{int w{},h{};
   HDC handle{};HBITMAP image{};HGDIOBJ old{};
   bool make(HDC screen,int width,int height){
    if(old&&w==width&&h==height)return true;
    release();w=width;h=height;
    handle=CreateCompatibleDC(screen);image=CreateCompatibleBitmap(screen,width,height);
    if(!image||!handle){release();return false;}
    old=SelectObject(handle,image);
    if(!old||old==HGDI_ERROR){old=nullptr;release();return false;}
    return true;
   }
   ~Surface(){release();}
   void release(){
    if(old&&old!=HGDI_ERROR)SelectObject(handle,old);
    if(image)DeleteObject(image);
    if(handle)DeleteDC(handle);
    handle=nullptr;image=nullptr;old=nullptr;w=h=0;
   }
  } source,target,scaled,toastSrc,toastDst;
 bool render(HWND h,bool firstFrame=false){
  bool full=menu||firstFrame;
  if(!full&&(!toast.start||GetTickCount64()-toast.start>=ULONGLONG(options.seconds)*1000)){
   if(toast.start){ShowWindow(wnd,SW_HIDE);toast={};}return true;
  }
  if(full&&!dirty){
   // Host movement or resizing can leave a topmost panel over a different
   // application. Reposition even if the logical card selection is unchanged.
   RECT previousBounds=bounds;
   if(!create(h))return false;
   if(EqualRect(&bounds,&previousBounds))return true;
   cached=false;
  }else if(!create(h))return false;
  int w=bounds.right-bounds.left,b=bounds.bottom-bounds.top;
  POINT origin{bounds.left,bounds.top},zero{};int alpha=cfg.opacity*255/100;
  if(!full){
   int t=int(GetTickCount64()-toast.start);alpha=options.motion?max(0,min({238,t*2,(1000*options.seconds-t)*2})):238;
   origin.x+=w*(options.position==0?58:options.position==1?3:30)/100;origin.y+=options.position==3?b*79/100:b/8;w=w*39/100;b=b*8/100;
  }
  auto& src=full?source:toastSrc;auto& dst=full?target:toastDst;
  bool reuse=full&&cached&&scaled.handle&&scaled.w==w&&scaled.h==b;
  int sw=full?1440:560,sh=full?810:65;
  HDC screen=GetDC(nullptr);if(!screen)return fail("screen DC",GetLastError());
  bool ready=src.make(screen,sw,sh)&&dst.make(screen,w,b)&&(!full||scaled.make(screen,w,b));DWORD e=GetLastError();ReleaseDC(nullptr,screen);
  if(!ready)return fail("GDI surface",e?e:ERROR_NOT_ENOUGH_MEMORY);
  renderError=false;dc=src.handle;
  if(full){if(!reuse){draw(dc);cached=!renderError;}}else{SetBkMode(dc,TRANSPARENT);box(0,0,560,65,dark,cfg.color);label(8,0,544,65,toast.line,21,cfg.color,true,true);}
  if(renderError||(firstFrame&&GetPixel(dc,6,6)!=dark))return fail("draw bitmap/font",ERROR_INVALID_DATA);
  if(firstFrame&&cfg.debug)logLine("[UI] Resources loaded (embedded GDI icons and system fonts; no SWF)");
  HDC output=full?scaled.handle:dst.handle;
  if(!reuse){
  SetStretchBltMode(output,COLORONCOLOR);
  if(!StretchBlt(output,0,0,w,b,dc,0,0,sw,sh,SRCCOPY))return fail("StretchBlt",GetLastError());
  }
  RECT changed{0,0,w,b};
  if(full){
   dc=dst.handle;int cx=x*w/1440,cy=y*b/810;
   if(reuse)changed={max(0,min(cx,cursorX)-10),max(0,min(cy,cursorY)-10),min(w,max(cx,cursorX)+11),min(b,max(cy,cursorY)+11)};
   cursorX=cx;cursorY=cy;
   if(!BitBlt(dc,changed.left,changed.top,changed.right-changed.left,changed.bottom-changed.top,scaled.handle,changed.left,changed.top,SRCCOPY))return fail("cursor",GetLastError());
   box(cx-9,cy-1,19,3,RGB(255,250,197));box(cx-1,cy-9,3,19,RGB(255,250,197));
  }
  SIZE dims{w,b};BLENDFUNCTION blend{AC_SRC_OVER,0,BYTE(alpha),0};
  UPDATELAYEREDWINDOWINFO region{sizeof(region),nullptr,&origin,&dims,dst.handle,&zero,0,&blend,ULW_ALPHA,&changed};
  if(!(reuse&&UpdateLayeredWindowIndirect(wnd,&region))&&!UpdateLayeredWindow(wnd,nullptr,&origin,&dims,dst.handle,&zero,0,&blend,ULW_ALPHA))return fail("UpdateLayeredWindow",GetLastError());
  if((!reuse||firstFrame)&&!SetWindowPos(wnd,HWND_TOPMOST,0,0,0,0,SWP_NOSIZE|SWP_NOMOVE|SWP_NOACTIVATE|SWP_SHOWWINDOW))return fail("SetWindowPos",GetLastError());
  if(full&&!reuse&&!visible())return fail("window visibility/geometry",ERROR_INVALID_WINDOW_HANDLE);
  if(firstFrame&&!composited())return false;
  if(firstFrame&&cfg.debug)trace("[UI] First frame rendered x=%ld y=%ld w=%d h=%d alpha=%d tid=%lu",origin.x,origin.y,w,b,alpha,GetCurrentThreadId());
  dirty=false;return true;
 }
} panel;
LRESULT CALLBACK Panel::mouse(int code,WPARAM w,LPARAM l){
 if(code>=0&&w==PM_REMOVE&&menu){
  auto& m=*(MSG*)l;
  if(m.message==WM_INPUT){
   RAWINPUT input{};UINT n=sizeof input;
   if(GetRawInputData((HRAWINPUT)m.lParam,RID_INPUT,&input,&n,sizeof(RAWINPUTHEADER))!=UINT(-1)&&input.header.dwType==RIM_TYPEMOUSE){
    auto& r=input.data.mouse;
    if(!(r.usFlags&MOUSE_MOVE_ABSOLUTE)){panel.raw=true;panel.dx+=r.lLastX;panel.dy+=r.lLastY;}
    if(r.usButtonFlags&RI_MOUSE_WHEEL){panel.rawWheel=GetTickCount64();panel.wheel+=SHORT(r.usButtonData);}
   }
  }
  if(m.message==WM_MOUSEMOVE&&!panel.raw){
   if(panel.have){panel.dx+=m.pt.x-panel.last.x;panel.dy+=m.pt.y-panel.last.y;}
   panel.last=m.pt;panel.have=true;
  }
  if(m.message==WM_MOUSEWHEEL&&GetTickCount64()-panel.rawWheel>30)panel.wheel+=GET_WHEEL_DELTA_WPARAM(m.wParam);
 }
 return CallNextHookEx(nullptr,code,w,l);
}
