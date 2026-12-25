param([switch]$Stage)
$ErrorActionPreference='Stop'
$oldTemp=$env:TEMP
$oldTmp=$env:TMP
Push-Location -LiteralPath $PSScriptRoot
try {
  foreach ($tool in 'g++.exe','windres.exe') {
    if (!(Get-Command $tool -ErrorAction SilentlyContinue)) {throw "Missing $tool. Add the MinGW-w64 bin directory to PATH."}
  }
  New-Item -ItemType Directory -Force -Path build/lean,release | Out-Null
  $env:TEMP="$PSScriptRoot\build"
  $env:TMP=$env:TEMP
  $inc="vendor/imgui"
  $flags=@('-std=c++17','-Oz','-fno-rtti','-DIMGUI_DISABLE_DEBUG_TOOLS','-DIMGUI_DISABLE_DEMO_WINDOWS','-DNDEBUG','-DUNICODE','-D_UNICODE','-DNOMINMAX','-D_WIN32_WINNT=0x0A00',"-I$inc","-I$inc/backends",'-ffunction-sections','-finput-charset=UTF-8','-fexec-charset=UTF-8')
  $objects=@()
  $headers=Get-ChildItem -Path "$inc/*.h","$inc/backends/*.h" | Sort-Object LastWriteTime -Descending | Select-Object -First 1
  foreach($name in 'imgui','imgui_draw','imgui_widgets','imgui_tables','backends/imgui_impl_win32','backends/imgui_impl_dx11'){
    $obj='build/lean/'+[IO.Path]::GetFileName($name)+'.o'
    $objects+=$obj
    $source=(Get-Item "$inc/$name.cpp").LastWriteTime
    $changed = $source, $headers.LastWriteTime, (Get-Item $PSCommandPath).LastWriteTime |
      Sort-Object -Descending | Select-Object -First 1
    if (!(Test-Path $obj) -or (Get-Item $obj).LastWriteTime -lt $changed) {
      g++.exe @flags -c "$inc/$name.cpp" -o $obj
      if($LASTEXITCODE){throw $name}
    }
  }

  $chars=Get-ChildItem *.cpp,*.hpp | ForEach-Object {[IO.File]::ReadAllText($_.FullName)}
  $glyphs=([regex]::Replace(($chars -join ''),'[\x00-\x7F]','')).ToCharArray() | Sort-Object -Unique -CaseSensitive
  [IO.File]::WriteAllText("$PSScriptRoot\build\chars.h",('u8"'+($glyphs -join '')+'"'),[Text.UTF8Encoding]::new($false))
  if(!(Test-Path logo.ico)){ & .\icon.ps1 }
  windres.exe aim.rc -O coff -o build/lean/resource.o
  if($LASTEXITCODE){throw 'resource'}
  g++.exe @flags -Wall -Wno-misleading-indentation -c main.cpp -o build/lean/main.o
  if($LASTEXITCODE){throw 'compile'}
  $objects += @('build/lean/main.o','build/lean/resource.o')
  g++.exe @objects -Oz -static -s -municode -mwindows '-Wl,--gc-sections' -o build/lean/AimLite.exe -ld3d11 -ld3dcompiler_47 -ldxgi -ldwmapi -limm32 -lgdi32 -lwinmm -lole32 -lshell32 -ladvapi32 -luuid -lmfreadwrite -lmfplat -lmfuuid
  if($LASTEXITCODE){throw 'link'}
  Get-Item build/lean/AimLite.exe | Select-Object FullName,Length
  if((Get-Item build/lean/AimLite.exe).Length -gt 1000000){throw 'Over the 1 MB budget'}
  if(!$Stage){Copy-Item -LiteralPath build/lean/AimLite.exe -Destination release/AimLite.exe -Force}



} finally {
  $env:TEMP=$oldTemp
  $env:TMP=$oldTmp
  Pop-Location
}

