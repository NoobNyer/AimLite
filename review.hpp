#pragma once
#include "playback.hpp"
struct TracePoint {
 float ms=0,x=0,y=0,yaw=0,pitch=0,err=0,on=0;
 int ads=0,down=0,shot=0,hits=0,miss=0,clicks=0,game=0;
 float dpi=0,sens=0;
 float tx=0,ty=0,fw=1,fh=1,pts=-1;
 float eventX=0,eventY=0;
};
struct Review {
 video::Player movie;
 vector<int> anchors;
 bool videoView=false,saving=false;
 double seekTime=0;
 vector<string> files,dates;
 vector<TracePoint> points;
 int selected=0,task=0,speed=2,axis=0;
 float time=0;
 bool playing=false,partial=false;
 wstring file()const{return files.empty()?L"":recordingFolder()+wide(files[selected]);}
 bool exists(const wchar_t*ext)const{return !files.empty()&&GetFileAttributesW((file()+ext).c_str())!=INVALID_FILE_ATTRIBUTES;}
 void read(){
  time=0;playing=partial=videoView=saving=false;points.clear();anchors.clear();movie.close();
  if(files.empty())return;
  saving=rec.pending(file());
  if(exists(L".mp4")){
   videoView=movie.open(file()+L".mp4");
   if(!videoView)notify("内置解码失败，可用外部播放器打开视频");
  }
  FILE*f=_wfopen((file()+L".csv").c_str(),L"rb");if(!f)return;
  char row[512];int clicks=0;
  if(fgets(row,sizeof row,f))while(fgets(row,sizeof row,f)){
   TracePoint q;int g,t;float s,d;
   int n=sscanf(row,"%f,%f,%f,%f,%f,%d,%d,%d,%d,%d,%f,%f,%d,%d,%f,%f,%f,%f,%f,%f,%f,%f,%f",&q.ms,&q.x,&q.y,&q.yaw,&q.pitch,
     &q.ads,&q.down,&q.shot,&q.hits,&q.miss,&q.err,&q.on,&g,&t,&s,&d,&q.tx,&q.ty,&q.fw,&q.fh,&q.pts,&q.eventX,&q.eventY);
   if((n!=16&&n!=23)||g<0||g>=8||t<0||t>=18||!isfinite(q.ms+q.x+q.y+q.yaw+q.pitch+q.err+q.on+s+d+q.tx+q.ty+q.fw+q.fh+q.pts+q.eventX+q.eventY)||q.ms<0||
      (n==23&&(q.tx<.00001f||q.ty<.00001f||q.fw<=0||q.fh<=0||q.fw>1||q.fh>1))||
      max({abs(q.x),abs(q.y),abs(q.yaw),abs(q.pitch)})>1e15f||(!points.empty()&&q.ms<points.back().ms)){partial=true;break;}
   if(points.empty())task=t;
   if(n==16){q.eventX=q.yaw;q.eventY=q.pitch;}
   q.game=g;q.dpi=d;q.sens=s;
   clicks+=q.shot!=0;q.clicks=clicks;
   if(points.size()>=1000000){partial=true;break;}
   if(q.pts>=0&&(anchors.empty()||q.pts>points[anchors.back()].pts))anchors.push_back(int(points.size()));
   points.push_back(q);
  }
  fclose(f);
 }
 void scan(){
  files.clear();dates.clear();selected=0;
  WIN32_FIND_DATAW fd{};
  HANDLE search=FindFirstFileW((recordingFolder()+L"AL_*").c_str(),&fd);
  if(search!=INVALID_HANDLE_VALUE){
   do{
    wstring n=fd.cFileName;
    if((fd.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)||n.size()!=26||(n.substr(22)!=L".csv"&&n.substr(22)!=L".mp4"))continue;
    if(n.substr(0,3)!=L"AL_"||n[11]!=L'_'||n[18]!=L'_')continue;
    bool digits=true;for(int i=3;i<22;i++)if(i!=11&&i!=18&&(n[i]<L'0'||n[i]>L'9'))digits=false;
    if(digits)files.emplace_back(n.begin(),n.begin()+22);
   }while(FindNextFileW(search,&fd));
   FindClose(search);
  }
  sort(files.rbegin(),files.rend());files.erase(unique(files.begin(),files.end()),files.end());
  for(auto&n:files)dates.push_back(n.substr(3,4)+"-"+n.substr(7,2)+"-"+n.substr(9,2)+"    "+n.substr(12,2)+":"+n.substr(14,2)+":"+n.substr(16,2)+"."+n.substr(19,3));
  read();
 }
 void open(){scan();page=3;binding=-1;}
 void playVideo(){
  playing=false;
  if(rec.pending(file())){notify("视频正在保存，请稍后再试");return;}
  if(!exists(L".mp4")){notify("本次没有可用视频");return;}
  if(!testing&&INT_PTR(ShellExecuteW(win,L"open",(file()+L".mp4").c_str(),nullptr,nullptr,SW_SHOW))<=32)notify("请在录制目录选择播放器打开");
 }
 int currentPoint(float ms,bool video)const{
  if(video&&!anchors.empty()){
   auto a=upper_bound(anchors.begin(),anchors.end(),ms+.6f,[&](float v,int i){return v<points[i].pts;});
   return a==anchors.begin()?anchors.front():*prev(a);
  }
  return max(0,int(upper_bound(points.begin(),points.end(),ms,[](float v,const TracePoint&q){return v<q.ms;})-points.begin())-1);
 }
 void film(){
  constexpr float cx=427,cy=386;
  {UniformUI frame(cx,cy);dl->AddImage((ImTextureID)movie.image,pos(43,170),pos(811,602));}
  rect(827,170,290,432,pal.card,13);
  label(850,203,points.empty()?"仅视频":tasks[task],21,pal.ink,0,true);
  label(850,239,fmt("%up    /    %u FPS",movie.height,movie.fps),16,pal.sub);
  line(850,266,1094,266,fade(pal.sub,44));
  if(points.empty()){
   label(850,312,"此视频没有配对的轨迹。",16,pal.sub);
   label(850,348,"下次可选择「视频 + 轨迹」。",16,pal.sub);
   return;
  }
  float at=float(movie.pts/10000.);
  int k=currentPoint(at,true);
  auto&p=points[k];
  C hit=rgb(0x32e4a9),miss=rgb(0xff5675),path=rgb(0x65dfff),dark=rgb(0x06121c,215);
  rx=850;ry=281;toggleRow("鼠标轨迹",cfg.trail,nullptr,190);toggleRow("命中与失误",cfg.markers,nullptr,190);
  line(850,390,1094,390,fade(pal.sub,44));
  ring(858,428,5,hit,2.2);label(877,428,"命中",16,pal.sub);label(1093,428,to_string(p.hits),19,pal.ink,2,true);
  auto cross=[](float x,float y,float r,C c,float w){line(x-r,y-r,x+r,y+r,c,w);line(x-r,y+r,x+r,y-r,c,w);};
  cross(858,467,4,miss,2.3);label(877,467,"失误",16,pal.sub);label(1093,467,to_string(p.miss),19,pal.ink,2,true);
  label(850,508,"目标偏差",16,pal.sub);label(1093,508,fmt("%.2f°",p.err),17,pal.ink,2);
  label(850,565,partial?"轨迹数据不完整":anchors.empty()?"旧版录像，位置为估算值":fmt("同步帧    %.3f s",at*.001),15,pal.accent);
  if((!cfg.trail&&!cfg.markers)||(partial&&at>points.back().ms+40))return;
  UniformUI frame(cx,cy);
  double ty=p.ty?p.ty:cfg.profiles[p.game].tangent(p.ads),tx=p.tx?p.tx:ty*aspect();
  float w=384*p.fw,h=216*p.fh;
  // Reproject past aim rays into this exact recorded camera. The crosshair
  // itself is fixed at screen centre, including while scoped or stretched.
  V3 forward=dir(p.yaw,p.pitch),right=dir(p.yaw+90,0),up=dir(p.yaw,p.pitch+90);
  auto project=[&](const TracePoint&q,P&v,bool mark=false){
   V3 a=mark?dir(q.eventX,q.eventY):dir(q.yaw,q.pitch);double z=a.dot(forward);if(z<=.001)return false;
   double x=a.dot(right)/(z*tx),y=-a.dot(up)/(z*ty);
   if(abs(x)>4||abs(y)>4)return false;
   v=P(cx+w*x,cy+h*y);return true;
  };
  dl->PushClipRect(pos(cx-w,cy-h),pos(cx+w,cy+h),true);
  int begin=k;while(begin>0&&p.ms-points[begin-1].ms<1250&&k-begin<2000)begin--;
  if(cfg.trail){
   bool have=false;P prev;
   for(int i=begin;i<=k;i++){
    auto&q=points[i];float alpha=1-(p.ms-q.ms)/850;P cur;
    if(alpha<=0||!project(q,cur)){have=false;continue;}
    if(have){
     line(prev.x,prev.y,cur.x,cur.y,fade(dark,int(155*alpha)),4);
     line(prev.x,prev.y,cur.x,cur.y,fade(path,int(255*alpha)),2);
    }
    prev=cur;have=true;
   }
   ring(cx,cy,5,dark,3);ring(cx,cy,5,path,1.6);
  }
  if(cfg.markers)for(int i=max(1,begin);i<=k;i++){
   auto&q=points[i];auto&prev=points[i-1];
   bool ok=q.hits>prev.hits;
   if(!ok&&((!q.shot&&!q.tx)||q.miss<=prev.miss))continue;
   P v;if(!project(q,v,true))continue;
   float age=p.ms-q.ms,r=8+3*max(0.f,1-age/160);
   int a=int(min(1.f,(1250-age)/350)*255);
   if(ok){ring(v.x,v.y,r,fade(dark,a),4.6);ring(v.x,v.y,r,fade(hit,a),2.7);}
   else{cross(v.x,v.y,r*.78,fade(dark,a),4.7);cross(v.x,v.y,r*.78,fade(miss,a),2.7);}
  }
  dl->PopClipRect();
 }
 void draw(){
  if(saving&&!rec.pending(file()))read();
  label(43,124,"训练复盘",28,pal.ink,0,true);
  if(!files.empty()){
   I::SetCursorScreenPos(pos(203,106));I::SetNextItemWidth(293*SX);
   if(I::BeginCombo("##recordings",dates[selected].c_str(),ImGuiComboFlags_HeightLarge)){
    for(int i=0;i<int(files.size());i++){
     if(I::Selectable(dates[i].c_str(),selected==i)){selected=i;read();}
     if(i==selected)I::SetItemDefaultFocus();
    }
    I::EndCombo();
   }
  }
  if(button("reload","刷新",508,103,74,40))scan();
  if(movie.reader&&!points.empty()&&button("switchView",videoView?"轨迹图":"视频复盘",593,103,107,40,2))videoView=!videoView;
  if(button("playMovie","外部播放",711,103,122,40))playVideo();
  if(button("folder","录制目录",849,103,125,40))openRecordings();
  if(button("return","返回记录",990,103,127,40)){page=2;playing=false;}
  if(!videoView)rect(43,170,1074,438,pal.card,15);
  if(points.empty()&&!videoView){
   label(580,318,files.empty()?"还没有录制片段":exists(L".mp4")?"这段录像仅包含视频":"该片段没有可用的轨迹数据",24,pal.ink,1,true);
   label(580,373,keyname(cfg.key[5])+"   训练时按一次开始录制，再按一次保存",17,pal.sub,1);
   if(button("goSettings","录制设置",495,414,170,43,2)){page=1;tab=7;}
   return;
  }
  float duration=videoView?movie.duration:points.back().ms;
  time=min(time,duration);
  static constexpr float speeds[]={.25f,.5f,1,2};
  if(playing){time=min(duration,time+I::GetIO().DeltaTime*1000*speeds[speed]);if(time>=duration)playing=false;}
  if(button("go",playing?"暂停":"播放",43,642,117,46,1)){
   if(time>=duration)time=0;
   playing=!playing;
  }
  I::SetCursorScreenPos(pos(186,649));I::SetNextItemWidth(477*SX);
  if(I::SliderFloat("##timeline",&time,0,max(.001f,duration),"",ImGuiSliderFlags_NoInput))playing=false;
  bool seeking=I::IsItemActive();
  label(683,665,fmt("%.2fs / %.2fs",time*.001,duration*.001),16,pal.ink);
  auto combo=[&](float x,float w,const char*n,int&value,const char*items){
   I::SetCursorScreenPos(pos(x,649));I::SetNextItemWidth(w*SX);I::Combo(n,&value,items);
  };
  combo(860,105,"##rate",speed,"0.25x\0" "0.5x\0" "1x\0" "2x\0");
  if(videoView){
   double step=1000./max(1u,movie.fps);
   if(button("prevF","上一帧",974,644,68,42,0,15)){time=max(0.,movie.pts/10000.-step+.01);playing=false;}
   if(button("nextF","下一帧",1049,644,68,42,0,15)){time=movie.next?float(movie.ahead/10000.):duration;playing=false;}
   if(!seeking||now()>=seekTime){
    if(!movie.show(time)){
     playing=videoView=false;movie.close();notify("解码中断，可选择外部播放");return;
    }
    if(seeking)seekTime=now()+.075;
   }
   film();return;
  }
  combo(980,137,"##axis",axis,"鼠标位移\0镜头角度\0");
  int current=currentPoint(time,false);
  auto&p=points[current];
  label(68,201,axis?"镜头转角   /   °":"原始位移   /   counts",18,pal.ink,0,true);
  C hit=rgb(0x28caa0),miss=rgb(0xff6379),shot=rgb(0xf4b34d);
  auto legend=[&](int x,C c,string text){dot(x,201,4,c);label(x+12,201,text,15,pal.sub);};
  legend(477,shot,"开枪");legend(553,hit,"命中");legend(632,miss,"失误");legend(709,pal.accent,"当前");
  rect(66,232,724,347,pal.panel,10);
  for(int i=-6;i<=6;i++)line(428+i*52,242,428+i*52,569,fade(pal.sub,i?17:36));
  for(int i=-3;i<=3;i++)line(76,405+i*52,780,405+i*52,fade(pal.sub,i?17:36));
  auto X=[&](const TracePoint&q){return axis?q.yaw:q.x;};
  auto Y=[&](const TracePoint&q){return axis?-q.pitch:q.y;};
  float l=X(points.front()),r=l,u=Y(points.front()),b=u;
  for(auto&q:points){l=min(l,X(q));r=max(r,X(q));u=min(u,Y(q));b=max(b,Y(q));}
  float scale=min(674*SX/max(.001f,r-l),300*SY/max(.001f,b-u));
  auto pt=[&](int i){return P(428+scale/SX*(X(points[i])-(r+l)*.5f),405+scale/SY*(Y(points[i])-(u+b)*.5f));};
  int step=max(1,int(points.size()/1600));
  auto path=[&](int first,int last,int stride,C c,float weight){
   for(int j=first;j<last;j+=stride){auto a=pt(j),z=pt(min(j+stride,last));line(a.x,a.y,z.x,z.y,c,weight);}
  };
  path(0,int(points.size())-1,step,fade(pal.sub,61),1.15);
  path(0,current,step,fade(pal.accent,146),1.5);
  int recent=current;while(recent>0&&p.ms-points[recent-1].ms<900&&current-recent<450)recent--;
  path(recent,current,1,pal.accent,2.7);
  int shown=0;
  for(int i=current;i>0&&shown<600;i--){
   auto&q=points[i];auto&prev=points[i-1];
   C c=q.hits>prev.hits?hit:q.miss>prev.miss?miss:q.shot?shot:0;
   if(c){P z=pt(i);dot(z.x,z.y,3.6f,c);shown++;}
  }
  P cur=pt(current);
  ring(cur.x,cur.y,8,pal.accent,2);dot(cur.x,cur.y,3,pal.ink);
  label(828,201,tasks[task],21,pal.ink,0,true);
  label(828,241,fmt("%s   /   %.0f DPI",games[p.game].name,p.dpi),15,pal.sub);
  line(826,268,1095,268,fade(pal.sub,42));
  const char*names[]={"灵敏度","开枪次数","命中 / 失误","最近目标偏差","有效跟枪","开镜","水平位移","垂直位移"};
  string values[]={fmt("%.6g",p.sens),to_string(p.clicks),fmt("%d / %d",p.hits,p.miss),fmt("%.2f°",p.err),fmt("%.2f s",p.on*.001),p.ads?"是":"否",fmt("%.0f",p.x),fmt("%.0f",p.y)};
  for(int i=0;i<8;i++){label(828,300+38*i,names[i],16,pal.sub);label(1090,300+38*i,values[i],17,i==2?pal.accent:pal.ink,2,true);}
  if(partial)label(45,718,"仅显示文件中可读取的前段数据",15,miss);
 }
} review;
