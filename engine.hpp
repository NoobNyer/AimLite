#pragma once
#include <cmath>
#include <algorithm>
#include <random>
#include <vector>
#include <string>
#include <array>
#include <cstdio>
#include <ctime>
using namespace std;
constexpr double rad=3.141592653589793/180.;
struct Preset {const char* name; double yaw,sens,fov;int axis;};
const Preset games[]={
 {"CS2",.022,1,90,0},{"VALORANT",.07,.314286,103,1},{"Apex Legends",.022,1,110,3},
 {"Overwatch 2",.0066,3.33,103,1},{"Call of Duty",.0066,3.33,105,1},
 {"Fortnite (%)",.005555,4,80,1},{"Rainbow Six Siege",.0001/rad,4,75,2},{"自定义",.022,1,90,0}};
const char* tasks[]={"六目标","三目标速射","极限微点","动态缩靶","爆头线","中心甩枪",
 "水平跟枪","急停变向","全向跟枪","弹跳跟枪","近距离缠斗","远距离跟枪",
 "多目标转移","闪现反应","180° 甩枪","颜色辨识","移动点射","综合热身"};
const char* tips[]={"击中任意小球，保持节奏","快速连续切换大目标","细微移动，精确点击","在目标消失前击中它","保持准星与目标同高","每次甩枪后回到中心",
 "按住左键，平稳追踪","跟随突然改变的方向","持续追踪全向运动","预判小球的落点","快速跟随近距离目标","小幅调整，稳定跟枪",
 "按住左键，逐个清空目标","小球闪现后立即点击","跟随方向提示转身射击","只击中彩色球，避开灰球","预判移动，单击命中","轮换练习点击、追踪和转移"};
constexpr int durations[]={15,30,60,120,0};
constexpr double optics[]={1.25,2,3,4,6,8,10};
struct Optic{double fov=40,mul=1;};
struct Profile {
 double sens=1,vertical=1,yaw=.022,pitch=.022,dpi=800,fov=90;int link=1,invert=0,axis=0,optic=0,scale=0;
 Optic lens[8];
 void init(int id){
  *this=Profile{};auto g=games[id];yaw=pitch=g.yaw;sens=vertical=g.sens;fov=g.fov;axis=g.axis;
  resetLenses(id);
  scale=(id==0||id==1)?0:1;
 }
 void resetLenses(int id){
  // Defaults based on the reference aspect, with individual overrides for each optic.
  constexpr double cs[]={40,10,40,15,45,40,15,30};
  constexpr double val[]={1.25,1.15,1.5,2.5,3.5,5,1,1};
  for(int i=0;i<8;i++){
   double z=i==7?1.:optics[i];
   double af=i==0?60:i==4?13.3125:i==6?8.01:i==7?55:atan(tan(35*rad)/z)*2/rad;
   lens[i].fov=id==0?cs[i]:id==1?base()/val[i]:id==2?af*base()/70.:atan(tan(base()*rad*.5)/z)*2/rad;
  }
 }
 double base()const{return axis==3 ? 70+(fov-70)*.9625:fov;}
 double zoom(bool ads)const{
  if(!ads)return 1;auto o=lens[optic];
  return o.mul*(scale==0?o.fov/base():scale==1?tan(o.fov*rad/2)/tan(base()*rad/2):1.);
 }
 double cm(bool ads=false)const{return 914.4/(sens*yaw*dpi*zoom(ads));}
 double tangent(bool ads)const{return tan((ads?lens[optic].fov:base())*rad*.5)/(axis==1?16./9:axis==2?1.:4./3);}
};
struct Camera {
 double x=0,y=0;long long dx=0,dy=0;
 void move(int a,int b,const Profile&p,bool ads){
  dx+=a;dy+=b;
  double k=p.zoom(ads);x+=a*p.sens*p.yaw*k;
  y=clamp(y+b*(p.invert?1:-1)*(p.link?p.sens:p.vertical)*p.pitch*k,-89.,89.);
 }
};
struct Setup{
 double size=1,speed=1,range=1,life=1,accel=1;int count=1,hp=1,diff=1,duration=2;
 void init(int id){*this=Setup{};int n[]={6,3,4,4,5,1,1,1,1,1,1,1,4,1,1,5,3,6};count=n[id];if(id==12)hp=4;}
};
struct Cross {int shape=0,len=7,gap=4,width=2,dot=1,outline=1,dynamic=0;float col[4]={.95,1,.98,1};};
struct Config{
 int game=0,task=0,theme=0,style=1,bg=3,grid=1,stroke=0,fx=1,reticle=0,motion=1;
 int res=0,aspect=0,stretch=0,screen=0,mode=0,fps=4,vsync=0,aa=1,render=100;
 int pct=50,alpha=100,lock=1,autoPlay=1,reset=0,bar=0,ox=-32000,oy=-32000,oh=50;
 int key[6]={119,120,121,122,27,117},tray=1,vol[3]={20,55,15},hud=1,compatKey=1;
 int recMode=0,recRate=0,recAuto=0,countdown=1,trail=1,markers=1;
 float ball[3]={.12,.95,.73},top[3]={.10,.12,.16},bottom[3]={.21,.27,.34},glow=1;
 Profile profiles[8];Setup setups[18];Cross crosses[4];
 Config(){for(int i=0;i<8;i++)profiles[i].init(i);for(int i=0;i<18;i++)setups[i].init(i);}
 Profile& p(){return profiles[game];} Setup& s(){return setups[task];}
} cfg;
struct V3 {double x,y,z;double dot(V3 b)const{return x*b.x+y*b.y+z*b.z;}};
V3 dir(double x,double y){x*=rad;y*=rad;return {sin(x)*cos(y),sin(y),cos(x)*cos(y)};}
struct Ball{
 double x=0,y=0,vx=0,vy=0,r=1,born=0,change=0,hp=1,phase=0;bool gray=false;
};
struct Result {
 long long when=0;int task=0,game=0,score=0,hits=0,miss=0,combo=0;
 double secs=0,acc=0,react=0,offset=0,longest=0,recover=0,sens=0;
};
struct Session{
 void (*onExpiry)(const Ball&)=nullptr;
 Camera cam; Ball balls[16]; int n=0,kind=0,streak=0,reactN=0,revN=0,stage=0,clickHits=0;
 bool ads=false,down=false,center=false,cal=false;
 double t=0,active=0,on=0,chain=0,err=0,reactSum=0,revSum=0,revTime=-1,lastHit=-1,lastShot=-1,phaseStart=0;
 Result out;
 mt19937 rng{123456};
 double random(double lo,double hi){return uniform_real_distribution<double>(lo,hi)(rng);}
 bool track()const{return kind>=6&&kind<=12;}
 double speed()const{return cfg.s().speed*(cfg.s().diff==0?.7:cfg.s().diff==2?1.35:cfg.s().diff==3?1.75:1);}
 double radius()const{
  static double base[]={1.55,3.6,.65,2.6,1.25,1.65,2.8,2.7,2.7,2.65,4.6,1.35,2.5,2.2,3.3,2.1,1.65};
  auto&s=cfg.s();return base[kind]*s.size*(s.diff==0?1.4:s.diff==2?.76:s.diff==3?.53:1.);
 }
 double life()const{return cfg.s().life*(kind==13?.82:kind==3?2.3:12.)/speed();}
 void spawn(int i){
  auto&s=cfg.s();Ball b;b.born=t;b.r=radius();b.hp=s.hp;b.phase=random(0,6.28);
  if(kind==15)b.gray=(i%3==1);
  double range=s.range;
  for(int j=0;j<100;j++){
   b.x=random(-27,27)*range;b.y=random(-15,15)*range;
   if(kind==4){b.y=0;b.x=(-1+(i+random(.15,.85))*2/n)*35*range;}
   if(kind==5&&center)b.x=b.y=0;
   if(kind==14){b.x=cam.x+random(156,204);b.y=random(-8,8);}
   if(kind==9)b.y=-13*range;
   if(kind==5&&!center&&hypot(b.x,b.y)<10*range)continue;
   bool free=true;
   for(int k=0;k<n;k++)if(k!=i&&balls[k].r>0&&hypot(b.x-balls[k].x,b.y-balls[k].y)<(b.r+balls[k].r)*1.3)free=false;
   if(free)break;
  }
  b.vx=(random(0,1)<.5?-1:1)*(kind==10?96:kind==11?12:kind==9?24:kind==16?17:41);
  b.vy=kind==9?68:random(-25,25);b.change=t+random(.22,.68)/speed();balls[i]=b;
 }
 void load(int id){
  kind=id;phaseStart=t;revTime=-1;chain=0;center=false;
  n=cfg.task==17?(kind==0?cfg.s().count:kind==12?4:1):cfg.s().count;
  if(kind==5||kind==14)n=1;
  for(auto&b:balls)b.r=0;
  for(int i=0;i<n;i++)spawn(i);
 }
 void begin(bool calibration=false){
  *this=Session{};rng.seed(unsigned(chrono::steady_clock::now().time_since_epoch().count()));cal=calibration;
  out.task=cfg.task;out.game=cfg.game;out.sens=cfg.p().sens;
  load(cfg.task==17?0:cfg.task);if(cal)n=0;
 }
 int nearest(double& distance){
  distance=181;int idx=-1;V3 look=dir(cam.x,cam.y);
  for(int i=0;i<n;i++){auto&b=balls[i];double d=acos(clamp(look.dot(dir(b.x,b.y)),-1.,1.))/rad;
   if(d<distance){distance=d;idx=i;}}
  return idx;
 }
 void miss(){out.miss++;streak=0;}
 void hit(int i){
  out.hits++;if(!track())clickHits++;out.combo=max(out.combo,++streak);lastHit=t;
  if(!track()){reactSum+=t-balls[i].born;reactN++;}
  if(kind==5)center=!center;
  spawn(i);
 }
 int click(){
  down=true;lastShot=t;if(track()||cal)return 0;
  double d;int i=nearest(d);auto&b=balls[i];
  if(d>b.r||b.gray){miss();return 2;}
  if(--b.hp<=0)hit(i);else{out.hits++;if(!track())clickHits++;out.combo=max(out.combo,++streak);lastHit=t;}
  return 1;
 }
 int tick(double dt){
  t+=dt;if(cal)return 0;auto&s=cfg.s();int sound=0;
  if(cfg.task==17){
   int st=int(t/(durations[s.duration]?durations[s.duration]/3.:20.));
   if(st!=stage&&(!durations[s.duration]||st<3)){stage=st;int ids[]={0,8,12};load(ids[st%3]);}
  }
  double k=speed(),u=dt*k;
  for(int i=0;i<n;i++){
   auto&b=balls[i];double age=t-b.born;
   if(kind==3)b.r=radius()*max(.05,1-age/life());
   if((kind==3||kind==13||s.life!=1)&&age>=life()){miss();if(onExpiry)onExpiry(b);spawn(i);continue;}
   if(!track()&&kind!=16)continue;
   if(kind==12)continue;
   if((kind==7||kind==8||kind==10||kind==16)&&t>b.change){
    b.vx=-b.vx;b.vy=random(-38,38);b.change=t+random(.21,.84)/(k*s.accel);revTime=t;
   }
   b.x+=b.vx*u;
   if(kind==9){b.vy-=99*u*s.accel;b.y+=u*b.vy;if(b.y< -13*s.range){b.y=-13*s.range;b.vy=sqrt(2*99*s.accel*random(13,29)*s.range);}}
   if(kind==8||kind==10||kind==11||kind==16)b.y+=u*b.vy;
   auto reflect=[&](double&v,double&vel,double bound){if(abs(v)>bound&&vel*v>0){vel=-vel;v=copysign(bound,v);revTime=t;}};
   reflect(b.x,b.vx,(kind==10?50:33)*s.range);reflect(b.y,b.vy,17*s.range);
  }
  if(track()){
   double d;int i=nearest(d);auto&b=balls[i];active+=dt;err+=dt*d;
   if(down&&d<=b.r){
    if(chain==0)sound=1;
    on+=dt;chain+=dt;out.longest=max(chain,out.longest);lastHit=t;
    if(revTime>=0){revSum+=t-revTime;revN++;revTime=-1;}
    if((b.hp-=dt*10)<=0){if(kind==12){hit(i);sound=1;}else{out.hits++;b.hp=s.hp;}}
   }else chain=0;
  }
  return sound;
 }
 double accuracy()const{
  double clicks=clickHits+out.miss;
  double a=clicks?max(0.,1.-out.miss/clicks):0;
  if(cfg.task==17&&active>0)return 100*((t-active)*a+on)/max(.001,t);
  return 100*(track()?on/max(.001,active):a);
 }
 Result result()const{
  auto v=out;v.when=time(nullptr);v.secs=t;v.acc=accuracy();v.react=reactSum*1000/max(1,reactN);
  v.recover=revSum*1000/max(1,revN);v.offset=err/max(.001,active);
  v.score=int((out.hits*100+on*300)*(.45+.0055*v.acc));return v;
 }
} run;
