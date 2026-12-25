#pragma once
namespace video {
// Read the native NV12 video stream. Only two decoded samples and the current
// D3D image are needed even when reviewing a long session.
struct Player {
 IMFSourceReader*reader=nullptr;
 IMFSample*next=nullptr;
 ID3D11Texture2D*plane[2]{};
 ID3D11ShaderResourceView *views[2]{},*image=nullptr;
 Pipeline draw;
 LONGLONG pts=-1,ahead=0;
 float duration=0;
 UINT32 fps=0,height=0,width=0,stride=0;
 bool started=false,eof=false;
 static constexpr DWORD stream=MF_SOURCE_READER_FIRST_VIDEO_STREAM;
 void close(){
  drop(next);drop(reader);drop(image);
  for(auto &v:views)drop(v);
  for(auto &t:plane)drop(t);
  draw.clear();if(started)mf.close();started=eof=false;pts=-1;duration=0;
 }
 bool prepare(const wstring&path){
  decltype(&MFCreateSourceReaderFromURL) source=nullptr;
  if(!mf.available()||!mf.get(source,mf.rw,"MFCreateSourceReaderFromURL")||FAILED(mf.init(MF_VERSION,MFSTARTUP_FULL)))return false;
  started=true;
  if(FAILED(source(path.c_str(),nullptr,&reader)))return false;
  PROPVARIANT d{};
  if(FAILED(reader->GetPresentationAttribute(MF_SOURCE_READER_MEDIASOURCE,MF_PD_DURATION,&d)))return false;
  if(d.vt==VT_UI8)duration=float(d.uhVal.QuadPart/10000.);
  PropVariantClear(&d);
  if(duration<=0)return false;
  IMFMediaType*type=nullptr;
  if(FAILED(mf.mediaType(&type)))return false;
  type->SetGUID(MF_MT_MAJOR_TYPE,MFMediaType_Video);type->SetGUID(MF_MT_SUBTYPE,MFVideoFormat_NV12);
  HRESULT hr=reader->SetCurrentMediaType(stream,nullptr,type);drop(type);
  if(FAILED(hr)||FAILED(reader->GetCurrentMediaType(stream,&type)))return false;
  UINT32 num=0,den=0;
  hr=MFGetAttributeSize(type,MF_MT_FRAME_SIZE,&width,&height);
  MFGetAttributeRatio(type,MF_MT_FRAME_RATE,&num,&den);fps=den?UINT32(round(double(num)/den)):0;
  if(FAILED(type->GetUINT32(MF_MT_DEFAULT_STRIDE,&stride)))stride=width;
  drop(type);
  if(FAILED(hr)||!((width==1920&&(height==1080||height==1088))||(width==1280&&height==720)))return false;
  draw.size(width==1920);height=draw.height;
  if(!draw.create(true)||FAILED(dev->CreateShaderResourceView(draw.surface,nullptr,&image)))return false;
  for(int i=0;i<2;i++){
   D3D11_TEXTURE2D_DESC desc{};desc.Width=width>>i;desc.Height=height>>i;
   desc.Format=i?DXGI_FORMAT_R8G8_UNORM:DXGI_FORMAT_R8_UNORM;
   desc.ArraySize=desc.MipLevels=desc.SampleDesc.Count=1;desc.BindFlags=D3D11_BIND_SHADER_RESOURCE;
   if(FAILED(dev->CreateTexture2D(&desc,nullptr,&plane[i]))||FAILED(dev->CreateShaderResourceView(plane[i],nullptr,&views[i])))return false;
  }
  return true;
 }
 bool upload(IMFSample*s){
  IMFMediaBuffer*b=nullptr;
  if(FAILED(s->ConvertToContiguousBuffer(&b)))return false;
  BYTE*p=nullptr;DWORD len=0;bool ok=false;
  if(SUCCEEDED(b->Lock(&p,nullptr,&len))){
   // IMFSample::Lock provides contiguous planes. Account for 1088 padded
   // decode surfaces when the coded height exceeds the visible 1080 rows.
   UINT32 pitch=width,rows=height;
   if(len!=width*height*3/2&&stride>=width&&stride<8192&&len>=stride*height*3/2)pitch=stride;
   if(height==1080&&len==pitch*1088*3/2)rows=1088;
   if(len>=pitch*rows*3/2){
    dc->UpdateSubresource(plane[0],0,nullptr,p,pitch,0);
    dc->UpdateSubresource(plane[1],0,nullptr,p+pitch*rows,pitch,0);ok=true;
   }
   b->Unlock();
  }
  drop(b);
  if(ok)draw.blit(views[0],views[1],{0,0,float(width),float(height),0,1});
  return ok;
 }
 bool show(float ms){
  if(!reader)return false;
  LONGLONG target=LONGLONG(ms*10000.)+10;
  if(pts>=0&&(target<pts||(!eof&&target>pts+ticks&&(!next||target>=ahead)))){
   PROPVARIANT at{};at.vt=VT_I8;at.hVal.QuadPart=max(0LL,target-10000);
   if(FAILED(reader->SetCurrentPosition(GUID_NULL,at)))return false;
   drop(next);pts=-1;eof=false;
  }
  IMFSample*use=nullptr;
  for(int i=0;!eof&&i<1800;i++){
   if(!next){
    DWORD flags=0;HRESULT hr=reader->ReadSample(stream,0,nullptr,&flags,&ahead,&next);
    if(FAILED(hr)||(flags&MF_SOURCE_READERF_ERROR)){drop(use);return false;}
    if(flags&MF_SOURCE_READERF_ENDOFSTREAM){eof=true;break;}
    if(!next)continue;
   }
   if(ahead>target&&pts>=0)break;
   drop(use);use=next;next=nullptr;pts=ahead;
  }
  bool ok=use?upload(use):pts>=0;
  drop(use);return ok;
 }
 bool open(const wstring&path){
  close();
  if(prepare(path)&&show(0))return true;
  close();return false;
 }
};
}
