// Executed only by checks.exe. No writes or code execution in the installed game.
void localValidation(const wchar_t* game,const wchar_t* db){
 HANDLE file=CreateFileW(game,GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr);
 CHECK(file!=INVALID_HANDLE_VALUE);
 HANDLE mapping=CreateFileMappingW(file,nullptr,PAGE_READONLY|SEC_IMAGE_NO_EXECUTE,0,0,nullptr);
 CHECK(mapping);
 P source=P(MapViewOfFile(mapping,FILE_MAP_READ,0,0,0));CHECK(source);
 auto dos=reinterpret_cast<const IMAGE_DOS_HEADER*>(source);
 CHECK(dos->e_magic==IMAGE_DOS_SIGNATURE);
 auto nt=reinterpret_cast<const IMAGE_NT_HEADERS64*>(source+dos->e_lfanew);
 CHECK(nt->Signature==IMAGE_NT_SIGNATURE&&nt->FileHeader.Machine==IMAGE_FILE_MACHINE_AMD64);
 CHECK(nt->OptionalHeader.SizeOfImage>0x32dd378);
 for(auto a:addresses)if(a.signature)at(base+a.rva)=at(source+a.rva);
 P anchor=at(source+virtuals[0].id)-virtuals[0].rva;
 printf("SEC_IMAGE view=%llX relocated image base=%llX\n",source,anchor);CHECK((anchor&0xffff)==0);
 for(auto a:virtuals){
  at(base+a.id)=base+(at(source+a.id)-anchor);
  at(base+a.rva)=at(source+a.rva);
 }
 for(P r:{0xcb1777,0x6cd805})at(base+r)=at(source+r);
 UnmapViewOfFile((void*)source);CloseHandle(mapping);CloseHandle(file);
 CHECK(validate(db));CHECK(support.input&&support.heap&&support.combat&&support.events&&support.notice&&support.stats&&support.shot);
 for(bool enabled:support.hook)CHECK(enabled);
 at(base+virtuals[2].id)=0;at<BYTE>(base+0x1657de0)^=1;at<BYTE>(base+0xcb1777)^=1;
 CHECK(validate(db)&&support.input&&support.hook[1]&&!support.hook[2]&&!support.heap);
 at<BYTE>(base+0x16688c0)^=1;
 CHECK(validate(db)&&!support.input);
 CHECK(!validate(L"nonexistent-db.bin"));
 puts("PASS installed PE and DB, simulated hook conflicts and missing DB");
}
P layerMask=~P(0),wrapper{};
bool allocateMock(P,P* result,const char*){*result=wrapper;return true;}
bool inputMock(P,U,U f,bool enabled,int){if(enabled)layerMask|=f;else layerMask&=~P(f);return true;}
bool otherMock(P,U,U f,bool enabled,int){if(enabled)layerMask|=P(f)<<32;else layerMask&=~(P(f)<<32);return true;}
U releaseMock(P){return 0;}
void windowTest(){
 threadId=GetCurrentThreadId();
 CHECK(!panel.edge('K',false)&&panel.edge('K',true)&&!panel.edge('K',true)&&!panel.edge('K',false)&&panel.edge('K',true));
 CHECK(MapVirtualKeyW('K',MAPVK_VK_TO_VSC)==0x25);
 CHECK(cfg.load(".\\WastelandDeck.ini")&&cfg.key==75&&!cfg.diagnostics&&cfg.scale==100);
 P manager=base+0x20000;wrapper=manager+0x800;
 at(base+0x30e88b0)=manager;at(base+0x30e8930)=manager+0x1000;
 at<Array>(manager,0x130)={&layerMask,1,0,1,0};
 at<Array>(manager,0x148)={&wrapper,1,0,1,0};
 CHECK(panel.init());
 HWND host=CreateWindowExW(WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW,L"STATIC",L"WD test",WS_POPUP,30,30,720,405,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
 CHECK(host);ShowWindow(host,SW_SHOWNOACTIVATE);
 CHECK(panel.render(host,true)&&panel.visible());panel.close();
 panel.open(host,false);
 CHECK(menu&&panel.visible()&&at<U>(ui(),0x1e0)==1&&menuLayer.owns());
 CHECK((layerMask&0xfff)==0);
 panel.open(host,false);
 CHECK(at<U>(ui(),0x1e0)==1&&menuLayer.owns());
 CHECK(SetWindowPos(host,nullptr,48,48,960,540,SWP_NOZORDER|SWP_NOACTIVATE));
 CHECK(panel.render(host)&&panel.visible()&&panel.bounds.right-panel.bounds.left==960);
 panel.close();CHECK(!menu&&!at<U>(ui(),0x1e0)&&layerMask==~P(0)&&!menuLayer.layer);
 support.input=false;panel.open(host,false);CHECK(menu&&panel.previewOnly&&!at<U>(ui(),0x1e0));panel.close();
 panel.open(host,true);CHECK(menu&&panel.visible()&&panel.previewOnly&&!at<U>(ui(),0x1e0));panel.close();
 support.input=true;ShowWindow(host,SW_HIDE);panel.open(host,false);CHECK(!menu&&!panel.paused&&layerMask==~P(0));
 ShowWindow(host,SW_SHOWNOACTIVATE);
 panel.releaseGraphics();
 DWORD objects=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
 for(int i=0;i<8;++i){
  panel.open(host,false);CHECK(menu&&panel.visible());
  panel.close();panel.releaseGraphics();
  CHECK(!panel.hook&&!menuLayer.layer&&!at<U>(ui(),0x1e0)&&!panel.source.handle);
 }
 DWORD remaining=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
 printf("GDI before=%lu after=%lu (8 open/close/release cycles)\n",objects,remaining);
 CHECK(objects&&remaining<=objects+1);
 DestroyWindow(panel.wnd);panel.wnd=nullptr;DestroyWindow(host);
 puts("PASS Win32 layered window, simulated foreground/input, close, preview and failed first frame");
}
