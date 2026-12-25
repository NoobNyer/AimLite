#pragma once
wstring root,ini,customDir;
vector<Result> records;
bool testing=false;
wstring wide(string s){wstring w(s.size()+1,0);int n=MultiByteToWideChar(CP_UTF8,0,s.c_str(),-1,w.data(),int(w.size()));w.resize(max(0,n-1));return w;}
string fmt(const char*f,...){char b[1024];va_list a;va_start(a,f);vsnprintf(b,sizeof b,f,a);va_end(a);return b;}
void settings(bool read){
 if(testing)return;
 string buf;string section;
 auto group=[&](string name){section=name;buf+="["+name+"]\r\n";};
 auto val=[&](string key,auto& v,double lo,double hi){
  if(read){wchar_t raw[90];GetPrivateProfileStringW(wide(section).c_str(),wide(key).c_str(),L"",raw,90,ini.c_str());
   if(*raw){wchar_t*e;double f=wcstod(raw,&e);if(e!=raw&&isfinite(f)&&f>=lo&&f<=hi)v=f;}}
  else buf+=key+"="+fmt("%.15g",double(v))+"\r\n";
 };
 #define FIELD(k,l,h) val(#k,o.k,l,h)
 #define COMPONENTS(k,m) for(int ch=0;ch<m;ch++)val(#k+to_string(ch),o.k[ch],0,1)
 group("general");auto&o=cfg;
 FIELD(motion,0,1);
 FIELD(game,0,7);FIELD(task,0,17);FIELD(theme,0,4);FIELD(style,0,7);FIELD(bg,0,5);FIELD(grid,0,1);FIELD(stroke,0,1);FIELD(fx,0,1);FIELD(reticle,0,3);
 FIELD(res,0,1000);FIELD(aspect,0,5);FIELD(stretch,0,1);FIELD(screen,0,32);FIELD(mode,0,2);FIELD(fps,0,7);FIELD(vsync,0,1);FIELD(aa,0,2);FIELD(render,50,150);
 FIELD(pct,20,100);FIELD(alpha,30,100);FIELD(lock,0,1);FIELD(autoPlay,0,1);FIELD(reset,0,1);FIELD(bar,0,1);FIELD(ox,-32000,32000);FIELD(oy,-32000,32000);FIELD(oh,20,100);
 FIELD(tray,0,1);FIELD(compatKey,0,1);FIELD(hud,0,1);FIELD(glow,0,2);COMPONENTS(ball,3);COMPONENTS(top,3);COMPONENTS(bottom,3);
 FIELD(recMode,0,2);FIELD(recRate,0,3);FIELD(recAuto,0,1);
 FIELD(countdown,0,1);FIELD(trail,0,1);FIELD(markers,0,1);
 // Keep the legacy ASCII INI readable while round-tripping Unicode folder names.
 if(read){
  wchar_t raw[1200];DWORD len=GetPrivateProfileStringW(L"general",L"folder16",L"",raw,1200,ini.c_str());
  customDir.clear();
  if(len%4==0&&len<=4*218)for(DWORD i=0;i<len;i+=4){
   wchar_t b[5]={raw[i],raw[i+1],raw[i+2],raw[i+3]},*end;
   auto c=wcstoul(b,&end,16);if(!c||end!=b+4){customDir.clear();break;}
   customDir+=wchar_t(c);
  }
  if(!customDir.empty()&&customDir.back()!=L'\\')customDir.clear();
 }else{
  buf+="folder16=";for(auto c:customDir)buf+=fmt("%04x",unsigned(c));buf+="\r\n";
 }
 for(int i=0;i<6;i++)val("key"+to_string(i),o.key[i],1,254);
 if(read&&find(o.key,o.key+5,o.key[5])!=o.key+5)
  for(int candidate=VK_F6;candidate>=VK_F1;--candidate)if(find(o.key,o.key+5,candidate)==o.key+5){o.key[5]=candidate;break;}
 for(int i=0;i<3;i++)val("volume"+to_string(i),o.vol[i],0,100);
 for(int i=0;i<8;i++){
  group("profile"+to_string(i));auto&o=cfg.profiles[i];
  FIELD(sens,.000001,9999);FIELD(vertical,.000001,9999);FIELD(yaw,.0000001,10);FIELD(pitch,.0000001,10);FIELD(dpi,1,200000);FIELD(fov,10,165);
  FIELD(link,0,1);FIELD(invert,0,1);FIELD(axis,0,3);FIELD(optic,0,7);FIELD(scale,0,2);
  for(int j=0;j<8;j++){val("adsFov"+to_string(j),o.lens[j].fov,.1,165);val("adsMult"+to_string(j),o.lens[j].mul,.000001,100);}
 }
 for(int i=0;i<18;i++){group("training"+to_string(i));auto&o=cfg.setups[i];FIELD(size,.25,3);FIELD(speed,.25,3);FIELD(range,.3,2);FIELD(life,.1,5);FIELD(accel,.25,3);FIELD(count,1,16);FIELD(hp,1,50);FIELD(diff,0,4);FIELD(duration,0,4);}
 for(int i=0;i<4;i++){group("cross"+to_string(i));auto&o=cfg.crosses[i];FIELD(shape,0,3);FIELD(len,1,40);FIELD(gap,0,30);FIELD(width,1,10);FIELD(dot,0,1);FIELD(outline,0,1);FIELD(dynamic,0,1);COMPONENTS(col,4);}
 #undef COMPONENTS
 #undef FIELD
 if(!read){wstring tmp=ini+L".tmp";FILE*f=_wfopen(tmp.c_str(),L"wb");if(f){auto n=fwrite(buf.data(),1,buf.size(),f);if(!fclose(f)&&n==buf.size())MoveFileExW(tmp.c_str(),ini.c_str(),MOVEFILE_REPLACE_EXISTING);}}
}
void storage(){
 wchar_t path[32768];GetModuleFileNameW(nullptr,path,32768);root=path;root.resize(root.rfind(L'\\')+1);
 if(testing)return;
 FILE*probe=_wfopen((root+L"records.dat").c_str(),L"ab");
 if(probe)fclose(probe);else{GetEnvironmentVariableW(L"LOCALAPPDATA",path,32768);root=wstring(path)+L"\\AimLite\\";CreateDirectoryW(root.c_str(),nullptr);}
 ini=root+L"config.ini";settings(true);
 FILE*f=_wfopen((root+L"records.dat").c_str(),L"rb");if(!f)return;
 Result r;while(fread(&r,sizeof r,1,f)==1&&r.task>=0&&r.task<18&&r.game>=0&&r.game<8&&r.when>0&&r.when<32503680000LL)records.push_back(r);
 fclose(f);
}
void saveResult(){auto r=run.result();records.push_back(r);if(testing)return;
 FILE*f=_wfopen((root+L"records.dat").c_str(),L"ab");if(f){fwrite(&r,sizeof r,1,f);fclose(f);}}
bool exportCSV(){
 FILE*f=_wfopen((root+L"AimLite.csv").c_str(),L"wb");if(!f)return false;
 fprintf(f,"\xef\xbb\xbf时间,项目,游戏,灵敏度,分数,秒,命中率%%,命中,失误,最大连击,目标响应ms,偏差角度,最长跟枪秒,变向恢复ms\n");
 for(auto&r:records){time_t t=r.when;char date[40]="";if(auto p=localtime(&t))strftime(date,40,"%Y-%m-%d %H:%M:%S",p);
 fprintf(f,"%s,%s,%s,%.6f,%d,%.2f,%.2f,%d,%d,%d,%.1f,%.3f,%.2f,%.1f\n",date,tasks[r.task],games[r.game].name,r.sens,r.score,r.secs,r.acc,r.hits,r.miss,r.combo,r.react,r.offset,r.longest,r.recover);}
 return !fclose(f);
}
