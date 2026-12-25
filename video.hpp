#pragma once
// All D3D calls stay on the render thread. The encoder receives only copies of
// completed AimLite frames, never a desktop surface or a handle to another app.
namespace video {
struct Format {
 int width=1280,height=720;
 void size(bool fullHD){width=fullHD?1920:1280;height=fullHD?1080:720;}
};
constexpr LONGLONG ticks=10000000;
struct Media {
 HMODULE plat=nullptr,rw=nullptr;
 decltype(&MFStartup) init=nullptr;
 decltype(&MFShutdown) close=nullptr;
 decltype(&MFCreateMediaType) mediaType=nullptr;
 decltype(&MFCreateMemoryBuffer) memory=nullptr;
 decltype(&MFCreateSample) sample=nullptr;
 decltype(&MFCreateSinkWriterFromURL) sink=nullptr;
 template<class T>bool get(T&dest,HMODULE dll,const char*name){
  auto fn=GetProcAddress(dll,name);memcpy(&dest,&fn,sizeof(fn));return fn!=nullptr;
 }
 bool available(){
  if(sink)return true;
  if(!plat)plat=LoadLibraryExW(L"mfplat.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
  if(!rw)rw=LoadLibraryExW(L"mfreadwrite.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
  return plat&&rw&&get(init,plat,"MFStartup")&&get(close,plat,"MFShutdown")&&
   get(mediaType,plat,"MFCreateMediaType")&&get(memory,plat,"MFCreateMemoryBuffer")&&
   get(sample,plat,"MFCreateSample")&&get(sink,rw,"MFCreateSinkWriterFromURL");
 }
 void unload(){if(rw)FreeLibrary(rw);if(plat)FreeLibrary(plat);rw=plat=nullptr;}
} mf;
struct Buffer {vector<BYTE> data;LONGLONG pts=0;};
struct Writer:Format {
 IMFSinkWriter *sink=nullptr;
 IMFSample*pending=nullptr;
 DWORD stream=0;LONGLONG lastPTS=0;
 int rate=30;
 bool started=false;
 HRESULT format(IMFMediaType*t,bool input,int fps){
  HRESULT hr=t->SetGUID(MF_MT_MAJOR_TYPE,MFMediaType_Video);
  if(SUCCEEDED(hr))hr=t->SetGUID(MF_MT_SUBTYPE,input?MFVideoFormat_NV12:MFVideoFormat_H264);
  if(SUCCEEDED(hr))hr=MFSetAttributeSize(t,MF_MT_FRAME_SIZE,width,height);
  if(SUCCEEDED(hr))hr=MFSetAttributeRatio(t,MF_MT_FRAME_RATE,fps,1);
  if(SUCCEEDED(hr))hr=MFSetAttributeRatio(t,MF_MT_PIXEL_ASPECT_RATIO,1,1);
  if(SUCCEEDED(hr))hr=t->SetUINT32(MF_MT_INTERLACE_MODE,MFVideoInterlace_Progressive);
  if(SUCCEEDED(hr))hr=t->SetUINT32(MF_MT_YUV_MATRIX,MFVideoTransferMatrix_BT709);
  if(input){
   if(SUCCEEDED(hr))hr=t->SetUINT32(MF_MT_DEFAULT_STRIDE,width);
   if(SUCCEEDED(hr))hr=sink->SetInputMediaType(stream,t,nullptr);
  }else{
   if(SUCCEEDED(hr))hr=t->SetUINT32(MF_MT_AVG_BITRATE,height==1080?(fps==60?12000000:8000000):(fps==60?6500000:4000000));
   if(SUCCEEDED(hr))hr=sink->AddStream(t,&stream);
  }
  return hr;
 }
 HRESULT open(const wchar_t*path,int fps){
  rate=fps;
  HRESULT hr=mf.sink(path,nullptr,nullptr,&sink);
  for(int i=0;i<2&&SUCCEEDED(hr);i++){
   IMFMediaType*t=nullptr;hr=mf.mediaType(&t);
   if(SUCCEEDED(hr))hr=format(t,i!=0,fps);
   drop(t);
  }
  if(SUCCEEDED(hr))hr=sink->BeginWriting();
  started=SUCCEEDED(hr);return hr;
 }
 // Convert 2x2 RGBA blocks into limited-range Rec.709 NV12.
 __attribute__((optimize("O3"))) void convert(BYTE*out,const BYTE*in){
  BYTE*uv=out+width*height;
  for(int y=0;y<height;y+=2)for(int x=0;x<width;x+=2){
   int r=0,g=0,b=0;
   for(int j=0;j<2;j++)for(int i=0;i<2;i++){
    int pixel=(y+j)*width+x+i;const BYTE*p=in+4*pixel;
    r+=p[0];g+=p[1];b+=p[2];out[pixel]=16+((47*p[0]+157*p[1]+16*p[2]+128)>>8);
   }
   *uv++=128+((-26*r-87*g+112*b+512)>>10);
   *uv++=128+((112*r-102*g-10*b+512)>>10);
  }
 }
 HRESULT commit(LONGLONG end){
  if(!pending)return S_OK;
  // Preserve the output cadence across a brief render stall. A repeated
  // picture keeps the same CSV camera anchor until a new picture arrives.
  LONGLONG index=(lastPTS*rate+ticks/2)/ticks;
  LONGLONG limit=(end*rate+ticks/2)/ticks;
  while(index+1<limit&&limit-index<=rate){
   LONGLONG next=(++index)*ticks/rate;
   IMFMediaBuffer*data=nullptr;
   HRESULT hr=pending->GetBufferByIndex(0,&data);
   if(SUCCEEDED(hr))hr=pending->SetSampleDuration(next-lastPTS);
   if(SUCCEEDED(hr))hr=sink->WriteSample(stream,pending);
   drop(pending);
   if(SUCCEEDED(hr))hr=mf.sample(&pending);
   if(SUCCEEDED(hr))hr=pending->AddBuffer(data);
   drop(data);
   if(SUCCEEDED(hr))hr=pending->SetSampleTime(next);
   if(FAILED(hr)){drop(pending);return hr;}
   lastPTS=next;
  }
  HRESULT hr=pending->SetSampleDuration(max(1LL,end-lastPTS));
  if(SUCCEEDED(hr))hr=sink->WriteSample(stream,pending);
  drop(pending);return hr;
 }
 HRESULT push(const Buffer&b){
  HRESULT hr=commit(b.pts);
  const DWORD len=width*height*3/2;
  IMFMediaBuffer*buf=nullptr;BYTE*p=nullptr;
  if(SUCCEEDED(hr))hr=mf.memory(len,&buf);
  if(SUCCEEDED(hr))hr=buf->Lock(&p,nullptr,nullptr);
  if(SUCCEEDED(hr)){convert(p,b.data.data());hr=buf->Unlock();}
  if(SUCCEEDED(hr))hr=buf->SetCurrentLength(len);
  if(SUCCEEDED(hr))hr=mf.sample(&pending);
  if(SUCCEEDED(hr))hr=pending->AddBuffer(buf);
  if(SUCCEEDED(hr))hr=pending->SetSampleTime(b.pts);
  lastPTS=b.pts;drop(buf);if(FAILED(hr))drop(pending);return hr;
 }
 HRESULT finish(LONGLONG end){
  LONGLONG frames=max((lastPTS*rate+ticks/2)/ticks+1,(end*rate+ticks/2)/ticks);
  HRESULT hr=commit(frames*ticks/rate);
  if(started){HRESULT x=sink->Finalize();if(FAILED(x))hr=x;}
  drop(sink);return hr;
 }
};

// Single producer, single consumer. A full queue skips a video frame, never
// stalls mouse input. Real training timestamps keep the track synchronized.
struct Job:Format {
 Buffer slots[4];
 atomic<unsigned> next{0},used{0};
 atomic<bool> done{false};
 HANDLE wake=nullptr,thread=nullptr;
 int fps=30;
 wstring path;
 LONGLONG end=0;
 HRESULT result=E_PENDING;
 bool full()const{return next.load()-used.load()>=4;}
 void submit(const D3D11_MAPPED_SUBRESOURCE&m,LONGLONG time){
  unsigned idx=next.load();
  Buffer&b=slots[idx%4];b.pts=idx?time:0;
  auto *src=static_cast<BYTE*>(m.pData);
  if(m.RowPitch==UINT(width*4))memcpy(b.data.data(),src,width*height*4);
  else for(int y=0;y<height;y++)memcpy(b.data.data()+y*width*4,src+y*m.RowPitch,width*4);
  next.store(idx+1);SetEvent(wake);
 }
 HRESULT encode(){
  Writer w;w.size(height==1080);wstring tmp=path+L".pending.mp4";
  auto hr=w.open(tmp.c_str(),fps);
  while(SUCCEEDED(hr)){
   unsigned i=used.load();
   if(i==next.load()){
    if(done.load()&&i==next.load())break;
    WaitForSingleObject(wake,INFINITE);continue;
   }
   hr=w.push(slots[i%4]);used.store(i+1);
  }
  auto finish=w.finish(done.load()?end:0);
  if(SUCCEEDED(hr))hr=finish;
  if(SUCCEEDED(hr)&&used.load()==0)hr=E_FAIL;
  if(SUCCEEDED(hr)&&!MoveFileW(tmp.c_str(),(path+L".mp4").c_str()))hr=HRESULT_FROM_WIN32(GetLastError());
  return hr;
 }
 static unsigned __stdcall worker(void*param){
  auto&job=*static_cast<Job*>(param);
  HRESULT hr=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
  if(SUCCEEDED(hr)){
   hr=mf.init(MF_VERSION,MFSTARTUP_FULL);
   if(SUCCEEDED(hr)){hr=job.encode();mf.close();}
   CoUninitialize();
  }
  job.result=hr;return 0;
 }
 bool begin(const wstring&file,int rate){
  path=file;fps=rate;
  wake=CreateEventW(nullptr,FALSE,FALSE,nullptr);if(!wake)return false;
  for(auto&b:slots)b.data.resize(width*height*4);
  thread=(HANDLE)_beginthreadex(nullptr,0,worker,this,0,nullptr);return thread!=nullptr;
 }
 void finish(LONGLONG time){
  end=max(time,ticks/fps);done.store(true);SetEvent(wake);
 }
 ~Job(){if(thread)CloseHandle(thread);if(wake)CloseHandle(wake);}
};
struct Pipeline:Format {
 static constexpr int capacity=6;
 ID3D11Texture2D*surface=nullptr,*readback[capacity]{};
 ID3D11RenderTargetView*target=nullptr;
 ID3D11VertexShader*vert=nullptr;
 ID3D11PixelShader*frag=nullptr;
 ID3D11SamplerState*sampler=nullptr;
 LONGLONG pts[capacity]{};
 int head=0,count=0,last=-1;
 void clear(){
  for(auto&t:readback)drop(t);
  drop(target);drop(surface);drop(vert);drop(frag);drop(sampler);head=count=0;last=-1;
 }
 bool create(bool playback=false){
  const char*code=R"(
Texture2D frameTex:register(t0);
Texture2D chroma:register(t1);
SamplerState bilinear:register(s0);
struct Vertex {float4 pos:SV_Position;float2 uv:TEXCOORD0;};
Vertex VS(uint id:SV_VertexID){
 Vertex o;o.uv=float2((id<<1)&2,id&2);
 o.pos=float4(o.uv*float2(2,-2)+float2(-1,1),0,1);return o;
}
float4 PS(Vertex i):SV_Target{return frameTex.Sample(bilinear,i.uv);}
float4 Decode(Vertex i):SV_Target{
 float y=(frameTex.Sample(bilinear,i.uv).r-16./255.)*1.16438;
 float2 c=chroma.Sample(bilinear,i.uv).rg-128./255.;
 return float4(y+1.793*c.y,y-.213*c.x-.533*c.y,y+2.112*c.x,1);
}
)";
  for(int i=0;i<2;i++){
   ID3DBlob*b=nullptr;
   if(FAILED(D3DCompile(code,strlen(code),nullptr,nullptr,nullptr,i?(playback?"Decode":"PS"):"VS",i?"ps_4_0":"vs_4_0",0,0,&b,nullptr)))return false;
   auto hr=i?dev->CreatePixelShader(b->GetBufferPointer(),b->GetBufferSize(),nullptr,&frag):
     dev->CreateVertexShader(b->GetBufferPointer(),b->GetBufferSize(),nullptr,&vert);
   drop(b);if(FAILED(hr))return false;
  }
  D3D11_SAMPLER_DESC sd{};sd.Filter=D3D11_FILTER_MIN_MAG_LINEAR_MIP_POINT;
  sd.AddressU=sd.AddressV=sd.AddressW=D3D11_TEXTURE_ADDRESS_CLAMP;sd.ComparisonFunc=D3D11_COMPARISON_NEVER;
  if(FAILED(dev->CreateSamplerState(&sd,&sampler)))return false;
  D3D11_TEXTURE2D_DESC d{};d.Width=width;d.Height=height;d.Format=DXGI_FORMAT_R8G8B8A8_UNORM;
  d.ArraySize=d.MipLevels=d.SampleDesc.Count=1;d.BindFlags=D3D11_BIND_RENDER_TARGET|(playback?D3D11_BIND_SHADER_RESOURCE:0);
  if(FAILED(dev->CreateTexture2D(&d,nullptr,&surface))||FAILED(dev->CreateRenderTargetView(surface,nullptr,&target)))return false;
  if(playback)return true;
  d.BindFlags=0;d.CPUAccessFlags=D3D11_CPU_ACCESS_READ;d.Usage=D3D11_USAGE_STAGING;
  for(auto&t:readback)if(FAILED(dev->CreateTexture2D(&d,nullptr,&t)))return false;
  return true;
 }
 void blit(ID3D11ShaderResourceView*image,ID3D11ShaderResourceView*uv,const D3D11_VIEWPORT&vp){
  float black[]={0,0,0,1};
  dc->OMSetRenderTargets(1,&target,nullptr);dc->ClearRenderTargetView(target,black);
  dc->RSSetViewports(1,&vp);dc->RSSetState(raster);dc->OMSetBlendState(nullptr,nullptr,~0u);
  dc->IASetInputLayout(nullptr);dc->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
  dc->VSSetShader(vert,nullptr,0);dc->PSSetShader(frag,nullptr,0);
  ID3D11ShaderResourceView*views[2]={image,uv};
  dc->PSSetShaderResources(0,2,views);dc->PSSetSamplers(0,1,&sampler);dc->Draw(3,0);
  views[0]=views[1]=nullptr;dc->PSSetShaderResources(0,2,views);
  dc->OMSetRenderTargets(1,&rt,nullptr);
 }
 bool drain(Job&job,bool flush){
  while(count>0){
   if(job.full()&&!flush)return true;
   if(flush)for(int i=0;i<25&&job.full()&&WaitForSingleObject(job.thread,1)==WAIT_TIMEOUT;i++){}
   D3D11_MAPPED_SUBRESOURCE data{};
   HRESULT hr=dc->Map(readback[head],0,D3D11_MAP_READ,flush?0:D3D11_MAP_FLAG_DO_NOT_WAIT,&data);
   if(hr==DXGI_ERROR_WAS_STILL_DRAWING)return true;
   if(FAILED(hr))return false;
   if(!job.full())job.submit(data,pts[head]);
   dc->Unmap(readback[head],0);head=(head+1)%capacity;count--;
  }
  return true;
 }
 bool feed(Job&job,double elapsed){
  if(!drain(job,false))return false;
  int n=int(elapsed*job.fps+1e-5);
  if(last==n||count==capacity)return true;
  ID3D11Resource*src=nullptr;rt->GetResource(&src);
  ID3D11ShaderResourceView*image=nullptr;auto hr=dev->CreateShaderResourceView(src,nullptr,&image);drop(src);
  if(FAILED(hr))return false;
  float scale=min(float(width)/W,float(height)/H);
  D3D11_VIEWPORT vp={(width-W*scale)*.5f,(height-H*scale)*.5f,W*scale,H*scale,0,1};
  blit(image,nullptr,vp);drop(image);
  int tail=(head+count)%capacity;dc->CopyResource(readback[tail],surface);pts[tail]=last<0?0:n*ticks/job.fps;last=n;count++;
  return true;
 }
};
}
