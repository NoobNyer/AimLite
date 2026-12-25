#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d11.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <process.h>
#include <atomic>
#include <shellapi.h>
#include <shobjidl.h>
#include <chrono>
#include "imgui.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_dx11.h"
#include "engine.hpp"
#include "storage.hpp"
#include "scene.hpp"
#include "platform.hpp"
#include "interface.hpp"
#include "hud.hpp"
#include "tests.hpp"
bool fonts(){
 auto&io=I::GetIO();io.IniFilename=nullptr;io.LogFilename=nullptr;
 io.ConfigFlags|=ImGuiConfigFlags_NoMouseCursorChange;
 ImFontGlyphRangesBuilder build;build.AddRanges(io.Fonts->GetGlyphRangesDefault());
 build.AddText(folderText().c_str());
 build.AddText(
 #include "build/chars.h"
 );
 static ImVector<ImWchar> ranges;build.BuildRanges(&ranges);
 char folder[MAX_PATH];GetWindowsDirectoryA(folder,MAX_PATH);
 ImFontConfig options;options.OversampleH=options.OversampleV=1;
 auto add=[&](const char*file,float size){return io.Fonts->AddFontFromFileTTF((string(folder)+"\\Fonts\\"+file).c_str(),size,&options,ranges.Data);};
 regular=add("msyh.ttc",24);bold=add("msyhbd.ttc",36);
 if(!regular)regular=add("simhei.ttf",24);
 if(!bold)bold=regular;
 static const ImWchar nums[]={'1','3',0};
 string numFile=string(folder)+"\\Fonts\\segoeuib.ttf";
 digits=io.Fonts->AddFontFromFileTTF(numFile.c_str(),98,&options,nums);
 if(!digits)digits=bold;
 return regular&&io.Fonts->Build();
}
bool paint(){
 acceptActivation();
 rec.poll();
 if((state!=HOME||page!=3)&&review.movie.reader){review.movie.close();review.playing=false;}
 if(reloadFonts){
  reloadFonts=false;
  ImGui_ImplDX11_InvalidateDeviceObjects();I::GetIO().Fonts->Clear();
  if(!fonts()||!ImGui_ImplDX11_CreateDeviceObjects())return false;
  I::GetIO().Fonts->ClearInputData();I::GetIO().Fonts->ClearTexData();
 }
 RECT rc;GetClientRect(win,&rc);
 if(!resize(rc.right,rc.bottom))return false;
 ImGui_ImplDX11_NewFrame();ImGui_ImplWin32_NewFrame();
 if(testing&&!desktopCheck)I::GetIO().DeltaTime=testUIstep;
 I::NewFrame();
 if(state==PLAY&&!dragging&&!testing){
  double clock=now(),dt=max(clock-lastFrame,0.);lastFrame=clock;
  if(countdownLeft>0){advanceCountdown(dt);dt=0;}
  dt=min(dt,.25);
  double limit=durations[cfg.s().duration];
  while(dt>1.e-8){
   double u=min(dt,1./240);dt-=u;int s=run.tick(u);if(s)audio.play(s);
   if(!run.cal&&limit&&run.t>=limit){finishRound();break;}
  }
 }else lastFrame=now();
 float clear[4]={.01,.014,.018,1};dc->OMSetRenderTargets(1,&rt,nullptr);dc->ClearRenderTargetView(rt,clear);
 bool trainingFrame=state==PLAY;
 frame();I::Render();ImGui_ImplDX11_RenderDrawData(I::GetDrawData());
 if(trainingFrame)rec.frame();
 motion::transition.capture();
 if(!locked&&!testing)SetCursor(LoadCursorW(nullptr,I::GetMouseCursor()==ImGuiMouseCursor_Hand?IDC_HAND:I::GetMouseCursor()==ImGuiMouseCursor_TextInput?IDC_IBEAM:IDC_ARROW));
 return true;
}
int fail(const wchar_t*s){
 if(testing){FILE*f=_wfopen(L"error.log",L"wt");if(f){fwprintf(f,L"%ls",s);fclose(f);}}
 else MessageBoxW(nullptr,s,L"AimLite",MB_ICONERROR);return 1;
}
int WINAPI wWinMain(HINSTANCE inst,HINSTANCE,LPWSTR cmd,int){
 const double boot=now();testing=wcsstr(cmd,L"--test")!=nullptr;
 SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
 if(!testing){auto existing=FindWindowW(L"AimLiteNativeV1",L"AimLite");if(existing){PostMessageW(existing,WM_APP+1,1,WM_LBUTTONUP);return 0;}}
 storage();category=cfg.task/6;
 EnumDisplayMonitors(nullptr,nullptr,enumerate,0);if(monitors.empty())return fail(L"没有可用的显示器");
 if(cfg.screen>=int(monitors.size()))cfg.screen=0;enumerateSizes();
 WNDCLASSEXW wc{};wc.cbSize=sizeof wc;wc.lpfnWndProc=proc;wc.hInstance=inst;wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);wc.lpszClassName=testing?L"AimLiteTest":L"AimLiteNativeV1";wc.hIcon=LoadIconW(inst,MAKEINTRESOURCEW(1));
 RegisterClassExW(&wc);
 win=CreateWindowExW(WS_EX_APPWINDOW,wc.lpszClassName,L"AimLite",WS_POPUP|WS_MINIMIZEBOX|WS_SYSMENU,0,0,1160,740,nullptr,nullptr,inst,nullptr);
 if(!win)return fail(L"无法创建窗口");layout();DWORD dark=1;DwmSetWindowAttribute(win,20,&dark,sizeof dark);
 if(!graphics(win))return fail(L"无法初始化 DirectX 11，请检查显卡驱动。");
 I::CreateContext();if(!fonts())return fail(L"请安装系统字体微软雅黑或黑体。");
 if(!ImGui_ImplWin32_Init(win)||!ImGui_ImplDX11_Init(dev,dc))return fail(L"无法初始化界面");
 if(!ImGui_ImplDX11_CreateDeviceObjects())return fail(L"无法创建界面渲染资源");
 // Glyphs are resident on the device. Do not retain the two complete font files.
 I::GetIO().Fonts->ClearInputData();I::GetIO().Fonts->ClearTexData();
 RAWINPUTDEVICE mouse{1,2,0,win};if(!RegisterRawInputDevices(&mouse,1,sizeof mouse))return fail(L"无法启用原始鼠标输入");
 if(cfg.compatKey&&!configureHotInput(true))notify("单键兼容模式不可用，仍可使用系统热键");
 int status=0;HRESULT com=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
 if(testing)status=tests(boot);
 else{
  hot=bindHot(cfg.key[0]);tray(true);hidden=wcsstr(cmd,L"--tray")!=nullptr;
  ShowWindow(win,hidden?SW_HIDE:SW_SHOW);
  timeBeginPeriod(1);
  while(!closeApp){
   double stamp=now();MSG m;
   while(PeekMessageW(&m,nullptr,0,0,PM_REMOVE)){
    if(m.message==WM_QUIT)closeApp=true;
    TranslateMessage(&m);DispatchMessageW(&m);
   }
   if(closeApp)break;
   checkHot();
   if(hidden||IsIconic(win)){
    MsgWaitForMultipleObjectsEx(0,nullptr,hot?32:INFINITE,QS_ALLINPUT,MWMO_INPUTAVAILABLE);continue;
   }
   if(!paint()){status=fail(L"渲染窗口初始化失败");break;}
   auto hr=swapchain->Present(cfg.vsync?1:0,0);if(FAILED(hr)){status=fail(L"图形设备不可用，请重启 AimLite。");break;}
   int rates[]={60,120,144,165,240,360,500,0};
   int rate=state==PLAY?rates[cfg.fps]:GetForegroundWindow()==win?60:15;
   if(rate){
    double end=stamp+1./rate,left=end-now();
    if(left>.001)Sleep(DWORD(left*1000));
    if(state==PLAY)while(now()<end)YieldProcessor();
   }
  }
  timeEndPeriod(1);release();settings(false);tray(false);unbindHot();
 }
 configureHotInput(false);review.movie.close();rec.shutdown();audio.shut();motion::transition.clear();ImGui_ImplDX11_Shutdown();ImGui_ImplWin32_Shutdown();I::DestroyContext();cleanup();DestroyWindow(win);if(SUCCEEDED(com))CoUninitialize();return status;
}
