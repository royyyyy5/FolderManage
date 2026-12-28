// FolderManage - 轻量级 Windows 文件夹窗口管理工具
// 纯 C++ / Win32 API，Win11 原生风格，无第三方库，无额外运行时依赖

#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <shlobj.h>
#include <shlwapi.h>
#include <shellapi.h>
#include <exdisp.h>
#include <shldisp.h>
#ifdef _MSC_VER
#include <shobjidl_core.h>
#else
#include <shobjidl.h>
#endif
#include <objbase.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <string>
#include <vector>

// MSVC 与 MinGW-w64 双兼容的 COM GUID 定义
#ifdef _MSC_VER
#  define CLSID_OF(T) __uuidof(T)
#  define IID_OF(T)   __uuidof(T)
#else
static const GUID kCLSID_ShellWindows    = {0x9BA05972,0xF6A8,0x11CF,{0xA4,0x42,0x00,0xA0,0xC9,0x0A,0x8F,0x39}};
static const GUID kIID_IShellWindows     = {0x85CB6900,0x4D95,0x11CF,{0x96,0x0C,0x00,0x80,0xC7,0xF4,0xEE,0x85}};
static const GUID kCLSID_FileOpenDialog  = {0xDC1C5A9C,0xE88A,0x4DDE,{0xA5,0xA1,0x60,0xF8,0x2A,0x20,0xAE,0xF7}};
static const GUID kIID_IFileOpenDialog   = {0xD57C7288,0xD4AD,0x4768,{0xBE,0x02,0x9D,0x96,0x95,0x32,0xD9,0x60}};
static const GUID kIID_IWebBrowser2      = {0xD30C1661,0xCDAF,0x11D0,{0x8A,0x3E,0x00,0xC0,0x4F,0xC9,0xE2,0x6E}};
static const GUID kCLSID_ApplicationDocumentLists = {0x86BEC222,0x30F2,0x47E0,{0x9F,0x25,0x60,0xD1,0x1C,0xD7,0x5C,0x28}};
static const GUID kIID_IApplicationDocumentLists = {0x3C594F9F,0x9F30,0x47A1,{0x97,0x9A,0xC9,0xE8,0x3D,0x3D,0x0A,0x06}};
static const GUID kIID_IShellFolderViewDual = {0xE7A1AF80,0x4D96,0x11CF,{0x96,0x0C,0x00,0x80,0xC7,0xF4,0xEE,0x85}};
static const GUID kIID_Folder2 = {0xF0D2D8EF,0x3890,0x11D2,{0xBF,0x8B,0x00,0xC0,0x4F,0xB9,0x36,0x61}};
#  define CLSID_OF(T) kCLSID_##T
#  define IID_OF(T)   kIID_##T
#endif

#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "shlwapi.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "uuid.lib")
#pragma comment(lib, "comctl32.lib")

// ============================================================
// Win11 浅色配色与尺寸（对齐任务管理器）
// ============================================================
static const wchar_t* kClassName   = L"FolderManageClass";
static const wchar_t* kWindowTitle = L"FolderManage";
static const wchar_t* kIniName     = L"FolderManage.ini";
static const wchar_t* kMutexName   = L"Local\\FolderManage_SingleInstance";

static const int kNavW     = 52;
static const int kCardLeftGap = 3;
static const int kCardGap  = 8;
static const int kToolbarH = 56;
static const int kHeaderH  = 40;
static const int kRowH     = 38;
static const int kQuickH   = 172;
static const int kStatusH  = 32;
static const int kDefW     = 1120;
static const int kDefH     = 760;
static const int kMinW     = 860;
static const int kMinH     = 560;

static const COLORREF C_CHROME    = RGB(243, 243, 243); // 窗口底色 / 导航栏 / 标题栏融合色
static const COLORREF C_CARD      = RGB(255, 255, 255); // 内容卡片
static const COLORREF C_BORDER    = RGB(229, 229, 229); // 卡片与控件细边框
static const COLORREF C_LINE      = RGB(239, 239, 239); // 表头/行分隔线
static const COLORREF C_TEXT      = RGB(0, 0, 0);       // 主文字
static const COLORREF C_SUBTEXT   = RGB(96, 96, 96);    // 次要文字
static const COLORREF C_DISABLED  = RGB(160, 160, 160);
static const COLORREF C_BLUE      = RGB(0, 120, 215);   // Win11 强调蓝
static const COLORREF C_BLUE_BG   = RGB(235, 244, 255);
static const COLORREF C_HOVER     = RGB(249, 249, 249);
static const COLORREF C_SELECT    = RGB(243, 243, 243);
static const COLORREF C_BTN_BD    = RGB(209, 209, 209);
static const COLORREF C_RED       = RGB(196, 43, 28);
static const COLORREF C_SUBTLE    = RGB(250, 250, 250);
// 链接文字色（参考 Apple 系统配色：链接蓝 #007AFF、红 #FF3B30）
static const COLORREF C_LINK             = RGB(0, 122, 255);
static const COLORREF C_LINK_HOVER       = RGB(0, 99, 204);
static const COLORREF C_LINK_PRESSED     = RGB(0, 64, 132);
static const COLORREF C_LINK_RED         = RGB(255, 59, 48);
static const COLORREF C_LINK_RED_HOVER   = RGB(215, 0, 21);
static const COLORREF C_LINK_RED_PRESSED = RGB(170, 25, 18);

#define WM_APP_SHOW      (WM_APP + 1)
#define WM_APP_TRAY      (WM_APP + 2)
#define WM_APP_WINEVENT  (WM_APP + 3)
#define IDM_CHANGE_HOTKEY 2003
#define IDM_TRAY_SHOW    2001
#define IDM_TRAY_EXIT    2002
#define IDM_LANG_ZH      2004
#define IDM_LANG_EN      2005
static const wchar_t* kCloseDlgClass = L"FolderManageCloseDlg";

// ============================================================
// 数据结构
// ============================================================
struct WindowItem {
    HWND hwnd;
    std::wstring path;      // 真实定位（文件系统路径或 ::{GUID}）
    std::wstring pathText;  // 界面显示与复制用路径（虚拟位置转为中文名）
    std::wstring name;
};
using WindowList = std::vector<WindowItem>;

struct QuickItem {
    std::wstring path;
    std::wstring name;
};
using QuickList = std::vector<QuickItem>;

enum class Action {
    None, NavWindows, NavQuick, NavSettings,
    OpenFolder, MinAll,
    RowCopy, RowOpen, RowClose,
    QuickOpen, QuickCard
};
struct HitBox {
    RECT rc;
    Action action;
    int index;
};
struct Layout {
    int w, h;
    RECT card, toolbar, header, list, quick, status;
    RECT search, openBtn, minBtn;
    int navW;
    int colNameX, colNameW, colPathX, colPathW;
    int colCopyX, colCopyW, colOpenX, colOpenW, colCloseX, colCloseW;
    int cardX[2], cardW, cardH;
    RECT quickGrid;
};

static HWND g_hwndMain = nullptr;
static HWND g_hwndSearch = nullptr;
static int  g_dpi = 96;
static HFONT g_fontTitle = nullptr;
static HFONT g_fontName = nullptr;
static HFONT g_fontPath = nullptr;
static HFONT g_fontBtn = nullptr;
static HFONT g_fontSmall = nullptr;
static HFONT g_fontLink = nullptr;
static HICON g_folderIcon = nullptr;
static NOTIFYICONDATAW g_nid = {};
static bool g_trayAdded = false;
static HWND g_hwndClose = nullptr;
static int  g_closeHover = 0;
static int  g_closeChoice = 0; // 0 取消 / 1 最小化到托盘 / 2 退出程序
static bool g_closeChk = false;       // 对话框内“记住选择”勾选状态
static bool g_closeRemember = false;  // 已记住关闭行为
static int  g_closeSavedChoice = 0;

static WindowList g_windows;
static WindowList g_filtered;
static QuickList  g_quick;
static std::wstring g_search;
static int  g_scroll = 0;
static int  g_tab = 0; // 0 = 窗口列表 + 常用, 1 = 仅常用文件夹
static int  g_selectedRow = -1;
static int  g_quickScroll = 0;
static bool g_qsDrag = false;
static int  g_qsGrab = 0;
static int  g_qMaxScroll = 0;
static int  g_qTrackTop = 0, g_qTrackH = 0, g_qThumbH = 0, g_qThumbTop = 0, g_qSbX = 0;
static int  g_hotkeyMod = MOD_CONTROL | MOD_ALT | MOD_SHIFT;
static int  g_hotkeyKey = 'F';
static bool g_hotkeyOk = false;
static std::vector<HitBox> g_hits;
static Action g_hoverAction = Action::None;
static int g_hoverIndex = -1;
static int g_hoverRow = -1;
static int g_pressedIndex = -1;
static Action g_pressedAction = Action::None;
static std::wstring g_notice;
static DWORD g_noticeTick = 0;
static bool g_imeComposing = false;
static std::vector<HWND> g_pendingWindows;
static int g_pendingTries = 0;
static HWINEVENTHOOK g_hookCreate = nullptr;
static HWINEVENTHOOK g_hookDestroy = nullptr;
static HWINEVENTHOOK g_hookName = nullptr;
static HWINEVENTHOOK g_hookForeground = nullptr;
static HWINEVENTHOOK g_hookDesktop = nullptr;
static HWND g_foregroundHwnd = nullptr;
static bool g_mainDestroying = false;

// ============================================================
// 界面语言：跟随“Windows 显示语言”，简体中文用中文，其余用英文
// ============================================================
static bool g_zh = true;

static bool IsSimplifiedChineseUI() {
    LANGID id = GetUserDefaultUILanguage();
    return PRIMARYLANGID(id) == LANG_CHINESE && SUBLANGID(id) == SUBLANG_CHINESE_SIMPLIFIED;
}

enum class Str {
    FoldersTitle, QuickTitle, MinimizeAll, OpenFolder,
    ColName, ColPath, CopyPath, Open, Close,
    ChangeHotkey, MinNoticePrefix, MinNoticeSuffix, NoMin, PathCopied, CloseSent,
    PressHotkey, HotkeyHint, HotkeyNeedMod, HotkeyChanged, HotkeyOccupied, HotkeyTitle,
    SearchHint, CloseDlgTitle, CloseAsk, CloseDesc, RememberChoice, MinToTray, ExitApp,
    TrayShow, TrayExit,
    ThisPc, Network, RecycleBin, ControlPanel, Libraries, QuickAccess,
    Language,
    Count
};

static const wchar_t* const kStrZh[(int)Str::Count] = {
    L"文件夹窗口", L"常用文件夹", L"全部最小化", L"打开文件夹",
    L"名称", L"路径", L"复制路径", L"打开", L"关闭",
    L"修改热键…", L"已最小化 ", L" 个文件夹窗口", L"没有可最小化的文件夹窗口", L"路径已复制到剪贴板", L"已发送关闭请求",
    L"请按下新的组合键", L"需包含 Ctrl / Alt / Shift，Esc 取消", L"需要至少一个修饰键（Ctrl / Alt / Shift）",
    L"呼出热键已改为 ", L"该组合键已被其他程序占用，请换一个", L"修改热键",
    L"搜索名称或路径…", L"关闭 FolderManage", L"要关闭 FolderManage 吗？",
    L"可最小化到系统托盘继续运行，或完全退出程序。", L"记住我的选择，以后不再提示",
    L"最小化到系统托盘", L"退出程序", L"打开主界面", L"退出",
    L"此电脑", L"网络", L"回收站", L"控制面板", L"库", L"快速访问",
    L"语言"
};

static const wchar_t* const kStrEn[(int)Str::Count] = {
    L"Folder Windows", L"Quick Folders", L"Minimize All", L"Open Folder",
    L"Name", L"Path", L"Copy Path", L"Open", L"Close",
    L"Change Hotkey…", L"Minimized ", L" folder windows", L"No folder windows to minimize",
    L"Path copied to clipboard", L"Close request sent",
    L"Press a new key combination", L"Use Ctrl / Alt / Shift, Esc to cancel",
    L"At least one modifier (Ctrl / Alt / Shift) is required",
    L"Hotkey changed to ", L"This shortcut is already in use, try another", L"Change Hotkey",
    L"Search name or path…", L"Close FolderManage", L"Close FolderManage?",
    L"Minimize to the system tray or exit the program.", L"Remember my choice, don't ask again",
    L"Minimize to Tray", L"Exit", L"Show Window", L"Exit",
    L"This PC", L"Network", L"Recycle Bin", L"Control Panel", L"Libraries", L"Quick Access",
    L"Language"
};

static const wchar_t* T(Str s) {
    int i = (int)s;
    if (i < 0 || i >= (int)Str::Count) return L"";
    return g_zh ? kStrZh[i] : kStrEn[i];
}

// ============================================================
// 基础工具
// ============================================================
#ifndef EM_SETCUEBANNER
#define EM_SETCUEBANNER 0x1501
#endif

static int S(int v) { return MulDiv(v, g_dpi, 96); }

static int GetWindowDpi(HWND hwnd) {
    auto p = reinterpret_cast<UINT (WINAPI*)(HWND)>(
        GetProcAddress(GetModuleHandleW(L"user32.dll"), "GetDpiForWindow"));
    return p ? (int)p(hwnd) : 96;
}

static HBRUSH g_brushCache[32] = {};
static COLORREF g_brushColors[32] = {};
static int g_brushCount = 0;

static HBRUSH GetBrush(COLORREF c) {
    for (int i = 0; i < g_brushCount; ++i) if (g_brushColors[i] == c) return g_brushCache[i];
    if (g_brushCount < 32) {
        HBRUSH b = CreateSolidBrush(c);
        g_brushColors[g_brushCount] = c;
        g_brushCache[g_brushCount] = b;
        ++g_brushCount;
        return b;
    }
    return (HBRUSH)GetStockObject(WHITE_BRUSH);
}

static void FreeGdiCache() {
    if (g_fontTitle) { DeleteObject(g_fontTitle); g_fontTitle = nullptr; }
    if (g_fontName)  { DeleteObject(g_fontName);  g_fontName = nullptr; }
    if (g_fontPath)  { DeleteObject(g_fontPath);  g_fontPath = nullptr; }
    if (g_fontBtn)   { DeleteObject(g_fontBtn);   g_fontBtn = nullptr; }
    if (g_fontSmall) { DeleteObject(g_fontSmall); g_fontSmall = nullptr; }
    if (g_fontLink)  { DeleteObject(g_fontLink);  g_fontLink = nullptr; }
    for (int i = 0; i < g_brushCount; ++i) {
        if (g_brushCache[i]) DeleteObject(g_brushCache[i]);
        g_brushCache[i] = nullptr;
    }
    g_brushCount = 0;
}
static void FillRectColor(HDC dc, const RECT& r, COLORREF c) {
    FillRect(dc, &r, GetBrush(c));
}

static void EnableDpiAwareness() {
    HMODULE u = GetModuleHandleW(L"user32.dll");
    auto p = reinterpret_cast<BOOL (WINAPI*)(DPI_AWARENESS_CONTEXT)>(
        GetProcAddress(u, "SetProcessDpiAwarenessContext"));
    if (p && p(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2)) return;
    HMODULE sh = LoadLibraryW(L"shcore.dll");
    if (sh) {
        auto q = reinterpret_cast<HRESULT (WINAPI*)(int)>(GetProcAddress(sh, "SetProcessDpiAwareness"));
        bool ok = q && SUCCEEDED(q(2)); // PROCESS_PER_MONITOR_DPI_AWARE
        FreeLibrary(sh);
        if (ok) return;
    }
    auto r = reinterpret_cast<BOOL (WINAPI*)()>(GetProcAddress(u, "SetProcessDPIAware"));
    if (r) r();
}

static void InitFonts() {
    auto make = [](int px, int weight) -> HFONT {
        return CreateFontW(-S(px), 0, 0, 0, weight, 0, 0, 0,
                           DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
                           CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE,
                           L"Segoe UI");
    };
    if (g_fontTitle) { DeleteObject(g_fontTitle); DeleteObject(g_fontName); DeleteObject(g_fontPath);
                       DeleteObject(g_fontBtn); DeleteObject(g_fontSmall); DeleteObject(g_fontLink); }
    g_fontTitle = make(15, FW_SEMIBOLD);
    g_fontName  = make(13, FW_NORMAL);
    g_fontPath  = make(12, FW_NORMAL);
    g_fontBtn   = make(12, FW_NORMAL);
    g_fontSmall = make(12, FW_NORMAL);
    g_fontLink  = CreateFontW(-S(12), 0, 0, 0, FW_NORMAL, 0, TRUE, 0,
                              DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
                              CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
}

static std::wstring IniPath() {
    std::wstring p;
    p.resize(32768);
    DWORD n = GetModuleFileNameW(nullptr, &p[0], static_cast<DWORD>(p.size()));
    if (n == 0) p.clear();
    else p.resize(n);
    size_t pos = p.find_last_of(L'\\');
    return (pos == std::wstring::npos ? p : p.substr(0, pos + 1)) + kIniName;
}

static std::wstring VirtualFolderLabel(const std::wstring& path) {
    // 虚拟位置（此电脑/网络/回收站等）的 {GUID} 路径不是可读路径，统一转成中文名
    if (path.size() < 3 || path[0] != L':' || path[1] != L':') return L"";
    static const struct { const wchar_t* guid; Str label; } map[] = {
        { L"::{20D04FE0-3AEA-1069-A2D8-08002B30309D}", Str::ThisPc },
        { L"::{F02C1A0D-BE21-4350-88B0-7367FC96EF3C}", Str::Network },
        { L"::{645FF040-5081-101B-9F08-00AA002F954E}", Str::RecycleBin },
        { L"::{21EC2020-3AEA-1069-A2DD-08002B30309D}", Str::ControlPanel },
        { L"::{031E4825-7B94-4DC3-B131-E946B44C8DD5}", Str::Libraries },
        { L"::{679F85CB-0220-4080-B29B-5540CC05AAB6}", Str::QuickAccess },
    };
    for (const auto& m : map)
        if (_wcsicmp(path.c_str(), m.guid) == 0) return T(m.label);
    PIDLIST_ABSOLUTE pidl = nullptr;
    if (SUCCEEDED(SHParseDisplayName(path.c_str(), nullptr, &pidl, 0, nullptr)) && pidl) {
        std::wstring label;
        PWSTR p = nullptr;
        if (SUCCEEDED(SHGetNameFromIDList(pidl, SIGDN_NORMALDISPLAY, &p)) && p) {
            label.assign(p);
            CoTaskMemFree(p);
        }
        CoTaskMemFree(pidl);
        return label;
    }
    return L"";
}

static std::wstring FolderDisplayName(const std::wstring& path) {
    std::wstring v = VirtualFolderLabel(path);
    if (!v.empty()) return v;
    if (path.size() == 3 && path[1] == L':' && path[2] == L'\\') return path;
    std::wstring p = path;
    while (p.size() > 1 && p.back() == L'\\') p.pop_back();
    size_t pos = p.find_last_of(L'\\');
    return pos == std::wstring::npos ? p : p.substr(pos + 1);
}

static std::wstring PathDisplayText(const std::wstring& path) {
    std::wstring v = VirtualFolderLabel(path);
    return v.empty() ? path : v;
}

static std::wstring KnownFolder(REFKNOWNFOLDERID id) {
    PWSTR p = nullptr;
    if (SUCCEEDED(SHGetKnownFolderPath(id, 0, nullptr, &p)) && p) {
        std::wstring s(p);
        CoTaskMemFree(p);
        return s;
    }
    return L"";
}

static const int kQuickCount = 4; // 常用文件夹只取前 4 个

static bool LoadQuick() {
    QuickList items;
    IApplicationDocumentLists* lists = nullptr;
    if (SUCCEEDED(CoCreateInstance(CLSID_OF(ApplicationDocumentLists), nullptr, CLSCTX_INPROC_SERVER,
                                   IID_OF(IApplicationDocumentLists), reinterpret_cast<void**>(&lists))) && lists) {
        lists->SetAppID(L"Microsoft.Windows.Explorer");
        IObjectArray* arr = nullptr;
        if (SUCCEEDED(lists->GetList(static_cast<APPDOCLISTTYPE>(0), 0, IID_IObjectArray,
                                     reinterpret_cast<void**>(&arr))) && arr) {
            UINT count = 0;
            arr->GetCount(&count);
            for (UINT i = 0; i < count; ++i) {
                IShellItem* item = nullptr;
                if (SUCCEEDED(arr->GetAt(i, IID_IShellItem, reinterpret_cast<void**>(&item))) && item) {
                    PWSTR p = nullptr;
                    if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &p)) && p) {
                        std::wstring path(p);
                        CoTaskMemFree(p);
                        DWORD attr = path.empty() ? INVALID_FILE_ATTRIBUTES : GetFileAttributesW(path.c_str());
                        if (attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY)) {
                            bool dup = false;
                            for (const auto& q : items)
                                if (_wcsicmp(q.path.c_str(), path.c_str()) == 0) { dup = true; break; }
                            if (!dup) items.push_back({ path, FolderDisplayName(path) });
                        }
                    }
                    item->Release();
                    if ((int)items.size() >= kQuickCount) break;
                }
            }
            arr->Release();
        }
        lists->Release();
    }
    if (items.empty()) {
        const GUID ids[] = { FOLDERID_Downloads, FOLDERID_Documents, FOLDERID_Pictures, FOLDERID_Desktop };
        for (const auto& id : ids) {
            std::wstring p = KnownFolder(id);
            if (!p.empty()) items.push_back({ p, FolderDisplayName(p) });
        }
    }
    bool changed = items.size() != g_quick.size();
    if (!changed) {
        for (size_t i = 0; i < items.size(); ++i)
            if (items[i].path != g_quick[i].path) { changed = true; break; }
    }
    if (changed) g_quick.swap(items);
    return changed;
}

static void LoadHotkey() {
    std::wstring ini = IniPath();
    int rawMod = GetPrivateProfileIntW(L"Hotkey", L"Mod", MOD_CONTROL | MOD_ALT | MOD_SHIFT, ini.c_str());
    g_hotkeyMod = (rawMod > 0 && (rawMod & ~0x0F) == 0) ? rawMod : (MOD_CONTROL | MOD_ALT | MOD_SHIFT);
    g_hotkeyKey = GetPrivateProfileIntW(L"Hotkey", L"Key", 'F', ini.c_str());
    if (g_hotkeyKey <= 0 || g_hotkeyKey > 255) g_hotkeyKey = 'F';
}

static std::wstring FormatHotkey(int mod, int key) {
    std::wstring s;
    if (mod & MOD_CONTROL) s += L"Ctrl + ";
    if (mod & MOD_ALT) s += L"Alt + ";
    if (mod & MOD_SHIFT) s += L"Shift + ";
    if (mod & MOD_WIN) s += L"Win + ";
    if (key == 0) {
        if (s.size() >= 3) s.erase(s.size() - 3);
        return s;
    }
    if ((key >= 'A' && key <= 'Z') || (key >= '0' && key <= '9')) s += (wchar_t)key;
    else if (key >= VK_F1 && key <= VK_F12) {
        wchar_t buf[8];
        wsprintfW(buf, L"F%d", key - VK_F1 + 1);
        s += buf;
    } else s += L"?";
    return s;
}

static std::wstring HotkeyText() { return FormatHotkey(g_hotkeyMod, g_hotkeyKey); }

static void CopyTextToClipboard(const std::wstring& text) {
    if (!OpenClipboard(nullptr)) return;
    EmptyClipboard();
    HGLOBAL h = GlobalAlloc(GMEM_MOVEABLE, (text.size() + 1) * sizeof(wchar_t));
    if (h) {
        wchar_t* p = static_cast<wchar_t*>(GlobalLock(h));
        if (p) {
            std::memcpy(p, text.c_str(), (text.size() + 1) * sizeof(wchar_t));
            GlobalUnlock(h);
            if (!SetClipboardData(CF_UNICODETEXT, h)) GlobalFree(h);
        } else GlobalFree(h);
    }
    CloseClipboard();
}

static std::wstring VirtualShellTarget(const std::wstring& path) {
    if (path.size() < 3 || path[0] != L':' || path[1] != L':') return L"";
    static const struct { const wchar_t* guid; const wchar_t* uri; } map[] = {
        { L"::{20D04FE0-3AEA-1069-A2D8-08002B30309D}", L"shell:MyComputerFolder" },
        { L"::{F02C1A0D-BE21-4350-88B0-7367FC96EF3C}", L"shell:NetworkPlacesFolder" },
        { L"::{645FF040-5081-101B-9F08-00AA002F954E}", L"shell:RecycleBinFolder" },
        { L"::{21EC2020-3AEA-1069-A2DD-08002B30309D}", L"shell:ControlPanelFolder" },
        { L"::{031E4825-7B94-4DC3-B131-E946B44C8DD5}", L"shell:Libraries" },
        { L"::{679F85CB-0220-4080-B29B-5540CC05AAB6}", L"shell:QuickAccess" },
    };
    for (const auto& m : map)
        if (_wcsicmp(path.c_str(), m.guid) == 0) return m.uri;
    return L"";
}

static void OpenFolderPath(const std::wstring& path) {
    bool isVirtual = path.size() >= 2 && path[0] == L':' && path[1] == L':';
    std::wstring args;
    SHELLEXECUTEINFOW sei = {};
    sei.cbSize = sizeof(sei);
    sei.fMask = SEE_MASK_FLAG_NO_UI;
    sei.hwnd = g_hwndMain;
    sei.nShow = SW_SHOWNORMAL;
    if (isVirtual) {
        // 虚拟位置只允许映射表中的已知项，避免把原始命名空间路径拼进 explorer 命令行
        args = VirtualShellTarget(path);
        if (args.empty()) return;
        args = L"\"" + args + L"\"";
        sei.lpFile = L"explorer.exe";
        sei.lpParameters = args.c_str();
    } else {
        sei.lpVerb = L"open";
        sei.lpFile = path.c_str();
    }
    ShellExecuteExW(&sei);
}

static bool PickFolder(HWND owner, std::wstring& out) {
    IFileOpenDialog* dlg = nullptr;
    if (FAILED(CoCreateInstance(CLSID_OF(FileOpenDialog), nullptr, CLSCTX_ALL,
                                IID_OF(IFileOpenDialog), reinterpret_cast<void**>(&dlg)))) return false;
    // 不加 FOS_FORCEFILESYSTEM，允许选择此电脑、网络这类虚拟位置
    dlg->SetOptions(FOS_PICKFOLDERS | FOS_PATHMUSTEXIST);
    bool ok = false;
    if (SUCCEEDED(dlg->Show(owner))) {
        IShellItem* item = nullptr;
        if (SUCCEEDED(dlg->GetResult(&item)) && item) {
            PWSTR p = nullptr;
            if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &p)) && p) {
                out = p;
                CoTaskMemFree(p);
                ok = true;
            } else if (SUCCEEDED(item->GetDisplayName(SIGDN_DESKTOPABSOLUTEPARSING, &p)) && p) {
                out = p;
                CoTaskMemFree(p);
                ok = true;
            }
            item->Release();
        }
    }
    dlg->Release();
    return ok;
}

static void SetNotice(const std::wstring& s) {
    g_notice = s;
    g_noticeTick = GetTickCount();
    InvalidateRect(g_hwndMain, nullptr, FALSE);
}

// ============================================================
// Explorer 窗口枚举
// ============================================================
static std::wstring MapShellUri(const std::wstring& url) {
    if (_wcsicmp(url.c_str(), L"shell:MyComputerFolder") == 0)   return L"::{20D04FE0-3AEA-1069-A2D8-08002B30309D}";
    if (_wcsicmp(url.c_str(), L"shell:NetworkPlacesFolder") == 0) return L"::{F02C1A0D-BE21-4350-88B0-7367FC96EF3C}";
    if (_wcsicmp(url.c_str(), L"shell:RecycleBinFolder") == 0)   return L"::{645FF040-5081-101B-9F08-00AA002F954E}";
    static const struct { const wchar_t* uri; GUID id; } map[] = {
        { L"shell:Downloads", FOLDERID_Downloads },
        { L"shell:Documents", FOLDERID_Documents },
        { L"shell:Desktop",   FOLDERID_Desktop },
        { L"shell:Pictures",  FOLDERID_Pictures },
        { L"shell:Music",     FOLDERID_Music },
        { L"shell:Videos",    FOLDERID_Videos },
    };
    for (const auto& m : map) {
        if (_wcsicmp(url.c_str(), m.uri) == 0) return KnownFolder(m.id);
    }
    return L"";
}

static std::wstring GetBrowserPath(IWebBrowser2* wb, std::wstring* outName) {
    // 1) 优先通过 Folder.Self 取路径和显示名（支持“此电脑”等虚拟文件夹，LocationURL 为空）
    IDispatch* doc = nullptr;
    if (SUCCEEDED(wb->get_Document(&doc)) && doc) {
        IShellFolderViewDual* view = nullptr;
        if (SUCCEEDED(doc->QueryInterface(IID_OF(IShellFolderViewDual), reinterpret_cast<void**>(&view))) && view) {
            Folder* fld = nullptr;
            if (SUCCEEDED(view->get_Folder(&fld)) && fld) {
                Folder2* f2 = nullptr;
                if (SUCCEEDED(fld->QueryInterface(IID_OF(Folder2), reinterpret_cast<void**>(&f2))) && f2) {
                    FolderItem* self = nullptr;
                    if (SUCCEEDED(f2->get_Self(&self)) && self) {
                        std::wstring path, name;
                        BSTR p = nullptr, n = nullptr;
                        if (SUCCEEDED(self->get_Path(&p)) && p) { path.assign(p, SysStringLen(p)); SysFreeString(p); }
                        if (outName && SUCCEEDED(self->get_Name(&n)) && n) { name.assign(n, SysStringLen(n)); SysFreeString(n); }
                        self->Release();
                        if (!path.empty()) {
                            if (outName) *outName = name;
                            f2->Release(); fld->Release(); view->Release(); doc->Release();
                            return path;
                        }
                    }
                    f2->Release();
                }
                fld->Release();
            }
            view->Release();
        }
        doc->Release();
    }

    // 2) 回退：LocationURL
    BSTR url = nullptr;
    if (FAILED(wb->get_LocationURL(&url)) || !url) return L"";
    std::wstring u(url, SysStringLen(url));
    SysFreeString(url);
    if (u.empty()) return L"";

    if (_wcsnicmp(u.c_str(), L"file:", 5) == 0) {
        wchar_t buf[MAX_PATH * 2] = {};
        DWORD len = ARRAYSIZE(buf);
        if (SUCCEEDED(PathCreateFromUrlW(u.c_str(), buf, &len, 0)) && buf[0]) {
            std::wstring p(buf);
            if (p.size() > 3 && p.back() == L'\\') p.pop_back();
            return p;
        }
        return L"";
    }
    if (_wcsnicmp(u.c_str(), L"shell:", 6) == 0) return MapShellUri(u);
    return L"";
}

static void ApplyFilter();

static bool IsExplorerWindowClass(HWND hwnd) {
    if (!hwnd || !IsWindow(hwnd)) return false;
    wchar_t cls[64] = {};
    if (!GetClassNameW(hwnd, cls, 64)) return false;
    return wcscmp(cls, L"CabinetWClass") == 0 || wcscmp(cls, L"ExploreWClass") == 0;
}

static bool ItemFromBrowser(HWND hwnd, IWebBrowser2* wb, WindowItem& out) {
    std::wstring name;
    std::wstring path = GetBrowserPath(wb, &name);
    if (path.empty()) return false;
    // 虚拟文件夹名称也跟随界面语言，不直接使用资源管理器按系统语言返回的名称
    std::wstring virt = VirtualFolderLabel(path);
    std::wstring shownPath = virt.empty() ? path : virt;
    std::wstring shownName = virt.empty()
        ? (name.empty() ? FolderDisplayName(path) : name) : virt;
    out = { hwnd, path, shownPath, shownName };
    return true;
}

static WindowList EnumerateShellWindows() {
    WindowList items;
    IShellWindows* sw = nullptr;
    if (SUCCEEDED(CoCreateInstance(CLSID_OF(ShellWindows), nullptr, CLSCTX_ALL,
                                   IID_OF(IShellWindows), reinterpret_cast<void**>(&sw))) && sw) {
        IUnknown* unk = nullptr;
        if (SUCCEEDED(sw->_NewEnum(&unk)) && unk) {
            IEnumVARIANT* ev = nullptr;
            if (SUCCEEDED(unk->QueryInterface(IID_IEnumVARIANT, reinterpret_cast<void**>(&ev))) && ev) {
                VARIANT v;
                VariantInit(&v);
                while (ev->Next(1, &v, nullptr) == S_OK) {
                    if (V_VT(&v) == VT_DISPATCH && V_DISPATCH(&v)) {
                        IWebBrowser2* wb = nullptr;
                        if (SUCCEEDED(V_DISPATCH(&v)->QueryInterface(IID_OF(IWebBrowser2),
                                                                     reinterpret_cast<void**>(&wb))) && wb) {
                            SHANDLE_PTR h = 0;
                            if (SUCCEEDED(wb->get_HWND(&h)) && h) {
                                HWND hwnd = reinterpret_cast<HWND>(static_cast<INT_PTR>(h));
                                if (IsWindowVisible(hwnd) && IsExplorerWindowClass(hwnd)) {
                                    WindowItem item;
                                    if (ItemFromBrowser(hwnd, wb, item)) items.push_back(item);
                                }
                            }
                            wb->Release();
                        }
                    }
                    VariantClear(&v);
                }
                ev->Release();
            }
            unk->Release();
        }
        sw->Release();
    }
    return items;
}

static bool IsWindowInList(HWND hwnd) {
    for (const auto& w : g_windows) if (w.hwnd == hwnd) return true;
    return false;
}

static bool AddOrUpdateWindowItem(const WindowItem& item) {
    for (auto& w : g_windows) {
        if (w.hwnd == item.hwnd) {
            if (w.path == item.path && w.pathText == item.pathText && w.name == item.name) return false;
            w = item;
            return true;
        }
    }
    g_windows.push_back(item);
    return true;
}

static void ApplyWindowsChange() {
    ApplyFilter();
    if (g_hwndMain) InvalidateRect(g_hwndMain, nullptr, FALSE);
}

static void ProcessPendingWindows() {
    if (!g_hwndMain) return;
    if (g_pendingWindows.empty()) {
        KillTimer(g_hwndMain, 3);
        g_pendingTries = 0;
        return;
    }
    WindowList shell = EnumerateShellWindows();
    bool changed = false;
    for (size_t i = 0; i < g_pendingWindows.size();) {
        HWND h = g_pendingWindows[i];
        if (!IsWindow(h) || !IsExplorerWindowClass(h)) {
            g_pendingWindows.erase(g_pendingWindows.begin() + i);
            continue;
        }
        bool found = false;
        if (IsWindowVisible(h)) {
            for (const auto& item : shell) {
                if (item.hwnd == h) {
                    if (AddOrUpdateWindowItem(item)) changed = true;
                    found = true;
                    break;
                }
            }
        }
        if (found) g_pendingWindows.erase(g_pendingWindows.begin() + i);
        else ++i;
    }
    if (g_pendingWindows.empty() || ++g_pendingTries >= 20) {
        g_pendingWindows.clear();
        g_pendingTries = 0;
        KillTimer(g_hwndMain, 3);
    }
    if (changed) ApplyWindowsChange();
}

static void RequestAddWindow(HWND hwnd) {
    if (!hwnd || !g_hwndMain || IsWindowInList(hwnd)) return;
    for (HWND h : g_pendingWindows) if (h == hwnd) return;
    if (g_pendingWindows.empty()) g_pendingTries = 0;
    g_pendingWindows.push_back(hwnd);
    SetTimer(g_hwndMain, 3, 120, nullptr);
}

static void RemoveWindowByHwnd(HWND hwnd) {
    for (size_t i = 0; i < g_pendingWindows.size();) {
        if (g_pendingWindows[i] == hwnd) g_pendingWindows.erase(g_pendingWindows.begin() + i);
        else ++i;
    }
    if (g_pendingWindows.empty()) {
        g_pendingTries = 0;
        if (g_hwndMain) KillTimer(g_hwndMain, 3);
    }
    auto it = std::remove_if(g_windows.begin(), g_windows.end(),
                             [hwnd](const WindowItem& w) { return w.hwnd == hwnd; });
    if (it != g_windows.end()) {
        g_windows.erase(it, g_windows.end());
        ApplyWindowsChange();
    }
}

static void UpdateWindowFromShell(HWND hwnd) {
    WindowList shell = EnumerateShellWindows();
    bool found = false;
    bool changed = false;
    for (const auto& item : shell) {
        if (item.hwnd == hwnd) {
            if (AddOrUpdateWindowItem(item)) changed = true;
            found = true;
            break;
        }
    }
    if (!found && IsExplorerWindowClass(hwnd) && IsWindowVisible(hwnd) && !IsWindowInList(hwnd))
        RequestAddWindow(hwnd);
    if (changed) ApplyWindowsChange();
}

static void OnForegroundChanged(HWND hwnd) {
    if (!IsExplorerWindowClass(hwnd) || !IsWindowVisible(hwnd)) {
        g_foregroundHwnd = nullptr;
        return;
    }
    g_foregroundHwnd = hwnd;
    UpdateWindowFromShell(hwnd);
    if (LoadQuick() && g_hwndMain) InvalidateRect(g_hwndMain, nullptr, FALSE);
}

static void ReplaceWindowList(WindowList items) {
    bool same = items.size() == g_windows.size();
    if (same) {
        for (size_t i = 0; i < items.size(); ++i) {
            if (items[i].hwnd != g_windows[i].hwnd || items[i].path != g_windows[i].path ||
                items[i].pathText != g_windows[i].pathText || items[i].name != g_windows[i].name) {
                same = false;
                break;
            }
        }
    }
    if (!same) {
        g_windows.swap(items);
        ApplyWindowsChange();
    }
}

static void RefreshAllWindows() {
    ReplaceWindowList(EnumerateShellWindows());
}

// 兜底清理：进程崩溃/被强杀时 EVENT_OBJECT_DESTROY 可能收不到，定期按 IsWindow + 窗口类校验
static void PruneDeadWindows() {
    bool changed = false;
    auto it = std::remove_if(g_windows.begin(), g_windows.end(), [](const WindowItem& w) {
        return !IsWindow(w.hwnd) || !IsExplorerWindowClass(w.hwnd);
    });
    if (it != g_windows.end()) {
        g_windows.erase(it, g_windows.end());
        changed = true;
    }
    for (size_t i = 0; i < g_pendingWindows.size();) {
        if (!IsWindow(g_pendingWindows[i]) || !IsExplorerWindowClass(g_pendingWindows[i]))
            g_pendingWindows.erase(g_pendingWindows.begin() + i);
        else ++i;
    }
    if (g_pendingWindows.empty() && g_hwndMain) {
        g_pendingTries = 0;
        KillTimer(g_hwndMain, 3);
    }
    if (changed) ApplyWindowsChange();
}

static BOOL CALLBACK EnumExplorerWindowsProc(HWND hwnd, LPARAM lp) {
    auto* list = reinterpret_cast<std::vector<HWND>*>(lp);
    if (IsWindowVisible(hwnd) && IsExplorerWindowClass(hwnd)) list->push_back(hwnd);
    return TRUE;
}

// 切换桌面/虚拟桌面后重新校准：保留仍有效的已记录窗口，补入 Shell 枚举与当前桌面上的窗口
static void SyncWindowsSnapshot() {
    PruneDeadWindows();
    WindowList shell = EnumerateShellWindows();
    bool changed = false;
    for (const auto& item : shell)
        if (AddOrUpdateWindowItem(item)) changed = true;
    std::vector<HWND> hwnds;
    EnumWindows(EnumExplorerWindowsProc, reinterpret_cast<LPARAM>(&hwnds));
    for (HWND h : hwnds)
        if (!IsWindowInList(h)) RequestAddWindow(h);
    if (changed) ApplyWindowsChange();
}

static void InitialScanWindows() {
    std::vector<HWND> hwnds;
    EnumWindows(EnumExplorerWindowsProc, reinterpret_cast<LPARAM>(&hwnds));
    WindowList shell = EnumerateShellWindows();
    WindowList items;
    for (HWND h : hwnds) {
        bool found = false;
        for (const auto& it : shell) {
            if (it.hwnd == h) {
                items.push_back(it);
                found = true;
                break;
            }
        }
        if (!found && !IsWindowInList(h)) RequestAddWindow(h);
    }
    ReplaceWindowList(items);
}

static void CALLBACK WinEventProc(HWINEVENTHOOK, DWORD event, HWND hwnd, LONG idObject, LONG idChild, DWORD, DWORD) {
    if (!g_hwndMain) return;
    if (event == EVENT_SYSTEM_DESKTOPSWITCH) {
        PostMessageW(g_hwndMain, WM_APP_WINEVENT, static_cast<WPARAM>(event), 0);
        return;
    }
    if (!hwnd) return;
    if (event == EVENT_SYSTEM_FOREGROUND) {
        PostMessageW(g_hwndMain, WM_APP_WINEVENT, static_cast<WPARAM>(event), reinterpret_cast<LPARAM>(hwnd));
        return;
    }
    if (idObject != OBJID_WINDOW || idChild != CHILDID_SELF) return;
    if ((event == EVENT_OBJECT_CREATE || event == EVENT_OBJECT_NAMECHANGE) && !IsExplorerWindowClass(hwnd))
        return;
    PostMessageW(g_hwndMain, WM_APP_WINEVENT, static_cast<WPARAM>(event), reinterpret_cast<LPARAM>(hwnd));
}

static void HandleShellEvent(UINT event, HWND hwnd) {
    if (event == EVENT_SYSTEM_DESKTOPSWITCH) {
        SyncWindowsSnapshot();
        if (LoadQuick() && g_hwndMain) InvalidateRect(g_hwndMain, nullptr, FALSE);
        return;
    }
    if (!hwnd) return;
    switch (event) {
    case EVENT_OBJECT_CREATE:
        if (IsExplorerWindowClass(hwnd)) RequestAddWindow(hwnd);
        break;
    case EVENT_OBJECT_DESTROY:
        RemoveWindowByHwnd(hwnd);
        break;
    case EVENT_OBJECT_NAMECHANGE:
        if (IsExplorerWindowClass(hwnd) && IsWindowVisible(hwnd)) {
            UpdateWindowFromShell(hwnd);
            if (LoadQuick() && g_hwndMain) InvalidateRect(g_hwndMain, nullptr, FALSE);
        }
        break;
    case EVENT_SYSTEM_FOREGROUND:
        OnForegroundChanged(hwnd);
        break;
    default:
        break;
    }
}

static void InstallShellHooks() {
    if (g_hookCreate) return;
    const DWORD flags = WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS;
    g_hookCreate = SetWinEventHook(EVENT_OBJECT_CREATE, EVENT_OBJECT_CREATE, nullptr, WinEventProc, 0, 0, flags);
    g_hookDestroy = SetWinEventHook(EVENT_OBJECT_DESTROY, EVENT_OBJECT_DESTROY, nullptr, WinEventProc, 0, 0, flags);
    g_hookName = SetWinEventHook(EVENT_OBJECT_NAMECHANGE, EVENT_OBJECT_NAMECHANGE, nullptr, WinEventProc, 0, 0, flags);
    g_hookForeground = SetWinEventHook(EVENT_SYSTEM_FOREGROUND, EVENT_SYSTEM_FOREGROUND, nullptr, WinEventProc, 0, 0, flags);
    g_hookDesktop = SetWinEventHook(EVENT_SYSTEM_DESKTOPSWITCH, EVENT_SYSTEM_DESKTOPSWITCH, nullptr, WinEventProc, 0, 0, flags);
}

static void UninstallShellHooks() {
    if (g_hookCreate) { UnhookWinEvent(g_hookCreate); g_hookCreate = nullptr; }
    if (g_hookDestroy) { UnhookWinEvent(g_hookDestroy); g_hookDestroy = nullptr; }
    if (g_hookName) { UnhookWinEvent(g_hookName); g_hookName = nullptr; }
    if (g_hookForeground) { UnhookWinEvent(g_hookForeground); g_hookForeground = nullptr; }
    if (g_hookDesktop) { UnhookWinEvent(g_hookDesktop); g_hookDesktop = nullptr; }
}

static void ApplyFilter() {
    g_filtered.clear();
    for (const auto& w : g_windows) {
        if (g_search.empty() ||
            StrStrIW(w.name.c_str(), g_search.c_str()) ||
            StrStrIW(w.pathText.c_str(), g_search.c_str()))
            g_filtered.push_back(w);
    }
    g_selectedRow = -1;
    g_hoverRow = -1;
    g_hoverAction = Action::None;
    g_hoverIndex = -1;
    g_pressedAction = Action::None;
    g_pressedIndex = -1;
    int maxScroll = std::max(0, (int)g_filtered.size() - 1);
    if (g_scroll > maxScroll) g_scroll = maxScroll;
}

// ============================================================
// 布局与绘制（Win11 任务管理器风格）
// ============================================================
static Layout ComputeLayout(int w, int h) {
    Layout L = {};
    L.w = w; L.h = h;
    L.navW = S(kNavW);
    int gap = S(kCardGap);
    L.card = { L.navW + S(kCardLeftGap), gap, w - gap, h - gap };
    L.toolbar = { L.card.left, L.card.top, L.card.right, L.card.top + S(kToolbarH) };
    L.header  = { L.card.left, L.toolbar.bottom, L.card.right, L.toolbar.bottom + S(kHeaderH) };
    L.status  = { L.card.left, L.card.bottom, L.card.right, L.card.bottom };

    int pad = S(20);
    int cardGap2 = S(12);
    L.cardH = S(54);
    // 常用文件夹固定显示 2×2 视口，超出部分纵向滚动
    int quickH = S(40) + 2 * L.cardH + S(10) + S(12);
    L.quick = { L.card.left, L.card.bottom - quickH, L.card.right, L.card.bottom };
    L.quickGrid = { L.card.left + pad, L.quick.top + S(40), L.card.right - pad, L.quick.bottom - S(12) };
    L.cardW = (L.quickGrid.right - L.quickGrid.left - cardGap2) / 2;
    L.cardX[0] = L.quickGrid.left;
    L.cardX[1] = L.cardX[0] + L.cardW + cardGap2;

    // 滚动参数
    int gridH = L.quickGrid.bottom - L.quickGrid.top;
    int totalRows = ((int)g_quick.size() + 1) / 2;
    int contentH = totalRows > 0 ? totalRows * L.cardH + (totalRows - 1) * S(10) : 0;
    g_qMaxScroll = std::max(0, contentH - gridH);
    if (g_quickScroll > g_qMaxScroll) g_quickScroll = g_qMaxScroll;
    if (g_quickScroll < 0) g_quickScroll = 0;
    g_qTrackTop = L.quickGrid.top;
    g_qTrackH = gridH;
    g_qSbX = L.card.right - S(12);
    g_qThumbH = (g_qMaxScroll > 0 && contentH > 0)
                    ? std::max(S(28), MulDiv(gridH, gridH, contentH)) : 0;
    g_qThumbTop = (g_qMaxScroll > 0)
                      ? g_qTrackTop + MulDiv(g_quickScroll, gridH - g_qThumbH, g_qMaxScroll)
                      : g_qTrackTop;

    if (g_tab == 1) { // 仅常用文件夹视图：隐藏列表表头
        L.header.bottom = L.header.top;
        L.quick.top = L.header.top;
        L.list = { L.card.left, L.header.top, L.card.right, L.header.top };
    } else {
        L.list = { L.card.left, L.header.bottom, L.card.right, L.quick.top };
    }

    int sh = S(30);
    int openBtnW = S(104);
    L.openBtn = { L.card.right - pad - openBtnW, L.toolbar.top + (S(kToolbarH) - sh) / 2,
                  L.card.right - pad, L.toolbar.top + (S(kToolbarH) + sh) / 2 };
    int minBtnW = S(104);
    L.minBtn = { L.openBtn.left - S(10) - minBtnW, L.openBtn.top,
                 L.openBtn.left - S(10), L.openBtn.bottom };
    int centerX = (L.card.left + L.card.right) / 2;
    int maxHalf = std::min(centerX - (L.card.left + S(140)), (L.minBtn.left - S(24)) - centerX);
    int searchW = std::min(S(320), std::max(S(160), maxHalf * 2));
    L.search = { centerX - searchW / 2, L.openBtn.top, centerX + searchW / 2, L.openBtn.bottom };

    L.colCloseW = S(44); L.colOpenW = S(52); L.colCopyW = S(80);
    int cgap = S(10);
    L.colCloseX = L.card.right - pad - L.colCloseW;
    L.colOpenX  = L.colCloseX - cgap - L.colOpenW;
    L.colCopyX  = L.colOpenX - cgap - L.colCopyW;

    L.colNameX = L.card.left + pad;
    L.colNameW = S(210);
    L.colPathX = L.colNameX + L.colNameW + S(12);
    L.colPathW = std::max(S(80), L.colCopyX - S(12) - L.colPathX);
    return L;
}

static void UpdateQuickScrollFromMouse(int y) {
    if (g_qMaxScroll <= 0) return;
    int travel = g_qTrackH - g_qThumbH;
    if (travel <= 0) return;
    int top = y - g_qsGrab;
    if (top < g_qTrackTop) top = g_qTrackTop;
    if (top > g_qTrackTop + travel) top = g_qTrackTop + travel;
    g_quickScroll = MulDiv(top - g_qTrackTop, g_qMaxScroll, travel);
    InvalidateRect(g_hwndMain, nullptr, FALSE);
}

static void RoundRectFill(HDC dc, const RECT& r, int rad, COLORREF fill, COLORREF border, int bw = 1) {
    HPEN pen = CreatePen(border == CLR_NONE ? PS_NULL : PS_SOLID, S(bw), border);
    HBRUSH br = CreateSolidBrush(fill);
    HPEN op = (HPEN)SelectObject(dc, pen);
    HBRUSH ob = (HBRUSH)SelectObject(dc, br);
    ::RoundRect(dc, r.left, r.top, r.right, r.bottom, S(rad) * 2, S(rad) * 2);
    SelectObject(dc, op);
    SelectObject(dc, ob);
    DeleteObject(pen);
    DeleteObject(br);
}

static void DrawLabel(HDC dc, const wchar_t* text, const RECT& r, HFONT font, COLORREF color,
                      UINT flags = DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX) {
    HFONT of = (HFONT)SelectObject(dc, font);
    SetTextColor(dc, color);
    SetBkMode(dc, TRANSPARENT);
    ::DrawTextW(dc, text, -1, const_cast<LPRECT>(&r), flags);
    SelectObject(dc, of);
}

static void DrawSearchIcon(HDC dc, int x, int y) {
    int s = S(13);
    HPEN pen = CreatePen(PS_SOLID, S(1), C_SUBTEXT);
    HPEN op = (HPEN)SelectObject(dc, pen);
    HBRUSH old = (HBRUSH)SelectObject(dc, GetStockObject(NULL_BRUSH));
    Ellipse(dc, x, y, x + s - S(4), y + s - S(4));
    MoveToEx(dc, x + s - S(5), y + s - S(5), nullptr);
    LineTo(dc, x + s, y + s);
    SelectObject(dc, old);
    SelectObject(dc, op);
    DeleteObject(pen);
}

static void DrawFolderIcon(HDC dc, int x, int y, int size) {
    if (g_folderIcon) {
        DrawIconEx(dc, x, y, g_folderIcon, S(size), S(size), 0, nullptr, DI_NORMAL);
        return;
    }
    // 兜底：蓝色线条文件夹
    int s = S(size);
    RECT back = { x + S(1), y + S(5), x + s - S(1), y + s - S(1) };
    RoundRectFill(dc, back, 2, C_BLUE_BG, C_BLUE, 1);
    RECT tab = { x + S(2), y + S(2), x + S(2) + s * 45 / 100, y + S(10) };
    RoundRectFill(dc, tab, 1, C_BLUE, C_BLUE, 1);
}

static void DrawNavIcon(HDC dc, int kind, int cx, int cy, COLORREF col) {
    HPEN pen = CreatePen(PS_SOLID, S(1), col);
    HPEN op = (HPEN)SelectObject(dc, pen);
    HBRUSH old = (HBRUSH)SelectObject(dc, GetStockObject(NULL_BRUSH));
    int r = S(8);
    if (kind == 0) { // 窗口列表
        RECT a = { cx - r, cy - r + S(2), cx + r - S(3), cy + r - S(2) };
        RECT b = { cx - r + S(4), cy - r - S(2), cx + r, cy + r - S(5) };
        Rectangle(dc, b.left, b.top, b.right, b.bottom);
        Rectangle(dc, a.left, a.top, a.right, a.bottom);
    } else if (kind == 1) { // 常用文件夹
        RECT f = { cx - r, cy - r + S(3), cx + r, cy + r - S(2) };
        Rectangle(dc, f.left, f.top, f.right, f.bottom);
        MoveToEx(dc, f.left, cy - r + S(3), nullptr);
        LineTo(dc, cx - S(2), cy - r + S(3));
    } else { // 设置齿轮（简化）
        Ellipse(dc, cx - r + S(2), cy - r + S(2), cx + r - S(2), cy + r - S(2));
        for (int i = 0; i < 8; ++i) {
            double ang = i * 3.14159265 / 4;
            int x1 = cx + (int)(S(6) * cos(ang)), y1 = cy + (int)(S(6) * sin(ang));
            int x2 = cx + (int)(S(9) * cos(ang)), y2 = cy + (int)(S(9) * sin(ang));
            MoveToEx(dc, x1, y1, nullptr); LineTo(dc, x2, y2);
        }
    }
    SelectObject(dc, old);
    SelectObject(dc, op);
    DeleteObject(pen);
}

static void AddHit(const RECT& r, Action a, int idx = -1) {
    g_hits.push_back({ r, a, idx });
}

static bool HitTest(int x, int y, Action& a, int& idx) {
    POINT pt = { x, y };
    for (auto it = g_hits.rbegin(); it != g_hits.rend(); ++it) {
        if (PtInRect(&it->rc, pt)) { a = it->action; idx = it->index; return true; }
    }
    a = Action::None; idx = -1;
    return false;
}

static int RowAtPoint(int x, int y) {
    if (g_tab != 0) return -1;
    RECT rc; GetClientRect(g_hwndMain, &rc);
    Layout L = ComputeLayout(rc.right, rc.bottom);
    int rowH = S(kRowH);
    if (y < L.list.top || y >= L.list.bottom) return -1;
    if (x < L.list.left || x >= L.list.right) return -1;
    int idx = g_scroll + (y - L.list.top) / rowH;
    if (idx < 0 || idx >= (int)g_filtered.size()) return -1;
    if (L.list.top + (idx - g_scroll + 1) * rowH > L.list.bottom) return -1;
    return idx;
}

static void DrawWin11Button(HDC dc, const RECT& r, const wchar_t* text, int style, bool hover, Action a, int idx = -1) {
    // style: 0=标准 Win11 按钮(白底灰框), 1=浅蓝底蓝字, 2=纯文字, 3=蓝色主按钮, 5=白底灰框红字
    COLORREF fill = C_CARD, border = C_BTN_BD, tc = C_TEXT;
    if (style == 0) { fill = hover ? RGB(249, 249, 249) : C_CARD; border = hover ? RGB(180, 180, 180) : C_BTN_BD; }
    else if (style == 1) { fill = hover ? RGB(249, 249, 249) : C_CARD; border = C_BTN_BD; }
    else if (style == 2) { fill = hover ? RGB(249, 239, 237) : C_CARD; border = CLR_NONE; tc = hover ? C_RED : C_SUBTEXT; }
    else if (style == 3) { fill = hover ? RGB(0, 104, 196) : C_BLUE; border = CLR_NONE; tc = RGB(255, 255, 255); }
    else if (style == 5) { fill = hover ? RGB(253, 242, 240) : C_CARD; border = hover ? RGB(209, 153, 148) : C_BTN_BD; tc = C_RED; }
    RoundRectFill(dc, r, 4, fill, border, 1);
    // Win11 按钮底部 1px 加深边缘，增强按钮立体感
    if (style == 0 || style == 5) {
        RECT bl = { r.left + S(3), r.bottom - S(2), r.right - S(3), r.bottom - S(1) };
        FillRectColor(dc, bl, hover ? RGB(170, 170, 170) : RGB(208, 208, 208));
    }
    DrawLabel(dc, text, r, g_fontBtn, tc, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    if (a != Action::None) AddHit(r, a, idx);
}

static void DrawTextLink(HDC dc, const RECT& r, const wchar_t* text, bool underline,
                         bool hover, bool pressed, bool red, Action a, int idx = -1) {
    COLORREF col = red ? (pressed ? C_LINK_RED_PRESSED : hover ? C_LINK_RED_HOVER : C_LINK_RED)
                       : (pressed ? C_LINK_PRESSED : hover ? C_LINK_HOVER : C_LINK);
    RECT rr = r;
    if (pressed) { rr.top += S(1); rr.bottom += S(1); } // 按压时轻微下沉
    DrawLabel(dc, text, rr, underline ? g_fontLink : g_fontBtn, col,
              DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    if (a != Action::None) AddHit(r, a, idx);
}

static void DrawContent(HDC dc, const Layout& L) {
    g_hits.clear();
    RECT all = { 0, 0, L.w, L.h };
    FillRectColor(dc, all, C_CHROME);

    // 左侧导航栏（窗口列表 / 设置）
    int navItemH = S(48);
    for (int i = 0; i < 2; ++i) {
        RECT item = { 0, i * navItemH, L.navW - S(1), (i + 1) * navItemH };
        bool active = (i == 0);
        bool hover = (i == 0 && g_hoverAction == Action::NavWindows) ||
                     (i == 1 && g_hoverAction == Action::NavSettings);
        if (active) {
            FillRectColor(dc, item, C_BLUE_BG);
            RECT bar = { 0, item.top, S(3), item.bottom };
            FillRectColor(dc, bar, C_BLUE);
        } else if (hover) FillRectColor(dc, item, RGB(235, 235, 235));
        DrawNavIcon(dc, i == 0 ? 0 : 2, (item.left + item.right) / 2, (item.top + item.bottom) / 2,
                    active ? C_BLUE : C_SUBTEXT);
        AddHit(item, i == 0 ? Action::NavWindows : Action::NavSettings);
    }

    // 白色圆角内容卡片
    RoundRectFill(dc, L.card, 8, C_CARD, C_BORDER, 1);

    // 工具栏
    RECT titleR = { L.card.left + S(20), L.toolbar.top, L.card.left + S(240), L.toolbar.bottom };
    DrawLabel(dc, g_tab == 1 ? T(Str::QuickTitle) : T(Str::FoldersTitle), titleR, g_fontTitle, C_TEXT);
    RoundRectFill(dc, L.search, 4, C_CARD, C_BTN_BD, 1);
    DrawSearchIcon(dc, L.search.left + S(10), L.search.top + (L.search.bottom - L.search.top - S(13)) / 2);
    DrawWin11Button(dc, L.minBtn, T(Str::MinimizeAll), 0, g_hoverAction == Action::MinAll, Action::MinAll);
    DrawWin11Button(dc, L.openBtn, T(Str::OpenFolder), 0, g_hoverAction == Action::OpenFolder, Action::OpenFolder);

    // 表头
    if (g_tab == 0) {
    RECT hLine = { L.card.left + S(1), L.header.bottom - 1, L.card.right - S(1), L.header.bottom };
    FillRectColor(dc, hLine, C_BORDER);
    RECT t1 = { L.colNameX, L.header.top, L.colNameX + L.colNameW, L.header.bottom };
    RECT t2 = { L.colPathX, L.header.top, L.colPathX + L.colPathW, L.header.bottom };
    RECT t3 = { L.colCopyX, L.header.top, L.colCopyX + L.colCopyW, L.header.bottom };
    RECT t4 = { L.colOpenX, L.header.top, L.colOpenX + L.colOpenW, L.header.bottom };
    RECT t5 = { L.colCloseX, L.header.top, L.colCloseX + L.colCloseW, L.header.bottom };
    DrawLabel(dc, T(Str::ColName), t1, g_fontSmall, C_SUBTEXT);
    DrawLabel(dc, T(Str::ColPath), t2, g_fontSmall, C_SUBTEXT);
    DrawLabel(dc, T(Str::CopyPath), t3, g_fontSmall, C_SUBTEXT, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    DrawLabel(dc, T(Str::Open), t4, g_fontSmall, C_SUBTEXT, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    DrawLabel(dc, T(Str::Close), t5, g_fontSmall, C_SUBTEXT, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    }

    // 列表区
    if (g_tab == 0) {
        SaveDC(dc);
        IntersectClipRect(dc, L.list.left + S(1), L.list.top, L.list.right - S(1), L.list.bottom);
        int rowH = S(kRowH);
        int visible = L.list.bottom > L.list.top ? (L.list.bottom - L.list.top) / rowH : 0;
        for (int i = g_scroll; i < (int)g_filtered.size() && i < g_scroll + visible; ++i) {
            int y = L.list.top + (i - g_scroll) * rowH;
            RECT row = { L.list.left, y, L.list.right, y + rowH };
            if (i == g_selectedRow) FillRectColor(dc, row, C_SELECT);
            else if (i == g_hoverRow) FillRectColor(dc, row, C_HOVER);

            DrawFolderIcon(dc, L.colNameX, y + (rowH - S(16)) / 2, 16);
            RECT rName = { L.colNameX + S(24), y, L.colNameX + L.colNameW, y + rowH };
            RECT rPath = { L.colPathX, y, L.colCopyX - S(12), y + rowH };
            DrawLabel(dc, g_filtered[i].name.c_str(), rName, g_fontName, C_TEXT);
            DrawLabel(dc, g_filtered[i].pathText.c_str(), rPath, g_fontPath, C_SUBTEXT);

            RECT b1 = { L.colCopyX, y, L.colCopyX + L.colCopyW, y + rowH };
            RECT b2 = { L.colOpenX, y, L.colOpenX + L.colOpenW, y + rowH };
            RECT b3 = { L.colCloseX, y, L.colCloseX + L.colCloseW, y + rowH };
            bool h1 = g_hoverAction == Action::RowCopy && g_hoverIndex == i;
            bool h2 = g_hoverAction == Action::RowOpen && g_hoverIndex == i;
            bool h3 = g_hoverAction == Action::RowClose && g_hoverIndex == i;
            bool p1 = g_pressedAction == Action::RowCopy && g_pressedIndex == i;
            bool p2 = g_pressedAction == Action::RowOpen && g_pressedIndex == i;
            bool p3 = g_pressedAction == Action::RowClose && g_pressedIndex == i;
            DrawTextLink(dc, b1, T(Str::CopyPath), false, h1, p1, false, Action::RowCopy, i);
            DrawTextLink(dc, b2, T(Str::Open), false, h2, p2, false, Action::RowOpen, i);
            DrawTextLink(dc, b3, T(Str::Close), false, h3, p3, true, Action::RowClose, i);
            RECT sep = { L.card.left + S(20), y + rowH - 1, L.card.right - S(20), y + rowH };
            FillRectColor(dc, sep, C_LINE);
        }
        RestoreDC(dc, -1);

        // 细滚动条
        int maxScroll = (int)g_filtered.size() - visible;
        if (maxScroll > 0) {
            int trackH = L.list.bottom - L.list.top - S(8);
            int barX = L.card.right - S(5);
            int thumbH = std::max(S(28), trackH * std::max(1, visible) / std::max(1, (int)g_filtered.size()));
            int thumbY = L.list.top + S(4) + (trackH - thumbH) * g_scroll / maxScroll;
            RECT thumb = { barX, thumbY, barX + S(3), thumbY + thumbH };
            RoundRectFill(dc, thumb, 2, RGB(205, 205, 205), CLR_NONE);
        }
    }

    // 常用文件夹标题区
    if (g_tab == 0) {
        RECT qLine = { L.card.left + S(1), L.quick.top, L.card.right - S(1), L.quick.top + 1 };
        FillRectColor(dc, qLine, C_BORDER);
        RECT qTitle = { L.card.left + S(20), L.quick.top, L.card.left + S(140), L.quick.top + S(40) };
        DrawLabel(dc, T(Str::QuickTitle), qTitle, g_fontTitle, C_TEXT);
    }

    // 常用文件夹卡片（固定 2×2 视口，可上下滚动）
    SaveDC(dc);
    IntersectClipRect(dc, L.quickGrid.left, L.quickGrid.top, L.quickGrid.right, L.quickGrid.bottom);
    for (size_t i = 0; i < g_quick.size(); ++i) {
        int col = (int)(i % 2), row = (int)(i / 2);
        int cy = L.quickGrid.top + row * (L.cardH + S(10)) - g_quickScroll;
        RECT card = { L.cardX[col], cy, L.cardX[col] + L.cardW, cy + L.cardH };
        if (card.bottom <= L.quickGrid.top || card.top >= L.quickGrid.bottom) continue;
        bool hover = ((g_hoverAction == Action::QuickOpen || g_hoverAction == Action::QuickCard) && g_hoverIndex == (int)i);
        RoundRectFill(dc, card, 4, hover ? C_HOVER : C_SUBTLE, hover ? C_BLUE : C_BORDER, 1);
        DrawFolderIcon(dc, card.left + S(12), card.top + (card.bottom - card.top - S(18)) / 2, 18);
        int tx = card.left + S(40);
        int rx = card.right - S(60);
        RECT rName = { tx, card.top + S(6), rx, card.top + S(28) };
        RECT rPath = { tx, card.top + S(28), rx, card.top + S(48) };
        DrawLabel(dc, g_quick[i].name.c_str(), rName, g_fontBtn, C_TEXT);
        DrawLabel(dc, g_quick[i].path.c_str(), rPath, g_fontSmall, C_SUBTEXT);
        RECT vis = { card.left, std::max(card.top, L.quickGrid.top),
                     card.right, std::min(card.bottom, L.quickGrid.bottom) };
        if (vis.top < vis.bottom) AddHit(vis, Action::QuickCard, (int)i);
        RECT act = { card.right - S(56), card.top, card.right - S(8), card.bottom };
        bool qh = g_hoverAction == Action::QuickOpen && g_hoverIndex == (int)i;
        bool qp = g_pressedAction == Action::QuickOpen && g_pressedIndex == (int)i;
        COLORREF qcol = qp ? C_LINK_PRESSED : qh ? C_LINK_HOVER : C_LINK;
        RECT actRR = act;
        if (qp) { actRR.top += S(1); actRR.bottom += S(1); }
        DrawLabel(dc, T(Str::Open), actRR, g_fontBtn, qcol,
                  DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        RECT visAct = { act.left, std::max(act.top, L.quickGrid.top),
                        act.right, std::min(act.bottom, L.quickGrid.bottom) };
        if (visAct.top < visAct.bottom) AddHit(visAct, Action::QuickOpen, (int)i);
    }
    RestoreDC(dc, -1);

    // 常用文件夹滚动条
    if (g_qMaxScroll > 0) {
        RECT track = { g_qSbX, g_qTrackTop, g_qSbX + S(4), g_qTrackTop + g_qTrackH };
        RoundRectFill(dc, track, 2, RGB(243, 243, 243), CLR_NONE);
        RECT thumb = { g_qSbX, g_qThumbTop, g_qSbX + S(4), g_qThumbTop + g_qThumbH };
        RoundRectFill(dc, thumb, 2, g_qsDrag ? RGB(120, 120, 120) : RGB(190, 190, 190), CLR_NONE);
    }
}

static HDC g_memDC = nullptr;
static HBITMAP g_memBmp = nullptr;
static HBITMAP g_oldBmp = nullptr;
static int g_memW = 0, g_memH = 0;

static void FreeMemDc() {
    if (g_memDC) {
        if (g_memBmp) { SelectObject(g_memDC, g_oldBmp); DeleteObject(g_memBmp); }
        DeleteDC(g_memDC);
        g_memDC = nullptr; g_memBmp = nullptr; g_oldBmp = nullptr; g_memW = g_memH = 0;
    }
}

static void Paint(HWND hwnd, HDC dc) {
    RECT rc;
    GetClientRect(hwnd, &rc);
    int w = rc.right, h = rc.bottom;
    if (w != g_memW || h != g_memH || !g_memBmp) {
        if (!g_memDC) g_memDC = CreateCompatibleDC(dc);
        if (g_memBmp) { SelectObject(g_memDC, g_oldBmp); DeleteObject(g_memBmp); }
        g_memBmp = CreateCompatibleBitmap(dc, w, h);
        g_oldBmp = (HBITMAP)SelectObject(g_memDC, g_memBmp);
        g_memW = w; g_memH = h;
    }
    Layout L = ComputeLayout(w, h);
    DrawContent(g_memDC, L);
    BitBlt(dc, 0, 0, w, h, g_memDC, 0, 0, SRCCOPY);

    if (g_hwndSearch) {
        int textH = S(16);
        HDC sdc = GetDC(g_hwndSearch);
        HFONT oldf = (HFONT)SelectObject(sdc, g_fontBtn);
        TEXTMETRICW tm = {};
        if (GetTextMetricsW(sdc, &tm) && tm.tmHeight > 0) textH = tm.tmHeight;
        SelectObject(sdc, oldf);
        ReleaseDC(g_hwndSearch, sdc);
        int editH = textH + S(4);
        int editY = L.search.top + ((L.search.bottom - L.search.top) - editH) / 2 + S(2);
        RECT want = { L.search.left + S(30), editY,
                      L.search.right - S(6), editY + editH };
        static RECT last = {};
        if (want.left != last.left || want.top != last.top || want.right != last.right || want.bottom != last.bottom) {
            MoveWindow(g_hwndSearch, want.left, want.top, want.right - want.left, want.bottom - want.top, TRUE);
            last = want;
        }
    }
}

// ============================================================
// 交互动作
// ============================================================
static void DoAction(Action a, int idx) {
    switch (a) {
    case Action::NavWindows:
        g_tab = 0; g_scroll = 0;
        InvalidateRect(g_hwndMain, nullptr, FALSE);
        break;
    case Action::NavSettings: {
        HMENU menu = CreatePopupMenu();
        AppendMenuW(menu, MF_STRING, IDM_CHANGE_HOTKEY, T(Str::ChangeHotkey));
        AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
        HMENU lang = CreatePopupMenu();
        AppendMenuW(lang, MF_STRING | (g_zh ? MF_CHECKED : 0), IDM_LANG_ZH, L"简体中文");
        AppendMenuW(lang, MF_STRING | (g_zh ? 0 : MF_CHECKED), IDM_LANG_EN, L"English");
        AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(lang), T(Str::Language));
        POINT pt; GetCursorPos(&pt);
        SetForegroundWindow(g_hwndMain);
        TrackPopupMenuEx(menu, TPM_LEFTALIGN | TPM_TOPALIGN | TPM_RIGHTBUTTON,
                         pt.x, pt.y, g_hwndMain, nullptr);
        PostMessageW(g_hwndMain, WM_NULL, 0, 0);
        DestroyMenu(menu);
        break;
    }
    case Action::OpenFolder: {
        std::wstring path;
        if (PickFolder(g_hwndMain, path)) OpenFolderPath(path);
        break;
    }
    case Action::MinAll: {
        int n = 0;
        for (const auto& w : g_windows) {
            if (IsWindow(w.hwnd) && !IsIconic(w.hwnd)) {
                ShowWindow(w.hwnd, SW_MINIMIZE);
                ++n;
            }
        }
        if (n > 0) SetNotice(T(Str::MinNoticePrefix) + std::to_wstring(n) + T(Str::MinNoticeSuffix));
        else SetNotice(T(Str::NoMin));
        break;
    }
    case Action::RowCopy:
        if (idx >= 0 && idx < (int)g_filtered.size()) {
            CopyTextToClipboard(g_filtered[idx].pathText);
            g_selectedRow = idx;
            SetNotice(T(Str::PathCopied));
        }
        break;
    case Action::RowOpen:
    case Action::RowClose:
        if (idx >= 0 && idx < (int)g_filtered.size()) {
            HWND target = g_filtered[idx].hwnd;
            std::wstring path = g_filtered[idx].path;
            g_selectedRow = idx;
            if (a == Action::RowClose) {
                PostMessageW(target, WM_CLOSE, 0, 0);
                SetNotice(T(Str::CloseSent));
            } else if (IsWindow(target)) {
                ShowWindow(target, SW_RESTORE);
                SetForegroundWindow(target);
            } else OpenFolderPath(path);
        }
        break;
    case Action::QuickOpen:
        if (idx >= 0 && idx < (int)g_quick.size()) OpenFolderPath(g_quick[idx].path);
        break;
    default:
        break;
    }
}

// ============================================================
// 修改热键对话框
// ============================================================
static const wchar_t* kHotkeyClass = L"FolderManageHotkeyClass";
static HWND g_hwndHotkey = nullptr;
static int g_hkMod = 0;
static int g_hkKey = 0;
static std::wstring g_hkMsg;

static int CurrentMods() {
    int m = 0;
    if (GetKeyState(VK_CONTROL) & 0x8000) m |= MOD_CONTROL;
    if (GetKeyState(VK_MENU) & 0x8000) m |= MOD_ALT;
    if (GetKeyState(VK_SHIFT) & 0x8000) m |= MOD_SHIFT;
    if ((GetKeyState(VK_LWIN) & 0x8000) || (GetKeyState(VK_RWIN) & 0x8000)) m |= MOD_WIN;
    return m;
}

static bool IsValidMainKey(int vk) {
    return (vk >= 'A' && vk <= 'Z') || (vk >= '0' && vk <= '9') || (vk >= VK_F1 && vk <= VK_F12);
}

static LRESULT CALLBACK HotkeyWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        RECT rc; GetClientRect(hwnd, &rc);
        FillRectColor(dc, rc, C_CARD);
        RECT r1 = { S(24), S(14), rc.right - S(24), S(38) };
        DrawLabel(dc, T(Str::PressHotkey), r1, g_fontTitle, C_TEXT);
        std::wstring preview;
        if (g_hkKey) preview = FormatHotkey(g_hkMod, g_hkKey);
        else if (g_hkMod) preview = FormatHotkey(g_hkMod, 0) + L" + …";
        else preview = HotkeyText();
        RECT r2 = { S(24), S(46), rc.right - S(24), S(80) };
        DrawLabel(dc, preview.c_str(), r2, g_fontTitle, C_BLUE);
        RECT r3 = { S(24), S(86), rc.right - S(24), rc.bottom - S(10) };
        DrawLabel(dc, g_hkMsg.empty() ? T(Str::HotkeyHint) : g_hkMsg.c_str(),
                  r3, g_fontSmall, C_SUBTEXT);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_LBUTTONDOWN:
        SetFocus(hwnd);
        return 0;
    case WM_KEYDOWN:
    case WM_SYSKEYDOWN: {
        int vk = (int)wp;
        if (vk == VK_CONTROL || vk == VK_MENU || vk == VK_SHIFT || vk == VK_LWIN || vk == VK_RWIN) {
            g_hkMod = CurrentMods(); g_hkKey = 0; g_hkMsg.clear();
            InvalidateRect(hwnd, nullptr, TRUE);
            return 0;
        }
        if (vk == VK_ESCAPE && CurrentMods() == 0) { DestroyWindow(hwnd); return 0; }
        if (!IsValidMainKey(vk)) return 0;
        int mods = CurrentMods();
        if (mods == 0) {
            g_hkMod = 0; g_hkKey = 0;
            g_hkMsg = T(Str::HotkeyNeedMod);
            InvalidateRect(hwnd, nullptr, TRUE);
            return 0;
        }
        int oldMod = g_hotkeyMod, oldKey = g_hotkeyKey;
        UnregisterHotKey(g_hwndMain, 1);
        if (RegisterHotKey(g_hwndMain, 1, mods, vk)) {
            g_hotkeyMod = mods; g_hotkeyKey = vk; g_hotkeyOk = true;
            wchar_t num[16];
            wsprintfW(num, L"%d", mods);
            WritePrivateProfileStringW(L"Hotkey", L"Mod", num, IniPath().c_str());
            wsprintfW(num, L"%d", vk);
            WritePrivateProfileStringW(L"Hotkey", L"Key", num, IniPath().c_str());
            SetNotice(T(Str::HotkeyChanged) + HotkeyText());
            DestroyWindow(hwnd);
        } else {
            g_hotkeyOk = RegisterHotKey(g_hwndMain, 1, oldMod, oldKey) != 0;
            g_hkMod = mods; g_hkKey = vk;
            g_hkMsg = T(Str::HotkeyOccupied);
            InvalidateRect(hwnd, nullptr, TRUE);
        }
        return 0;
    }
    case WM_KEYUP:
    case WM_SYSKEYUP:
        if (!g_hkKey) { g_hkMod = CurrentMods(); InvalidateRect(hwnd, nullptr, TRUE); }
        return 0;
    case WM_SYSCHAR:
        return 0;
    case WM_CLOSE:
        DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY:
        g_hwndHotkey = nullptr;
        if (!g_mainDestroying && g_hwndMain) {
            EnableWindow(g_hwndMain, TRUE);
            SetForegroundWindow(g_hwndMain);
            InvalidateRect(g_hwndMain, nullptr, FALSE);
        }
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static void OpenHotkeyDialog() {
    if (g_hwndHotkey) { SetForegroundWindow(g_hwndHotkey); return; }
    RECT rc; GetWindowRect(g_hwndMain, &rc);
    int w = S(320), h = S(140);
    int x = rc.left + ((rc.right - rc.left) - w) / 2;
    int y = rc.top + ((rc.bottom - rc.top) - h) / 2;
    g_hkMod = g_hotkeyMod; g_hkKey = g_hotkeyKey; g_hkMsg.clear();
    HWND hwnd = CreateWindowExW(WS_EX_DLGMODALFRAME, kHotkeyClass, T(Str::HotkeyTitle),
        WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE, x, y, w, h,
        g_hwndMain, nullptr, GetModuleHandleW(nullptr), nullptr);
    if (hwnd) {
        EnableWindow(g_hwndMain, FALSE);
        SetForegroundWindow(hwnd);
        SetFocus(hwnd);
    }
}

static void OpenHotkeyDialog();
static void ShowMainWindow();

static void LoadLanguagePref() {
    wchar_t buf[16] = {};
    GetPrivateProfileStringW(L"UI", L"Language", L"", buf, ARRAYSIZE(buf), IniPath().c_str());
    if (_wcsicmp(buf, L"zh") == 0) g_zh = true;
    else if (_wcsicmp(buf, L"en") == 0) g_zh = false;
    else g_zh = IsSimplifiedChineseUI();
}

static void SwitchLanguage(bool zh) {
    if (g_zh == zh) return;
    g_zh = zh;
    WritePrivateProfileStringW(L"UI", L"Language", zh ? L"zh" : L"en", IniPath().c_str());
    g_notice.clear();
    LoadQuick();
    RefreshAllWindows();
    InvalidateRect(g_hwndMain, nullptr, TRUE);
    if (g_hwndSearch) InvalidateRect(g_hwndSearch, nullptr, TRUE);
}

static void OnCommand(HWND hwnd, int id, HWND ctrl, UINT code) {
    if (ctrl == g_hwndSearch && code == EN_CHANGE) {
        std::wstring text;
        int len = GetWindowTextLengthW(g_hwndSearch);
        if (len > 0) {
            text.resize(len + 1);
            int got = GetWindowTextW(g_hwndSearch, &text[0], len + 1);
            text.resize(got > 0 ? got : 0);
        }
        g_search.swap(text);
        g_scroll = 0;
        ApplyFilter();
        InvalidateRect(hwnd, nullptr, FALSE);
        return;
    }
    if (id == IDM_CHANGE_HOTKEY) {
        OpenHotkeyDialog();
    } else if (id == IDM_TRAY_SHOW) {
        ShowMainWindow();
    } else if (id == IDM_TRAY_EXIT) {
        if (g_hwndClose) DestroyWindow(g_hwndClose);
        if (g_hwndHotkey) DestroyWindow(g_hwndHotkey);
        DestroyWindow(g_hwndMain);
    } else if (id == IDM_LANG_ZH) {
        SwitchLanguage(true);
    } else if (id == IDM_LANG_EN) {
        SwitchLanguage(false);
    }
}

static WNDPROC g_origEditProc = nullptr;
static LRESULT CALLBACK SearchEditProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_PAINT) {
        LRESULT r = CallWindowProcW(g_origEditProc, hwnd, msg, wp, lp);
        if (GetWindowTextLengthW(hwnd) == 0 && !g_imeComposing) {
            HDC dc = GetDC(hwnd);
            RECT rc; GetClientRect(hwnd, &rc);
            int xoff = (GetFocus() == hwnd) ? S(2) : 0; // 聚焦时为光标让出 2px
            RECT tr = { rc.left + xoff, rc.top + S(1), rc.right, rc.bottom };
            DrawLabel(dc, T(Str::SearchHint), tr, g_fontBtn, C_DISABLED,
                      DT_LEFT | DT_TOP | DT_SINGLELINE | DT_NOPREFIX);
            ReleaseDC(hwnd, dc);
        }
        return r;
    }
    if (msg == WM_SETFOCUS || msg == WM_KILLFOCUS) {
        LRESULT r = CallWindowProcW(g_origEditProc, hwnd, msg, wp, lp);
        InvalidateRect(hwnd, nullptr, TRUE);
        return r;
    }
    if (msg == WM_IME_STARTCOMPOSITION) {
        g_imeComposing = true;
        InvalidateRect(hwnd, nullptr, TRUE);
    } else if (msg == WM_IME_ENDCOMPOSITION) {
        g_imeComposing = false;
        InvalidateRect(hwnd, nullptr, TRUE);
    }
    return CallWindowProcW(g_origEditProc, hwnd, msg, wp, lp);
}

static void TrayAdd() {
    if (g_trayAdded) return;
    g_nid.cbSize = sizeof(g_nid);
    g_nid.hWnd = g_hwndMain;
    g_nid.uID = 1;
    g_nid.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
    g_nid.uCallbackMessage = WM_APP_TRAY;
    g_nid.hIcon = g_folderIcon;
    lstrcpynW(g_nid.szTip, L"FolderManage", ARRAYSIZE(g_nid.szTip));
    if (Shell_NotifyIconW(NIM_ADD, &g_nid)) g_trayAdded = true;
}

static void TrayRemove() {
    if (!g_trayAdded) return;
    Shell_NotifyIconW(NIM_DELETE, &g_nid);
    g_trayAdded = false;
}

static void HideToTray() {
    ShowWindow(g_hwndMain, SW_HIDE);
}

static void ShowMainWindow() {
    if (!g_hwndMain || !IsWindow(g_hwndMain)) return;
    if (IsIconic(g_hwndMain) || !IsWindowVisible(g_hwndMain))
        ShowWindow(g_hwndMain, SW_RESTORE);
    else
        ShowWindow(g_hwndMain, SW_SHOW);
    // 置顶再取消置顶，确保立即冲到最前
    SetWindowPos(g_hwndMain, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW);
    SetWindowPos(g_hwndMain, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW);
    SetForegroundWindow(g_hwndMain);
    SetActiveWindow(g_hwndMain);
    SetFocus(g_hwndMain);
    if (LoadQuick()) InvalidateRect(g_hwndMain, nullptr, FALSE);
}

static void LoadClosePref() {
    std::wstring ini = IniPath();
    int rem = GetPrivateProfileIntW(L"Close", L"Remember", 0, ini.c_str());
    int ch = GetPrivateProfileIntW(L"Close", L"Choice", 0, ini.c_str());
    g_closeRemember = (rem == 1 && (ch == 1 || ch == 2));
    g_closeSavedChoice = g_closeRemember ? ch : 0;
}

static void SaveClosePref(int choice) {
    std::wstring ini = IniPath();
    WritePrivateProfileStringW(L"Close", L"Remember", L"1", ini.c_str());
    WritePrivateProfileStringW(L"Close", L"Choice", choice == 1 ? L"1" : L"2", ini.c_str());
    g_closeRemember = true;
    g_closeSavedChoice = choice;
}

static void PerformCloseChoice(int choice) {
    if (choice == 1) HideToTray();
    else if (choice == 2) DestroyWindow(g_hwndMain);
}

static void CloseDlgLayout(HWND hwnd, RECT& trayRc, RECT& exitRc, RECT& cbRc) {
    RECT rc;
    GetClientRect(hwnd, &rc);
    int pad = S(20), gap = S(10), bh = S(34);
    int bw = (rc.right - pad * 2 - gap) / 2;
    int y = rc.bottom - pad - bh;
    trayRc = { pad, y, pad + bw, y + bh };
    exitRc = { pad + bw + gap, y, rc.right - pad, y + bh };
    cbRc = { pad, y - S(36), rc.right - pad, y - S(36) + S(22) };
}

static LRESULT CALLBACK CloseDlgProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        RECT rc;
        GetClientRect(hwnd, &rc);
        FillRectColor(dc, rc, C_CARD);
        RECT r1 = { S(20), S(16), rc.right - S(20), S(42) };
        DrawLabel(dc, T(Str::CloseAsk), r1, g_fontTitle, C_TEXT);
        RECT r2 = { S(20), S(44), rc.right - S(20), S(72) };
        DrawLabel(dc, T(Str::CloseDesc), r2, g_fontSmall, C_SUBTEXT);
        RECT tr, ex, cb;
        CloseDlgLayout(hwnd, tr, ex, cb);
        // “记住我的选择”复选框
        RECT box = { cb.left, cb.top + S(3), cb.left + S(15), cb.top + S(18) };
        RoundRectFill(dc, box, 3, g_closeChk ? C_LINK : C_CARD,
                      g_closeChk ? C_LINK : (g_closeHover == 3 ? C_BLUE : C_BTN_BD), 1);
        if (g_closeChk) {
            HPEN pen = CreatePen(PS_SOLID, S(2), RGB(255, 255, 255));
            HPEN op = (HPEN)SelectObject(dc, pen);
            MoveToEx(dc, box.left + S(4), box.top + S(7), nullptr);
            LineTo(dc, box.left + S(6), box.top + S(10));
            LineTo(dc, box.left + S(11), box.top + S(4));
            SelectObject(dc, op);
            DeleteObject(pen);
        }
        RECT cbText = { cb.left + S(22), cb.top, cb.right, cb.bottom };
        DrawLabel(dc, T(Str::RememberChoice), cbText, g_fontSmall,
                  g_closeHover == 3 ? C_TEXT : C_SUBTEXT);
        RoundRectFill(dc, tr, 4, g_closeHover == 1 ? RGB(249, 249, 249) : C_CARD, C_BTN_BD, 1);
        DrawLabel(dc, T(Str::MinToTray), tr, g_fontBtn, C_TEXT,
                  DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        RoundRectFill(dc, ex, 4, g_closeHover == 2 ? RGB(253, 242, 240) : C_CARD, C_BTN_BD, 1);
        DrawLabel(dc, T(Str::ExitApp), ex, g_fontBtn, g_closeHover == 2 ? C_RED : C_TEXT,
                  DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_MOUSEMOVE: {
        RECT tr, ex, cb;
        CloseDlgLayout(hwnd, tr, ex, cb);
        POINT pt = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
        int hov = PtInRect(&tr, pt) ? 1 : PtInRect(&ex, pt) ? 2 : PtInRect(&cb, pt) ? 3 : 0;
        if (hov != g_closeHover) {
            g_closeHover = hov;
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, hwnd, 0 };
        TrackMouseEvent(&tme);
        return 0;
    }
    case WM_MOUSELEAVE:
        if (g_closeHover) {
            g_closeHover = 0;
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;
    case WM_LBUTTONDOWN: {
        RECT tr, ex, cb;
        CloseDlgLayout(hwnd, tr, ex, cb);
        POINT pt = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
        if (PtInRect(&tr, pt)) {
            if (g_closeChk) SaveClosePref(1);
            g_closeChoice = 1;
            DestroyWindow(hwnd);
        } else if (PtInRect(&ex, pt)) {
            if (g_closeChk) SaveClosePref(2);
            g_closeChoice = 2;
            DestroyWindow(hwnd);
        } else if (PtInRect(&cb, pt)) {
            g_closeChk = !g_closeChk;
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;
    }
    case WM_KEYDOWN:
        if (wp == VK_ESCAPE) DestroyWindow(hwnd);
        return 0;
    case WM_CLOSE:
        DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY: {
        g_hwndClose = nullptr;
        int choice = g_closeChoice;
        g_closeChoice = 0;
        if (g_mainDestroying || !g_hwndMain) return 0;
        EnableWindow(g_hwndMain, TRUE);
        if (choice == 1 || choice == 2) {
            PerformCloseChoice(choice);
        } else {
            SetForegroundWindow(g_hwndMain);
            InvalidateRect(g_hwndMain, nullptr, FALSE);
        }
        return 0;
    }
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static void OpenCloseDialog() {
    if (g_hwndClose) { SetForegroundWindow(g_hwndClose); return; }
    RECT rc;
    GetWindowRect(g_hwndMain, &rc);
    int w = S(370), h = S(214);
    int x = rc.left + ((rc.right - rc.left) - w) / 2;
    int y = rc.top + ((rc.bottom - rc.top) - h) / 2;
    g_closeHover = 0;
    g_closeChoice = 0;
    g_closeChk = false;
    g_hwndClose = CreateWindowExW(WS_EX_DLGMODALFRAME, kCloseDlgClass, T(Str::CloseDlgTitle),
        WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE, x, y, w, h,
        g_hwndMain, nullptr, GetModuleHandleW(nullptr), nullptr);
    if (g_hwndClose) {
        EnableWindow(g_hwndMain, FALSE);
        SetForegroundWindow(g_hwndClose);
        SetFocus(g_hwndClose);
    }
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE:
        g_hwndMain = hwnd;
        g_dpi = GetWindowDpi(hwnd);
        {
            int scrW = GetSystemMetrics(SM_CXSCREEN), scrH = GetSystemMetrics(SM_CYSCREEN);
            int ww = std::min(MulDiv(kDefW, g_dpi, 96), scrW - 40);
            int hh = std::min(MulDiv(kDefH, g_dpi, 96), scrH - 80);
            SetWindowPos(hwnd, nullptr, (scrW - ww) / 2, (scrH - hh) / 2, ww, hh,
                         SWP_NOZORDER | SWP_NOACTIVATE);
        }
        InitFonts();
        // 使用系统文件夹图标作为窗口图标
        {
            SHFILEINFOW sfi = {};
            if (SHGetFileInfoW(L"", FILE_ATTRIBUTE_DIRECTORY, &sfi, sizeof(sfi),
                               SHGFI_ICON | SHGFI_SMALLICON | SHGFI_USEFILEATTRIBUTES)) {
                g_folderIcon = CopyIcon(sfi.hIcon);
                DestroyIcon(sfi.hIcon);
                SendMessageW(hwnd, WM_SETICON, ICON_SMALL, (LPARAM)g_folderIcon);
                SendMessageW(hwnd, WM_SETICON, ICON_BIG, (LPARAM)g_folderIcon);
            }
        }
        // Win11 圆角窗口与原生标题栏配色
        {
            auto p = reinterpret_cast<HRESULT (WINAPI*)(HWND, DWORD, const void*, UINT)>(
                GetProcAddress(GetModuleHandleW(L"dwmapi.dll"), "DwmSetWindowAttribute"));
            if (p) {
                int pref = 2; // DWMWCP_ROUND
                p(hwnd, 33, &pref, sizeof(pref));
                DWORD caption = 0x00F3F3F3; // DWMWA_CAPTION_COLOR (BGR)
                DWORD border  = 0x00E5E5E5; // DWMWA_BORDER_COLOR
                p(hwnd, 35, &caption, sizeof(caption));
                p(hwnd, 34, &border, sizeof(border));
            }
        }
        g_hwndSearch = CreateWindowExW(0, L"EDIT", nullptr,
            WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 0, 0, 10, 10, hwnd, (HMENU)1, nullptr, nullptr);
        SendMessageW(g_hwndSearch, WM_SETFONT, (WPARAM)g_fontBtn, TRUE);
        g_origEditProc = reinterpret_cast<WNDPROC>(
            SetWindowLongPtrW(g_hwndSearch, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(SearchEditProc)));
        g_hotkeyOk = RegisterHotKey(hwnd, 1, g_hotkeyMod, g_hotkeyKey) != 0;
        TrayAdd();
        InstallShellHooks();
        InitialScanWindows();
        SetTimer(hwnd, 4, 5000, nullptr);
        return 0;

    case WM_CTLCOLOREDIT:
        SetTextColor((HDC)wParam, C_TEXT);
        SetBkColor((HDC)wParam, C_CARD);
        return (LRESULT)GetBrush(C_CARD);

    case WM_SIZE:
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;

    case WM_DPICHANGED: {
        g_dpi = HIWORD(wParam);
        InitFonts();
        SendMessageW(g_hwndSearch, WM_SETFONT, (WPARAM)g_fontBtn, TRUE);
        const RECT* sug = reinterpret_cast<const RECT*>(lParam);
        SetWindowPos(hwnd, nullptr, sug->left, sug->top, sug->right - sug->left,
                     sug->bottom - sug->top, SWP_NOZORDER | SWP_NOACTIVATE);
        return 0;
    }

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        Paint(hwnd, dc);
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_ERASEBKGND:
        return 1;

    case WM_TIMER:
        if (wParam == 3) ProcessPendingWindows();
        else if (wParam == 4) PruneDeadWindows();
        return 0;

    case WM_HOTKEY:
        if (g_hwndClose) { SetForegroundWindow(g_hwndClose); return 0; }
        if (g_hwndHotkey) { SetForegroundWindow(g_hwndHotkey); return 0; }
        ShowMainWindow();
        return 0;

    case WM_APP_TRAY:
        if (lParam == WM_LBUTTONUP || lParam == WM_LBUTTONDBLCLK) {
            ShowMainWindow();
            return 0;
        }
        if (lParam == WM_RBUTTONUP || lParam == WM_CONTEXTMENU) {
            HMENU menu = CreatePopupMenu();
            AppendMenuW(menu, MF_STRING, IDM_TRAY_SHOW, T(Str::TrayShow));
            AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
            AppendMenuW(menu, MF_STRING, IDM_TRAY_EXIT, T(Str::TrayExit));
            POINT pt;
            GetCursorPos(&pt);
            SetForegroundWindow(hwnd);
            TrackPopupMenuEx(menu, TPM_RIGHTBUTTON | TPM_BOTTOMALIGN, pt.x, pt.y, hwnd, nullptr);
            PostMessageW(hwnd, WM_NULL, 0, 0);
            DestroyMenu(menu);
        }
        return 0;

    case WM_APP_WINEVENT:
        HandleShellEvent(static_cast<UINT>(wParam), reinterpret_cast<HWND>(lParam));
        return 0;

    case WM_APP_SHOW:
        ShowMainWindow();
        return 0;

    case WM_CLOSE:
        if (g_closeRemember) PerformCloseChoice(g_closeSavedChoice);
        else OpenCloseDialog();
        return 0;

    case WM_MOUSEMOVE: {
        int x = GET_X_LPARAM(lParam), y = GET_Y_LPARAM(lParam);
        TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, hwnd, 0 };
        TrackMouseEvent(&tme);
        if (g_qsDrag) {
            UpdateQuickScrollFromMouse(y);
            break;
        }
        Action a; int idx;
        HitTest(x, y, a, idx);
        int hr = RowAtPoint(x, y);
        if (a != g_hoverAction || idx != g_hoverIndex || hr != g_hoverRow) {
            g_hoverAction = a; g_hoverIndex = idx; g_hoverRow = hr;
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        break;
    }

    case WM_MOUSELEAVE:
        g_hoverAction = Action::None; g_hoverIndex = -1; g_hoverRow = -1;
        InvalidateRect(hwnd, nullptr, FALSE);
        break;

    case WM_LBUTTONDOWN: {
        int x = GET_X_LPARAM(lParam), y = GET_Y_LPARAM(lParam);
        RECT rc; GetClientRect(hwnd, &rc);
        ComputeLayout(rc.right, rc.bottom);
        if (g_qMaxScroll > 0 && x >= g_qSbX - S(6) && x <= g_qSbX + S(10) &&
            y >= g_qTrackTop && y <= g_qTrackTop + g_qTrackH) {
            POINT pt = { x, y };
            RECT thumb = { g_qSbX, g_qThumbTop, g_qSbX + S(4), g_qThumbTop + g_qThumbH };
            g_qsGrab = PtInRect(&thumb, pt) ? (y - g_qThumbTop) : g_qThumbH / 2;
            g_qsDrag = true;
            SetCapture(hwnd);
            UpdateQuickScrollFromMouse(y);
            break;
        }
        Action a; int idx;
        if (HitTest(x, y, a, idx)) {
            g_pressedAction = a; g_pressedIndex = idx;
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        break;
    }

    case WM_LBUTTONUP: {
        if (g_qsDrag) {
            g_qsDrag = false;
            ReleaseCapture();
            InvalidateRect(hwnd, nullptr, FALSE);
            break;
        }
        Action a; int idx;
        bool pressed = (g_pressedAction != Action::None);
        if (HitTest(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam), a, idx) &&
            a == g_pressedAction && idx == g_pressedIndex) DoAction(a, idx);
        g_pressedAction = Action::None; g_pressedIndex = -1;
        if (pressed) InvalidateRect(hwnd, nullptr, FALSE);
        break;
    }

    case WM_CAPTURECHANGED:
        if (g_qsDrag) {
            g_qsDrag = false;
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;

    case WM_MOUSEWHEEL: {
        int delta = GET_WHEEL_DELTA_WPARAM(wParam);
        POINT pt = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
        ScreenToClient(hwnd, &pt);
        RECT rc; GetClientRect(hwnd, &rc);
        Layout L = ComputeLayout(rc.right, rc.bottom);
        if (PtInRect(&L.quick, pt) && g_qMaxScroll > 0) {
            int stepPx = S(30);
            g_quickScroll += (delta > 0 ? -stepPx : stepPx);
            if (g_quickScroll < 0) g_quickScroll = 0;
            if (g_quickScroll > g_qMaxScroll) g_quickScroll = g_qMaxScroll;
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }
        int steps = delta > 0 ? -3 : 3;
        g_scroll += steps;
        int visible = (L.list.bottom - L.list.top) / S(kRowH);
        g_scroll = std::max(0, std::min(g_scroll, std::max(0, (int)g_filtered.size() - visible)));
        g_hoverRow = -1;
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    }

    case WM_COMMAND:
        OnCommand(hwnd, LOWORD(wParam), (HWND)lParam, HIWORD(wParam));
        return 0;

    case WM_KEYDOWN:
        if (wParam == VK_ESCAPE) {
            if (g_hwndSearch && GetFocus() == g_hwndSearch && !g_search.empty()) {
                SetWindowTextW(g_hwndSearch, L"");
            } else {
                HideToTray();
            }
        }
        return 0;

    case WM_GETMINMAXINFO: {
        MINMAXINFO* mmi = reinterpret_cast<MINMAXINFO*>(lParam);
        mmi->ptMinTrackSize.x = S(kMinW);
        mmi->ptMinTrackSize.y = S(kMinH);
        return 0;
    }

    case WM_DESTROY:
        g_mainDestroying = true;
        UninstallShellHooks();
        KillTimer(hwnd, 3);
        KillTimer(hwnd, 4);
        g_pendingWindows.clear();
        if (g_hwndClose) { HWND cd = g_hwndClose; g_hwndClose = nullptr; DestroyWindow(cd); }
        if (g_hwndHotkey) { HWND hk = g_hwndHotkey; g_hwndHotkey = nullptr; DestroyWindow(hk); }
        FreeMemDc();
        TrayRemove();
        if (g_folderIcon) { DestroyIcon(g_folderIcon); g_folderIcon = nullptr; }
        UnregisterHotKey(hwnd, 1);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, PWSTR, int nCmdShow) {
    g_zh = IsSimplifiedChineseUI();
    EnableDpiAwareness();
    if (FAILED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED))) return 1;
    InitCommonControls();

    HANDLE mutex = CreateMutexW(nullptr, TRUE, kMutexName);
    if (!mutex) { CoUninitialize(); return 1; }
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        HWND existing = FindWindowW(kClassName, nullptr);
        if (existing) { ShowWindow(existing, SW_RESTORE); SetForegroundWindow(existing); PostMessageW(existing, WM_APP_SHOW, 0, 0); }
        CloseHandle(mutex);
        CoUninitialize();
        return 0;
    }

    LoadLanguagePref();
    LoadQuick();
    LoadHotkey();
    LoadClosePref();

    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)GetStockObject(NULL_BRUSH);
    wc.lpszClassName = kClassName;
    wc.style = CS_DBLCLKS | CS_HREDRAW | CS_VREDRAW;
    if (!RegisterClassExW(&wc)) { CloseHandle(mutex); CoUninitialize(); return 1; }

    WNDCLASSEXW wcHk = {};
    wcHk.cbSize = sizeof(wcHk);
    wcHk.lpfnWndProc = HotkeyWndProc;
    wcHk.hInstance = hInst;
    wcHk.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wcHk.hbrBackground = (HBRUSH)GetStockObject(NULL_BRUSH);
    wcHk.lpszClassName = kHotkeyClass;
    if (!RegisterClassExW(&wcHk)) { CloseHandle(mutex); CoUninitialize(); return 1; }

    WNDCLASSEXW wcClose = {};
    wcClose.cbSize = sizeof(wcClose);
    wcClose.lpfnWndProc = CloseDlgProc;
    wcClose.hInstance = hInst;
    wcClose.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wcClose.hbrBackground = (HBRUSH)GetStockObject(NULL_BRUSH);
    wcClose.lpszClassName = kCloseDlgClass;
    if (!RegisterClassExW(&wcClose)) { CloseHandle(mutex); CoUninitialize(); return 1; }

    int screenW = GetSystemMetrics(SM_CXSCREEN);
    int screenH = GetSystemMetrics(SM_CYSCREEN);
    int sysDpi = 96;
    auto dpiFn = reinterpret_cast<UINT (WINAPI*)()>(
        GetProcAddress(GetModuleHandleW(L"user32.dll"), "GetDpiForSystem"));
    if (dpiFn) sysDpi = (int)dpiFn();
    int w = std::min(MulDiv(kDefW, sysDpi, 96), screenW - 40);
    int h = std::min(MulDiv(kDefH, sysDpi, 96), screenH - 80);
    int x = (screenW - w) / 2;
    int y = (screenH - h) / 2;

    HWND hwnd = CreateWindowExW(0, kClassName, kWindowTitle,
                                WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN | WS_CLIPSIBLINGS,
                                x, y, w, h, nullptr, nullptr, hInst, nullptr);
    if (!hwnd) { CloseHandle(mutex); CoUninitialize(); return 1; }
    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);
    SetFocus(hwnd);

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    FreeGdiCache();
    CoUninitialize();
    if (mutex) CloseHandle(mutex);
    return (int)msg.wParam;
}
