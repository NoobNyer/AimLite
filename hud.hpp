#include "review.hpp"
void openReview(){review.open();}
void history(){
 static int offset=0;
 label(43,124,"训练记录",29,pal.ink,0,true);
 if(button("review","训练复盘",658,102,142,42,2))openReview();
 if(button("recSettings","录制设置",817,102,141,42)){page=1;tab=7;}
 if(button("csv","导出 CSV",976,102,140,42))notify(exportCSV()?"已导出到记录目录 AimLite.csv":"导出失败，请关闭已打开的 CSV");
 rect(43,170,1074,146,pal.card,13);
 int n=int(records.size()),best=0;double sum=0,acc=0;
 for(auto&r:records){sum+=r.secs;acc+=r.acc;best=max(best,r.score);}
 string fields[]={"训练次数","累计时长","平均命中率","最高分"};
 string vals[]={to_string(n),fmt("%.1f min",sum/60),fmt("%.1f%%",acc/max(1,n)),to_string(best)};
 for(int i=0;i<4;i++){float x=74+194*i;label(x,210,fields[i],16,pal.sub);label(x,262,vals[i],28,pal.ink,0,true);}
 label(850,210,"近 20 次命中率",15,pal.sub);
 for(int i=0;i<min(n,20);i++){float h=records[n-1-i].acc*.54;rect(1080-11*i,285-h,7,h,pal.accent,2);}
 const char*cols[]={"日期","项目","游戏","时长","命中率","得分"};float xx[]={61,288,502,744,885,1012};
 for(int i=0;i<6;i++)label(xx[i],358,cols[i],16,pal.sub);
 if(!n)label(580,477,"完成第一次训练后，成绩会保存在这里",18,pal.sub,1);
 int shown=offset;
 {motion::Slide slide(motion::Rows);
 for(int i=0;i<6&&i+offset<n;i++){
  auto&r=records[n-1-offset-i];time_t t=r.when;char date[60]="";if(auto p=localtime(&t))strftime(date,60,"%Y-%m-%d   %H:%M",p);
  string vs[]={date,tasks[r.task],games[r.game].name,fmt("%.0fs",r.secs),fmt("%.2f%%",r.acc),to_string(r.score)};
  float y=406+i*44;line(43,y-22,1117,y-22,fade(pal.sub,36));for(int j=0;j<6;j++)label(xx[j],y,vs[j],16,j==5?pal.accent:pal.ink);
 }}
 if(offset&&button("prev","上一页",870,671,114,39))offset-=6;
 if(offset+6<n&&button("next","下一页",1000,671,114,39))offset+=6;
 if(shown!=offset)motion::transition.request(motion::Rows,32,377,1095,276,offset>shown?10:-10,0);
}
void crosshair(float x,float y,float factor,bool dynamic){
 UniformUI local(x,y);
 auto&c=cfg.crosses[cfg.reticle];float w=c.width*factor,gap=factor*(c.gap+(dynamic&&c.dynamic?max(0.,1-(run.t-run.lastShot)*6)*6:0)),len=c.len*factor;
 for(int pass=c.outline;pass>=0;pass--){
  C color=pass?rgb(0x080e12,int(c.col[3]*225)):I::ColorConvertFloat4ToU32({c.col[0],c.col[1],c.col[2],c.col[3]});
  float width=w+pass*2*factor;
  if(c.shape==0||c.shape==3)for(int i=0;i<(c.shape==3?3:4);i++){
   int a[]={1,0,-1,0},b[]={0,1,0,-1};line(x+a[i]*gap,y+b[i]*gap,x+a[i]*(gap+len),y+b[i]*(gap+len),color,width);}
  if(c.shape==2)ring(x,y,len+gap,color,width);
  if(c.shape==1||c.dot)dot(x,y,(c.shape==1?len*.5:w*.55)+factor*pass,color);
 }
}
void finishRound(){release();rec.stop();if(run.cal){home();return;}state=DONE;saveResult();}
void training(){
 int w,h;double ratio=aspect();trainingView(w,h,ratio);
 int rw=w,rh=h;
 if(cfg.mode==2&&cfg.res&&!floating){rw=sizes[cfg.res].first;rh=sizes[cfg.res].second;}
 if(draw3d(rw,rh,ratio))dl->AddImage((ImTextureID)sceneView,P((W-w)*.5f,(H-h)*.5f),P((W+w)*.5f,(H+h)*.5f),{0,0},{1,1},IM_COL32(255,255,255,255));
 else notify("渲染失败，请降低分辨率");
 if(state==PLAY){
  SX=SY=S=clamp(min(W/1100.f,H/660.f),.65f,2.1f);ox=oy=0;float x=W*.5/S,y=H*.5/S;
  C white=rgb(0xffffff),mint=rgb(0x73f8d0),black=rgb(0x0d151b,198);
  float top=(floating&&cfg.bar?38:16)+(H-h)*.5f/S;
  if(floating&&cfg.bar){rect(0,0,2*x,24,black,0);label(12,12,"AimLite     /     "+string(tasks[cfg.task]),14,white);}
  if(countdownLeft>0){
   int number=int(ceil(countdownLeft));float phase=number-countdownLeft;
   rect(0,0,x*2,y*2,rgb(0x07141e,125),0);
   dot(x,y,64,black);ring(x,y,61,fade(white,48),3);
   dl->PathArcTo(pos(x,y),61*S,-1.5708f,-1.5708f+6.28318f*(1-phase),80);
   dl->PathStroke(mint,0,3*S);
   string text=to_string(number);float sz=S*(cfg.motion?74+9*pow(1-phase,4):74);
   P c=pos(x,y);c.x-=digits->CalcTextSizeA(sz,1e5,0,text.c_str()).x*.5f;c.y-=sz*.51f;
   dl->AddText(digits,sz,c,white,text.c_str());
   label(x,y+92,rec.autoPending?"准备开始   /   自动录制":"准备开始",18,white,1,true);
   return;
  }
  if(run.cal){
   rect(x-219,top,438,83,black);
   label(x,top+20,fmt("水平 %+.3f°      垂直 %+.3f°",run.cam.x,run.cam.y),20,mint,1,true);
   label(x,top+44,fmt("%lld counts     %.3f cm    /    360° = %.3f cm",run.cam.dx,abs(double(run.cam.dx))*2.54/cfg.p().dpi,cfg.p().cm(run.ads)),16,white,1);
   label(x,top+67,keyname(cfg.key[1])+" 归零    /    右键开镜    /    Esc 暂停",15,white,1);
  }else if(cfg.hud){
   int duration=durations[cfg.s().duration],s=duration?max(0,int(ceil(duration-run.t))):int(run.t);
   rect(x-159,top,318,44,black,22);
   label(x-99,top+21,fmt("%02d:%02d",s/60,s%60),19,white,1,true);
   label(x,top+21,fmt("%.1f%%",run.accuracy()),19,mint,1,true);
   label(x+98,top+21,fmt("%d",run.result().score),19,white,1,true);
   if(cfg.task==17)label(x,top+65,tasks[run.kind],16,white,1,true);
   if(!floating&&x>440&&w/S>770){float pad=(W-w)*.5f/S;rect(pad+18,top,166,36,black);label(pad+101,top+18,tasks[cfg.task],16,white,1);rect(2*x-pad-157,top,140,36,black);label(2*x-pad-87,top+18,fmt("%.0f FPS   Esc",I::GetIO().Framerate),15,white,1);}
  }
  if(rec.on()){
   float bottom=2*y-44-(H-h)*.5f/S;
   int seconds=int(rec.elapsed());
   rect(16,bottom,172,31,black,15);dot(34,bottom+15.5,4.5,rgb(0xff5064));
   label(48,bottom+15,fmt("%02d:%02d   %s",seconds/60,seconds%60,rec.mode()),15,white,0,true);
  }
  crosshair(x,y,1,true);
  if(cfg.fx&&!run.cal&&run.t-run.lastHit<.105)for(int a:{-1,1})for(int b:{-1,1})line(x+a*12,y+b*12,x+a*18,y+b*18,mint,2);
  if(!run.cal){
   double d;int k=run.nearest(d);
   if(k>=0){auto b=run.balls[k];double a=remainder(b.x-run.cam.x,360.),v=run.cam.y-b.y;
    auto fov=cfg.p().tangent(run.ads);if(abs(a)>atan(ratio*fov)/rad||abs(v)>atan(fov)/rad){
     double t=atan2(v,a);float X=x+cos(t)*min(115.f,x*.7f),Y=y+sin(t)*min(115.f,y*.65f);
     dl->AddTriangleFilled(pos(X+cos(t)*10,Y+sin(t)*10),pos(X-sin(t)*6,Y+cos(t)*6),pos(X+sin(t)*6,Y-cos(t)*6),mint);
    }}
  }
  return;
 }
 float reveal=motion::modal;
 rect(-ox/S,-oy/S,W/S,H/S,rgb(0x050c10,int(148*reveal)),0);
 SX=SY=S=min({W/660.f,H/490.f,1.6f});ox=W*.5f-330*S;oy=H*.5f-245*S+round((1-reveal)*10*S);
 int panelStart=dl->VtxBuffer.Size;
 bool done=state==DONE;rect(23,22,614,446,pal.bg,18);border(23,22,614,446,fade(pal.sub,70),18);
 label(330,67,run.cal?"灵敏度校准":tasks[cfg.task],19,pal.accent,1,true);
 if(!done&&button("pause-settings","设置",514,46,91,40,2,17))editPause.enter();
 label(330,124,done?fmt("%d 分",run.result().score):"已暂停",37,pal.ink,1,true);
 auto v=run.result();bool tracking=run.track()||cfg.task==17;
 if(!run.cal){
  string fields[]={"命中率","时间",tracking?"平均偏差":"命中 / 失误",tracking?"最长追踪":"最大连击",tracking?"变向恢复":"目标响应",tracking?"跟枪时间":"命中间隔"};
  string vals[]={fmt("%.2f%%",v.acc),fmt("%.1fs",v.secs),tracking?fmt("%.2f°",v.offset):fmt("%d / %d",v.hits,v.miss),tracking?fmt("%.2fs",v.longest):to_string(v.combo),fmt("%.0f ms",tracking?v.recover:v.react),tracking?fmt("%.2fs",run.on):fmt("%.0f ms",v.hits?v.secs*1000/v.hits:0)};
  for(int i=0;i<6;i++){float x=150+i%3*180,y=185+i/3*80;label(x,y,fields[i],16,pal.sub,1);label(x,y+30,vals[i],22,pal.ink,1,true);}
 }else{label(330,205,fmt("水平转角    %.4f°",run.cam.x),22,pal.ink,1);label(330,256,fmt("移动距离    %.4f cm",abs(double(run.cam.dx))*2.54/cfg.p().dpi),22,pal.ink,1);}
 if(done){
  int best=0,last=0;for(int i=int(records.size())-2;i>=0;i--)if(records[i].task==cfg.task){if(!last)last=records[i].score;best=max(best,records[i].score);}
  label(330,341,fmt("%s    /    较上次  %+d",v.score>best?"个人新高":"本次得分",v.score-last),16,pal.accent,1);
 }
 else if(!run.cal)label(330,341,rec.on()?"录制已暂停，继续训练后恢复":keyname(cfg.key[5])+"   训练中录制",15,pal.sub,1);
 if(button("resume",done?"再来一次":"继续训练",60,378,172,50,1)){if(done)start();else resume();}
 if(button("home","返回主页",244,378,172,50))home();
 if(button("end",floating&&done?"隐藏窗口":done?"查看记录":run.cal?"重新校准":"结束并保存",428,378,172,50)){
  if(done){if(floating)hide();else{home();page=2;}}else if(run.cal)start(true);else finishRound();}
 if(reveal<1)for(int i=panelStart;i<dl->VtxBuffer.Size;i++){
  C& c=dl->VtxBuffer[i].col;
  c=fade(c,int((c>>24)*reveal));
 }
}
void frame(){
 SX=W/1160.f;SY=H/740.f;S=min(SX,SY);ox=oy=0;
 if(!menuVisible()){ox=(W-1160*S)/2;oy=(H-740*S)/2;SX=SY=S;}
 motion::begin();style();
 I::SetNextWindowPos({0,0});I::SetNextWindowSize({float(W),float(H)});
 I::Begin("AimLite",nullptr,ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoBackground|ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoBringToFrontOnFocus);
 dl=I::GetWindowDrawList();I::SetWindowFontScale(16.5f*S/regular->FontSize);
 if(pausedSettings){
  rect(0,0,1160,740,pal.bg,0);
  logo(57,40,13,pal.accent);label(83,39,"训练设置",22,pal.ink,0,true);
  label(1110,39,fmt("%s   /   已暂停   %.1f s",run.cal?"转身校准":tasks[cfg.task],run.t),17,pal.accent,2);
  line(43,70,1117,70,fade(pal.sub,35));
  settingsUI();motion::transition.composite();
 }else if(state==HOME){
  int shown=page;
  rect(0,0,1160,740,pal.bg,0);
  if(backRequested){page=page==3?2:0;binding=-1;}
  header();
  {
   motion::Slide content(motion::Page);
   if(shown==0)dashboard();else if(shown==1)settingsUI();else if(shown==3)review.draw();else history();
  }
  if(shown!=page){
   auto order=[](int p){return p==0?0:3-p;};
   motion::transition.request(motion::Page,0,74,1160,666,order(page)>order(shown)?10:-10,0);
  }
  motion::transition.composite();
 }
 else training();
 backRequested=false;
 double remaining=until-now();
 if(remaining>0){
  float a=motion::enabled?min(motion::out(float((2.6-remaining)/.15)),motion::smooth(float(remaining/.18))):1;
  float y=(H-oy)/SY-61+round(9*(1-a)),x=(W*.5f-ox)/SX;
  rect(x-219,y,438,49,fade(pal.deep,int(a*255)),12);
  label(x,y+24,toast,16,fade(pal.accent,int(a*255)),1);
 }
 I::End();
}
