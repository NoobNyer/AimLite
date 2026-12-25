#pragma once
#include <windowsx.h>
#include <shellapi.h>
#include <mmsystem.h>
#include <dwmapi.h>
#include <set>
enum State {HOME,PLAY,PAUSE,DONE};
HWND win=nullptr,previous=nullptr;
State state=HOME;
bool floating=false,hidden=false,locked=false,closeApp=false,dragging=false,hot=false,desktopCheck=false;
bool modified=false,backupHot=false;DWORD hotError=0;
constexpr int altId=0x100;
string recentHot,hotState;
double retryActivation=0;
int page=0,tab=0,category=0,binding=-1,actualKey=0;
bool backRequested=false,pausedSettings=false;
bool menuVisible(){return state==HOME||pausedSettings;}
string toast;double until=0;double now(){return chrono::duration<double>(chrono::steady_clock::now().time_since_epoch()).count();}
void notify(string t){toast=t;until=now()+2.6;}
double lastFrame=0,startTick=0,awaitActivation=0;
POINT dragStart;RECT dragRect;
struct Display{RECT rc,work;wstring name;};vector<Display> monitors;
vector<pair<int,int>> sizes={{1160,740}};
BOOL CALLBACK enumerate(HMONITOR m,HDC,LPRECT,LPARAM){
 MONITORINFOEXW inf{};inf.cbSize=sizeof inf;GetMonitorInfoW(m,&inf);
 monitors.push_back({inf.rcMonitor,inf.rcWork,inf.szDevice});return TRUE;
}
void enumerateSizes(){
 sizes.resize(1);set<pair<int,int>> s={{1280,720},{1280,960},{1440,1080},{1920,1080},{2560,1440},{1024,768},{1600,900},{1920,1200}};
 DEVMODEW dm{};dm.dmSize=sizeof dm;
 for(int i=0;EnumDisplaySettingsW(monitors[cfg.screen].name.c_str(),i,&dm);i++)
  if(dm.dmPelsWidth>=960&&dm.dmPelsHeight>=600&&dm.dmPelsWidth>=dm.dmPelsHeight)s.emplace(dm.dmPelsWidth,dm.dmPelsHeight);
 sizes.insert(sizes.end(),s.begin(),s.end());if(cfg.res>=int(sizes.size()))cfg.res=0;
}
double aspect(){
 double a[]={0,16./9,4./3,5./4,1.6,21./9};
 if(cfg.aspect)return a[cfg.aspect];
 if(cfg.res)return double(sizes[cfg.res].first)/sizes[cfg.res].second;
 auto r=monitors[cfg.screen].rc;return double(r.right-r.left)/(r.bottom-r.top);
}
void release(){
 if(locked){ClipCursor(nullptr);locked=false;SetCursor(LoadCursorW(nullptr,IDC_ARROW));}
 run.ads=run.down=false;
}
void captureMouse(){
 if((testing&&!desktopCheck)||state!=PLAY||GetForegroundWindow()!=win||dragging||hidden)return;
 RECT r;GetClientRect(win,&r);MapWindowPoints(win,nullptr,(POINT*)&r,2);locked=ClipCursor(&r)!=0;if(locked)SetCursor(nullptr);else state=PAUSE;
}
bool layout(){
 auto &m=monitors[cfg.screen];RECT rc=m.rc;int mw=rc.right-rc.left,mh=rc.bottom-rc.top;
 int w=mw,h=mh,x=rc.left,y=rc.top;
 bool overlay=floating&&!pausedSettings;
 if(overlay){
  w=max(320,mw*cfg.pct/100);h=cfg.lock?int(w/aspect()+.5):mh*cfg.oh/100;
  if(h>mh&&cfg.lock){h=mh;w=int(h*aspect());}
  h=clamp(h,180,mh);w=min(w,mw);
  x=clamp(cfg.ox==-32000?x+(mw-w)/2:cfg.ox,int(rc.left),int(rc.right)-w);
  y=clamp(cfg.oy==-32000?y+(mh-h)/2:cfg.oy,int(rc.top),int(rc.bottom)-h);
 }else if(!cfg.mode){
  auto work=m.work;double menuScale=clamp(min(mw/1920.,mh/1080.),1.,1.75);sizes[0]={int(1160*menuScale),int(740*menuScale)};w=min(sizes[cfg.res].first,int(work.right-work.left));h=min(sizes[cfg.res].second,int(work.bottom-work.top));
  if(!cfg.stretch&&(cfg.aspect||cfg.res)){
   // Shrink the outer window to the visible viewport without cropping the scene.
   double ratio=aspect();w=min(w,int(h*ratio+.5));h=min(h,int(w/ratio+.5));
  }
  x=work.left+(work.right-work.left-w)/2;y=work.top+(work.bottom-work.top-h)/2;
 }
 if(testing&&!desktopCheck&&!overlay&&!cfg.mode&&!cfg.res&&!cfg.aspect){x=y=0;w=1160;h=740;}
 LONG_PTR ex=GetWindowLongPtrW(win,GWL_EXSTYLE);bool alpha=overlay&&cfg.alpha!=100;
 SetWindowLongPtrW(win,GWL_EXSTYLE,alpha?ex|WS_EX_LAYERED:ex&~WS_EX_LAYERED);
 if(alpha)SetLayeredWindowAttributes(win,0,BYTE(cfg.alpha*2.55+.5),LWA_ALPHA);
 if(!SetWindowPos(win,overlay?HWND_TOPMOST:HWND_NOTOPMOST,x,y,w,h,SWP_NOACTIVATE|SWP_FRAMECHANGED)){
  notify("窗口切换失败，请重新应用窗口设置");return false;
 }
 if(locked)captureMouse();
 return true;
}
// An explicit display-mode selection, like the fullscreen shortcut, leaves
// the F8 overlay. Merely editing another setting keeps the overlay intact.
bool applyDisplay(bool explicitMode){
 if(explicitMode)floating=false;
 if(!layout())return false;
 settings(false);return true;
}
double countdownLeft=0;
#include "recorder.hpp"
void advanceCountdown(double dt){
 if(state!=PLAY||countdownLeft<=0)return;
 countdownLeft=max(0.,countdownLeft-dt);
 if(!countdownLeft){
  if(rec.autoPending)rec.begin();
  startTick=lastFrame=now();
 }
}
struct PauseEdit {
 Setup old;
 void enter(){
  if(state!=PAUSE)return;
  old=cfg.s();binding=-1;tab=0;pausedSettings=true;
  if(floating)layout();
 }
 void leave(){
  if(!pausedSettings)return;
  pausedSettings=false;binding=-1;
  if(!run.cal){
   auto&s=cfg.s();
   if(old.count!=s.count&&run.kind!=5&&run.kind!=14&&(cfg.task!=17||run.kind==0)){
    int n=run.n;run.n=s.count;
    for(int i=n;i<run.n;i++)run.balls[i].r=0;
    for(int i=n;i<run.n;i++)run.spawn(i);
   }
   for(int i=0;i<run.n;i++){
    if(s.size!=old.size||s.diff!=old.diff)run.balls[i].r=run.radius();
    if(s.hp!=old.hp)run.balls[i].hp=s.hp;
   }
  }
  run.out.game=cfg.game;run.out.sens=cfg.p().sens;
  settings(false);if(floating)layout();
 }
} editPause;
void pauseGame(){awaitActivation=0;release();if(state==PLAY)state=PAUSE;}
void resume(){
 awaitActivation=0;
 editPause.leave();
 if((!testing||desktopCheck)&&GetForegroundWindow()!=win){pauseGame();return;}
 state=PLAY;lastFrame=now();captureMouse();
 if(rec.autoPending&&state==PLAY&&!countdownLeft)rec.begin();
}
void start(bool cal=false){
 editPause.leave();
 rec.stop();release();if(!testing)settings(false);run.begin(cal);state=PLAY;
 countdownLeft=cfg.countdown&&!cal?3:0;
 rec.autoPending=cfg.recAuto&&!cal;resume();startTick=lastFrame=now();
}
void home(){
 countdownLeft=0;
 editPause.leave();
 rec.stop();
 release();if(floating){floating=false;layout();}state=HOME;page=run.cal?1:0;if(run.cal)tab=0;
 category=cfg.task/6;run.cal=false;binding=-1;hidden=false;
 if(!testing){ShowWindow(win,SW_SHOW);SetForegroundWindow(win);}
}
void hide(){
 pauseGame();hidden=true;dragging=false;binding=-1;ReleaseCapture();ShowWindow(win,SW_HIDE);
 editPause.leave();
 if((!testing||desktopCheck)&&previous&&IsWindow(previous)&&previous!=win)SetForegroundWindow(previous);
 rec.stop();
 settings(false);
}
void raiseOverlay(){
 // Restore first: restoring an iconic window can replace its bounds and Z order.
 if(IsIconic(win))ShowWindow(win,SW_RESTORE);
 if(!IsWindowVisible(win))ShowWindow(win,SW_SHOWNOACTIVATE);
 SetWindowPos(win,HWND_TOPMOST,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_SHOWWINDOW);
 SetForegroundWindow(win);
 if(GetForegroundWindow()==win)SetFocus(win);
}
void toggle(){
 bool simulate=testing&&!desktopCheck;
 bool showing=floating&&!hidden&&(simulate||(IsWindowVisible(win)&&!IsIconic(win)));
 if(showing&&(GetForegroundWindow()==win||awaitActivation>0||simulate)){
  hide();hotState="已隐藏";return;
 }
 auto old=GetForegroundWindow();if(old!=win)previous=old;
 bool keep=(floating||pausedSettings)&&state==PAUSE&&(!cfg.reset||showing);
 editPause.leave();
 if(!showing)rec.stop();
 pauseGame();floating=true;hidden=false;binding=-1;dragging=false;
 if(IsIconic(win))ShowWindow(win,SW_RESTORE);
 if(!layout()){hotState="窗口调整失败";return;}
 if(!simulate)raiseOverlay();
 if(!keep){run.begin();state=PAUSE;countdownLeft=cfg.countdown?3:0;}
 if(!showing)rec.autoPending=cfg.recAuto&&!run.cal;
 if(simulate||GetForegroundWindow()==win){
  hotState="已呼出";if(cfg.autoPlay)resume();
 }else{
  hotState="等待窗口获得焦点";awaitActivation=now()+.85;retryActivation=now()+.12;
 }
}
void acceptActivation(){
 if(awaitActivation<=0)return;
 if(hidden||state!=PAUSE||pausedSettings||!floating){awaitActivation=0;return;}
 HWND fg=GetForegroundWindow();
 if(fg==win){awaitActivation=0;hotState="已呼出";if(cfg.autoPlay)resume();return;}
 if(now()>awaitActivation||(fg&&fg!=previous)){
  awaitActivation=0;hotState="已收到按键，窗口未获得焦点";
  notify("请点击悬浮窗继续，或从托盘打开");return;
 }
 if(now()>=retryActivation){retryActivation=now()+.28;raiseOverlay();}
}
string keyname(int vk){
 if(vk>=VK_F1&&vk<=VK_F24)return fmt("F%d",vk-VK_F1+1);
 if(vk==VK_ESCAPE)return "Esc";
 return string(1,char(vk));
}
bool rawHotEnabled=false,rawHeld=false,pendingRaw=false;
double lastSystemHot=-1;
bool rawHotAvailable(){return rawHotEnabled&&cfg.compatKey;}
string hotLabel(){return (modified&&!rawHotAvailable()?"Ctrl + Alt + ":"")+keyname(cfg.key[0]);}
string hotChoices(){
 if(!hot&&!testing)return "快捷键冲突，请在按键设置中更换";
 return hotLabel()+((backupHot||(modified&&rawHotAvailable()))?"   /   Ctrl + Alt + "+keyname(cfg.key[0]):"");
}
bool heldHot=false;
double pendingHot=0,ignoreEcho=0;
bool configureHotInput(bool enable){
 if(enable==rawHotEnabled)return true;
 RAWINPUTDEVICE keyboard{1,6,DWORD(enable?RIDEV_INPUTSINK:RIDEV_REMOVE),enable?win:nullptr};
 if(!RegisterRawInputDevices(&keyboard,1,sizeof keyboard))return false;
 rawHotEnabled=enable;rawHeld=pendingRaw=false;pendingHot=0;return true;
}
void unbindHot(){
 if(hot)UnregisterHotKey(win,actualKey);
 if(backupHot)UnregisterHotKey(win,altId+actualKey);
 hot=backupHot=modified=heldHot=false;actualKey=0;pendingHot=ignoreEcho=0;
 rawHeld=pendingRaw=false;lastSystemHot=-1;
}
bool bindHot(int key){
 if(hot&&actualKey==key)return true;
 bool plain=RegisterHotKey(win,key,MOD_NOREPEAT,key)!=0;
 hotError=plain?0:GetLastError();
 bool combo=RegisterHotKey(win,plain?altId+key:key,MOD_NOREPEAT|MOD_CONTROL|MOD_ALT,key)!=0;
 if(!plain&&!combo){notify("快捷键被占用，请在设置中更换");return false;}
 unbindHot();modified=!plain;backupHot=plain&&combo;actualKey=key;hot=true;
 heldHot=(GetAsyncKeyState(key)&0x8000)!=0;
 if(!plain)notify(rawHotAvailable()?"单键已占用，已启用单键兼容模式":"单键已占用，已启用 Ctrl + Alt 组合");
 return true;
}
void handleOverlayHot(bool combo,const char*source="系统热键"){
 auto key=actualKey?actualKey:cfg.key[0];
 SYSTEMTIME t;GetLocalTime(&t);
 recentHot=fmt("%02d:%02d:%02d    ",t.wHour,t.wMinute,t.wSecond)+(combo?"Ctrl + Alt + ":"")+keyname(key)+"    "+source;
 toggle();
}
// WM_HOTKEY is primary. Only sample the configured, successfully registered
// shortcut if Windows has not sent its message. Never install a keyboard hook.
bool pendingCombo=false;
// A physical function-key tap may begin and end between two polls. Only
// consider the selected function key. Other key events are discarded.
void rawHotEdge(const RAWKEYBOARD&k,double t,bool modifiers){
 if(!hot||!rawHotAvailable()||actualKey<VK_F1||actualKey>VK_F11||k.VKey!=actualKey)return;
 if(k.Flags&RI_KEY_BREAK){rawHeld=false;return;}
 if(rawHeld)return;
 rawHeld=true;
 if(modifiers||t<ignoreEcho||t-lastSystemHot<.13||
    (binding>=0&&!hidden&&GetForegroundWindow()==win))return;
 pendingRaw=true;pendingCombo=false;heldHot=true;pendingHot=t+.045;
}
bool hotModifier(int k){return (GetAsyncKeyState(k)&0x8000)!=0;}
bool extraHotModifiers(){return hotModifier(VK_SHIFT)||hotModifier(VK_LWIN)||hotModifier(VK_RWIN);}
void sampleHot(bool down,bool allowed,bool combo,double t){
 if(down&&!heldHot&&allowed&&t>=ignoreEcho&&!pendingRaw&&t-lastSystemHot>=.13){
  pendingHot=t+.055;pendingCombo=combo;
 }
 heldHot=down;
 if(pendingHot&&t>=pendingHot){
  pendingHot=0;ignoreEcho=t+.18;
  bool physical=pendingRaw;pendingRaw=false;
  handleOverlayHot(pendingCombo,physical?"单键兼容":"按键检测");
 }
}
void checkHot(){
 if(!hot||(testing&&!desktopCheck))return;
 bool down=(GetAsyncKeyState(actualKey)&0x8000)!=0;
 if(!down&&!heldHot&&!pendingHot)return;
 if(binding>=0&&!hidden&&GetForegroundWindow()==win){heldHot=down;pendingHot=0;pendingRaw=false;return;}
 bool ctrl=hotModifier(VK_CONTROL),alt=hotModifier(VK_MENU),combo=ctrl&&alt;
 bool allowed=!extraHotModifiers()&&
              ((!ctrl&&!alt&&!modified)||(combo&&(modified||backupHot)));
 sampleHot(down,allowed,combo,now());
}
void startup(bool on){
 if(testing)return;
 HKEY key;if(RegCreateKeyExW(HKEY_CURRENT_USER,L"Software\\Microsoft\\Windows\\CurrentVersion\\Run",0,nullptr,0,KEY_SET_VALUE,nullptr,&key,nullptr))return;
 wchar_t path[32768];GetModuleFileNameW(nullptr,path,32768);wstring cmd=L"\""+wstring(path)+L"\" --tray";
 if(on)RegSetValueExW(key,L"AimLite",0,REG_SZ,(BYTE*)cmd.c_str(),(cmd.size()+1)*2);else RegDeleteValueW(key,L"AimLite");
 RegCloseKey(key);
}
bool autostart(){wchar_t b[32768];DWORD len=sizeof b;return RegGetValueW(HKEY_CURRENT_USER,L"Software\\Microsoft\\Windows\\CurrentVersion\\Run",L"AimLite",RRF_RT_REG_SZ,nullptr,b,&len)==0;}
NOTIFYICONDATAW trayIcon{};
void tray(bool add){
 if(testing)return;
 auto&v=trayIcon;v.cbSize=sizeof v;v.hWnd=win;v.uID=1;v.uFlags=NIF_ICON|NIF_MESSAGE|NIF_TIP;v.uCallbackMessage=WM_APP+1;
 v.hIcon=LoadIconW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(1));wcscpy(v.szTip,L"AimLite  •  双击打开训练主页");
 Shell_NotifyIconW(add?NIM_ADD:NIM_DELETE,&v);
}
void minimize(){binding=-1;if(cfg.tray||floating)hide();else ShowWindow(win,SW_MINIMIZE);}
struct Audio{
 HWAVEOUT handle=nullptr;WAVEHDR headers[12]{};short samples[12][1440]{};
 void play(int id){
  if(testing||!cfg.vol[id])return;
  if(!handle){WAVEFORMATEX format={WAVE_FORMAT_PCM,1,24000,48000,2,16,0};
   if(waveOutOpen(&handle,WAVE_MAPPER,&format,0,0,CALLBACK_NULL))return;}
  for(int i=0;i<12;i++){
   auto &h=headers[i];if(h.dwFlags&WHDR_INQUEUE)continue;
   if(h.dwFlags&WHDR_PREPARED)waveOutUnprepareHeader(handle,&h,sizeof h);
   for(int j=0;j<1440;j++){
    double t=j/24000.,a=id==0?sin(j*j*.017)*exp(-160*t):id==1?sin(7900*t)*exp(-69*t):sin(960*t)*exp(-77*t);
    samples[i][j]=short(a*136*cfg.vol[id]);
   }
   h={};h.lpData=(LPSTR)samples[i];h.dwBufferLength=sizeof samples[i];waveOutPrepareHeader(handle,&h,sizeof h);waveOutWrite(handle,&h,sizeof h);break;
  }
 }
 void shut(){if(handle){waveOutReset(handle);for(auto&h:headers)waveOutUnprepareHeader(handle,&h,sizeof h);waveOutClose(handle);}}
} audio;
void raw(const RAWMOUSE&m){
 if(!locked||state!=PLAY||dragging||countdownLeft>0)return;
 if(!(m.usFlags&MOUSE_MOVE_ABSOLUTE))run.cam.move(m.lLastX,m.lLastY,cfg.p(),run.ads);
 auto flags=m.usButtonFlags;
 if(flags&RI_MOUSE_RIGHT_BUTTON_DOWN)run.ads=true;
 if(flags&RI_MOUSE_RIGHT_BUTTON_UP)run.ads=false;
 if((flags&RI_MOUSE_LEFT_BUTTON_DOWN)&&!(floating&&(GetKeyState(VK_MENU)&0x8000))){
  double error=-1;if(rec.csv)run.nearest(error);
  audio.play(0);int s=run.click();if(s)audio.play(s);rec.sample(true,false,error);
 }
 if(flags&RI_MOUSE_LEFT_BUTTON_UP)run.down=false;
 if(flags&(RI_MOUSE_LEFT_BUTTON_UP|RI_MOUSE_RIGHT_BUTTON_DOWN|RI_MOUSE_RIGHT_BUTTON_UP))rec.sample(false,true);
}
bool handleKey(int k){
 if(binding>=0){
  if(k==VK_ESCAPE&&binding!=4){binding=-1;return true;}
  if(!((k>=VK_F1&&k<=VK_F11)||(binding>0&&((k>='A'&&k<='Z')||(k>='0'&&k<='9')||k==VK_ESCAPE)))){
   notify("全局键支持 F1 至 F11，其他操作也可用字母或数字");return true;}
  for(int i=0;i<6;i++)if(i!=binding&&cfg.key[i]==k){notify("按键重复");return true;}
  if(binding!=0||bindHot(k))cfg.key[binding]=k;
  binding=-1;return true;
 }
 if(pausedSettings){
  if(k==cfg.key[4]||k==VK_ESCAPE){editPause.leave();return true;}
  return false;
 }
 if(k==cfg.key[4]||k==VK_ESCAPE){if(state==PLAY)pauseGame();else if(state==PAUSE)resume();else if(state==DONE)home();else backRequested=true;return true;}
 if(k==cfg.key[3]){cfg.mode=cfg.mode?0:2;applyDisplay(true);return true;}
 if(state!=HOME){
  if(k==cfg.key[5]){rec.toggle();return true;}
  if(k==cfg.key[1]){start(run.cal);return true;}
  if(k==cfg.key[2]){cfg.task=(cfg.task+1)%18;start();return true;}
 }
 return false;
}
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND,UINT,WPARAM,LPARAM);
LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){
 if(m==WM_INPUT){
  RAWINPUT ri{};UINT n=sizeof ri;
  const auto bytes=GetRawInputData((HRAWINPUT)l,RID_INPUT,&ri,&n,sizeof(RAWINPUTHEADER));
  if(bytes!=UINT(-1)&&bytes>=sizeof(RAWINPUTHEADER)+sizeof(RAWMOUSE)&&ri.header.dwType==RIM_TYPEMOUSE)raw(ri.data.mouse);
  if(bytes!=UINT(-1)&&bytes>=sizeof(RAWINPUTHEADER)+sizeof(RAWKEYBOARD)&&
     ri.header.dwType==RIM_TYPEKEYBOARD&&ri.data.keyboard.VKey==actualKey)
   rawHotEdge(ri.data.keyboard,now(),hotModifier(VK_CONTROL)||hotModifier(VK_MENU)||extraHotModifiers());
  return DefWindowProcW(h,m,w,l);
 }
 if(m==WM_HOTKEY){
  int key=hot?actualKey:cfg.key[0];bool secondary=int(w)==altId+key;
  if(!testing&&(!hot||(int(w)!=key&&(!backupHot||!secondary))))return 0;
  pendingHot=0;pendingRaw=false;heldHot=true;lastSystemHot=now();
  if(binding>=0&&!hidden&&GetForegroundWindow()==win)handleKey(key);
  else if(now()>=ignoreEcho)handleOverlayHot(modified||secondary);
  return 0;
 }
 if(m==WM_APP+1){
  if(l==WM_LBUTTONDBLCLK||l==WM_LBUTTONUP)home();
  if(l==WM_RBUTTONUP){HMENU menu=CreatePopupMenu();AppendMenuW(menu,MF_STRING,1,L"打开 AimLite");AppendMenuW(menu,MF_STRING,2,L"悬浮训练");AppendMenuW(menu,MF_STRING,3,L"退出");
   POINT p;GetCursorPos(&p);SetForegroundWindow(h);int a=TrackPopupMenu(menu,TPM_RETURNCMD,p.x,p.y,0,h,nullptr);DestroyMenu(menu);if(a==1)home();if(a==2)toggle();if(a==3)closeApp=true;}
  return 0;
 }
 if(m==WM_KILLFOCUS){pauseGame();dragging=false;ReleaseCapture();}
 if(m==WM_CLOSE){closeApp=true;return 0;}
 if(m==WM_SETCURSOR&&locked){SetCursor(nullptr);return TRUE;}
 if(m==WM_KEYDOWN&&!(l&(1<<30))&&(!menuVisible()||!ImGui::GetCurrentContext()||!ImGui::GetIO().WantTextInput||binding>=0)){
  if(handleKey(int(w)))return 0;
 }
 if(m==WM_MOUSEWHEEL&&floating&&!pausedSettings&&(GET_KEYSTATE_WPARAM(w)&MK_CONTROL)){
  cfg.pct=clamp(cfg.pct+GET_WHEEL_DELTA_WPARAM(w)/WHEEL_DELTA*5,20,100);layout();return 0;
 }
 if(m==WM_LBUTTONDOWN&&((floating&&!pausedSettings&&((GetKeyState(VK_MENU)&0x8000)||(!locked&&cfg.bar&&GET_Y_LPARAM(l)<22)))||
    (!floating&&state==HOME&&!cfg.mode&&GET_Y_LPARAM(l)<int(H*.085)&&GET_X_LPARAM(l)>W*.56&&GET_X_LPARAM(l)<W*.78))){
  dragging=true;release();GetCursorPos(&dragStart);GetWindowRect(h,&dragRect);SetCapture(h);return 0;
 }
 if(m==WM_MOUSEMOVE&&dragging){POINT p;GetCursorPos(&p);int x=dragRect.left+p.x-dragStart.x,y=dragRect.top+p.y-dragStart.y;
  if(floating){cfg.ox=x;cfg.oy=y;}SetWindowPos(h,nullptr,x,y,0,0,SWP_NOZORDER|SWP_NOACTIVATE|SWP_NOSIZE);return 0;}
 if(m==WM_LBUTTONUP&&dragging){dragging=false;ReleaseCapture();captureMouse();return 0;}
 if(locked&&(m==WM_LBUTTONDOWN||m==WM_RBUTTONDOWN))return 0;
 if(ImGui::GetCurrentContext()&&ImGui_ImplWin32_WndProcHandler(h,m,w,l))return TRUE;
 return DefWindowProcW(h,m,w,l);
}
