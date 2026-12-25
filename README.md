# FolderManage

[![Download FolderManage.exe](https://img.shields.io/badge/Download-FolderManage.exe-2ea44f?style=flat-square&logo=windows&logoColor=white)](https://github.com/royyyyy5/FolderManage/releases/download/v1.0.0/FolderManage.exe)

A tiny Windows tool for people who always have too many File Explorer windows open.

I made it for one very specific annoyance: when I'm sorting out documents or migrating a project, I usually end up with a dozen File Explorer windows open. Windows 10 and Windows 11 tuck them all under a single Explorer icon on the taskbar, so finding the one folder I actually need turns into a game of hide-and-seek. FolderManage puts every open Explorer window into one list — name and full path included — so I can find, jump to, copy the path of, or close the right folder right away.

It's written in C++ with the Win32 API: no third-party libraries, no runtime to install, just one portable exe. It's deliberately small and quiet — quick to start, easy on memory, and it lives in the system tray until I need it.

## Features

- Lists all open File Explorer windows with their names and paths, refreshes every 1.2 seconds.
- Search box filters the list by name or path.
- Each row has Copy path / Open / Close actions.
- "Minimize all" button minimizes every listed Explorer window.
- Handles virtual locations too — This PC, Network, Recycle Bin and friends — not just drive paths.
- Quick folder area shows up to 4 folders from Explorer's recent folder list as cards (falls back to Downloads / Documents / Pictures / Desktop when the list is empty).
- Global hotkey (default `Ctrl+Alt+Shift+F`) brings the window to the front. The hotkey can be changed in settings.
- Lives in the system tray. Left click opens the window, right click gives Open / Exit.
- UI language follows the Windows display language: Simplified Chinese shows Chinese, everything else shows English.

## Requirements

- 64-bit Windows 10 or Windows 11.

## Usage

1. [Download `FolderManage.exe`](https://github.com/royyyyy5/FolderManage/releases/download/v1.0.0/FolderManage.exe) and run it.
2. Press `Ctrl+Alt+Shift+F` to bring the window to the front at any time.
3. Use the search box, row actions or the quick folder cards as needed.
4. On close, pick minimize to tray or exit.

Settings are stored in `FolderManage.ini` next to the exe. The file is created the first time you change the hotkey, switch the UI language or let the program remember your close choice.

```ini
[Hotkey]
Mod=7        ; MOD_ALT | MOD_CONTROL | MOD_SHIFT
Key=70       ; F

[UI]
Language=zh  ; zh or en; empty = follow Windows display language

[Close]
Remember=1   ; 1 = remember close choice
Choice=1     ; 1 = minimize to tray, 2 = exit
```

## Screenshot

<img src="https://github.com/user-attachments/assets/cf214631-ed60-4aa1-af33-2293a756672c" alt="FolderManage main window" width="640">

## Build

You need MinGW-w64 with g++ (C++17) and windres. Run in the project folder:

```bat
windres -O coff -i FolderManage.rc -o FolderManage.res
g++ -O2 -s -std=c++17 -municode -mwindows -static ^
    FolderManage.cpp FolderManage.res -o FolderManage.exe ^
    -luser32 -lgdi32 -lshell32 -lshlwapi -lole32 -luuid -lcomctl32 -loleaut32
```

If MinGW isn't on PATH, add its `bin` folder to PATH or pass the include and lib paths with `-I` / `-L`.

`FolderManage.rc` and `FolderManage.ico` embed the folder icon and version info into the exe. You can skip the `windres` step, the program still works, but the exe will have the default application icon.

The source also has an MSVC code path (via the `_MSC_VER` branches), though it has only been built and tested with MinGW-w64.

## About false positives

This is a small personal tool I wrote for myself first. It has no network code, collects no data and doesn't touch system settings. Everything it does is in `FolderManage.cpp`: listing Explorer windows, minimizing / focusing / closing them, reading Explorer's recent folder list, registering a global hotkey and showing a tray icon.

The exe isn't code-signed, so Windows SmartScreen or antivirus software like 360 may raise an eyebrow at it — especially because it watches Explorer windows and uses a global hotkey. If that happens, build it yourself from source or add it to your trusted list.

## License

[MIT](LICENSE) © 2026 Roy Wang

---

# FolderManage（中文）

[![下载 FolderManage.exe](https://img.shields.io/badge/Download-FolderManage.exe-2ea44f?style=flat-square&logo=windows&logoColor=white)](https://github.com/royyyyy5/FolderManage/releases/download/v1.0.0/FolderManage.exe)

一个给“文件夹永远开一堆”的人用的小工具。

做它的原因很具体：整理文档、迁移项目的时候，我经常同时开十几个文件资源管理器窗口。Windows 10 / 11 会把它们全收在任务栏同一个资源管理器图标下面，想找某个文件夹得一个个翻，找半天。FolderManage 把所有已打开的资源管理器窗口集中列在一个列表里，直接显示名称和路径，配上搜索和常用文件夹，定位、切换、复制路径、关掉不需要的窗口都能一步完成。

整个项目用 C++ 和 Win32 API 写，没有第三方库，不需要安装运行环境，一个 exe 双击就能用。它也很克制：启动快、占内存小，平时安静地待在系统托盘里，需要时喊一声就出来。

## 功能

- 列出当前打开的所有文件资源管理器窗口，显示名称和路径，每 1.2 秒刷新一次。
- 搜索框按名称或路径过滤列表。
- 每行有复制路径、打开、关闭三个操作。
- "全部最小化"按钮可以把列表里的资源管理器窗口一次最小化。
- 支持"此电脑""网络""回收站"等虚拟位置，不只是普通磁盘路径。
- 常用文件夹区域显示资源管理器"常用"列表里的前 4 个文件夹，列表为空时用下载、文档、图片、桌面代替。
- 全局热键默认 `Ctrl+Alt+Shift+F`，按下就把窗口拉到最前面，可以在设置里改。
- 常驻系统托盘，左键打开窗口，右键菜单有打开主界面和退出。
- 界面语言跟随"Windows 显示语言"：中文（简体）显示中文，其他语言显示英文。

## 运行环境

- 64 位 Windows 10 或 Windows 11。

## 使用

1. [下载 `FolderManage.exe`](https://github.com/royyyyy5/FolderManage/releases/download/v1.0.0/FolderManage.exe)，双击运行。
2. 随时按 `Ctrl+Alt+Shift+F` 把窗口叫到最前面。
3. 搜索、行操作、常用文件夹卡片按界面点点就行。
4. 关窗口时选最小化到托盘或退出。

改过热键、切换过界面语言或者记住了关闭选择后，exe 同目录会生成 `FolderManage.ini`：

```ini
[Hotkey]
Mod=7        ; MOD_ALT | MOD_CONTROL | MOD_SHIFT
Key=70       ; F

[UI]
Language=zh  ; zh 或 en，留空表示跟随 Windows 显示语言

[Close]
Remember=1   ; 1 = 记住关闭选择
Choice=1     ; 1 = 最小化到系统托盘，2 = 退出程序
```

## 演示图

<img src="https://github.com/user-attachments/assets/855c8d43-645c-490c-8374-292e3205e9d3" alt="FolderManage 主窗口" width="640">

## 编译

需要带 g++（C++17）和 windres 的 MinGW-w64。在项目目录里执行：

```bat
windres -O coff -i FolderManage.rc -o FolderManage.res
g++ -O2 -s -std=c++17 -municode -mwindows -static ^
    FolderManage.cpp FolderManage.res -o FolderManage.exe ^
    -luser32 -lgdi32 -lshell32 -lshlwapi -lole32 -luuid -lcomctl32 -loleaut32
```

MinGW 不在 PATH 里的话，把它的 `bin` 加进 PATH，或者用 `-I` / `-L` 指定头文件和库目录。

`FolderManage.rc` 和 `FolderManage.ico` 用来把文件夹图标和版本信息打进 exe。不跑 `windres` 也能编译运行，只是 exe 会变成默认的程序图标。

源码里也留了 MSVC 分支（通过 `_MSC_VER` 条件编译），不过只在 MinGW-w64 下编译测试过。

## 关于误报

这首先是个我给自己写的小工具。它没有任何网络行为，不收集数据，也不改系统设置。程序干的事全在 `FolderManage.cpp` 里：枚举资源管理器窗口、最小化 / 激活 / 关闭窗口、读取资源管理器的"常用"文件夹列表、注册全局热键、显示托盘图标。

exe 没有做代码签名，Windows SmartScreen 或者 360 这类安全软件可能会多看一眼——尤其是它还会盯着资源管理器窗口、注册全局热键。遇到了的话可以自己从源码编译，或者把程序加到信任区。

## 许可证

[MIT](LICENSE) © 2026 Roy Wang
