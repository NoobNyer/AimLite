# AimLite

Windows 轻量练枪工具 · 1.3.3 · 单文件运行 · **源码公开，仅限非商业使用**

选好游戏和灵敏度，双击训练项目就能开始。练完可以逐帧查看鼠标轨迹、命中和失误，找出哪一次移动偏过了头。

![AimLite 训练首页和六目标项目](docs/images/home.png)

## 从第一枪到复盘

1. **校准手感**　选择 CS2、VALORANT、Apex Legends 等 7 款游戏的预设或自定义参数，填入灵敏度与 DPI。用「转身校准」对照实际转身距离，按需要调整视野和开镜倍率。
2. **挑选项目**　18 个项目分为精准点击、跟枪追踪和综合训练。可调整目标大小、速度和时长，切换 5 种界面主题和 8 种目标风格。
3. **悬浮练习**　按 `F8` 呼出或隐藏悬浮窗，`Ctrl + 滚轮` 缩放，`Alt + 左键` 拖动。窗口大小只改变画面尺寸，鼠标原始计数到视角转角的换算保持不变。
4. **同步复盘**　在「设置 → 训练录制」选「视频 + 轨迹」，训练中按 `F6` 开始或结束录制。支持 720p、1080p，各有 30 和 60 FPS 两档。在「记录 → 训练复盘」里分别开关轨迹和落点标记。

![复盘中的蓝色鼠标轨迹、绿色命中圈与红色失误叉](docs/images/sync.png)

`Esc` 可暂停并进入设置，`F9` 重开，`F10` 切换项目，`F11` 切换全屏。更多操作、倍镜校准、录制目录和 CSV 字段见[使用说明](docs/guide.md)。

## 运行环境

- Windows 10 / 11 x64、DirectX 11、微软雅黑或黑体。MP4 录制和播放需要 Windows 媒体组件。
- 已有可执行文件时，把 `AimLite.exe` 放进可写目录后双击运行。下载的是源码时，按下方步骤构建。
- 默认在程序旁保存 `config.ini`、`records.dat` 和 `Recordings/`。目录不可写时会尝试使用 `%LOCALAPPDATA%\AimLite`。录像只包含训练画面，无声音。复盘时请将同名 MP4 和 CSV 放在一起。

## 从源码构建

在 Windows 上准备 PowerShell 和 64 位 MinGW-w64。已验证的工具链为 MSYS2 MINGW64 的 GCC 16.2.0 和 GNU windres。仓库已包含所需的 Dear ImGui 源码。

使用 MSYS2 时，在 MINGW64 终端安装工具链。

```sh
pacman -S --needed mingw-w64-x86_64-gcc mingw-w64-x86_64-binutils
```

在仓库根目录打开 PowerShell。如果工具链尚未加入 PATH，先将下方示例目录换成自己的安装位置。

```powershell
$env:Path = "C:\msys64\mingw64\bin;$env:Path"
Get-Command g++.exe, windres.exe
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\build.ps1
.\release\AimLite.exe
```

构建脚本从源码生成中文字形表，编译程序和资源，检查 EXE 是否超过 1,000,000 字节。产物位于 `release/AimLite.exe`。传入 `-Stage` 可仅生成 `build/lean/AimLite.exe`。更换编译器后请在干净的工作目录重建。

### 自测

先退出正在运行的 AimLite，确保全局快捷键可用。在仓库根目录用 PowerShell 执行以下命令。测试会在 `build/lean/` 下生成报告、测试截图和短录像。

```powershell
$dir = (Resolve-Path .\build\lean).Path
$p = Start-Process -FilePath "$dir\AimLite.exe" -WorkingDirectory $dir -ArgumentList '--test','--display-test','--record-test' -PassThru -Wait
Get-Content "$dir\report.txt" -Tail 10
if ($p.ExitCode -ne 0) { throw "AimLite self-test failed ($($p.ExitCode))" }
```

### 已知限制

- 在部分 VALORANT 无边框窗口环境中，单按 `F8` 可能无响应，可试 `Ctrl + Alt + F8`。悬浮窗需要切换焦点。自测报告中的 `register F8` 错误 1409 表示快捷键已被占用。
- 灵敏度预设按转角和视野换算，武器、游戏版本和鼠标驱动都可能影响实测结果。建议用相同的 DPI 和转身距离校准。
- 视频帧率受渲染和编码性能影响。缺少媒体组件时仍可单独记录 CSV。

## 代码导航

| 文件 | 职责 |
| --- | --- |
| `main.cpp`、`platform.hpp` | 入口、窗口、原始输入、热键和渲染循环 |
| `engine.hpp`、`scene.hpp` | 训练逻辑、灵敏度换算和场景绘制 |
| `interface.hpp`、`hud.hpp`、`motion.hpp` | 主界面、训练信息和动效 |
| `recorder.hpp`、`video.hpp`、`playback.hpp`、`review.hpp` | 录像、轨迹、解码和同步复盘 |
| `storage.hpp`、`tests.hpp` | 本地存储和内置自测 |

## 使用许可

AimLite 原创部分采用[自定义非商业使用许可](LICENSE)。允许为非商业目的学习、使用、修改和免费分发。分发时保留声明和协议，修改版请标明改动。**禁止销售、付费捆绑、广告变现、收费训练服务及其他商业用途。**

[Dear ImGui 1.91.9b](vendor/imgui/LICENSE.txt) 适用其原有 MIT 许可。所附 stb 代码保留了各自文件中的许可声明。项目的非商业限制不改变第三方组件的许可。
