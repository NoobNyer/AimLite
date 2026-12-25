#pragma once
namespace I=ImGui;
using C=ImU32;
using P=ImVec2;
struct Palette{C bg,card,panel,ink,sub,accent,deep;};
constexpr C rgb(int v,int a=255){return IM_COL32(v>>16,(v>>8)&255,v&255,a);}
Palette themes[]={
 {rgb(0x0c1013),rgb(0x171d21),rgb(0x101719),rgb(0xf0f6f5),rgb(0x91a2a7),rgb(0x66ebc2),rgb(0x112f2b)},
 {rgb(0xedf1f6),rgb(0xffffff),rgb(0xe6edf5),rgb(0x13233a),rgb(0x5c7088),rgb(0x216bdd),rgb(0xd4e6ff)},
 {rgb(0x100f1b),rgb(0x1f1c32),rgb(0x181529),rgb(0xf6f1ff),rgb(0xaaa4cd),rgb(0xc09aff),rgb(0x332451)},
 {rgb(0x151513),rgb(0x242421),rgb(0x1e1e1a),rgb(0xfffaf0),rgb(0xafa99f),rgb(0xffa558),rgb(0x442c18)},
 {rgb(0x130f13),rgb(0x231c22),rgb(0x1b161a),rgb(0xfff4f6),rgb(0xb7a0a7),rgb(0xff6479),rgb(0x471f2a)}
};
Palette pal;ImFont *regular,*bold,*digits;ImDrawList*dl;
float S=1,SX=1,SY=1,ox=0,oy=0;
C fade(C a,int t){return (a&0xffffff)|(unsigned(clamp(t,0,255))<<24);}
C mix(C a,C b,float v){auto x=I::ColorConvertU32ToFloat4(a),y=I::ColorConvertU32ToFloat4(b);
 return I::ColorConvertFloat4ToU32({x.x+(y.x-x.x)*v,x.y+(y.y-x.y)*v,x.z+(y.z-x.z)*v,x.w+(y.w-x.w)*v});}
P pos(float x,float y){return {ox+x*SX,oy+y*SY};}
// Panels and hit regions fill the client area. Keep circular artwork,
// crosshairs and video in their original proportions about a local centre.
struct UniformUI {
 float x=ox,y=oy,w=SX,h=SY;
 UniformUI(float cx,float cy){ox+=cx*(SX-S);oy+=cy*(SY-S);SX=SY=S;}
 ~UniformUI(){ox=x;oy=y;SX=w;SY=h;}
};
#include "motion.hpp"
void rect(float x,float y,float w,float h,C c,float r=10){dl->AddRectFilled(pos(x,y),pos(x+w,y+h),c,r*S);}
void border(float x,float y,float w,float h,C c,float r=10,float line=1){dl->AddRect(pos(x,y),pos(x+w,y+h),c,r*S,0,line*S);}
void dot(float x,float y,float r,C c){dl->AddCircleFilled(pos(x,y),r*S,c,40);}
void ring(float x,float y,float r,C c,float thick=1){dl->AddCircle(pos(x,y),r*S,c,60,S*thick);}
void line(float x,float y,float X,float Y,C c,float w=1){dl->AddLine(pos(x,y),pos(X,Y),c,S*w);}
void label(float x,float y,string s,float size,C col,int align=0,bool heavy=false){
 auto f=heavy?bold:regular;float h=size*S;P p=pos(x,y);if(align)p.x-=f->CalcTextSizeA(h,1e5,0,s.c_str()).x*align*.5f;
 p.y-=h*.5f;dl->AddText(f,h,p,col,s.c_str());
}
bool area(string id,float x,float y,float w,float h){
 I::SetCursorScreenPos(pos(x,y));bool press=I::InvisibleButton(id.c_str(),{w*SX,h*SY});
 if(I::IsItemHovered())I::SetMouseCursor(ImGuiMouseCursor_Hand);return press;
}
bool button(string id,string text,float x,float y,float w,float h,int type=0,float sz=16){
 bool a=area(id,x,y,w,h);
 float over=motion::hover(),down=motion::press(),chosen=motion::selected(type==2);
 C bg=type==1?pal.accent:mix(pal.card,pal.deep,chosen);
 C ink=type==1?pal.bg:mix(pal.ink,pal.accent,chosen);
 // Only the painted surface moves. Holding a button near its edge is stable.
 float inset=1.6f*down,lift=over*(1-down)-down;
 x+=inset;y+=inset-lift;w-=2*inset;h-=2*inset;
 rect(x,y,w,h,mix(mix(bg,pal.ink,.09f*over),pal.bg,.11f*down),9);
 if(type!=1)border(x,y,w,h,fade(mix(pal.sub,pal.accent,over),int((1-chosen)*45+over*65)),9);
 label(x+w/2,y+h/2,text,sz,ink,1,true);return a;
}
void logo(float x,float y,float r,C c){
 UniformUI local(x,y);
 dl->PathArcTo(pos(x,y),r*S,-.34f,5.05f,48);dl->PathStroke(c,0,3*S);
 dot(x,y,r*.31f,c);line(x+r*.21f,y-r*.21f,x+r*1.17f,y-r*1.17f,c,2.6);
}
void header(){
 logo(57,40,13,pal.accent);label(83,39,"AimLite",27,pal.ink,0,true);
 float over[3];
 for(int i=0;i<3;i++){
  int p=i==0?0:3-i;float x=235+i*94;
  if(area(fmt("nav%d",i),x,13,88,52)){page=p;binding=-1;settings(false);}
  over[i]=motion::hover();
 }
 float active=motion::indicator("nav-page",page==0?0:page==1?2:1);
 for(int i=0;i<3;i++){
  C c=mix(mix(pal.sub,pal.accent,over[i]),pal.ink,max(0.f,1-abs(active-i)));
  label(279+i*94,39,i==0?"训练":i==1?"记录":"设置",17,c,1,true);
 }
 rect(265+active*94,65,28,3,pal.accent,1);
 if(area("mini",1020,16,46,44))minimize();line(1035,39,1050,39,mix(pal.sub,pal.accent,motion::hover()),1.7);
 if(area("quit",1075,16,46,44))closeApp=true;
 C c=mix(pal.sub,rgb(0xff6577),motion::hover());line(1092,32,1105,45,c,1.7);line(1092,45,1105,32,c,1.7);
 line(43,70,1117,70,fade(pal.sub,35));
}
void sphere(float x,float y,float r,C color){
 for(int i=10;i>0;i--)dot(x,y,r*(1+i*.07),fade(color,3));
 dot(x,y,r,mix(color,rgb(0x041a22),.6));
 for(int i=39;i>0;i--){float k=i/40.f;dot(x-r*.32*(1-k),y-r*.52*(1-k),r*k,mix(mix(color,rgb(0x00141b),.52),color,pow(1-k,.46)));}
 for(int i=22;i>0;i--){float k=i/22.f;dot(x-.32*r,y-.52*r,r*k*.49,fade(rgb(0xffffff),int((1-k)*15)));}
 ring(x,y,r-.4,fade(color,115),.85);
}
void art(){
 dl->PushClipRect(pos(422,99),pos(1109,336),true);
 for(int j=0;j<38;j++){
  float px=0,py=0;
  for(int i=0;i<=112;i++){
   float k=i/112.f,x=422+694*k,v=j/37.f;
   float y=247+131*v-65*sin(k*6.5f-1.35f+v*.92f)-137*exp(-pow((k-.95+v*.19)*5.1,2.))*(1-v*.48);
   if(i)line(px,py,x,y,fade(pal.accent,int(115*k*(1-v*.69))),.92);px=x;py=y;
  }
 }
 float x=857,y=209;UniformUI local(x,y);
 for(int k=0;k<3;k++)ring(x,y,75+k*36,fade(pal.accent,47-k*13));
 for(int i=0;i<60;i++){float a=i*rad*6;line(x+cos(a)*84,y+sin(a)*84,x+cos(a)*(i%5?87:92),y+sin(a)*(i%5?87:92),fade(pal.accent,i%5?50:130));}
 sphere(x,y,48,pal.accent);sphere(697,154,14,pal.accent);sphere(1005,271,23,pal.accent);
 dl->PopClipRect();
}
void glyph(int id,float x,float y,C c){
 UniformUI local(x,y);
 auto pt=[&](float a,float b,float r=3.4){dot(x+a,y+b,r,c);};
 switch(id%6){
 case 0:for(int j=-1;j<=1;j++){pt(j*12,-6);pt(j*12,6);}break;
 case 1:pt(0,-9,5);pt(-11,8,5);pt(11,8,5);break;
 case 2:ring(x,y,14,c,1.6);pt(0,0);line(x-18,y,x-10,y,c,2);line(x+10,y,x+18,y,c,2);break;
 case 3:ring(x,y,15,fade(c,100),2);ring(x,y,9,c,1.7);pt(0,0);break;
 case 4:line(x-20,y,x+20,y,fade(c,140));pt(-14,0);pt(0,0);pt(14,0);break;
 case 5:pt(0,0,5);pt(-12,-11,3);pt(12,-11,3);pt(-12,11,3);pt(12,11,3);break;
 }
 if(id>=6){line(x-15,y+20,x+12,y+20,c,1.4);line(x+8,y+16,x+13,y+20,c,1.4);}
}
void dashboard(){
 rect(43,94,1074,247,mix(pal.card,pal.deep,.42),18);
 border(43,94,1074,247,fade(pal.accent,43),18);art();
 auto&p=cfg.p();int id=cfg.task;
 if(area("sensitivity",72,110,500,38)){page=1;tab=0;}
 dot(83,130,4,pal.accent);
 label(97,129,fmt("%s    /    %.6g   ·   %.0f DPI    /    %.2f cm / 360°",games[cfg.game].name,p.sens,p.dpi,p.cm()),16,mix(pal.accent,pal.ink,motion::hover()));
 {motion::Slide slide(motion::Title);
  label(77,185,tasks[id],43,pal.ink,0,true);label(79,231,tips[id],18,pal.sub);}
 if(button("start","开始训练     →",78,264,160,48,1,18))start();
 if(button("adjust","项目参数",250,264,113,48,0)){page=1;tab=1;}
 const char* cats[]={"精准点击","跟枪追踪","综合训练"};
 int shownCategory=category;
 float hovered[3];
 for(int i=0;i<3;i++){float x=43+i*123;
  if(area(fmt("cat%d",i),x,364,111,43))category=i;
  hovered[i]=motion::hover();
 }
 float position=motion::indicator("category",category);
 rect(43+position*123,364,111,43,pal.deep,9);
 for(int i=0;i<3;i++){
  C c=mix(mix(pal.sub,pal.ink,hovered[i]),pal.accent,max(0.f,1-abs(position-i)));
  label(98+i*123,385,cats[i],17,c,1,true);
 }
 if(area("recordOptions",687,364,143,43)){page=1;tab=7;}
 label(821,385,keyname(cfg.key[5])+"   训练录制",16,mix(pal.sub,pal.accent,motion::hover()),2);
 if(area("overlay",858,364,259,43)){page=1;tab=5;}
 label(1109,385,hot||testing?hotLabel()+"   呼出悬浮窗": "全局快捷键冲突，点击修改",16,!hot&&!testing?rgb(0xff9660):mix(pal.sub,pal.accent,motion::hover()),2);
 {motion::Slide slide(motion::Grid);
 for(int j=0;j<6;j++){
  int k=j+shownCategory*6;float x=43+(j%3)*363,y=425+j/3*126;
  if(area(fmt("task%d",k),x,y,348,112))cfg.task=k;
  if(I::IsItemHovered()&&I::IsMouseDoubleClicked(0)){cfg.task=k;start();}
  float over=motion::hover(),chosen=motion::selected(cfg.task==k),down=motion::press();
  y+=round(2*down-2*over);
  rect(x,y,348,112,mix(mix(pal.card,pal.ink,.05f*over),pal.deep,.65f*chosen),13);
  border(x,y,348,112,fade(mix(pal.sub,pal.accent,chosen),int(20+156*chosen+(1-chosen)*55*over)),13,1+.6f*chosen);
  glyph(k,x+42,y+56,mix(pal.sub,pal.accent,max(chosen,over)));
  label(x+84,y+39,tasks[k],20,pal.ink,0,true);
  label(x+84,y+74,tips[k],14.7,pal.sub);
  if(chosen>.01f){
   dot(x+320,y+29,8*chosen,fade(pal.accent,int(255*chosen)));
   C tick=fade(pal.bg,int(255*motion::smooth((chosen-.4f)/.6f)));
   line(x+316,y+29,x+319,y+32,tick,1.7);line(x+319,y+32,x+324,y+26,tick,1.7);
  }
 }}
 if(category!=shownCategory)motion::transition.request(motion::Grid,23,411,1114,263,category>shownCategory?12:-12,0);
 else if(id!=cfg.task)motion::transition.request(motion::Title,68,151,385,103,0,7);
 auto &s=cfg.s();const char*diff[]={"简单","普通","困难","大师","自定义"};
 label(45,702,fmt("%s    /    %s",diff[s.diff],durations[s.duration]?fmt("%d 秒",durations[s.duration]).c_str():"无限时长"),15,pal.sub);
 label(1115,702,"双击项目直接开始   ·   Esc 暂停",15,pal.sub,2);
}
void style(){
 auto &s=I::GetStyle();s.WindowPadding={0,0};s.WindowBorderSize=0;s.PopupRounding=8*S;s.PopupBorderSize=1;
 s.FramePadding={10*S,15.25f*SY-8.25f*S};s.FrameRounding=6*S;s.ItemSpacing={6*S,6*S};s.GrabRounding=4*S;s.GrabMinSize=10*S;s.ScrollbarSize=9*S;
 auto col=[&](int id,C c){s.Colors[id]=I::ColorConvertU32ToFloat4(c);};
 col(ImGuiCol_Text,pal.ink);col(ImGuiCol_TextDisabled,pal.sub);col(ImGuiCol_FrameBg,mix(pal.card,pal.sub,.12));col(ImGuiCol_FrameBgHovered,mix(pal.card,pal.sub,.25));col(ImGuiCol_FrameBgActive,pal.deep);
 col(ImGuiCol_PopupBg,pal.card);col(ImGuiCol_Header,pal.deep);col(ImGuiCol_HeaderHovered,mix(pal.deep,pal.accent,.14));col(ImGuiCol_HeaderActive,pal.deep);
 col(ImGuiCol_SliderGrab,pal.accent);col(ImGuiCol_SliderGrabActive,pal.accent);col(ImGuiCol_CheckMark,pal.accent);
 col(ImGuiCol_Button,pal.deep);col(ImGuiCol_ButtonHovered,mix(pal.deep,pal.accent,.18));col(ImGuiCol_ButtonActive,pal.sub);col(ImGuiCol_Border,fade(pal.sub,60));
}
float rx,ry;
void field(const char*name){label(rx,ry+17,name,16,pal.sub);I::SetCursorScreenPos(pos(rx+153,ry));I::SetNextItemWidth(226*SX);ry+=51;}
string ident(const char*n){return "##"+string(n);}
bool choice(const char*n,int &v,vector<string> names){
 field(n);bool ret=false;
 if(I::BeginCombo(ident(n).c_str(),names.at(v).c_str())){
  for(int i=0;i<int(names.size());i++){
   if(I::Selectable(names[i].c_str(),i==v)){v=i;ret=true;}if(i==v)I::SetItemDefaultFocus();}
  I::EndCombo();}
 return ret;
}
bool number(const char*n,double&v,double lo=.000001,double hi=9999,const char*f="%.6f"){
 field(n);double old=v;
 I::InputDouble(ident(n).c_str(),&v,0,0,f);
 if(!isfinite(v))v=old;v=clamp(v,lo,hi);return old!=v;
}
void slider(const char*n,int&v,int lo,int hi,const char*f="%d"){field(n);I::SliderInt(ident(n).c_str(),&v,lo,hi,f,ImGuiSliderFlags_AlwaysClamp);}
void slide(const char*n,double&v,double lo=.25,double hi=3){field(n);I::SliderScalar(ident(n).c_str(),ImGuiDataType_Double,&v,&lo,&hi,"%.2fx",ImGuiSliderFlags_AlwaysClamp);}
bool toggleRow(const char*n,int&v,float*amount=nullptr,float offset=325){
 field(n);float x=rx+offset,y=ry-46;bool changed=area(ident(n),x-8,y-4,64,34);
 if(changed)v=!v;
 float on=motion::follow(I::GetItemID(),motion::Thumb,float(v),.185f,&v==&cfg.motion);
 if(amount)*amount=on;
 UniformUI local(x+25.5f,y+12.5f);
 float over=motion::hover(),down=motion::press();
 C track=mix(fade(pal.sub,int(85+over*28)),pal.accent,on);
 rect(x,y,51,25,track,14);
 border(x-2,y-2,55,29,fade(pal.accent,int(over*72)),15);
 float cx=x+13+25*on;
 float radius=9.2f+.45f*over-1.15f*down;
 dot(cx,y+13.4f,radius+.85f,rgb(0x03070b,70));
 dot(cx,y+12.5f,radius,mix(pal.ink,pal.bg,motion::smooth((on-.36f)/.22f)));
 ring(cx,y+12.5f,radius,fade(pal.ink,int(125*4*on*(1-on))),1);
 return changed;
}
// Clip both the widget and its hit area while the next row unfolds.
template<class Draw> void optionalRow(float visible,Draw draw){
 if(visible<=0)return;
 if(visible>=1){draw();return;}
 float start=ry,h=round(51*visible);
 if(h<1)return;
 I::PushClipRect(pos(rx-2,start),pos(rx+386,start+h),true);
 ry=start+round(8*(visible-1));
 draw();
 I::PopClipRect();
 rect(rx-2,start,386,h,fade(pal.card,int(255*(1-motion::smooth(visible)))),0);
 ry=start+h;
}
void color(const char*n,float*c,bool alpha=false){
 field(n);int f=ImGuiColorEditFlags_DisplayHex|ImGuiColorEditFlags_NoOptions;
 if(alpha)I::ColorEdit4(ident(n).c_str(),c,f);else I::ColorEdit3(ident(n).c_str(),c,f);
}
void crosshair(float x,float y,float factor,bool dynamic);
void column(int i,string name){
 rx=i?700:263;ry=167;label(rx,128,name,20,pal.ink,0,true);
}
vector<string> gameNames(){vector<string>a;for(auto g:games)a.push_back(g.name);return a;}
void openReview();
void settingsUI(){
 const char* names[]={"灵敏度","训练参数","显示","界面与目标","准星","悬浮窗","按键与声音","训练录制"};
 const int shown=tab;
 float over[8];
 for(int i=0;i<8;i++){
  float y=100+i*60;
  if(area(fmt("set%d",i),43,y,169,49)){tab=i;binding=-1;}
  over[i]=motion::hover();
  rect(43,y,169,49,fade(pal.card,int(255*over[i])),9);
 }
 float position=motion::indicator("setting-section",tab);
 rect(43,100+position*60,169,49,pal.deep,9);
 for(int i=0;i<8;i++){
  float active=motion::follow(I::GetID(fmt("active%d",i).c_str()),motion::Selected,i==tab,.155f);
  label(65+round(3*active),124+i*60,names[i],17,mix(mix(pal.sub,pal.ink,over[i]),pal.accent,active),0,true);
 }
 rect(234,94,883,554,pal.card,15);
 line(670,122,670,618,fade(pal.sub,35));
 if(button("back",pausedSettings?"返回暂停":"返回训练",43,664,169,45)){
  if(pausedSettings){editPause.leave();return;}
  page=0;category=cfg.task/6;binding=-1;settings(false);
 }
 if(button("save",pausedSettings?"保存并继续":"保存设置",951,664,166,45,1)){
  if(shown==2&&!layout())return;
  if(pausedSettings){resume();return;}
  settings(false);notify("设置已保存");
 }
 label(245,686,pausedSettings?"Esc 返回暂停   /   修改参数不会重开本轮":"参数自动记忆   /   数值框可直接输入，滑块支持 Ctrl + 单击",15,pal.sub);
 if(tab!=shown)motion::transition.request(motion::Settings,244,102,863,538,0,tab>shown?8:-8);
 motion::Slide slidePanel(motion::Settings);
 switch(shown){
 case 0:{
  column(0,"鼠标输入");choice("游戏配置",cfg.game,gameNames());auto&p=cfg.p();
  number("水平灵敏度",p.sens);number("鼠标 DPI",p.dpi,1,200000,"%.0f");
  float synced;toggleRow("同步水平与垂直",p.link,&synced);
  optionalRow(1-synced,[&]{number("垂直灵敏度",p.vertical);});
  number("水平系数 Yaw",p.yaw,1e-7,10,"%.9f");number("垂直系数 Pitch",p.pitch,1e-7,10,"%.9f");toggleRow("反转 Y 轴",p.invert);
  label(263,591,fmt("%.3f cm / 360°    ·    %.2f eDPI",p.cm(),p.dpi*p.sens),18,pal.accent,0,true);
  label(263,620,"原始输入已开启，DPI 只用于计算移动距离",15,pal.sub);
  column(1,"视野与开镜");bool viewChanged=choice("视野基准",p.axis,{"水平 4:3","水平 16:9","垂直","Apex 滑块估算"});
  if(number("常规 FOV",p.fov,10,165,"%.3f")||viewChanged)p.resetLenses(cfg.game);
  choice("右键开镜",p.optic,cfg.game==0?vector<string>{"AWP   1","AWP   2","SSG 08   1","SSG 08   2","AUG / SG 553","SCAR / G3   1","SCAR / G3   2","自定义"}:
   cfg.game==1?vector<string>{"1.25x   步枪","1.15x","1.5x","2.5x   Operator","3.5x   Marshal","5x   Operator","自定义 1","自定义 2"}:
   vector<string>{"1x / ADS","2x","3x","4x","6x","8x","10x",cfg.game==2?"步枪机瞄":"自定义"});
  auto&o=p.lens[p.optic];number("镜内实际 FOV",o.fov,.1,165,"%.3f");number("开镜倍率",o.mul,.000001,100);
  choice("转速算法",p.scale,{"FOV 比例 × 倍率","焦距比例 × 倍率","直接使用倍率"});
  label(700,485,fmt("开镜 %.3f cm / 360°  ·  预设可按武器校准",p.cm(true)),15,pal.sub);
  static int dest=1;ry=509;choice("等距离换算至",dest,gameNames());
  label(701,571,fmt("等效灵敏度    %.6f",p.sens*p.yaw*p.dpi/cfg.profiles[dest].yaw/cfg.profiles[dest].dpi),17,pal.accent);
  if(!pausedSettings&&button("cal","转身校准",700,596,170,36,2))start(true);
  if(button("default","重置本配置",884,596,195,36))p.init(cfg.game);
  break;}
 case 1:{
  column(0,"训练计划");vector<string> options(tasks,tasks+18);
  I::BeginDisabled(pausedSettings);choice("项目",cfg.task,options);I::EndDisabled();
  category=cfg.task/6;auto&s=cfg.s();
  choice("训练时长",s.duration,{"15 秒","30 秒","60 秒","120 秒","无限"});choice("难度",s.diff,{"简单","普通","困难","大师","自定义"});
  if(cfg.task!=5&&cfg.task!=14)slider("目标数量",s.count,1,16);
  slider("生命值",s.hp,1,50);toggleRow("显示训练数据",cfg.hud);
  toggleRow("开始前倒计时 3 秒",cfg.countdown);
  label(263,530,tips[cfg.task],18,pal.accent);
  if(!pausedSettings&&button("try","开始训练",263,575,176,44,1))start();
  column(1,"目标行为");slide("目标尺寸",s.size);slide("生成范围",s.range,.3,2);slide("移动速度",s.speed);slide("变向 / 重力",s.accel);slide("存活时间",s.life,.1,5);
  label(700,449,"速度、重力与变向仅影响相应的移动项目。",15,pal.sub);
  label(700,480,"存活时间设为 1 时使用项目默认规则。",15,pal.sub);
  label(700,511,"自定义难度使用原始尺寸与速度系数。",15,pal.sub);
  if(button("rst","恢复项目默认值",700,575,196,44))s.init(cfg.task);
  break;}
 case 2:{
  column(0,"窗口与画面");vector<string> display;for(int i=0;i<int(monitors.size());i++)display.push_back(fmt("显示器 %d",i+1));
  bool screenChanged=choice("显示器",cfg.screen,display);
  if(screenChanged){cfg.res=0;enumerateSizes();}
  bool modeSelected=choice("显示模式",cfg.mode,{"窗口化","无边框全屏","全屏 / 指定分辨率"});
  vector<string>a={"自动"};for(size_t i=1;i<sizes.size();i++)a.push_back(fmt("%d × %d",sizes[i].first,sizes[i].second));
  bool resolutionChanged=choice("分辨率",cfg.res,a);
  bool fitChanged=choice("视野宽高比",cfg.aspect,{"自动","16:9","4:3","5:4","16:10","21:9"});
  fitChanged|=choice("画面适配",cfg.stretch,{cfg.mode?"保持比例 / 黑边":"保持比例 / 自动收边","拉伸铺满"});
  bool apply=button("apply","应用窗口设置",263,442,188,43,1);
  if(modeSelected||screenChanged||resolutionChanged||fitChanged||apply)applyDisplay(modeSelected||apply);
  label(470,463,"选择后立即生效",15,pal.accent);
  label(263,521,cfg.mode?"无边框全屏使用桌面尺寸。指定分辨率只":"窗口化保持比例时，窗口会自动去掉黑边，",15,pal.sub);
  label(263,548,cfg.mode?"改变全屏训练的渲染尺寸，不改系统分辨率。":"实际尺寸不超过所选分辨率和桌面可用范围。",15,pal.sub);
  label(263,586,floating?"选择显示模式或应用窗口设置会退出悬浮窗。":"模拟 CS2 拉伸时选择 4:3 和拉伸铺满。",15,floating?pal.accent:pal.sub);
  column(1,"渲染");choice("帧率上限",cfg.fps,{"60","120","144","165","240","360","500","无限制"});toggleRow("垂直同步",cfg.vsync);
  choice("边缘采样",cfg.aa,{"关闭","2x","4x"});slider("渲染比例",cfg.render,50,150,"%d%%");
  label(700,425,fmt("当前窗口   %d × %d   /   %.0f FPS",W,H,I::GetIO().Framerate),16,pal.accent);
  label(700,467,warp?"当前使用软件渲染":"DirectX 11   ·   硬件加速",15,pal.sub);
  break;}
 case 3:{
  column(0,"外观");choice("界面主题",cfg.theme,{"极夜薄荷","冰川白","霓虹紫","战术橙","暗夜红"});
  choice("训练背景",cfg.bg,{"经典灰","纯白","深色","科技网格","自定义纯色","自定义渐变"});
  toggleRow("场景网格",cfg.grid);color("自定义背景",cfg.top);color("渐变底色",cfg.bottom);
  for(int i=0;i<5;i++){
   float x=263+75*i;
   if(area(fmt("theme%d",i),x,465,64,74))cfg.theme=i;
   float hovered=motion::hover(),on=motion::selected(cfg.theme==i);
   float y=465+round(2*motion::press()-3*hovered);
   rect(x,y,64,74,themes[i].bg,10);logo(x+32,y+37,13,themes[i].accent);
   border(x,y,64,74,fade(pal.accent,int(255*max(on,hovered*.43f))),10,1.4f);
  }
  ry=571;toggleRow("界面动效",cfg.motion);
  column(1,"小球");choice("目标风格",cfg.style,{"经典纯色","磨砂立体","高光金属","霓虹发光","空心圆环","同心靶","水晶","线框"});
  color("小球颜色",cfg.ball);toggleRow("深色描边",cfg.stroke);toggleRow("命中反馈",cfg.fx);field("发光强度");I::SliderFloat("##glow",&cfg.glow,0,2,"%.2f");
  if(!pausedSettings&&button("preview","进入训练预览",700,466,188,43,2))start();break;}
 case 4:{
  column(0,"准星样式");choice("方案",cfg.reticle,{"方案 1","方案 2","方案 3","方案 4"});auto&c=cfg.crosses[cfg.reticle];
  choice("形状",c.shape,{"十字","圆点","空心圆","T 字"});slider("长度",c.len,1,40);slider("粗细",c.width,1,10);slider("间距",c.gap,0,30);
  toggleRow("中心点",c.dot);toggleRow("描边",c.outline);toggleRow("动态准星",c.dynamic);color("颜色与透明度",c.col,true);
  column(1,"预览");rect(700,167,379,319,rgb(0x24333d));crosshair(889,326,1.8,false);
  if(button("resetcross","恢复默认",700,526,163,41))c=Cross{};break;}
 case 5:{
  column(0,"悬浮窗");slider("屏幕宽度占比",cfg.pct,20,100,"%d%%");
  float lockedRatio;toggleRow("锁定宽高比",cfg.lock,&lockedRatio);
  optionalRow(1-lockedRatio,[&]{slider("屏幕高度占比",cfg.oh,20,100,"%d%%");});
  slider("窗口不透明度",cfg.alpha,30,100,"%d%%");toggleRow("显示标题栏",cfg.bar);toggleRow("呼出立即训练",cfg.autoPlay);toggleRow("隐藏后重置",cfg.reset);
  if(button("recenter","恢复居中",263,555,153,42))cfg.ox=cfg.oy=-32000;
  if(!pausedSettings&&button("open","打开悬浮窗",430,555,187,42,1))toggle();
  column(1,"呼出或隐藏");
  label(700,185,hotChoices(),18,hot||testing?pal.accent:rgb(0xe47a44),0,true);
  label(700,221,modified&&rawHotAvailable()?"单键已被占用，兼容模式可能同时触发其他操作。":rawHotAvailable()?"单键兼容模式已开启，最小化后仍可呼出。":"保持程序运行，最小化后也可以呼出。",15,pal.sub);
  label(700,268,"Ctrl + 滚轮     调整窗口尺寸",16,pal.ink);label(700,306,"Alt + 左键     拖动窗口",16,pal.ink);label(700,344,"Esc     暂停后可返回主页",16,pal.ink);
  int ratios[]={25,33,50,75};for(int i=0;i<4;i++)if(button(fmt("pct%d",i),fmt("%d%%",ratios[i]),700+95*i,385,83,38,cfg.pct==ratios[i]?2:0))cfg.pct=ratios[i];
  line(700,452,1079,452,fade(pal.sub,44));
  label(700,484,"最近一次快捷键",16,pal.ink,0,true);
  label(700,518,recentHot.empty()?"本次启动后尚未收到按键":recentHot,16,pal.accent);
  label(700,550,recentHot.empty()?"最小化至托盘后，在游戏中按快捷键测试。":hotState,15,pal.sub);
  label(700,598,"建议游戏使用无边框，悬浮训练会切换焦点。",15,pal.sub);break;}
 case 6:{
  column(0,"自定义按键");const char* labels[]={"全局悬浮窗","重新开始","下个项目","全屏切换","暂停 / 继续","开始 / 停止录制"};
  for(int i=0;i<6;i++){label(263,184+i*54,labels[i],17,pal.sub);
   if(button(fmt("bind%d",i),binding==i?"请按键":(i?keyname(cfg.key[i]):hotLabel()),453,165+i*54,180,38,binding==i?2:0))binding=binding==i?-1:i;}
  label(263,527,"全局键支持 F1 至 F11。Esc 始终可暂停。",15,pal.sub);
  if(!hot&&!testing)label(263,568,"注册失败，请更换全局快捷键",16,rgb(0xf89c54));
  column(1,"音效与启动");slider("射击音量",cfg.vol[0],0,100,"%d%%");slider("命中音量",cfg.vol[1],0,100,"%d%%");slider("失误音量",cfg.vol[2],0,100,"%d%%");
  for(int i=0;i<3;i++)if(button(fmt("snd%d",i),i==0?"射击":i==1?"命中":"失误",700+127*i,329,117,35))audio.play(i);
  ry=410;toggleRow("最小化至托盘",cfg.tray);static int automatic=autostart();if(toggleRow("开机启动至托盘",automatic)){startup(automatic);automatic=autostart();}
  if(toggleRow("单键兼容模式",cfg.compatKey)&&!configureHotInput(cfg.compatKey!=0)){
   cfg.compatKey=rawHotEnabled;notify("切换失败，请检查系统输入设备");
  }
  label(700,568,"只响应绑定的功能键，不保存键盘输入。",15,pal.sub);
  label(700,604,"AimLite   1.3.3   /   本地离线",15,pal.sub);break;}
 case 7:{
  column(0,"录制选项");
  choice("录制内容",cfg.recMode,{"视频 + 轨迹","仅视频 MP4","仅轨迹 CSV"});
  I::BeginDisabled(cfg.recMode==2);choice("视频规格",cfg.recRate,{"720p   /   30 FPS","720p   /   60 FPS","1080p   /   30 FPS","1080p   /   60 FPS"});I::EndDisabled();
  toggleRow("每轮自动录制",cfg.recAuto);
  label(263,361,keyname(cfg.key[5])+"    训练中开始或停止录制",18,pal.accent,0,true);
  label(263,405,"仅录制练枪画面，不采集桌面或声音。",16,pal.sub);
  label(263,441,"暂停时不计时，隐藏、重开或结束时保存。",16,pal.sub);
  label(263,477,"录制选项将在下次开始录制时生效。",16,pal.sub);
  if(button("changeKey","更改快捷键",263,554,171,44,2))tab=6;
  column(1,"保存位置");
  string path=folderText();
  rect(700,166,379,46,pal.panel,8);
  while(path.size()>4&&regular->CalcTextSizeA(16,1e5,0,path.c_str()).x>349){
   size_t j=path.substr(0,3)=="..."?4:1;
   while(j<path.size()&&(path[j]&0xc0)==0x80)j++;
   path="..."+path.substr(j);
  }
  label(713,189,path,16,pal.ink);
  if(area("dirTip",700,166,379,46))openRecordings();
  if(I::IsItemHovered())I::SetTooltip("%s",folderText().c_str());
  if(button("chooseDir","更改目录",700,232,160,42,2))chooseFolder();
  if(button("defaultDir","恢复默认目录",883,232,196,42))setFolder(L"");
  label(700,303,"切换目录后，已有文件仍保留在原位置。",16,pal.sub);
  line(700,338,1079,338,fade(pal.sub,44));
  label(700,379,"同步复盘",20,pal.ink,0,true);
  label(700,421,"选择「视频 + 轨迹」，在录像上查看鼠标轨迹、",16,pal.sub);
  label(700,453,"命中和失误。两种标注可以分别开关。",16,pal.sub);
  label(700,491,"请将同名的 MP4 和 CSV 放在一起。",16,pal.accent);
  if(button("openFolder","录制目录",700,554,160,44))openRecordings();
  if(!pausedSettings&&button("review","训练复盘",883,554,196,44,1))openReview();
  break;}
 }
}
