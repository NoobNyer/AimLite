#include "imgui_internal.h"
bool paint();
float testUIstep=1.f/60;
bool capture(const char*name){
 if(!paint())return false;
 ID3D11Texture2D*src=nullptr,*dest=nullptr;
 if(FAILED(swapchain->GetBuffer(0,IID_PPV_ARGS(&src))))return false;
 D3D11_TEXTURE2D_DESC td{};src->GetDesc(&td);td.Usage=D3D11_USAGE_STAGING;td.BindFlags=0;td.CPUAccessFlags=D3D11_CPU_ACCESS_READ;td.MiscFlags=0;
 if(FAILED(dev->CreateTexture2D(&td,nullptr,&dest)))return false;
 dc->CopyResource(dest,src);D3D11_MAPPED_SUBRESOURCE m{};
 if(FAILED(dc->Map(dest,0,D3D11_MAP_READ,0,&m)))return false;
 BITMAPFILEHEADER hdr={0x4D42,DWORD(W*H*4+54),0,0,54};
 BITMAPINFOHEADER bi={40,W,-H,1,32,BI_RGB,DWORD(W*H*4),0,0,0,0};
 FILE*f=fopen(name,"wb");if(!f)return false;fwrite(&hdr,14,1,f);fwrite(&bi,40,1,f);
 for(int y=0;y<H;y++){vector<unsigned char>b((BYTE*)m.pData+y*m.RowPitch,(BYTE*)m.pData+y*m.RowPitch+W*4);
 for(int x=0;x<W;x++)swap(b[x*4],b[x*4+2]);fwrite(b.data(),1,b.size(),f);}
 fclose(f);dc->Unmap(dest,0);drop(dest);drop(src);return true;
}
template<class Check> void motionTests(Check check){
 auto original=cfg;cfg=Config{};page=0;tab=0;category=0;state=HOME;
 auto&io=I::GetIO();auto&trans=motion::transition;
 auto step=[](float time){testUIstep=time;paint();};
 auto snap=[](const char*file,float t){testUIstep=t;return capture(file);};
 auto click=[&](float x,float y){
  io.AddMousePosEvent(x,y);step(.011f);
  io.AddMouseButtonEvent(0,true);step(.015f);
  io.AddMouseButtonEvent(0,false);step(.014f);
 };
 auto thumb=[&](const char*name){
  ImGuiID id=ImHashStr(name,0,ImHashStr("AimLite"));
  auto it=motion::tracks.find({id,motion::Thumb});
  return it==motion::tracks.end()?-1.f:it->second.sample();
 };
 step(.3f);step(.3f);
 click(224,385);check(category==1&&trans.active.part==motion::Grid,"category change");
 step(.18f);check(!trans.view,"category texture released");
 click(192,467);check(cfg.task==6&&trans.active.part==motion::Title,"selected task title");
 step(.19f);
 click(460,40);check(page==1&&trans.active.part==motion::Page,"menu click + old frame retained");
 check(snap("motion-page.bmp",.084f)&&trans.alpha>0&&trans.alpha<.16&&trans.incoming>.25&&trans.incoming<.5,"page fade through midpoint");
 click(370,36);check(page==2&&trans.active.part==motion::Page,"redirect page mid-animation");
 step(.3f);check(!trans.view,"finished transition releases snapshot");
 click(464,40);step(.23f);
 click(612,336);
 check(!cfg.p().link&&thumb("##同步水平与垂直")>.99f,"switch changes setting immediately");
 bool thumbSnap=snap("motion-switch.bmp",.041f);
 float half=thumb("##同步水平与垂直");
 check(thumbSnap&&half>.25&&half<.7,"thumb between endpoints at 41 ms");
 click(612,336);
 float reverse=thumb("##同步水平与垂直");
 check(cfg.p().link&&reverse>0&&reverse<half,"switch reverses from current position");
 step(.225f);check(thumb("##同步水平与垂直")==1,"thumb settles at enabled endpoint");
 click(98,425);check(tab==5&&trans.active.part==motion::Settings,"settings slide");
 step(.24f);click(1040,398);
 check(cfg.pct==75,"preset button action during feedback");
 click(612,235);step(.092f);
 check(!cfg.lock&&thumb("##锁定宽高比")>0&&thumb("##锁定宽高比")<.35,"unfold height slider");
 step(.2f);click(95,300);step(.25f);click(444,506);
 step(.01f);step(.09f);check(cfg.theme==2&&pal.bg!=themes[0].bg&&pal.bg!=themes[2].bg,"theme intermediate color");
 step(.23f);check(pal.bg==themes[2].bg,"theme settles to exact palette");
 click(612,589);step(.24f);click(92,126);
 check(!cfg.motion&&tab==0&&!trans.view,"motion off has no transition layer");
 click(612,336);check(!cfg.p().link&&thumb("##同步水平与垂直")==0,"motion off snaps switch");
 cfg.motion=1;state=PAUSE;step(.02f);step(.055f);
 check(motion::modal>0&&motion::modal<1,"pause panel enters");
 state=PLAY;step(.01f);check(!trans.view,"no transition over active training");
 cfg=original;state=HOME;page=0;tab=0;category=cfg.task/6;testUIstep=1.f/60;
 io.AddMousePosEvent(-FLT_MAX,-FLT_MAX);
}
template<class Check>void recorderTests(Check check){
 auto saved=cfg;auto savedRoot=root;
 wchar_t cwd[32768];GetCurrentDirectoryW(32768,cwd);root=wstring(cwd)+L"\\";
 cfg=Config{};page=1;tab=7;state=HOME;testUIstep=.25f;until=0;paint();testUIstep=1.f/60;
 check(capture("setting7.bmp"),"recording options");
 auto click=[](float x,float y){
  auto&io=I::GetIO();io.AddMousePosEvent(x,y);paint();
  io.AddMouseButtonEvent(0,true);paint();io.AddMouseButtonEvent(0,false);paint();
 };
 auto point=[](int dx,int dy,int flags=0){
  RAWMOUSE m{};m.lLastX=dx;m.lLastY=dy;m.usButtonFlags=flags;
  locked=true;raw(m);locked=false;
 };
 cfg.task=0;cfg.motion=0;cfg.recRate=0;start();
 check(countdownLeft==3&&capture("countdown.bmp"),"new round starts at three");
 point(430,0,RI_MOUSE_LEFT_BUTTON_DOWN);advanceCountdown(1);
 check(countdownLeft==2&&run.t==0&&run.cam.dx==0&&run.out.miss==0&&!run.down,"countdown freezes score and input");
 handleKey(VK_ESCAPE);advanceCountdown(1);check(countdownLeft==2,"pause freezes countdown");
 handleKey(VK_ESCAPE);advanceCountdown(1);
 check(countdownLeft==1&&state==PLAY,"countdown resumes at remaining time");
 run.rng.seed(107);run.load(0);
 handleKey(VK_F6);
 check(rec.autoPending&&!rec.on(),"F6 arms after countdown");
 advanceCountdown(1);check(!countdownLeft&&run.t==0&&rec.elapsed()==0,"recording clock starts at zero");
 cfg.countdown=0;
 check(rec.csv&&rec.active,"F6 starts MP4 and CSV");
 wstring base=rec.base;
 // Aim at the center of the first ball and then fire outside the targets.
 int dx=lround(run.balls[0].x/.022),dy=lround(-run.balls[0].y/.022);
 for(int i=0;i<120;i++){
  if(i==22){
   point(dx,dy,RI_MOUSE_LEFT_BUTTON_DOWN);point(0,0,RI_MOUSE_LEFT_BUTTON_UP);
  }
  if(i==30){point(-dx,-dy);}
  if(i==36){point(0,965,RI_MOUSE_LEFT_BUTTON_DOWN);point(0,-965,RI_MOUSE_LEFT_BUTTON_UP);}
  if(i==47){
   double elapsed=run.t;int count=rec.frames;double yaw=run.cam.x;
   handleKey(VK_ESCAPE);paint();click(942,83);
   check(pausedSettings&&state==PAUSE,"pause settings button");
   check(capture("pause-settings.bmp"),"pause settings screen");
   click(612,488);check(cfg.p().invert==1,"pause setting changed");
   click(1022,686);
   check(state==PLAY&&!pausedSettings&&run.t==elapsed&&run.cam.x==yaw&&rec.frames==count&&rec.on(),"resume without reset or menu recording");
   cfg.p().invert=0;
  }
  if(i>=55)point(int(27*cos(i*.071)),int(19*sin(i*.091)));
  if(i==63){floating=true;cfg.pct=25;layout();}
  if(i==80){cfg.pct=50;layout();}
  if(i==90){floating=false;layout();}
  paint();dc->Flush();run.tick(1./60);Sleep(10);
 }
 check(run.out.hits==1&&run.out.miss==1,"one hit one miss");
 handleKey(VK_F6);rec.poll(true);
 check(!rec.on()&&rec.failures==0&&GetFileAttributesW((base+L".mp4").c_str())!=INVALID_FILE_ATTRIBUTES,"clip finalized");
 home();review.open();review.playing=false;
 check(!review.points.empty()&&review.file()==base&&review.exists(L".mp4")&&!review.partial,"matched MP4 and CSV");
 if(!review.points.empty()){
  auto&q=review.points.back();
  check(q.hits==1&&q.miss==1&&q.clicks==2&&q.x==run.cam.dx&&q.y==run.cam.dy&&abs(q.ms-2000)<.01,"CSV timeline and raw counts");
  auto firstShot=find_if(review.points.begin(),review.points.end(),[](auto&p){return p.shot==1;});
  check(firstShot!=review.points.end()&&firstShot->err<.03,"shot offset measured before target respawn");
  check(review.videoView&&review.movie.reader&&review.movie.width==1280&&review.anchors.size()>20,"video opens with camera frame anchors");
  review.time=800;testUIstep=.016f;until=0;check(capture("sync.bmp"),"synchronized video view");
  if(review.videoView){
   int k=review.currentPoint(float(review.movie.pts/10000.),true);
   check(review.points[k].hits==1&&review.points[k].miss==1&&abs(review.points[k].pts-review.movie.pts/10000.)<.7,"frame uses matching timestamp and shot results");
   click(1065,299);check(!cfg.trail&&cfg.markers&&capture("marks.bmp"),"trail toggle independent");
   click(1065,350);check(!cfg.trail&&!cfg.markers&&capture("clean.bmp"),"clean video toggle");
   click(1065,299);click(1065,350);
   click(643,120);check(!review.videoView&&capture("trace.bmp"),"trajectory view");
   click(643,120);check(review.videoView,"switch back to video");
  }
  review.time=review.videoView?review.movie.duration:q.ms;
  click(99,657);paint();check(review.playing&&review.time>0&&review.time<100,"in-app playback");
  click(418,665);check(!review.playing&&review.time>800&&review.time<1200,"scrub to midpoint");
  if(review.videoView){
   auto before=review.movie.pts;
   click(1084,665);auto after=review.movie.pts;click(1006,665);
   check(after>before&&abs(review.movie.pts-before)<5000,"next and previous frame");
   click(238,665);check(review.movie.pts<3500000,"backward seek");
  }
 }
 cfg.recMode=2;cfg.recAuto=1;cfg.task=6;start();check(rec.csv&&!rec.active,"auto data-only");
 run.tick(.1);rec.frame();finishRound();
 check(!rec.on()&&GetFileAttributesW((rec.base+L".csv").c_str())!=INVALID_FILE_ATTRIBUTES,"round end saves trace");
 cfg.task=13;start();auto expired=run.balls[0];run.tick(run.life()+.01);rec.frame();rec.stop();home();review.open();
 auto missed=find_if(review.points.begin(),review.points.end(),[](TracePoint&q){return q.miss>0;});
 check(missed!=review.points.end()&&abs(missed->eventX-expired.x)<.00001&&abs(missed->eventY-expired.y)<.00001,"missed timed target records its own location");
 cfg.recMode=1;cfg.recRate=1;start();
 check(!rec.csv&&rec.active,"auto MP4 only");
 for(int i=0;i<60;i++){
  if(i==10){
   floating=true;cfg.pct=33;layout();handleKey(VK_ESCAPE);editPause.enter();paint();
   check(pausedSettings&&W==1160&&H==740,"overlay settings use readable dimensions");
   handleKey(VK_ESCAPE);paint();check(!pausedSettings&&state==PAUSE&&floating&&(GetWindowLongPtrW(win,GWL_EXSTYLE)&WS_EX_TOPMOST),"Esc returns to floating pause menu");
   handleKey(VK_ESCAPE);
  }
  paint();dc->Flush();run.tick(1./60);Sleep(12);
 }
 hide();rec.poll(true);
 check(!rec.on()&&rec.failures==0&&GetFileAttributesW((rec.base+L".mp4").c_str())!=INVALID_FILE_ATTRIBUTES,"hiding overlay finalizes 60fps MP4");
 home();review.open();paint();check(review.videoView&&review.points.empty()&&review.movie.fps==60,"video-only playback");
 auto oldIni=ini;ini=root+L"test-folder.ini";
 wstring folder=root+L"视频 1080p";
 CreateDirectoryW(folder.c_str(),nullptr);
 check(setFolder(folder),"choose Unicode recording folder");
 testing=false;settings(false);customDir.clear();settings(true);testing=true;ini=oldIni;
 check(recordingFolder()==folder+L"\\","recording folder persists");
 page=1;tab=7;reloadFonts=true;cfg.recRate=3;cfg.recMode=0;until=0;check(capture("path.bmp"),"custom folder shown");
 cfg.recMode=0;cfg.recAuto=1;cfg.countdown=1;cfg.task=0;
 for(int rate:{30,60}){
  cfg.recRate=rate==30?2:3;start();
  check(!rec.on()&&rec.autoPending,"automatic recording waits for countdown");
  advanceCountdown(3);check(rec.active&&rec.csv,"1080p auto starts");
  int seconds=wcsstr(GetCommandLineW(),L"--extended")?5:1;
  double stamp=now();
  for(int i=0;i<rate*seconds;i++){
   point(15,0,i==rate/4?RI_MOUSE_RIGHT_BUTTON_DOWN:i==rate/2?RI_MOUSE_RIGHT_BUTTON_UP:0);
   paint();dc->Flush();run.tick(1./rate);
   double left=stamp+(i+1.)/rate-now();if(left>0)Sleep(DWORD(left*1000));
  }
  home();rec.poll(true);review.open();
  auto&m=review.movie;
  check(rec.failures==0&&review.file()==rec.base&&review.videoView&&m.height==1080&&m.width==1920&&int(m.fps)==rate&&abs(m.duration-1000*seconds)<40,
    fmt("1080p%d decode %u x %u @ %u, %.1f ms, %d submitted in %.3f s",rate,m.width,m.height,m.fps,m.duration,rec.frames,now()-stamp));
  if(review.videoView&&!review.anchors.empty()){
   review.time=400;until=0;check(capture(rate==60?"hd60.bmp":"hd30.bmp"),"full-HD frame");
   auto &q=review.points[review.currentPoint(float(m.pts/10000.),true)];
   check(q.ads&&abs(q.pts-m.pts/10000.)<.7,"scope sync in HD");
   review.time=855;paint();review.time=100;paint();
   check(m.pts>=0&&m.pts<=1000100&&!review.points[review.currentPoint(float(m.pts/10000.),true)].ads,"HD backward seek from unscoped frame");
   if(seconds>1){
    for(int t:{3672,1284,4900,233,2000}){
     review.time=t;paint();
     check(m.pts<=t*10000LL+10&&m.pts>=(t-35)*10000LL,fmt("seek to %d ms got %.2f ms",t,m.pts/10000.));
    }
   }
  }
 }
 if(wcsstr(GetCommandLineW(),L"--legacy-test")){
  customDir=root+L"..\\..\\release\\Recordings\\";review.open();
  review.time=23000;paint();
  check(review.videoView&&!review.partial&&!review.points.empty()&&review.anchors.empty()&&review.movie.pts>220000000,"read legacy MP4 and CSV and seek to 23 seconds");
 }
 review.movie.close();setFolder(L"");
 cfg=saved;root=savedRoot;home();page=tab=category=0;until=0;
}
template<class Check> void displayTests(Check check){
 auto saved=cfg;auto oldIni=ini;
 cfg=Config{};cfg.motion=0;state=HOME;page=1;tab=2;floating=pausedSettings=false;until=0;
 layout();paint();paint();
 auto click=[](P p){
  auto&io=I::GetIO();io.AddMousePosEvent(p.x,p.y);paint();
  io.AddMouseButtonEvent(0,true);paint();io.AddMouseButtonEvent(0,false);paint();
  paint();paint();
 };
 auto mode=[&](int target){
  click(pos(526,234));
  auto&open=I::GetCurrentContext()->OpenPopupStack;
  if(open.empty()||!open.back().Window){check(false,"display mode menu opened");return;}
  auto*popup=open.back().Window;auto&dc=popup->DC;
  float gap=I::GetStyle().ItemSpacing.y;
  float step=(dc.CursorMaxPos.y-dc.CursorStartPos.y+gap)/3;
  click({popup->Pos.x+popup->Size.x*.5f,dc.CursorStartPos.y+step*(target+.5f)-gap*.5f});
  check(cfg.mode==target,fmt("display dropdown selects %d (value %d)",target,cfg.mode));
 };
 auto bounds=[&](bool full,const char*action){
  auto&r=monitors[cfg.screen].rc;RECT actual{};GetWindowRect(win,&actual);
  check(bool(EqualRect(&r,&actual))==full&&W==actual.right-actual.left&&H==actual.bottom-actual.top,
   fmt("%s window %dx%d at %ld,%ld monitor %ldx%ld",action,W,H,actual.left,actual.top,r.right-r.left,r.bottom-r.top));
 };
 mode(1);bounds(true,"select borderless");
 click(pos(1022,686));bounds(true,"save borderless");
 click(pos(357,461));bounds(true,"apply borderless");
 mode(0);bounds(false,"select windowed");
 cfg.res=int(find(sizes.begin(),sizes.end(),make_pair(1600,900))-sizes.begin());
 for(int a:{1,2,3,4,5}){
  cfg.aspect=a;cfg.stretch=0;layout();page=0;until=0;paint();paint();
  int w,h;trainingView(w,h,aspect());
  auto end=pos(1160,740);
  check(abs(end.x-W)<.1f&&abs(end.y-H)<.1f&&abs(ox)<.1f&&abs(oy)<.1f&&abs(w-W)<=1&&abs(h-H)<=1,
    fmt("edge fit %d window %dx%d scene %dx%d",a,W,H,w,h));
  capture(fmt("ratio%d.bmp",a).c_str());
  click(pos(461,40));click(pos(95,423));
  check(page==1&&tab==5,fmt("ratio %d hit regions",a));
  if(a==2)capture("ratio-overlay.bmp");
  click(pos(102,240));check(tab==2,fmt("ratio %d display tab",a));
 }
 cfg.aspect=0;
 cfg.res=int(find(sizes.begin(),sizes.end(),make_pair(1280,960))-sizes.begin());cfg.stretch=1;
 click(pos(357,461));
 auto &work=monitors[cfg.screen].work;
 check(W==min(1280L,work.right-work.left)&&H==min(960L,work.bottom-work.top),"apply window resolution");
 mode(2);bounds(true,"select fullscreen");
 click(pos(1022,686));bounds(true,"save fullscreen");
 run.begin();state=PLAY;paint();check(sw==1280&&sh==960,"specified fullscreen renders selected 1280x960");
 state=HOME;paint();mode(1);bounds(true,"fullscreen to borderless");
 state=PLAY;paint();check(sw==W&&sh==H,"borderless renders at desktop size");
 state=HOME;paint();mode(2);paint();capture("display-full.bmp");
 handleKey(cfg.key[3]);paint();bounds(false,"shortcut to window");
 handleKey(cfg.key[3]);paint();bounds(true,"shortcut to fullscreen");
 handleKey(cfg.key[3]);paint();
 run.begin();run.t=1.25;state=PAUSE;editPause.enter();tab=2;paint();paint();
 mode(1);click(pos(1025,685));bounds(true,"save and resume from pause");
 check(state==PLAY&&!pausedSettings&&run.t==1.25,"pause display change retains training");
 pauseGame();floating=true;cfg.pct=40;layout();editPause.enter();tab=2;paint();paint();
 mode(2);click(pos(1023,685));bounds(true,"explicit fullscreen exits floating mode");
 check(!floating&&state==PLAY&&run.t==1.25&&!(GetWindowLongPtrW(win,GWL_EXSTYLE)&WS_EX_TOPMOST),"display switch exits overlay without restarting");
 pauseGame();floating=true;layout();editPause.enter();tab=2;paint();paint();
 click(pos(1023,685));check(floating&&state==PLAY&&W<monitors[0].rc.right-monitors[0].rc.left,"save without mode selection preserves overlay");
 pauseGame();home();cfg=saved;ini=oldIni;tab=0;category=cfg.task/6;layout();paint();
}
template<class Check>void hotTests(Check check){
 auto saved=cfg;cfg=Config{};page=tab=0;state=HOME;
 hidden=true;binding=0;pendingHot=ignoreEcho=0;heldHot=false;
 SendMessageW(win,WM_HOTKEY,VK_F8,0);
 check(floating&&!hidden&&state==PLAY&&binding==-1,"hidden window receives F8 even with stale key binding");
 sampleHot(true,true,false,now());sampleHot(true,true,false,now()+.15);
 check(floating&&!hidden&&!pendingHot,"registered event and sampled edge do not double-toggle");
 sampleHot(false,false,false,now());
 SendMessageW(win,WM_HOTKEY,altId+VK_F8,0);
 check(hidden&&recentHot.find("Ctrl + Alt + F8")!=string::npos,"alternative shortcut hides overlay");
 double t=now()+1;sampleHot(false,false,false,t);
 sampleHot(true,false,false,t+.001);sampleHot(false,false,false,t+.08);
 check(hidden&&!pendingHot,"unregistered modifiers ignored");
 sampleHot(true,true,false,t+.1);sampleHot(true,true,false,t+.18);
 check(floating&&!hidden&&state==PLAY,"shortcut state fallback when primary message missing");
 SendMessageW(win,WM_HOTKEY,VK_F8,0);
 check(!hidden,"suppress late hotkey echo");
 RAWINPUTDEVICE devices[8]{};UINT count=8;
 auto got=GetRegisteredRawInputDevices(devices,&count,sizeof(RAWINPUTDEVICE));
 bool mouseOK=false,keyOK=false;
 for(UINT i=0;got!=UINT(-1)&&i<got;i++){
  if(devices[i].hwndTarget!=win||devices[i].usUsagePage!=1)continue;
  if(devices[i].usUsage==2)mouseOK=true;
  if(devices[i].usUsage==6&&(devices[i].dwFlags&RIDEV_INPUTSINK))keyOK=true;
 }
 check(keyOK&&mouseOK&&rawHotAvailable(),"background function key and mouse registered independently");
 hot=true;actualKey=VK_F8;heldHot=false;rawHeld=false;
 RAWKEYBOARD k{};k.VKey=VK_F7;rawHotEdge(k,t+1,false);
 check(!pendingHot,"ignore non-bound keys");
 k.VKey=VK_F8;rawHotEdge(k,t+1,true);k.Flags=RI_KEY_BREAK;rawHotEdge(k,t+1.01,true);
 check(!pendingHot,"physical combo does not trigger plain shortcut");
 k.Flags=0;rawHotEdge(k,t+2,false);k.Flags=RI_KEY_BREAK;rawHotEdge(k,t+2.005,false);
 sampleHot(false,false,false,t+2.06);
 check(hidden&&recentHot.find("单键兼容")!=string::npos,"5 ms F8 tap works without hotkey message or polling hit");
 SendMessageW(win,WM_HOTKEY,VK_F8,0);
 check(hidden&&!pendingHot,"raw tap plus delayed WM_HOTKEY fires once");
 k.Flags=0;rawHotEdge(k,t+3,false);sampleHot(false,false,false,t+3.06);
 rawHotEdge(k,t+3.35,false);sampleHot(false,false,false,t+3.45);
 check(!hidden&&!pendingHot,"holding F8 does not repeat");
 k.Flags=RI_KEY_BREAK;rawHotEdge(k,t+3.46,false);
 ignoreEcho=0;heldHot=false;
 k.Flags=0;rawHotEdge(k,t+4,false);SendMessageW(win,WM_HOTKEY,VK_F8,0);
 sampleHot(false,false,false,t+4.07);
 check(hidden&&!pendingHot&&recentHot.find("系统热键")!=string::npos,"system event supersedes queued raw shortcut");
 check(configureHotInput(false)&&!rawHotEnabled&&configureHotInput(true),"raw shortcut can be disabled and re-enabled");
 hot=false;actualKey=0;lastSystemHot=-1;
 heldHot=false;pendingHot=ignoreEcho=0;previous=nullptr;
 home();cfg=saved;layout();paint();
}
int tests(double boot){
 FILE*f=fopen("report.txt","w");if(!f)return 9;
 int bad=0;auto check=[&](bool ok,string msg){fprintf(f,"%s %s\n",ok?"PASS":"FAIL",msg.c_str());fflush(f);if(!ok)bad++;};
 check(capture("home.bmp"),fmt("Home warmup=%.3fs",now()-boot));fprintf(f,"renderer=%s\n",warp?"WARP":"GPU");
 if(wcsstr(GetCommandLineW(),L"--display-test")){
  displayTests(check);hotTests(check);
  if(wcsstr(GetCommandLineW(),L"--display-only")){fprintf(f,"%d failures\n",bad);fclose(f);return bad;}
 }
 testUIstep=.25f;
 page=1;for(tab=0;tab<7;tab++)check(capture(fmt("setting%d.bmp",tab).c_str()),fmt("settings %d",tab));
 for(int i=0;i<8;i++){
  cfg.game=i;auto&p=cfg.p();double target=cfg.p().yaw*p.sens*10000;
  Camera c;for(int j=0;j<10000;j++)c.move(1,0,p,false);
  check(abs(c.x-target)<1.e-7&&abs(p.cm()*target*p.dpi-9144000)<.001,fmt("game=%d deg=%.8f cm360=%.5f",i,c.x,p.cm()));
 }
 cfg.game=0;state=PLAY;
 for(int i=0;i<18;i++){
  cfg.task=i;run.begin();run.rng.seed(77);run.load(i==17?0:i);
  bool ok=true;
  for(int j=0;j<15000;j++){
   auto&b=run.balls[0];run.cam.x=b.x;run.cam.y=b.y;
   if(j%32==0)run.click();
   run.tick(1./240);if(!isfinite(b.x+b.y+b.r)||run.n<1||run.n>16)ok=false;
  }
  check(ok&&run.result().score>0&&run.accuracy()<=100.001,fmt("task=%d score=%d",i,run.result().score));
 }
 cfg.task=0;run.begin();run.rng.seed(123);run.load(0);
 check(capture("play.bmp"),"scene");
 for(cfg.style=0;cfg.style<8;cfg.style++)check(paint(),"style");cfg.style=1;
 state=PAUSE;paint();check(capture("pause.bmp"),"pause");state=PLAY;
 floating=true;
 for(int v:{20,25,33,50,75,100}){
  cfg.pct=v;layout();run.cam={};locked=true;RAWMOUSE m{};m.lLastX=5000;raw(m);locked=false;
  bool painted=paint();check(painted&&abs(run.cam.x-110)<1e-10&&(GetWindowLongPtrW(win,GWL_EXSTYLE)&WS_EX_TOPMOST),fmt("topmost %d%% %dx%d %.8f degrees",v,W,H,run.cam.x));
  if(v==25){run.cam={};capture("mini.bmp");}
 }
 floating=false;layout();state=HOME;page=2;
 check(capture("history.bmp")&&!(GetWindowLongPtrW(win,GWL_EXSTYLE)&WS_EX_TOPMOST),"restored");
 cfg.motion=1;motionTests(check);
 bool registered=bindHot(VK_F8);check(registered,fmt("register %s original error=%lu",hotLabel().c_str(),hotError));unbindHot();
 auto original=cfg;wchar_t dir[32768];GetCurrentDirectoryW(32768,dir);ini=wstring(dir)+L"\\roundtrip-test.ini";testing=false;
 cfg.profiles[1].sens=.362929;cfg.profiles[0].lens[2].mul=1.434321;cfg.ox=-270;cfg.setups[6].hp=4;cfg.motion=0;
 settings(false);cfg=Config{};settings(true);
 check(cfg.profiles[1].sens==.362929&&cfg.profiles[0].lens[2].mul==1.434321&&cfg.ox==-270&&cfg.setups[6].hp==4,"config round trip");
 check(cfg.motion==0,"motion preference persists");
 cfg=original;testing=true;
 cfg.game=0;run.begin();state=PLAY;locked=true;RAWMOUSE input{};input.usButtonFlags=RI_MOUSE_RIGHT_BUTTON_DOWN;raw(input);
 input.usButtonFlags=0;input.lLastX=9000;raw(input);check(abs(run.cam.x-88)<.00001,"CS2 ADS first zoom 40/90");
 input.usButtonFlags=RI_MOUSE_RIGHT_BUTTON_UP;input.lLastX=-9000;raw(input);check(abs(run.cam.x)<.00001&&!run.ads,"ADS release");
 locked=false;state=HOME;
 check(abs(cfg.profiles[1].zoom(true)-.8)<1e-10,"Valorant ADS 1.25");
 check(abs(cfg.profiles[2].lens[0].fov-93)<1e-10&&abs(cfg.profiles[2].zoom(true)-tan(46.5*rad)/tan(54.25*rad))<1e-10,"Apex 110 1x");
 for(int i=0;i<8;i++){
  auto&p=cfg.profiles[i];bool ok=true;
  for(int optic=0;optic<8;optic++){
   p.optic=optic;for(int dpi:{400,800,1600,3200}){
    p.dpi=dpi;Camera c;for(int j=0;j<100;j++)c.move(-127,0,p,true);
    ok&=abs(c.x+12700*914.4/(p.cm(true)*dpi))<1e-6;
   }
  }
  check(ok,fmt("game %d - 8 scopes x 4 DPIs",i));p.init(i);
 }
 if(wcsstr(GetCommandLineW(),L"--window-test")){
  desktopCheck=true;RECT oldClip;GetClipCursor(&oldClip);cfg.alpha=89;cfg.pct=33;cfg.autoPlay=1;page=0;
  bool systemTest=wcsstr(GetCommandLineW(),L"--system-hotkey")!=nullptr;
  if(systemTest&&bindHot(VK_F8)&&!modified){
   check(backupHot,"registered simultaneous Ctrl+Alt+F8");
   fprintf(f,"Awaiting OS F8 %lu\n",GetCurrentProcessId());fflush(f);
   double stop=now()+8;bool messageReceived=false,sampled=false;
   while(!floating&&now()<stop){
    MSG msg;
    while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){
     if(msg.message==WM_HOTKEY)messageReceived=true;
     TranslateMessage(&msg);DispatchMessageW(&msg);
    }
    checkHot();if(heldHot)sampled=true;
    if(!floating)Sleep(5);
   }
   check(floating,fmt("received registered OS hotkey message=%d sampled=%d elapsed=%.3f",messageReceived,sampled,now()-stop+8));
   if(!floating){unbindHot();desktopCheck=false;fprintf(f,"%d failures\n",bad);fclose(f);return bad;}
  }else SendMessageW(win,WM_HOTKEY,VK_F8,0);
  unbindHot();
  for(int i=0;i<45&&awaitActivation>0;i++){
   MSG msg;while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE))DispatchMessageW(&msg);
   acceptActivation();Sleep(10);
  }
  check(IsWindowVisible(win)&&floating&&paint()&&SUCCEEDED(swapchain->Present(0,0)),fmt("show hotkey state=%d foreground=%d",int(state),GetForegroundWindow()==win));
  check(state==PLAY&&locked,"acquire training focus + cursor clip");
  SendMessageW(win,WM_KEYDOWN,VK_ESCAPE,0);check(state==PAUSE&&!locked,"Esc frees cursor");
  SendMessageW(win,WM_KEYDOWN,VK_ESCAPE,0);check(state==PLAY&&locked,"Esc resumes");
  run.t=2.5;SendMessageW(win,WM_HOTKEY,VK_F8,0);
  RECT clip;GetClipCursor(&clip);
  check(hidden&&!locked&&!IsWindowVisible(win)&&EqualRect(&clip,&oldClip),"hide + release clip");
  SendMessageW(win,WM_HOTKEY,VK_F8,0);
  check(!hidden&&run.t==2.5,"resume");
  SendMessageW(win,WM_MOUSEWHEEL,MAKEWPARAM(MK_CONTROL,WHEEL_DELTA),0);
  check(cfg.pct==38,"Ctrl+wheel");
  SendMessageW(win,WM_HOTKEY,VK_F8,0);cfg.reset=1;
  SendMessageW(win,WM_HOTKEY,VK_F8,0);check(!hidden&&run.t==0,"restart");
  SendMessageW(win,WM_HOTKEY,VK_F8,0);
  desktopCheck=false;
 }
 if(wcsstr(GetCommandLineW(),L"--record-test")){home();recorderTests(check);}
 fprintf(f,"%d failures\n",bad);fclose(f);return bad;
}

