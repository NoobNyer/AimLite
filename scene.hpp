#pragma once
#include <d3d11.h>
#include <d3dcompiler.h>
template<class T> void drop(T*&o){if(o)o->Release();o=nullptr;}
ID3D11Device *dev=nullptr;ID3D11DeviceContext *dc=nullptr;
IDXGISwapChain *swapchain=nullptr;ID3D11RenderTargetView *rt=nullptr,*sceneRT=nullptr;
ID3D11ShaderResourceView *sceneView=nullptr;
ID3D11VertexShader *vs=nullptr;ID3D11PixelShader *ps=nullptr;ID3D11Buffer* cb=nullptr;
ID3D11BlendState *blend=nullptr;ID3D11RasterizerState *raster=nullptr;
int W=0,H=0,sw=0,sh=0;
bool warp=false;
struct F4{float x,y,z,w;F4(double a=0,double b=0,double c=0,double d=0):x(a),y(b),z(c),w(d){} F4(V3 v,double t=0):F4(v.x,v.y,v.z,t){}};
struct Uniform{F4 eye,u,v,info,tint,top,bot,fx,balls[16],props[16];};
const char* shader=R"hlsl(
cbuffer Globals:register(b0){
 float4 eye,U,V,info,tint,top,bot,fx,balls[16],props[16];
};
struct P{float4 pos:SV_Position;float2 uv:TEXCOORD0;nointerpolation int id:TEXCOORD1;};
P VS(uint idx:SV_VertexID,uint iid:SV_InstanceID){
 P o;
 float2 q=float2((idx==1||idx==4||idx==5)?1:-1,(idx==2||idx==3||idx==5)?1:-1);
 o.id=int(iid)-1;
 if(iid>0){
  float4 b=balls[iid-1];float z=dot(eye.xyz,b.xyz);
  float2 p=float2(dot(b.xyz,U.xyz)/U.w,dot(b.xyz,V.xyz)/V.w);
  float m=b.w*(tint.w==3?2.1:1.12);
  float2 size=m*(1/float2(U.w,V.w)+abs(p)/max(.01,z))/max(.01,z-m);
  q=z<=-m?float2(-3,-3):z<=m?q:p/z+q*size;
 }
 o.pos=float4(q,0,1);o.uv=q;return o;
}
float gridLine(float2 uv,float weight){
 float2 fw=max(fwidth(uv),.00001);
 float2 k=abs(frac(uv+.5)-.5)/fw;
 return saturate(weight-min(k.x,k.y));
}
float4 PS(P i):SV_Target{
 float3 d=normalize(eye.xyz+i.uv.x*U.xyz*U.w+i.uv.y*V.xyz*V.w);
 if(i.id<0){
  float3 a=float3(16,9,16)/max(abs(d),.000001);
  float l=min(a.x,min(a.y,a.z));float3 p=l*d;
  float2 uv=a.y==l?p.xz:(a.x==l?p.zy:p.xy);
  float edge=min(16-max(abs(p.x),abs(p.z)),9-abs(p.y));
  float h=saturate(.5-d.y*.85);
  float3 col=lerp(top.xyz,bot.xyz,h);
  if(info.z<4){
   float3 dist=abs(float3(16,9,16)-abs(p));
   edge=min(max(dist.x,dist.z),min(max(dist.y,dist.x),max(dist.y,dist.z)));
   col*=.84+.16*saturate(edge/5);
   if(a.y==l)col*=d.y<0?.76:1.12;
   if(info.w>0)col+=gridLine(uv/2,.96)*(info.z==3?.078:.041)*(1-smoothstep(14,30,l));
   if(info.z==3){
    col+=float3(.04,.26,.25)*exp(-7*edge);
    col+=float3(.08,.21,.21)*smoothstep(7.9,8.,p.y)*saturate(1-abs(p.y-8.13)*9);
    col+=float3(.032,.064,.072)*exp(-abs(p.y-8.13)*1.4);
   }
  }
  if(fx.w>0){
    float ang=atan2(d.x,d.z)*57.29578;
    float f=abs(frac(ang/90+.5)-.5)*90;
    col+=float3(.15,.7,.6)*saturate(1-f*6);
    col+=.4*step(abs(d.y),.03)*step(frac(ang/10),.025);
  }
  return float4(col*(1-.085*dot(i.uv,i.uv)),1);
 }
 float4 b=balls[i.id];float3 target=b.xyz;
 float3 delta=cross(d,target)/b.w;float r=length(delta);
 float w=max(.0002,fwidth(r)*fx.x);
 float alpha=1-smoothstep(1-w,1+w,r);
 if(fx.x>.1){
  float2 grad=float2(ddx(r),ddy(r));
  float2 offsets=fx.x>.6?float2(dot(grad,float2(-.375,-.125)),dot(grad,float2(-.125,.375))):float2(dot(grad,float2(.25,.25)),dot(grad,float2(.25,.25)));
  alpha=dot(1-smoothstep(1-w*.36,1+w*.36,r+float4(offsets,-offsets)),float4(.25,.25,.25,.25));
 }
 float z=sqrt(saturate(1-r*r));
 float3 N=normalize((dot(d,target)*d-target)/b.w-z*d+1e-7);
 float3 L=normalize(float3(-.48,.8,-.52));
 float diff=saturate(dot(N,L)*.68+.4);
 float spec=saturate(dot(N,normalize(L-d)));
 float3 c=props[i.id].x>0?float3(.5,.52,.57):tint.xyz;
 float3 col=c;int mode=int(tint.w);
 if(mode==1)col=c*(.55+.5*diff)+.19*pow(spec,16)+.09*pow(1-z,3);
 if(mode==2)col=c*(.24+.58*diff+.4*step(0,N.y))+.9*pow(spec,60)+.38*pow(1-z,3);
 if(mode==3){col=c*(.7+.3*r)+pow(saturate(1-abs(r-.86)),22)*.7;alpha=max(alpha,.55*fx.y*exp(-max(0,r-1)*4));}
 if(mode==4)alpha*=smoothstep(.68-w,.68+w,r);
 if(mode==5)col=lerp(c,float3(1,1,1),step(.5,frac(r*2.5)));
 if(mode==6){col=c*(.56+.54*diff)+pow(spec,55)+.42*pow(1-z,2);alpha*=.44+.56*pow(1-z,2)+pow(spec,15);}
 if(mode==7)alpha*=max(.15,max(gridLine(float2(atan2(N.x,N.z)*2.54,N.y*5),1.15),smoothstep(.93,.99,r)));
 if(fx.z>0)col=lerp(col,float3(.02,.03,.04),smoothstep(.92-w,.94+w,r)*alpha);
 if(props[i.id].y<1&&r>.87&&atan2(delta.y,delta.x)+3.14159<6.28318*props[i.id].y)col=1;
 return float4(col,saturate(alpha));
}
)hlsl";
bool resize(int w,int h){
 if(!w||!h)return false;if(W==w&&H==h&&rt)return true;
 dc->OMSetRenderTargets(0,nullptr,nullptr);drop(rt);
 if(FAILED(swapchain->ResizeBuffers(0,w,h,DXGI_FORMAT_UNKNOWN,0)))return false;
 ID3D11Texture2D*tex=nullptr;if(FAILED(swapchain->GetBuffer(0,IID_PPV_ARGS(&tex))))return false;
 auto hr=dev->CreateRenderTargetView(tex,nullptr,&rt);drop(tex);W=w;H=h;return SUCCEEDED(hr);
}
bool graphics(HWND hwnd){
 DXGI_SWAP_CHAIN_DESC s={};s.BufferCount=2;s.BufferDesc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;
 s.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT|DXGI_USAGE_SHADER_INPUT;s.OutputWindow=hwnd;s.SampleDesc.Count=1;s.Windowed=TRUE;s.SwapEffect=DXGI_SWAP_EFFECT_DISCARD;
 for(auto type:{D3D_DRIVER_TYPE_HARDWARE,D3D_DRIVER_TYPE_WARP}){
  warp=type==D3D_DRIVER_TYPE_WARP;
  if(SUCCEEDED(D3D11CreateDeviceAndSwapChain(nullptr,type,nullptr,0,nullptr,0,D3D11_SDK_VERSION,&s,&swapchain,&dev,nullptr,&dc)))break;
 }
 if(!dev)return false;
 IDXGIFactory *factory=nullptr;if(SUCCEEDED(swapchain->GetParent(IID_PPV_ARGS(&factory)))){factory->MakeWindowAssociation(hwnd,DXGI_MWA_NO_ALT_ENTER);drop(factory);}
 for(int i=0;i<2;i++){
  ID3DBlob *blob=nullptr,*error=nullptr;auto hr=D3DCompile(shader,strlen(shader),nullptr,nullptr,nullptr,i?"PS":"VS",i?"ps_4_0":"vs_4_0",0,0,&blob,&error);
  if(FAILED(hr)){if(error){FILE*f=_wfopen(L"shader.log",L"wb");if(f){fwrite(error->GetBufferPointer(),1,error->GetBufferSize(),f);fclose(f);}}return false;}drop(error);
  if(i)hr=dev->CreatePixelShader(blob->GetBufferPointer(),blob->GetBufferSize(),nullptr,&ps);
  else hr=dev->CreateVertexShader(blob->GetBufferPointer(),blob->GetBufferSize(),nullptr,&vs);drop(blob);if(FAILED(hr))return false;
 }
 D3D11_BUFFER_DESC bd={};bd.ByteWidth=sizeof(Uniform);bd.BindFlags=D3D11_BIND_CONSTANT_BUFFER;
 if(FAILED(dev->CreateBuffer(&bd,nullptr,&cb)))return false;
 D3D11_BLEND_DESC b={};auto &a=b.RenderTarget[0];a.BlendEnable=true;a.SrcBlend=D3D11_BLEND_SRC_ALPHA;a.DestBlend=D3D11_BLEND_INV_SRC_ALPHA;
 a.BlendOp=a.BlendOpAlpha=D3D11_BLEND_OP_ADD;a.SrcBlendAlpha=D3D11_BLEND_ONE;a.DestBlendAlpha=D3D11_BLEND_INV_SRC_ALPHA;a.RenderTargetWriteMask=15;
 if(FAILED(dev->CreateBlendState(&b,&blend)))return false;
 D3D11_RASTERIZER_DESC rs={};rs.FillMode=D3D11_FILL_SOLID;rs.CullMode=D3D11_CULL_NONE;rs.DepthClipEnable=true;
 return SUCCEEDED(dev->CreateRasterizerState(&rs,&raster));
}
bool draw3d(int width,int height,double ratio){
 int x=max(1,width*cfg.render/100),y=max(1,height*cfg.render/100);
 if(x!=sw||y!=sh||!sceneRT){
  drop(sceneView);drop(sceneRT);
  D3D11_TEXTURE2D_DESC td={};td.Width=x;td.Height=y;td.MipLevels=td.ArraySize=1;td.SampleDesc.Count=1;
  td.Format=DXGI_FORMAT_R8G8B8A8_UNORM;td.BindFlags=D3D11_BIND_RENDER_TARGET|D3D11_BIND_SHADER_RESOURCE;
  ID3D11Texture2D *tex=nullptr;if(FAILED(dev->CreateTexture2D(&td,nullptr,&tex)))return false;
  auto hr=dev->CreateRenderTargetView(tex,nullptr,&sceneRT);auto h2=dev->CreateShaderResourceView(tex,nullptr,&sceneView);drop(tex);
  if(FAILED(hr)||FAILED(h2))return false;sw=x;sh=y;
 }
 Uniform data;auto&c=run.cam;double ty=cfg.p().tangent(run.ads);
 data.eye=dir(c.x,c.y);data.u=F4(dir(c.x+90,0),ty*ratio);data.v=F4(dir(c.x,c.y+90),ty);
 data.info={x*1.,y*1.,double(cfg.bg),double(cfg.grid)};data.tint={cfg.ball[0],cfg.ball[1],cfg.ball[2],double(cfg.style)};
 F4 tops[]={{.42,.46,.51},{.89,.91,.94},{.065,.072,.095},{.065,.102,.145},{cfg.top[0],cfg.top[1],cfg.top[2]},{cfg.top[0],cfg.top[1],cfg.top[2]}};
 F4 bots[]={{.63,.67,.71},{1,1,1},{.14,.16,.2},{.13,.21,.26},tops[4],{cfg.bottom[0],cfg.bottom[1],cfg.bottom[2]}};
 data.top=tops[cfg.bg];data.bot=bots[cfg.bg];data.fx={cfg.aa==0?.01:cfg.aa==1?.5:.83,cfg.glow,double(cfg.stroke),double(run.cal)};
 for(int i=0;i<run.n;i++){auto&b=run.balls[i];data.balls[i]=F4(dir(b.x,b.y),sin(b.r*rad));data.props[i]={double(b.gray),b.hp/cfg.s().hp};}
 dc->UpdateSubresource(cb,0,nullptr,&data,0,0);dc->OMSetRenderTargets(1,&sceneRT,nullptr);dc->OMSetBlendState(blend,nullptr,~0u);
 D3D11_VIEWPORT vp={0,0,float(x),float(y),0,1};dc->RSSetViewports(1,&vp);dc->RSSetState(raster);
 dc->IASetInputLayout(nullptr);dc->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
 dc->VSSetShader(vs,nullptr,0);dc->PSSetShader(ps,nullptr,0);dc->VSSetConstantBuffers(0,1,&cb);dc->PSSetConstantBuffers(0,1,&cb);
 dc->DrawInstanced(6,run.n+1,0,0);dc->OMSetRenderTargets(1,&rt,nullptr);return true;
}
void cleanup(){if(dc)dc->ClearState();drop(sceneRT);drop(sceneView);drop(rt);drop(vs);drop(ps);drop(cb);drop(blend);drop(raster);drop(swapchain);drop(dc);drop(dev);}
