#pragma once
#include <map>

// Use elapsed time, not the number of rendered frames. Retarget from the
// sampled position so repeated clicks cannot snap a moving control to an end.
namespace motion {
double clockTime=0;
bool enabled=true;
float smooth(float t){t=clamp(t,0.f,1.f);return t*t*(3-2*t);}
float out(float t){float r=1-clamp(t,0.f,1.f);return 1-r*r*r;}
struct Track {
 float from=0,target=0,duration=0;
 bool glide=false;
 int frame=-2;
 double start=0;
 float sample() const {
  if(duration<=0)return target;
  float t=float((clockTime-start)/duration);
  if(t>=1)return target;
  float progress=glide?.5f*(smooth(t)+out(t)):out(t);
  return from+(target-from)*progress;
 }
 float follow(float dest,float seconds,bool animate){
  int current=I::GetFrameCount();
  if(!animate||current-frame>1){duration=0;from=target=dest;}
  else if(target!=dest){from=sample();target=dest;start=clockTime;duration=seconds;}
  frame=current;return sample();
 }
};
enum Channel {Hover,Press,Selected,Thumb,Indicator};
map<pair<ImGuiID,Channel>,Track> tracks;
float follow(ImGuiID id,Channel field,float target,float seconds,bool force=false){
 auto&track=tracks[{id,field}];
 track.glide=(field==Thumb||field==Indicator);
 return track.follow(target,seconds,enabled||force);
}
float hover(){bool on=I::IsItemHovered();return follow(I::GetItemID(),Hover,on,on?.135f:.16f);}
float press(){bool on=I::IsItemActive();return follow(I::GetItemID(),Press,on,on?.065f:.14f);}
float selected(bool on){return follow(I::GetItemID(),Selected,on,.16f);}
float indicator(const char*name,float target){return follow(I::GetID(name),Indicator,target,.205f);}

Palette blendPalette(Palette a,Palette b,float t){
 return {mix(a.bg,b.bg,t),mix(a.card,b.card,t),mix(a.panel,b.panel,t),mix(a.ink,b.ink,t),
         mix(a.sub,b.sub,t),mix(a.accent,b.accent,t),mix(a.deep,b.deep,t)};
}
struct Theme {
 int target=-1;
 Palette from{};
 double start=0;
 Palette current() const {return blendPalette(from,themes[target],smooth(float(clockTime-start)/.21f));}
 Palette update(){
  if(!enabled||target<0){target=cfg.theme;from=themes[target];start=clockTime;}
  else if(target!=cfg.theme){from=current();target=cfg.theme;start=clockTime;}
  if(clockTime-start>=.21)return themes[target];
  return current();
 }
} theme;

// Store just the outgoing rectangle on the GPU when a section changes.
// The outgoing image is composited above the live UI. There is no download,
// duplicate set of active widgets or extra render pass during training.
enum Part {None,Page,Settings,Grid,Title,Rows};
struct Region {
 Part part=None;
 int x=0,y=0,w=0,h=0;
 float dx=0,dy=0;
};
struct Transition {
 Region active{},pending{};
 ID3D11ShaderResourceView *view=nullptr;
 int width=0,height=0;
 double start=0;
 float alpha=0,incoming=1;
 void clear(){drop(view);active={};alpha=0;incoming=1;}
 void begin(){
  pending={};
  if(!view)return;
  if(!enabled||!menuVisible()||width!=W||height!=H){clear();return;}
  float t=float(clockTime-start)/(active.part==Page?.185f:.155f);
  if(t>=1){clear();return;}
  // Fade through the local surface color to keep two sets of text from
  // occupying the same place at full contrast.
  alpha=1-smooth(t/.57f);
  incoming=smooth((t-.18f)/.74f);
 }
 void request(Part part,float x,float y,float w,float h,float dx,float dy){
  if(!enabled||!menuVisible())return;
  P a=pos(x,y),b=pos(x+w,y+h);
  int l=max(0,int(floor(a.x))),t=max(0,int(floor(a.y)));
  int r=min(W,int(ceil(b.x))),bottom=min(H,int(ceil(b.y)));
  if(l<r&&t<bottom)pending={part,l,t,r-l,bottom-t,dx*SX,dy*SY};
 }
 void composite(){
  if(!view)return;
  const auto&r=active;
  P a(float(r.x),float(r.y)),b(float(r.x+r.w),float(r.y+r.h));
  C surface=r.part==Settings?pal.card:r.part==Title?mix(pal.card,pal.deep,.42f):pal.bg;
  float veil=clamp(1-incoming/max(.00001f,1-alpha),0.f,1.f);
  if(veil>0)dl->AddRectFilled(a,b,fade(surface,int(255*veil+.5f)));
  if(alpha>0)dl->AddImage((ImTextureID)view,a,b,{0,0},{1,1},IM_COL32(255,255,255,int(alpha*255+.5f)));
 }
 // Called after the existing UI has rendered and before DXGI presents it.
 void capture(){
  if(pending.part==None)return;
  clear();
  if(!menuVisible()||hidden||!cfg.motion)return;
  auto&r=pending;
  D3D11_TEXTURE2D_DESC d{};
  d.Width=r.w;d.Height=r.h;d.MipLevels=d.ArraySize=d.SampleDesc.Count=1;
  d.Format=DXGI_FORMAT_R8G8B8A8_UNORM;d.BindFlags=D3D11_BIND_SHADER_RESOURCE;
  ID3D11Texture2D *tex=nullptr;
  if(FAILED(dev->CreateTexture2D(&d,nullptr,&tex)))return;
  if(SUCCEEDED(dev->CreateShaderResourceView(tex,nullptr,&view))){
   ID3D11Resource *src=nullptr;rt->GetResource(&src);
   D3D11_BOX box={UINT(r.x),UINT(r.y),0,UINT(r.x+r.w),UINT(r.y+r.h),1};
   dc->OMSetRenderTargets(0,nullptr,nullptr);
   dc->CopySubresourceRegion(tex,0,0,0,0,src,0,&box);
   dc->OMSetRenderTargets(1,&rt,nullptr);drop(src);
   active=r;width=W;height=H;start=clockTime;alpha=1;incoming=0;
  }
  drop(tex);
 }
} transition;

struct Slide {
 float left=ox,top=oy;
 explicit Slide(Part p){
  if(transition.active.part==p){
   float progress=1-transition.incoming;
   ox+=round(transition.active.dx*progress);oy+=round(transition.active.dy*progress);
  }
 }
 ~Slide(){ox=left;oy=top;}
};
int prevState=-1;
double modalStart=0;
float modal=1;
void begin(){
 clockTime=I::GetTime();
 enabled=cfg.motion!=0;
 int mode=pausedSettings?4:int(state);
 if(mode!=prevState){prevState=mode;modalStart=clockTime;}
 modal=enabled?out(float(clockTime-modalStart)/.155f):1;
 transition.begin();
 pal=theme.update();
}
}
