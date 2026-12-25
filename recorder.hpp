#pragma once
#include "video.hpp"
wstring recordingFolder(){return customDir.empty()?root+L"Recordings\\":customDir;}
string folderText(){
 auto w=recordingFolder();string s(w.size()*4,0);
 s.resize(WideCharToMultiByte(CP_UTF8,0,w.data(),int(w.size()),s.data(),int(s.size()),nullptr,nullptr));return s;
}
bool reloadFonts=false;
bool setFolder(wstring path){
 if(!path.empty()){
  if(path.back()!=L'\\')path+=L'\\';
  if(path.size()>218){notify("路径过长，请选择更短的目录");return false;}
  HANDLE h=CreateFileW(path.c_str(),FILE_ADD_FILE,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
   nullptr,OPEN_EXISTING,FILE_FLAG_BACKUP_SEMANTICS,nullptr);
  if(h==INVALID_HANDLE_VALUE){notify("无法写入，请选择其他目录");return false;}
  CloseHandle(h);
 }
 customDir=path;settings(false);reloadFonts=!testing;
 notify("已更改目录，下次录制时生效");return true;
}
void chooseFolder(){
 IFileOpenDialog*dlg=nullptr;IShellItem*item=nullptr;
 HRESULT hr=CoCreateInstance(CLSID_FileOpenDialog,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&dlg));
 if(SUCCEEDED(hr)){
  dlg->SetTitle(L"选择录像和轨迹的保存目录");
  hr=dlg->SetOptions(FOS_PICKFOLDERS|FOS_FORCEFILESYSTEM|FOS_PATHMUSTEXIST|FOS_DONTADDTORECENT);
  if(SUCCEEDED(SHCreateItemFromParsingName(recordingFolder().c_str(),nullptr,IID_PPV_ARGS(&item)))){dlg->SetFolder(item);drop(item);}
  if(SUCCEEDED(hr))hr=dlg->Show(win);
  if(SUCCEEDED(hr))hr=dlg->GetResult(&item);
  PWSTR name=nullptr;if(SUCCEEDED(hr))hr=item->GetDisplayName(SIGDN_FILESYSPATH,&name);
  if(SUCCEEDED(hr)){setFolder(name);CoTaskMemFree(name);}
  drop(item);drop(dlg);
 }
 if(FAILED(hr)&&hr!=HRESULT_FROM_WIN32(ERROR_CANCELLED))notify("无法选择录制目录");
}
void trainingView(int&w,int&h,double ratio){
 w=W;h=H;
 if(!cfg.stretch){w=min(W,int(H*ratio+.5));h=min(H,int(W/ratio+.5));}
}
bool makeFolder(){
 auto path=recordingFolder();
 return CreateDirectoryW(path.c_str(),nullptr)||GetLastError()==ERROR_ALREADY_EXISTS;
}
void openRecordings(){
 if(!testing&&(!makeFolder()||INT_PTR(ShellExecuteW(win,L"open",recordingFolder().c_str(),nullptr,nullptr,SW_SHOW))<=32))
  notify("无法打开录制目录");
}
struct Recorder {
 FILE*csv=nullptr;video::Pipeline render;
 video::Job *active=nullptr,*jobs[2]{};
 double startTime=0,lastTime=-1,trackStart=0;
 long long originX=0,originY=0;
 int initHits=0,initMiss=0,prevHits=0,prevMiss=0,frames=0,failures=0;
 bool autoPending=false;
 wstring base;
 bool on()const{return csv||active;}
 double elapsed()const{return max(0.,run.t-startTime);}
 const char*mode()const{return active?(csv?"MP4 + CSV":"MP4"):"CSV";}
 void poll(bool wait=false){
  for(auto &job:jobs)if(job&&WaitForSingleObject(job->thread,wait?INFINITE:0)==WAIT_OBJECT_0){
   bool current=active==job;
   if(current){active=nullptr;render.clear();}
   if(FAILED(job->result)){
    failures++;
    notify(csv?"视频编码失败，仍在记录轨迹":"视频保存失败，请检查磁盘和媒体组件");
   }else if(!on())notify("录像已保存，可在记录中复盘");
   delete job;job=nullptr;
  }
 }
 bool pending(const wstring&path)const{
  for(auto j:jobs)if(j&&j->path==path)return true;
  return false;
 }
 void sample(bool shot=false,bool force=false,double shotError=-1,double frameMs=-1,const Ball*expired=nullptr){
  if(!csv)return;
  int hits=run.out.hits-initHits,miss=run.out.miss-initMiss;
  double t=elapsed();
  if(!force&&!shot&&hits==prevHits&&miss==prevMiss&&t-lastTime<1./120.-1e-7)return;
  double deviation=shotError;if(deviation<0)run.nearest(deviation);
  int w,h;double ratio=aspect(),ty=cfg.p().tangent(run.ads);trainingView(w,h,ratio);
  double scale=min(16./W,9./H);
  int n=fprintf(csv,"%.3f,%lld,%lld,%.8f,%.8f,%d,%d,%d,%d,%d,%.4f,%.3f,%d,%d,%.6f,%.0f,%.8f,%.8f,%.7f,%.7f,%.4f,%.8f,%.8f\n",
    t*1000,run.cam.dx-originX,run.cam.dy-originY,run.cam.x,run.cam.y,int(run.ads),int(run.down),int(shot),
    hits,miss,deviation,(run.on-trackStart)*1000,run.out.game,run.out.task,run.out.sens,cfg.profiles[run.out.game].dpi,
    ty*ratio,ty,w*scale/16,h*scale/9,frameMs,expired?expired->x:run.cam.x,expired?expired->y:run.cam.y);
  prevHits=hits;prevMiss=miss;lastTime=t;
  if(n<0){fclose(csv);csv=nullptr;failures++;notify("轨迹写入失败，请检查磁盘空间");}
 }
 void endMovie(){
  if(!active)return;
  if(!render.drain(*active,true)){failures++;notify("视频读回失败");}
  active->finish(LONGLONG(elapsed()*video::ticks));active=nullptr;render.clear();
 }
 void stop(){
  run.onExpiry=nullptr;
  autoPending=false;if(!on())return;
  bool movie=active!=nullptr;endMovie();
  bool traced=csv!=nullptr;
  if(csv&&lastTime!=elapsed())sample(false,true);
  if(csv){int err=fclose(csv);csv=nullptr;
   if(err){failures++;notify("轨迹保存失败");return;}}
  else if(traced)return;
  if(movie)notify(traced?"轨迹已保存，正在完成视频":"正在完成视频");
  else notify("轨迹已保存，可在记录中复盘");
 }
 bool startMovie(){
  if(!video::mf.available())return false;
  for(auto&j:jobs)if(!j){
   render.size(cfg.recRate>=2);
   if(!render.create()){render.clear();return false;}
   j=new video::Job;
   j->size(cfg.recRate>=2);
   if(!j->begin(base,(cfg.recRate&1)?60:30)){
    render.clear();delete j;j=nullptr;return false;
   }
   active=j;return true;
  }
  return false;
 }
 void begin(){
  autoPending=false;
  if(on()||state!=PLAY||run.cal||countdownLeft>0)return;
  poll();if(!makeFolder()){notify("不能创建录制文件夹");return;}
  SYSTEMTIME st;GetLocalTime(&st);
  wstring prefix=recordingFolder()+wide(fmt("AL_%04d%02d%02d_%02d%02d%02d_",st.wYear,st.wMonth,st.wDay,st.wHour,st.wMinute,st.wSecond));
  for(int i=0;i<1000;i++){
   base=prefix+wide(fmt("%03d",(st.wMilliseconds+i)%1000));
   if(!pending(base)&&GetFileAttributesW((base+L".csv").c_str())==INVALID_FILE_ATTRIBUTES&&
      GetFileAttributesW((base+L".mp4").c_str())==INVALID_FILE_ATTRIBUTES&&
      GetFileAttributesW((base+L".pending.mp4").c_str())==INVALID_FILE_ATTRIBUTES)break;
   if(i==999){notify("无法创建新的录制文件");return;}
  }
  startTime=run.t;originX=run.cam.dx;originY=run.cam.dy;initHits=run.out.hits;initMiss=run.out.miss;
  trackStart=run.on;lastTime=-1;frames=prevHits=prevMiss=0;
  if(cfg.recMode!=1){
   csv=_wfopen((base+L".csv").c_str(),L"wb");
   if(csv){
    setvbuf(csv,nullptr,_IOFBF,65536);
    fputs("time_ms,raw_x,raw_y,yaw_deg,pitch_deg,ads,holding,shot,hits,misses,nearest_deg,on_target_ms,game_id,task_id,sensitivity,dpi,tan_x,tan_y,view_w,view_h,frame_pts_ms,event_yaw,event_pitch\n",csv);
    run.onExpiry=expiredBall;
    sample(false,true);
   }
  }
  if(cfg.recMode!=2&&!startMovie()){
   failures++;notify(csv?"视频不可用，已改为仅记录轨迹":"视频不可用，请检查媒体组件或稍后再试");
  }else if(cfg.recMode!=1&&!csv){failures++;notify(active?"轨迹文件不可用，仅录制视频":"无法写入轨迹文件");}
  else until=0;
 }
 void toggle(){
  if(on())stop();
  else if(state==PLAY&&countdownLeft>0){autoPending=!autoPending;notify(autoPending?"倒计时结束后开始录制":"已取消本轮录制");}
  else if(state==PLAY&&!run.cal)begin();
  else notify("请在正式训练时开始录制");
 }
 void frame(){
  if(!on()||state!=PLAY||run.cal||dragging||countdownLeft>0)return;
  if(active){
   int prev=render.last;
   if(!render.feed(*active,elapsed())){endMovie();failures++;notify("无法读取训练画面，视频已停止");}
   else if(render.last!=prev){
    frames++;
    sample(false,true,-1,prev<0?0:double(render.last*video::ticks/active->fps)/10000);
    return;
   }
  }
  sample();
 }
 static void expiredBall(const Ball&b);
 void shutdown(){stop();poll(true);video::mf.unload();}
} rec;
void Recorder::expiredBall(const Ball&b){rec.sample(false,true,-1,-1,&b);}
