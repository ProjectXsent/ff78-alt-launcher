// FF7 Alt Launcher for FINAL FANTASY VII Steam 2013 release.
// License: GPL-3.0-or-later.
//
// Build (MVSC - x86 Native Tools Command Prompt):
//     cl /EHsc /O2 /utf-8 ff7_main.cpp /Fe:FF7_Launcher.exe /link /SUBSYSTEM:WINDOWS
//
// Build (MinGW-W64 g++):
//     g++ -O2 -municode -mwindows -static ff7_main.cpp -o ff7_launcher.exe -lgdiplus -lcomctl32 -lshlwapi -lwinmm -lole32 -luuid -lshell32 -ladvapi32 -lgdi32 -luser32
//
// Optional: FF7.ico next to the exe (the game folder) is used as the window icon.
// Optional: launcher_bg.png (650x500) next to the exe is used as the main-window background
// (jpg/bmp or an embedded RCDATA 101 also work).
//
// LAUNCHER ONLY: Play / Settings / Quit. No Achievements, Booster or account features.
//
#ifndef UNICODE
#define UNICODE
#define _UNICODE
#endif
#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <shlobj.h>
#include <objidl.h>
#include <gdiplus.h>
#include <mmsystem.h>
#include <tlhelp32.h>
#include <shlwapi.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <vector>

#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "uuid.lib")
#pragma comment(lib, "winmm.lib")
#pragma comment(lib, "shlwapi.lib")
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "gdiplus.lib")

using std::wstring;

enum { ID_PLAY = 100, ID_SETTINGS, ID_QUIT };
enum { ID_TAB = 500, ID_LANG = 520, ID_RES, ID_SAVEDIR, ID_CHK = 530,
       ID_KEYBTN = 600, ID_JOYBTN = 630, ID_DEF_KB = 660, ID_DEF_JS, ID_STATUS };
#define WM_GAME_DONE (WM_APP + 1)
#define WM_GAME_STARTED (WM_APP + 2)    // wParam = process id of the game

static const wchar_t* LANGS[] = { L"en", L"fr", L"de", L"es" };
static const wchar_t* LANG_NAMES[] = { L"English", L"Fran\u00e7ais", L"Deutsch", L"Espa\u00f1ol" };

struct Config {
    wstring lang, saveDir;
    int width, height, refresh, fullscreen, aspect, linear, original, skipPrompt, returnAfterGame, borderless;
};

static HINSTANCE g_inst;
static HWND g_main, g_settings;
static Config g_cfg;
static wstring g_dir, g_ini, g_error;
static Gdiplus::Image* g_bg;
static HFONT g_font, g_big, g_title;
static DWORD g_gamePid, g_gameStart;    // used while waiting for the game window
static int g_focusTries;
static bool g_makeBorderless;           // the running game window is to be made borderless
static int g_gameW, g_gameH;            // resolution in ff7video.cfg, used as the borderless window size

// ----- Files -----
static bool Exists(const wstring& p) { return GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES; }
static bool IsDir(const wstring& p) {
    DWORD a = GetFileAttributesW(p.c_str());
    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY);
}
static unsigned long long FileSize(const wstring& p) {
    WIN32_FILE_ATTRIBUTE_DATA d;
    if (!GetFileAttributesExW(p.c_str(), GetFileExInfoStandard, &d)) return 0;
    return ((unsigned long long)d.nFileSizeHigh << 32) | d.nFileSizeLow;
}
static wstring DocDir() {
    if (IsDir(g_dir + L"\\data\\music_2")) return g_dir;
    PWSTR p = NULL;
    wstring r = g_dir;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Documents, 0, NULL, &p)))
        r = wstring(p) + L"\\Square Enix\\FINAL FANTASY VII Steam";
    CoTaskMemFree(p);
    return r;
}
static unsigned long long NewestSave(const wstring& dir) {
    WIN32_FIND_DATAW f;
    unsigned long long best = 0;
    HANDLE h = FindFirstFileW((dir + L"\\*.ff7").c_str(), &f);
    if (h == INVALID_HANDLE_VALUE) return 0;
    do {
        unsigned long long t = ((unsigned long long)f.ftLastWriteTime.dwHighDateTime << 32) | f.ftLastWriteTime.dwLowDateTime;
        if (t > best) best = t;
    } while (FindNextFileW(h, &f));
    FindClose(h);
    return best;
}
static std::vector<wstring> SaveDirs() {
    std::vector<wstring> v;
    wstring doc = DocDir();
    WIN32_FIND_DATAW f;
    HANDLE h = FindFirstFileW((doc + L"\\user_*").c_str(), &f);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            if (f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) v.push_back(doc + L"\\" + f.cFileName);
        } while (FindNextFileW(h, &f));
        FindClose(h);
    }
    if (IsDir(g_dir + L"\\save")) v.push_back(g_dir + L"\\save");
    if (IsDir(doc + L"\\save")) v.push_back(doc + L"\\save");
    return v;
}
static wstring ResolveSaveDir() {
    if (!g_cfg.saveDir.empty() && IsDir(g_cfg.saveDir)) return g_cfg.saveDir;
    std::vector<wstring> v = SaveDirs();
    if (v.empty()) return DocDir() + L"\\save";
    size_t best = 0;
    for (size_t i = 1; i < v.size(); i++)
        if (NewestSave(v[i]) > NewestSave(v[best])) best = i;
    return v[best];
}

// ----- Config (ini) -----
static int IniInt(const wchar_t* k, int def) { return (int)GetPrivateProfileIntW(L"Launcher", k, def, g_ini.c_str()); }
static wstring IniStr(const wchar_t* k, const wchar_t* def) {
    wchar_t b[1024];
    GetPrivateProfileStringW(L"Launcher", k, def, b, 1024, g_ini.c_str());
    return b;
}
static void IniSet(const wchar_t* k, const wstring& v) { WritePrivateProfileStringW(L"Launcher", k, v.c_str(), g_ini.c_str()); }
static void IniSet(const wchar_t* k, int v) { IniSet(k, std::to_wstring(v)); }

static void LoadConfig() {
    g_cfg.lang = IniStr(L"Language", L"en");
    g_cfg.skipPrompt = IniInt(L"SkipKeyboardPrompt", 1);
    g_cfg.returnAfterGame = IniInt(L"ReturnToLauncher", 1);
    g_cfg.saveDir = IniStr(L"SaveDir", L"");
    g_cfg.borderless = IniInt(L"BorderlessWindow", 0);
}
static void SaveConfig() {
    IniSet(L"Language", g_cfg.lang);
    IniSet(L"SkipKeyboardPrompt", g_cfg.skipPrompt);
    IniSet(L"ReturnToLauncher", g_cfg.returnAfterGame);
    IniSet(L"SaveDir", g_cfg.saveDir);
    IniSet(L"BorderlessWindow", g_cfg.borderless);
}

static bool WriteDwords(const wstring& path, const uint32_t* v, size_t n) {
    FILE* f = _wfopen(path.c_str(), L"wb");
    if (!f) return false;
    bool ok = fwrite(v, 4, n, f) == n;
    return fclose(f) == 0 && ok;
}
// ff7video.cfg: eight big-endian dwords: width, height, refresh Hz, fullscreen, (unused, written as 0
// in a new file), keep aspect, linear filtering, original graphics.
static wstring VideoPath() { return DocDir() + L"\\ff7video.cfg"; }
static bool ReadVideoCfg(uint32_t (&v)[8]) {
    if (FileSize(VideoPath()) != sizeof(v)) return false;
    FILE* f = _wfopen(VideoPath().c_str(), L"rb");
    if (!f) return false;
    bool ok = fread(v, 4, 8, f) == 8;
    fclose(f);
    for (int i = 0; i < 8; i++) v[i] = _byteswap_ulong(v[i]);
    return ok;
}
// ff7video.cfg is the storage for the video settings. Without a valid file, the keys that older
// versions kept in the ini (or the defaults) are used until the file is first written.
static void LoadVideo() {
    g_cfg.width = IniInt(L"Width", 0);
    g_cfg.height = IniInt(L"Height", 0);
    g_cfg.refresh = IniInt(L"RefreshRate", 0);
    g_cfg.fullscreen = IniInt(L"Fullscreen", 0);
    g_cfg.aspect = IniInt(L"KeepAspectRatio", 1);
    g_cfg.linear = IniInt(L"LinearFiltering", 0);
    g_cfg.original = IniInt(L"OriginalMode", 0);
    uint32_t v[8];
    if (!ReadVideoCfg(v)) return;
    g_cfg.width = v[0]; g_cfg.height = v[1]; g_cfg.refresh = v[2];
    g_cfg.fullscreen = v[3] != 0; g_cfg.aspect = v[5] != 0;
    g_cfg.linear = v[6] != 0;     g_cfg.original = v[7] != 0;
}
static bool WriteVideoCfg() {
    SHCreateDirectoryExW(NULL, DocDir().c_str(), NULL);
    DEVMODEW dm = {};
    dm.dmSize = sizeof(dm);
    EnumDisplaySettingsW(NULL, ENUM_CURRENT_SETTINGS, &dm);
    uint32_t w = g_cfg.width, h = g_cfg.height, r = g_cfg.refresh;
    if (!w || !h) {
        w = g_cfg.fullscreen ? dm.dmPelsWidth : 640;
        h = g_cfg.fullscreen ? dm.dmPelsHeight : 480;
    }
    if (!r) r = g_cfg.fullscreen ? dm.dmDisplayFrequency : 60;
    uint32_t old[8];
    uint32_t unused = ReadVideoCfg(old) ? old[4] : 0;                  // keep the field we don't edit
    uint32_t video[8] = { w, h, r, (uint32_t)g_cfg.fullscreen, unused, (uint32_t)g_cfg.aspect,
                          (uint32_t)g_cfg.linear, (uint32_t)g_cfg.original };
    for (int i = 0; i < 8; i++) video[i] = _byteswap_ulong(video[i]);   // big-endian
    if (!WriteDwords(VideoPath(), video, 8)) return false;
    static const wchar_t* OLD_KEYS[] = { L"Width", L"Height", L"RefreshRate", L"Fullscreen", L"KeepAspectRatio", L"LinearFiltering", L"OriginalMode",
                                      L"SavedWidth", L"SavedHeight", L"SavedRefreshRate" };
    for (size_t i = 0; i < sizeof(OLD_KEYS) / sizeof(OLD_KEYS[0]); i++)
        WritePrivateProfileStringW(L"Launcher", OLD_KEYS[i], NULL, g_ini.c_str());
    return true;
}
// Before launch: an existing ff7video.cfg is left as it is; a missing or invalid one is created.
static bool WriteGameConfigs() {
    SHCreateDirectoryExW(NULL, DocDir().c_str(), NULL);
    uint32_t v[8];
    return ReadVideoCfg(v) || WriteVideoCfg();
}

// ----- Controls (ff7input.cfg) -----
// 301 bytes: 1 header byte, then 75 little-endian dwords. The slot numbers below were
// read out of the original FF7_Launcher.exe. Slots not listed here are never changed.
static const int CFG_SIZE = 301;
static const int ACTIONS = 14;
static const wchar_t* ACTION_NAMES[ACTIONS] = { L"OK", L"Cancel", L"Menu", L"Switch", L"Page Up", L"Page Down",
    L"Camera", L"Target", L"Assist", L"Start", L"Up", L"Down", L"Left", L"Right" };
static const int KEY_SLOT[ACTIONS] = { 5, 6, 4, 7, 2, 3, 0, 1, 8, 11, 12, 14, 15, 13 };
static const int JOY_SLOT[ACTIONS] = { 30, 31, 29, 32, 27, 28, 25, 26, 33, 36, 37, 40, 39, 38 };
static const uint8_t KEY_DEF[ACTIONS] = { 0x2D, 0x2E, 0x2F, 0xD2, 0xC9, 0xD1, 0xC7, 0xCF, 0xD3, 0x30, 0xC8, 0xD0, 0xCB, 0xCD };
static const uint8_t JOY_DEF[ACTIONS] = { 0xED, 0xEC, 0xEE, 0xEB, 0xEF, 0xF0, 0xF1, 0xF2, 0xF3, 0xF4, 0xE3, 0xE5, 0xE4, 0xE6 };
// Complete default file as (slot, value), including the entries the launcher does not edit.
static const uint8_t DEFAULTS[][2] = {
    {0,0xC7},{1,0xCF},{2,0xC9},{3,0xD1},{4,0x2F},{5,0x2D},{6,0x2E},{7,0xD2},{8,0xD3},{11,0x30},{12,0xC8},{13,0xCD},
    {14,0xD0},{15,0xCB},{16,0x01},{17,0xC8},{18,0xD0},{19,0xCB},{20,0xCD},{21,0x1C},{22,0xDF},{23,0xEB},{24,0xED},
    {25,0xF1},{26,0xF2},{27,0xEF},{28,0xF0},{29,0xEE},{30,0xED},{31,0xEC},{32,0xEB},{33,0xF3},{36,0xF4},{37,0xE3},
    {38,0xE6},{39,0xE4},{40,0xE5},{41,0xEC},{42,0xE3},{43,0xE4},{44,0xE5},{45,0xE6},{47,0xE0} };

// Order of the rows on the Keyboard / Controller pages (row -> action), same arrangement as the FF8
// launcher: left column OK Cancel Menu Up Down Left Right, right column the remaining actions.
static const int UI_ORDER[ACTIONS] = { 0, 1, 2, 10, 11, 12, 13, 3, 4, 5, 6, 7, 8, 9 };

static uint8_t g_input[CFG_SIZE], g_edit[CFG_SIZE];

static uint8_t& Slot(uint8_t* data, int slot) { return data[1 + slot * 4]; }
static wstring InputPath() { return DocDir() + L"\\ff7input.cfg"; }

static void DefaultInput(uint8_t* data) {
    memset(data, 0, CFG_SIZE);
    data[0] = 1;
    for (size_t i = 0; i < sizeof(DEFAULTS) / sizeof(DEFAULTS[0]); i++) Slot(data, DEFAULTS[i][0]) = DEFAULTS[i][1];
}
static bool LoadInput() {
    if (!Exists(InputPath())) { DefaultInput(g_input); return true; }
    if (FileSize(InputPath()) != CFG_SIZE) return false;
    FILE* f = _wfopen(InputPath().c_str(), L"rb");
    if (!f) return false;
    bool ok = fread(g_input, 1, CFG_SIZE, f) == CFG_SIZE;
    fclose(f);
    return ok;
}
static bool SaveInput(const uint8_t* data) {
    wstring path = InputPath();
    SHCreateDirectoryExW(NULL, DocDir().c_str(), NULL);
    CopyFileW(path.c_str(), (path + L".bak").c_str(), TRUE);    // keeps the first backup only
    FILE* f = _wfopen(path.c_str(), L"wb");
    if (!f) return false;
    bool ok = fwrite(data, 1, CFG_SIZE, f) == CFG_SIZE;
    return fclose(f) == 0 && ok;
}

// Keyboard values are DirectInput DIK codes: scan code, plus 0x80 for extended keys.
static wstring KeyName(uint8_t dik) {
    if (!dik) return L"-";
    if (dik == 0xC5) return L"Pause";
    if (dik == 0x45) return L"Num Lock";
    LONG lp = (LONG)(dik & 0x7F) << 16;
    if (dik & 0x80) lp |= 1 << 24;
    wchar_t b[64] = {};
    if (GetKeyNameTextW(lp, b, 64) > 0) return b;
    swprintf(b, 64, L"Key 0x%02X", dik);
    return b;
}
static wstring JoyName(uint8_t v) {
    if (!v) return L"-";
    if (v == 0xE3) return L"Up";
    if (v == 0xE4) return L"Left";
    if (v == 0xE5) return L"Down";
    if (v == 0xE6) return L"Right";
    if (v >= 0xEB && v <= 0xF8) return L"Button " + std::to_wstring(v - 0xEA);
    return L"Unknown";
}

// ----- Capture -----
static int g_capture = -1;          // button id being captured, or -1
static bool g_navPrimed;            // controller navigation baseline (see NavTick)
static bool g_launching;            // true from Play until the game exits: the launcher must not read the pad
static void UpdateNavMap();          // reloads the pad buttons used for navigation from ff7input.cfg
static DWORD g_captureStart, g_baseButtons[16], g_baseDirs[16];

static void RefreshControls(HWND w) {
    for (int i = 0; i < ACTIONS; i++) {
        SetDlgItemTextW(w, ID_KEYBTN + i, KeyName(Slot(g_edit, KEY_SLOT[UI_ORDER[i]])).c_str());
        SetDlgItemTextW(w, ID_JOYBTN + i, JoyName(Slot(g_edit, JOY_SLOT[UI_ORDER[i]])).c_str());
    }
}
static void EndCapture(const wchar_t* status) {
    if (!g_settings) return;
    KillTimer(g_settings, 1);
    g_capture = -1;
    g_navPrimed = false;            // the button that ended the capture must not also navigate
    RefreshControls(g_settings);
    SetDlgItemTextW(g_settings, ID_STATUS, status);
}
// Ends a capture that finished by itself (input, Esc or timeout) and puts the cursor back on its button.
static void FinishCapture(const wchar_t* status) {
    int id = g_capture;
    EndCapture(status);
    if (g_settings && id >= 0) SetFocus(GetDlgItem(g_settings, id));
}
// Assigns a value; an action that already used it receives the old one (swap).
static void Assign(const int* slots, int action, uint8_t value) {
    uint8_t old = Slot(g_edit, slots[action]);
    for (int i = 0; i < ACTIONS; i++)
        if (i != action && Slot(g_edit, slots[i]) == value) Slot(g_edit, slots[i]) = old;
    Slot(g_edit, slots[action]) = value;
}

static bool ReadPad(int id, DWORD* buttons, DWORD* dirs) {
    JOYINFOEX j = {};
    j.dwSize = sizeof(j);
    j.dwFlags = JOY_RETURNALL;
    if (joyGetPosEx(id, &j) != JOYERR_NOERROR) return false;
    *buttons = j.dwButtons;
    DWORD d = 0;    // bit 0 up, 1 left, 2 down, 3 right
    if (j.dwYpos < 16384) d |= 1;
    if (j.dwXpos < 16384) d |= 2;
    if (j.dwYpos > 49152) d |= 4;
    if (j.dwXpos > 49152) d |= 8;
    if (j.dwPOV != JOY_POVCENTERED && j.dwPOV < 36000) {
        if (j.dwPOV >= 31500 || j.dwPOV <= 4500) d |= 1;
        else if (j.dwPOV >= 22500) d |= 2;
        else if (j.dwPOV >= 13500) d |= 4;
        else d |= 8;
    }
    *dirs = d;
    return true;
}
static void StartCapture(HWND w, int id) {
    if (g_capture >= 0) EndCapture(L"");
    g_capture = id;
    g_captureStart = GetTickCount();
    SetDlgItemTextW(w, id, L"...");
    SetFocus(w);
    if (id >= ID_JOYBTN) {
        int found = 0;
        for (int i = 0; i < 16; i++) {
            g_baseButtons[i] = g_baseDirs[i] = 0xFFFFFFFF;
            if (ReadPad(i, &g_baseButtons[i], &g_baseDirs[i])) found++;
        }
        SetDlgItemTextW(w, ID_STATUS, found ? L"Press a controller button or direction (Esc cancels)."
                                            : L"No controller detected. Connect one (Esc cancels).");
        SetTimer(w, 1, 20, NULL);
    } else {
        SetDlgItemTextW(w, ID_STATUS, L"Press a key (Esc cancels).");
    }
}
static void PollPad() {
    if (g_capture < ID_JOYBTN) return;
    if (GetTickCount() - g_captureStart > 8000) { FinishCapture(L"Timed out."); return; }
    static const uint8_t DIR_CODE[4] = { 0xE3, 0xE4, 0xE5, 0xE6 };
    for (int i = 0; i < 16; i++) {
        DWORD b, d;
        if (!ReadPad(i, &b, &d)) continue;
        DWORD newB = b & ~g_baseButtons[i], newD = d & ~g_baseDirs[i];
        g_baseButtons[i] &= b;      // once released, an input can be detected again
        g_baseDirs[i] &= d;
        int value = 0;
        for (int n = 0; n < 14 && !value; n++) if (newB & (1u << n)) value = 0xEB + n;
        for (int n = 0; n < 4 && !value; n++) if (newD & (1u << n)) value = DIR_CODE[n];
        if (value) {
            Assign(JOY_SLOT, UI_ORDER[g_capture - ID_JOYBTN], (uint8_t)value);
            FinishCapture(L"");
            return;
        }
    }
}
// Called from the message loop so that Tab, Enter, arrows and Alt can be bound too.
static bool CaptureKey(const MSG& m) {
    if (g_capture < 0 || (m.message != WM_KEYDOWN && m.message != WM_SYSKEYDOWN)) return false;
    if (m.wParam == VK_ESCAPE) { FinishCapture(L""); return true; }
    if (g_capture >= ID_JOYBTN) return true;
    int dik = (int)((m.lParam >> 16) & 0xFF);
    if (m.lParam & (1 << 24)) dik |= 0x80;
    if (m.wParam == VK_PAUSE) dik = 0xC5;
    if (m.wParam == VK_NUMLOCK) dik = 0x45;
    if (dik & 0x7F) {
        Assign(KEY_SLOT, UI_ORDER[g_capture - ID_KEYBTN], (uint8_t)dik);
        FinishCapture(L"");
    }
    return true;
}

// ----- Game Launch -----
struct Link {
    HANDLE gameCanRead, gameDidRead, launcherCanRead, launcherDidRead, mapping, process;
    uint8_t* view;
};

// ----- Keyboard Prompt Flag Bypass -----
// The stock AF3DN.P keeps a one-time flag byte (initially 1) that makes it show a keyboard
// prompt. Clearing it in the running game equals the one-byte file patch, without touching
// the file. The flag is located by the code that uses it:
//   cmp [flag],bl / je / cmp [mode],edi / jne / push 48h / mov [flag],bl
static bool PatchPromptFlag(HANDLE process) {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, GetProcessId(process));
    if (snap == INVALID_HANDLE_VALUE) return false;
    MODULEENTRY32W me = {};
    me.dwSize = sizeof(me);
    BYTE* base = NULL;
    DWORD size = 0;
    for (BOOL more = Module32FirstW(snap, &me); more; more = Module32NextW(snap, &me)) {
        if (_wcsicmp(me.szModule, L"AF3DN.P") == 0) {
            base = me.modBaseAddr;
            size = me.modBaseSize;
            break;
        }
    }
    CloseHandle(snap);
    if (!base || size < 24) return false;

    std::vector<BYTE> img(size);
    SIZE_T got = 0;
    if (!ReadProcessMemory(process, base, &img[0], size, &got) || got < size) return false;

    static const int PAT[24] = { 0x38,0x1D,-1,-1,-1,-1, 0x74,0x48, 0x39,0x3D,-1,-1,-1,-1, 0x75,0x40,
                                 0x6A,0x48, 0x88,0x1D,-1,-1,-1,-1 };
    for (size_t i = 0; i + 24 <= img.size(); i++) {
        int j = 0;
        while (j < 24 && (PAT[j] < 0 || img[i + j] == PAT[j])) j++;
        if (j < 24 || memcmp(&img[i + 2], &img[i + 20], 4) != 0) continue;

        uint32_t flag;
        memcpy(&flag, &img[i + 2], 4);
        uint32_t start = (uint32_t)(uintptr_t)base;
        if (flag < start || flag >= start + size) return false;     // not relocated yet

        BYTE value = 0xFF;
        void* address = (void*)(uintptr_t)flag;
        if (!ReadProcessMemory(process, address, &value, 1, &got) || got != 1) return false;
        if (value == 0) return true;
        if (value != 1) return false;
        BYTE zero = 0;
        return WriteProcessMemory(process, address, &zero, 1, &got) && got == 1;
    }
    return false;
}
// Retries until the driver is loaded, the game exits or a minute passes.
static DWORD WINAPI PromptBypassThread(LPVOID process) {
    DWORD started = GetTickCount();
    while (WaitForSingleObject((HANDLE)process, 0) == WAIT_TIMEOUT && GetTickCount() - started < 60000) {
        if (PatchPromptFlag((HANDLE)process)) return 0;
        Sleep(5);
    }
    return 1;
}

// ----- Game Texts -----
// Text the original launcher hands to the game (message 15): exactly 165 entries, each an id
// and a string. Ids 0..20 are the strings below. Ids 21..164 are key names; their DirectInput
// codes are in KEY_TEXT_CODES and the names come from Windows (KeyName).
static const int FIRST_KEY_TEXT = 21, TEXTS = 165;
static const wchar_t* GAME_TEXT[FIRST_KEY_TEXT] = {
    L"Achievement Unlocked", L"Failed to sync the saves with the cloud",
    L"Cloud saving timed out. Using local save files.", L"Saves have been synced with the cloud",
    L"Save file has been locally saved", L"Keyboard",
    L"Select \u201cQuit\u201d in the game menu to exit the game.", L"OK",
    L"Cancel", L"Menu",
    L"Up", L"Left",
    L"Right", L"Down",
    L"Start", L"Switch",
    L"Page up", L"Page down",
    L"Target", L"Assist",
    L"Camera",
};
static const uint8_t KEY_TEXT_CODES[TEXTS - FIRST_KEY_TEXT] = {
    0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C,
    0x0D, 0x0E, 0x0F, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18,
    0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F, 0x20, 0x21, 0x22, 0x23, 0x24,
    0x25, 0x26, 0x27, 0x28, 0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F, 0x30,
    0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3A, 0x3B, 0x3C,
    0x3D, 0x3E, 0x3F, 0x40, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48,
    0x49, 0x4A, 0x4B, 0x4C, 0x4D, 0x4E, 0x4F, 0x50, 0x51, 0x52, 0x53, 0x56,
    0x57, 0x58, 0x64, 0x65, 0x66, 0x70, 0x73, 0x79, 0x7B, 0x7D, 0x7E, 0x8D,
    0x90, 0x91, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x99, 0x9C, 0x9D, 0xA0,
    0xA1, 0xA2, 0xA4, 0xAE, 0xB0, 0xB2, 0xB3, 0xB5, 0xB7, 0xB8, 0xC5, 0xC7,
    0xC8, 0xC9, 0xCB, 0xCD, 0xCF, 0xD0, 0xD1, 0xD2, 0xD3, 0xDB, 0xDC, 0xDD,
    0xDE, 0xDF, 0xE3, 0xE5, 0xE6, 0xE7, 0xE8, 0xE9, 0xEA, 0xEB, 0xEC, 0xED,
};

typedef std::vector<uint8_t> Bytes;
static void Put(Bytes& b, uint32_t v) {
    const uint8_t* p = (const uint8_t*)&v;
    b.insert(b.end(), p, p + 4);
}
static void PutStr(Bytes& b, const wstring& s) {
    Put(b, (uint32_t)s.size());
    const uint8_t* p = (const uint8_t*)s.data();
    b.insert(b.end(), p, p + s.size() * sizeof(wchar_t));
}
static Bytes GameText() {                      // message 15: 165 x (id, string)
    Bytes b;
    for (int i = 0; i < TEXTS; i++) {
        wstring t = i < FIRST_KEY_TEXT ? GAME_TEXT[i] : KeyName(KEY_TEXT_CODES[i - FIRST_KEY_TEXT]);
        Put(b, i);
        PutStr(b, t);
    }
    return b;
}

// Message 16: the keys listed on the game's "Keyboard" screen: a count, then one DirectInput code
// per action, in the order of the labels (text ids 7..20).
static Bytes KeyboardData() {
    static const int ORDER[ACTIONS] = { 0, 1, 2, 10, 12, 13, 11, 9, 3, 4, 5, 7, 8, 6 };
    uint8_t data[CFG_SIZE];
    DefaultInput(data);
    FILE* f = _wfopen(InputPath().c_str(), L"rb");
    if (f) {
        if (fread(data, 1, CFG_SIZE, f) != CFG_SIZE) DefaultInput(data);
        fclose(f);
    }
    Bytes b;
    Put(b, ACTIONS);
    for (int i = 0; i < ACTIONS; i++) Put(b, Slot(data, KEY_SLOT[ORDER[i]]));
    return b;
}

// Hands one message to the game, while still acknowledging anything it sends us.
static bool SendBytes(Link& l, uint32_t id, const Bytes& data) {
    uint8_t* msg = l.view + 0x10000;
    if (data.size() > 0x10000 - 4) return false;
    memcpy(msg, &id, 4);
    if (!data.empty()) memcpy(msg + 4, &data[0], data.size());
    ReleaseSemaphore(l.gameCanRead, 1, NULL);
    HANDLE h[3] = { l.gameDidRead, l.launcherCanRead, l.process };
    for (;;) {
        DWORD r = WaitForMultipleObjects(3, h, FALSE, 60000);
        if (r == WAIT_OBJECT_0) return true;
        if (r == WAIT_OBJECT_0 + 1) { ReleaseSemaphore(l.launcherDidRead, 1, NULL); continue; }
        return false;
    }
}
static bool Send(Link& l, uint32_t id, const wstring* text) {
    Bytes b;
    if (text) PutStr(b, *text);
    return SendBytes(l, id, b);
}

static wstring RunGame() {
    wstring exe = g_dir + L"\\ff7_" + g_cfg.lang + L".exe";
    if (!Exists(exe)) return L"Game executable not found:\n" + exe;
    bool ffnx = FileSize(g_dir + L"\\AF3DN.P") > 1024 * 1024;

    Link l = {};
    wstring err;
    if (!ffnx) {
        if (!WriteGameConfigs()) return L"Could not write ff7video.cfg in:\n" + DocDir();
        l.mapping = CreateFileMappingW(INVALID_HANDLE_VALUE, NULL, PAGE_READWRITE, 0, 0x20000, L"ff7_sharedMemoryWithLauncher");
        if (!l.mapping || GetLastError() == ERROR_ALREADY_EXISTS) {
            if (l.mapping) CloseHandle(l.mapping);
            return L"Another FF7 launcher or game is already running.";
        }
        l.view = (uint8_t*)MapViewOfFile(l.mapping, FILE_MAP_ALL_ACCESS, 0, 0, 0);
        l.gameCanRead = CreateSemaphoreW(NULL, 0, 1, L"ff7_gameCanReadMsgSem");
        l.gameDidRead = CreateSemaphoreW(NULL, 0, 1, L"ff7_gameDidReadMsgSem");
        l.launcherCanRead = CreateSemaphoreW(NULL, 0, 1, L"ff7_launcherCanReadMsgSem");
        l.launcherDidRead = CreateSemaphoreW(NULL, 0, 1, L"ff7_launcherDidReadMsgSem");
        if (!l.view || !l.gameCanRead || !l.gameDidRead || !l.launcherCanRead || !l.launcherDidRead)
            err = L"Could not create the objects used to talk to the game.";
    }

    if (err.empty()) {
        STARTUPINFOW si = {};
        si.cb = sizeof(si);
        PROCESS_INFORMATION pi = {};
        std::wstring cmd = L"\"" + exe + L"\"";
        uint32_t video[8];
        g_makeBorderless = !ffnx && g_cfg.borderless && ReadVideoCfg(video) && !video[3];   // not in fullscreen
        if (g_makeBorderless) { g_gameW = video[0]; g_gameH = video[1]; }
        if (g_makeBorderless)                   // no DPI scaling, so the window matches the screen pixels
            SetEnvironmentVariableW(L"__COMPAT_LAYER", L"HighDpiAware");
        BOOL started = CreateProcessW(exe.c_str(), &cmd[0], NULL, NULL, FALSE, 0, NULL, g_dir.c_str(), &si, &pi);
        DWORD startError = GetLastError();
        if (g_makeBorderless) SetEnvironmentVariableW(L"__COMPAT_LAYER", NULL);
        if (!started) {
            err = L"Could not start the game (error " + std::to_wstring(startError) + L").";
        } else {
            CloseHandle(pi.hThread);
            l.process = pi.hProcess;
            AllowSetForegroundWindow(pi.dwProcessId);
            PostMessageW(g_main, WM_GAME_STARTED, pi.dwProcessId, 0);
            HANDLE bypass = NULL;
            if (!ffnx && g_cfg.skipPrompt)
                bypass = CreateThread(NULL, 0, PromptBypassThread, l.process, 0, NULL);
            if (!ffnx) {
                wstring lang = L"lang-" + g_cfg.lang, save = ResolveSaveDir(), doc = DocDir(), ver = L"FF7 Alt Launcher v0.3.0";
                SHCreateDirectoryExW(NULL, save.c_str(), NULL);
                bool ok = Send(l, 13, &lang) && SendBytes(l, 15, GameText()) && SendBytes(l, 16, KeyboardData()) &&
                          Send(l, 10, &save) && Send(l, 11, &doc) &&
                          Send(l, 12, &g_dir) && Send(l, 18, &ver) && Send(l, 22, NULL) && Send(l, 24, NULL);
                if (!ok) {
                    err = L"The game stopped responding during startup.";
                    TerminateProcess(l.process, 1);
                }
                HANDLE h[2] = { l.process, l.launcherCanRead };
                while (WaitForMultipleObjects(2, h, FALSE, INFINITE) == WAIT_OBJECT_0 + 1)
                    ReleaseSemaphore(l.launcherDidRead, 1, NULL);
            } else {
                WaitForSingleObject(l.process, INFINITE);
            }
            if (bypass) {
                WaitForSingleObject(bypass, INFINITE);     // it stops once the game has exited
                CloseHandle(bypass);
            }
            CloseHandle(l.process);
        }
    }

    if (l.view) UnmapViewOfFile(l.view);
    HANDLE all[5] = { l.mapping, l.gameCanRead, l.gameDidRead, l.launcherCanRead, l.launcherDidRead };
    for (int i = 0; i < 5; i++) if (all[i]) CloseHandle(all[i]);
    return err;
}

static DWORD WINAPI GameThread(LPVOID) {
    g_error = RunGame();
    PostMessageW(g_main, WM_GAME_DONE, 0, 0);
    return 0;
}

static void Play() {
    if (!Exists(InputPath())) {
        uint8_t data[CFG_SIZE];
        DefaultInput(data);
        if (!SaveInput(data)) {
            MessageBoxW(g_main, L"Could not create ff7input.cfg.", L"FF7 Launcher", MB_ICONERROR);
            return;
        }
    }
    g_launching = true;
    ShowWindow(g_main, SW_HIDE);
    HANDLE t = CreateThread(NULL, 0, GameThread, NULL, 0, NULL);
    if (t) CloseHandle(t);
    else { g_launching = false; ShowWindow(g_main, SW_SHOW); }
}

// Gives a window the focus even though this process is in the background, where a plain
// SetForegroundWindow is usually refused. Used for the game window and for coming back from it.
static void TakeForeground(HWND w) {
    INPUT in = {};
    in.type = INPUT_MOUSE;                  // empty mouse input: moves and clicks nothing, but makes
    SendInput(1, &in, sizeof(in));          // this process the last one to send input
    SetForegroundWindow(w);
    if (GetForegroundWindow() == w) return;
    HWND fg = GetForegroundWindow();        // second try: share the input state of the foreground window
    DWORD other = fg ? GetWindowThreadProcessId(fg, NULL) : 0, self = GetCurrentThreadId();
    if (other && other != self && AttachThreadInput(self, other, TRUE)) {
        BringWindowToTop(w);
        SetForegroundWindow(w);
        AttachThreadInput(self, other, FALSE);
    }
}

static BOOL CALLBACK FindGameWindow(HWND h, LPARAM lp) {
    DWORD pid = 0;
    GetWindowThreadProcessId(h, &pid);
    RECT r;
    wchar_t cls[32] = L"";
    GetClassNameW(h, cls, 32);
    if (pid != g_gamePid || !IsWindowVisible(h) || !GetWindowRect(h, &r) || r.right - r.left < 200 ||
        wcscmp(cls, L"ConsoleWindowClass") == 0)
        return TRUE;
    *(HWND*)lp = h;
    return FALSE;
}
// Timer 3: once the game window is up, give it the focus (retried for about 2 seconds).
static void SwitchToGame() {
    HWND game = NULL;
    EnumWindows(FindGameWindow, (LPARAM)&game);
    if (!game) {
        if (GetTickCount() - g_gameStart >= 60000) KillTimer(g_main, 3);
        return;
    }
    if (GetForegroundWindow() != game) {
        TakeForeground(game);
        if (GetForegroundWindow() != game && ++g_focusTries < 20) return;
    }
    KillTimer(g_main, 3);
}

// Timer 4: removes the title bar and border of the game window, sizes it to the resolution setting
// and centres it on the primary screen (it covers the screen when that is the desktop resolution).
// It keeps checking while the game runs, in case the game sets up its window again.
static void ApplyBorderless() {
    HWND game = NULL;
    EnumWindows(FindGameWindow, (LPARAM)&game);
    if (!game || IsIconic(game) || IsHungAppWindow(game)) return;
    wchar_t cls[16] = L"";
    GetClassNameW(game, cls, 16);
    if (wcscmp(cls, L"#32770") == 0) return;            // leave message boxes alone

    MONITORINFO mi = { sizeof(mi) };
    POINT origin = { 0, 0 };
    if (!GetMonitorInfoW(MonitorFromPoint(origin, MONITOR_DEFAULTTOPRIMARY), &mi)) return;
    LONG style = GetWindowLongW(game, GWL_STYLE), ex = GetWindowLongW(game, GWL_EXSTYLE);
    RECT r, m = mi.rcMonitor, want;
    want.left = m.left + (m.right - m.left - g_gameW) / 2;
    want.top = m.top + (m.bottom - m.top - g_gameH) / 2;
    want.right = want.left + g_gameW;
    want.bottom = want.top + g_gameH;
    GetWindowRect(game, &r);
    if (!(style & (WS_CAPTION | WS_THICKFRAME)) && EqualRect(&r, &want)) return;

    SetWindowLongW(game, GWL_STYLE, (style & ~(WS_CAPTION | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_SYSMENU)) | WS_POPUP);
    SetWindowLongW(game, GWL_EXSTYLE, ex & ~(WS_EX_DLGMODALFRAME | WS_EX_WINDOWEDGE | WS_EX_CLIENTEDGE | WS_EX_STATICEDGE));
    SetWindowPos(game, NULL, want.left, want.top, g_gameW, g_gameH,
                 SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED | SWP_ASYNCWINDOWPOS);
}

// ----- Settings Window -----
static const COLORREF C_BG = RGB(14, 14, 18), C_ROW = RGB(30, 30, 36), C_BOX = RGB(0, 0, 0), C_TXT = RGB(235, 235, 235);
static const int TABS = 4, CHECKS = 5;
static HBRUSH g_bgBrush;
static std::vector<HWND> g_page[TABS];
static int g_tab;
static int g_comboOrig = -1;            // selection when the open dropdown was opened (restored on cancel)
static int g_chk[CHECKS];               // fullscreen, borderless, keep aspect, linear filtering, original graphics
struct Mode { int w, h, hz; };
static std::vector<Mode> g_modes;
static std::vector<wstring> g_saveChoices;     // save folder dropdown entries; "" = automatic
static const wchar_t* CHK_NAMES[CHECKS] = { L"Fullscreen", L"Borderless window", L"Keep 4:3 aspect ratio", L"Linear filtering", L"Original graphics mode" };

static HWND Add(HWND p, const wchar_t* cls, const wchar_t* text, DWORD style, int x, int y, int w, int h, int id, int page = -1) {
    HWND c = CreateWindowExW(0, cls, text, WS_CHILD | WS_VISIBLE | style, x, y, w, h, p, (HMENU)(INT_PTR)id, g_inst, NULL);
    SendMessageW(c, WM_SETFONT, (WPARAM)g_font, TRUE);
    if (page >= 0) g_page[page].push_back(c);
    return c;
}
static void ShowTab(int t) {
    g_tab = t;
    for (int p = 0; p < TABS; p++)
        for (size_t i = 0; i < g_page[p].size(); i++) ShowWindow(g_page[p][i], p == t ? SW_SHOW : SW_HIDE);
    if (g_settings) InvalidateRect(g_settings, NULL, TRUE);
}
// Short name for a save folder: relative to the game or Documents folder when inside one of them.
// The game folder is checked first because DocDir() is the game folder on some installs.
static wstring SaveDirLabel(const wstring& dir) {
    const wstring roots[2] = { g_dir, DocDir() };
    static const wchar_t* ROOT_NAMES[2] = { L"Game folder", L"Documents" };
    for (int i = 0; i < 2; i++) {
        size_t n = roots[i].size();
        if (_wcsnicmp(dir.c_str(), roots[i].c_str(), n) != 0) continue;
        if (dir.size() == n) return ROOT_NAMES[i];
        if (dir[n] == L'\\') return ROOT_NAMES[i] + dir.substr(n);
    }
    return dir;
}
static int FindSaveChoice(const wstring& dir) {
    for (size_t i = 0; i < g_saveChoices.size(); i++)
        if (_wcsicmp(g_saveChoices[i].c_str(), dir.c_str()) == 0) return (int)i;
    return -1;
}
static void FillSaveDirs(HWND combo) {
    g_saveChoices.assign(1, L"");
    std::vector<wstring> found = SaveDirs();
    for (size_t i = 0; i < found.size(); i++)
        if (FindSaveChoice(found[i]) < 0) g_saveChoices.push_back(found[i]);
    int sel = FindSaveChoice(g_cfg.saveDir);            // "" selects Automatic
    if (sel < 0) {                                      // a folder set by hand in the ini: keep it selectable
        sel = (int)g_saveChoices.size();
        g_saveChoices.push_back(g_cfg.saveDir);
    }
    HDC dc = GetDC(combo);
    HGDIOBJ old = SelectObject(dc, g_font);
    int widest = 270;                                   // widen the open list so long paths are readable
    for (size_t i = 0; i < g_saveChoices.size(); i++) {
        wstring label = i ? SaveDirLabel(g_saveChoices[i]) : wstring(L"Automatic (newest save)");
        if (i && !IsDir(g_saveChoices[i])) label += L" (missing)";
        ComboBox_AddString(combo, label.c_str());
        SIZE sz;
        if (GetTextExtentPoint32W(dc, label.c_str(), (int)label.size(), &sz) && sz.cx + 30 > widest) widest = sz.cx + 30;
    }
    SelectObject(dc, old);
    ReleaseDC(combo, dc);
    SendMessageW(combo, CB_SETDROPPEDWIDTH, widest, 0);
    ComboBox_SetCurSel(combo, sel);
}

static void BuildSettings(HWND w) {
    for (int p = 0; p < TABS; p++) g_page[p].clear();
    g_tab = 0;
    g_chk[0] = g_cfg.fullscreen; g_chk[1] = g_cfg.borderless && !g_cfg.fullscreen; g_chk[2] = g_cfg.aspect;
    g_chk[3] = g_cfg.linear; g_chk[4] = g_cfg.original;

    const wchar_t* tabs[TABS] = { L"GAME", L"VIDEO", L"KEYBOARD", L"CONTROLLER" };
    for (int i = 0; i < TABS; i++) Add(w, L"BUTTON", tabs[i], BS_OWNERDRAW | WS_TABSTOP, 20 + i * 120, 70, 120, 38, ID_TAB + i);

    // --- Video Tab
    Add(w, L"STATIC", L"RESOLUTION", 0, 40, 124, 200, 20, 0, 1);
    HWND res = Add(w, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, 340, 120, 270, 300, ID_RES, 1);
    g_modes.clear();
    DEVMODEW dm = {}, cur = {};
    dm.dmSize = cur.dmSize = sizeof(dm);
    EnumDisplaySettingsW(NULL, ENUM_CURRENT_SETTINGS, &cur);
    int sel = -1;
    for (DWORD i = 0; EnumDisplaySettingsW(NULL, i, &dm); i++) {
        Mode m = { (int)dm.dmPelsWidth, (int)dm.dmPelsHeight, (int)dm.dmDisplayFrequency };
        if (m.w < 640 || m.hz <= 1) continue;
        bool seen = false;
        for (size_t k = 0; k < g_modes.size(); k++)
            seen = seen || (g_modes[k].w == m.w && g_modes[k].h == m.h && g_modes[k].hz == m.hz);
        if (seen) continue;
        g_modes.push_back(m);
        wchar_t b[64];
        swprintf(b, 64, L"%dx%d @ %dHz", m.w, m.h, m.hz);
        int n = ComboBox_AddString(res, b);
        if (m.w == g_cfg.width && m.h == g_cfg.height && m.hz == g_cfg.refresh) sel = n;
        if (sel < 0 && !g_cfg.width && m.w == (int)cur.dmPelsWidth && m.h == (int)cur.dmPelsHeight &&
            m.hz == (int)cur.dmDisplayFrequency) sel = n;
    }
    bool listed = false;
    for (size_t k = 0; k < g_modes.size(); k++)
        listed = listed || (g_modes[k].w == g_cfg.width && g_modes[k].h == g_cfg.height && g_modes[k].hz == g_cfg.refresh);
    if (!listed && g_cfg.width > 0 && g_cfg.height > 0) {
        Mode m = { g_cfg.width, g_cfg.height, g_cfg.refresh };
        g_modes.push_back(m);
        wchar_t b[64];
        swprintf(b, 64, L"%dx%d @ %dHz", m.w, m.h, m.hz);
        sel = ComboBox_AddString(res, b);
    }
    if (sel < 0 && !g_modes.empty()) sel = 0;
    ComboBox_SetCurSel(res, sel);
    for (int i = 0; i < CHECKS; i++)
        Add(w, L"BUTTON", CHK_NAMES[i], BS_OWNERDRAW | WS_TABSTOP, 40, 160 + i * 38, 570, 32, ID_CHK + i, 1);

    // --- Game Tab (language, save folder)
    Add(w, L"STATIC", L"LANGUAGE", 0, 40, 124, 200, 20, 0, 0);
    HWND lang = Add(w, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP, 340, 120, 270, 200, ID_LANG, 0);
    for (int i = 0; i < 4; i++) {
        if (!Exists(g_dir + L"\\ff7_" + LANGS[i] + L".exe")) continue;     // only languages that are installed
        int n = ComboBox_AddString(lang, LANG_NAMES[i]);
        ComboBox_SetItemData(lang, n, i);
        if (g_cfg.lang == LANGS[i]) ComboBox_SetCurSel(lang, n);
    }
    if (ComboBox_GetCurSel(lang) < 0 && ComboBox_GetCount(lang) > 0) ComboBox_SetCurSel(lang, 0);

    Add(w, L"STATIC", L"SAVE FOLDER", 0, 40, 164, 200, 20, 0, 0);
    HWND save = Add(w, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, 340, 160, 270, 200, ID_SAVEDIR, 0);
    FillSaveDirs(save);

    // --- Keyboard / Controller Tabs
    for (int page = 2; page <= 3; page++) {
        int base = page == 2 ? ID_KEYBTN : ID_JOYBTN;
        for (int i = 0; i < ACTIONS; i++) {
            int col = i / 7, r = i % 7;
            int x = col ? 340 : 30, y = 125 + r * 36;
            Add(w, L"STATIC", ACTION_NAMES[UI_ORDER[i]], 0, x + 8, y + 7, 150, 20, 0, page);
            Add(w, L"BUTTON", L"", BS_OWNERDRAW | WS_TABSTOP, col ? 490 : 190, y, 125, 28, base + i, page);
        }
        Add(w, L"BUTTON", L"RESET TO DEFAULT", BS_OWNERDRAW | WS_TABSTOP, 235, 384, 180, 28, page == 2 ? ID_DEF_KB : ID_DEF_JS, page);
    }
    Add(w, L"STATIC", L"", 0, 30, 420, 590, 20, ID_STATUS);
    Add(w, L"BUTTON", L"OK", BS_OWNERDRAW | BS_DEFPUSHBUTTON | WS_TABSTOP, 190, 448, 130, 40, IDOK);
    Add(w, L"BUTTON", L"CANCEL", BS_OWNERDRAW | WS_TABSTOP, 335, 448, 130, 40, IDCANCEL);
    RefreshControls(w);
    ShowTab(0);
}

static bool ApplySettings(HWND w) {
    HWND lang = GetDlgItem(w, ID_LANG), res = GetDlgItem(w, ID_RES), save = GetDlgItem(w, ID_SAVEDIR);
    int n = ComboBox_GetCurSel(lang);
    if (n >= 0) {
        int li = (int)ComboBox_GetItemData(lang, n);
        if (li >= 0 && li < 4) g_cfg.lang = LANGS[li];
    }
    n = ComboBox_GetCurSel(res);
    if (n >= 0 && n < (int)g_modes.size()) { g_cfg.width = g_modes[n].w; g_cfg.height = g_modes[n].h; g_cfg.refresh = g_modes[n].hz; }
    n = ComboBox_GetCurSel(save);
    if (n >= 0 && n < (int)g_saveChoices.size()) g_cfg.saveDir = g_saveChoices[n];
    g_cfg.fullscreen = g_chk[0]; g_cfg.borderless = g_chk[1]; g_cfg.aspect = g_chk[2];
    g_cfg.linear = g_chk[3]; g_cfg.original = g_chk[4];
    SaveConfig();
    return WriteVideoCfg();
}

static void FillRectColor(HDC dc, const RECT& r, COLORREF c) {
    HBRUSH b = CreateSolidBrush(c);
    FillRect(dc, &r, b);
    DeleteObject(b);
}
static void FrameColor(HDC dc, const RECT& r, COLORREF c) {
    HBRUSH b = CreateSolidBrush(c);
    FrameRect(dc, &r, b);
    DeleteObject(b);
}
static void DrawSettingsItem(const DRAWITEMSTRUCT* d) {
    int id = (int)d->CtlID;
    bool down = (d->itemState & ODS_SELECTED) != 0, focus = (d->itemState & ODS_FOCUS) != 0;
    RECT r = d->rcItem;
    wchar_t text[96];
    GetWindowTextW(d->hwndItem, text, 96);
    SetBkMode(d->hDC, TRANSPARENT);
    HGDIOBJ old = SelectObject(d->hDC, g_font);
    if (id >= ID_CHK && id < ID_CHK + CHECKS) {
        FillRectColor(d->hDC, r, C_ROW);
        RECT box = { r.left + 8, r.top + 7, r.left + 28, r.top + 27 };
        FillRectColor(d->hDC, box, C_BOX);
        FrameColor(d->hDC, box, RGB(200, 200, 200));
        if (g_chk[id - ID_CHK]) {
            HPEN pen = CreatePen(PS_SOLID, 2, C_TXT);
            HGDIOBJ op = SelectObject(d->hDC, pen);
            MoveToEx(d->hDC, box.left + 4, box.top + 10, NULL);
            LineTo(d->hDC, box.left + 8, box.top + 15);
            LineTo(d->hDC, box.left + 16, box.top + 4);
            SelectObject(d->hDC, op);
            DeleteObject(pen);
        }
        if (focus) FrameColor(d->hDC, r, RGB(130, 200, 190));
        SetTextColor(d->hDC, C_TXT);
        RECT t = { r.left + 42, r.top, r.right, r.bottom };
        DrawTextW(d->hDC, text, -1, &t, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    } else if (id >= ID_TAB && id < ID_TAB + TABS) {
        bool active = (id - ID_TAB) == g_tab;
        FillRectColor(d->hDC, r, active ? RGB(235, 235, 235) : C_ROW);
        SetTextColor(d->hDC, active ? RGB(0, 0, 0) : RGB(210, 210, 210));
        DrawTextW(d->hDC, text, -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        if (focus) {                                    // 3 px cursor frame, darker on the white (open) tab
            COLORREF c = active ? RGB(0, 140, 125) : RGB(130, 200, 190);
            RECT f = r;
            for (int i = 0; i < 3; i++, InflateRect(&f, -1, -1)) FrameColor(d->hDC, f, c);
        }
    } else {
        bool keyBox = (id >= ID_KEYBTN && id < ID_KEYBTN + ACTIONS) || (id >= ID_JOYBTN && id < ID_JOYBTN + ACTIONS);
        FillRectColor(d->hDC, r, keyBox ? (down ? RGB(40, 40, 60) : C_BOX) : (down ? RGB(70, 80, 110) : C_ROW));
        FrameColor(d->hDC, r, focus ? RGB(130, 200, 190) : RGB(150, 150, 160));
        SetTextColor(d->hDC, C_TXT);
        DrawTextW(d->hDC, text, -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }
    SelectObject(d->hDC, old);
}

static LRESULT CALLBACK SettingsProc(HWND w, UINT m, WPARAM wp, LPARAM lp) {
    switch (m) {
    case WM_CREATE: g_settings = w; BuildSettings(w); return 0;
    case WM_ERASEBKGND: {
        RECT r;
        GetClientRect(w, &r);
        FillRect((HDC)wp, &r, g_bgBrush);
        return 1;
    }
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(w, &ps);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, C_TXT);
        HGDIOBJ old = SelectObject(dc, g_big);
        RECT t = { 20, 12, 630, 56 };
        DrawTextW(dc, L"SETTINGS", -1, &t, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
        SelectObject(dc, old);
        EndPaint(w, &ps);
        return 0;
    }
    case WM_CTLCOLORSTATIC: {
        HDC dc = (HDC)wp;
        SetTextColor(dc, GetDlgCtrlID((HWND)lp) == ID_STATUS ? RGB(255, 120, 120) : C_TXT);
        SetBkColor(dc, C_BG);
        return (LRESULT)g_bgBrush;
    }
    case WM_DRAWITEM: DrawSettingsItem((const DRAWITEMSTRUCT*)lp); return TRUE;
    case WM_TIMER: if (wp == 1) PollPad(); return 0;
    case WM_COMMAND: {
        int id = LOWORD(wp);
        if ((id == ID_LANG || id == ID_RES || id == ID_SAVEDIR) && HIWORD(wp) == CBN_DROPDOWN) {
            g_comboOrig = ComboBox_GetCurSel((HWND)lp);
        } else if (id >= ID_TAB && id < ID_TAB + TABS) {
            if (g_capture >= 0) EndCapture(L"");
            ShowTab(id - ID_TAB);
            InvalidateRect(w, NULL, TRUE);
        } else if (id >= ID_CHK && id < ID_CHK + CHECKS) {
            g_chk[id - ID_CHK] ^= 1;
            InvalidateRect(GetDlgItem(w, id), NULL, FALSE);
            int other = id == ID_CHK ? 1 : (id == ID_CHK + 1 ? 0 : -1);   // fullscreen and borderless exclude each other
            if (other >= 0 && g_chk[id - ID_CHK] && g_chk[other]) {
                g_chk[other] = 0;
                InvalidateRect(GetDlgItem(w, ID_CHK + other), NULL, FALSE);
            }
        } else if ((id >= ID_KEYBTN && id < ID_KEYBTN + ACTIONS) || (id >= ID_JOYBTN && id < ID_JOYBTN + ACTIONS)) {
            StartCapture(w, id);
        } else if (id == ID_DEF_KB || id == ID_DEF_JS) {
            for (int i = 0; i < ACTIONS; i++) {
                if (id == ID_DEF_KB) Slot(g_edit, KEY_SLOT[i]) = KEY_DEF[i];
                else Slot(g_edit, JOY_SLOT[i]) = JOY_DEF[i];
            }
            EndCapture(L"Defaults restored. Press OK to save.");
        } else if (id == IDOK) {
            if (g_capture >= 0) EndCapture(L"");
            if (!ApplySettings(w)) MessageBoxW(w, L"Could not save ff7video.cfg.", L"FF7 Launcher", MB_ICONERROR);
            else if (SaveInput(g_edit)) { UpdateNavMap(); DestroyWindow(w); }
            else MessageBoxW(w, L"Could not save ff7input.cfg.", L"FF7 Launcher", MB_ICONERROR);
        } else if (id == IDCANCEL) {
            DestroyWindow(w);
        }
        return 0;
    }
    case WM_ACTIVATE:
        if (LOWORD(wp) == WA_INACTIVE && g_capture >= 0) EndCapture(L"");
        return 0;
    case WM_CLOSE: DestroyWindow(w); return 0;
    case WM_DESTROY:
        KillTimer(w, 1);
        g_capture = -1;
        g_settings = NULL;
        EnableWindow(g_main, TRUE);
        SetForegroundWindow(g_main);
        return 0;
    }
    return DefWindowProcW(w, m, wp, lp);
}

static HWND CreateSized(const wchar_t* cls, const wchar_t* title, DWORD style, int cw, int ch, HWND owner) {
    RECT r = { 0, 0, cw, ch };
    AdjustWindowRect(&r, style, FALSE);
    int w = r.right - r.left, h = r.bottom - r.top;
    return CreateWindowExW(0, cls, title, style, (GetSystemMetrics(SM_CXSCREEN) - w) / 2,
                           (GetSystemMetrics(SM_CYSCREEN) - h) / 2, w, h, owner, NULL, g_inst, NULL);
}

// ----- Controller Navigation -----
// The launcher polls joyGetPosEx, so with the winmm.dll proxy next to the exe the pad is seen
// here exactly as the game sees it. D-pad / left stick moves the focus, the buttons assigned to OK,
// Cancel, Page Up and Page Down in ff7input.cfg act as confirm / back / previous tab / next tab
// (buttons 1, 2, 5, 6 when one of them is unassigned).
static DWORD g_navOK = 1u << 0, g_navCancel = 1u << 1, g_navPrevTab = 1u << 4, g_navNextTab = 1u << 5;

static void UpdateNavMap() {
    uint8_t data[CFG_SIZE];
    DefaultInput(data);
    if (FileSize(InputPath()) == CFG_SIZE) {
        FILE* f = _wfopen(InputPath().c_str(), L"rb");
        if (f) {
            if (fread(data, 1, CFG_SIZE, f) != CFG_SIZE) DefaultInput(data);
            fclose(f);
        }
    }
    static const int ACT[4] = { 0, 1, 4, 5 };           // OK, Cancel, Page Up, Page Down
    DWORD m[4];
    for (int i = 0; i < 4; i++) {
        uint8_t v = Slot(data, JOY_SLOT[ACT[i]]);
        m[i] = (v >= 0xEB && v <= 0xF8) ? 1u << (v - 0xEB) : 1u << ACT[i];
    }
    g_navOK = m[0]; g_navCancel = m[1]; g_navPrevTab = m[2]; g_navNextTab = m[3];
}

struct NavList { HWND parent; std::vector<HWND> items; };
static BOOL CALLBACK NavEnum(HWND h, LPARAM lp) {
    NavList* n = (NavList*)lp;
    if (GetParent(h) == n->parent && (GetWindowLongW(h, GWL_STYLE) & WS_TABSTOP) &&
        IsWindowVisible(h) && IsWindowEnabled(h))
        n->items.push_back(h);
    return TRUE;
}
static bool IsCombo(HWND h) {
    wchar_t cls[16] = L"";
    GetClassNameW(h, cls, 16);
    return _wcsicmp(cls, L"ComboBox") == 0;
}
static void NavRect(HWND h, RECT* r) {
    GetWindowRect(h, r);
    if (IsCombo(h)) {                                   // keep only the closed part of a combo box
        int ih = (int)SendMessageW(h, CB_GETITEMHEIGHT, (WPARAM)-1, 0);
        if (ih > 0) r->bottom = r->top + ih + 6;
    }
}
static long NavGap(long a0, long a1, long b0, long b1) {    // distance between two intervals, 0 if they overlap
    return b1 < a0 ? a0 - b1 : (b0 > a1 ? b0 - a1 : 0);
}
// dir: 0 up, 1 left, 2 down, 3 right. Picks the nearest control in that direction.
static void MoveFocus(HWND parent, HWND cur, int dir) {
    int from = GetDlgCtrlID(cur);
    if (dir == 2 && g_settings == parent && from >= ID_TAB && from < ID_TAB + TABS) {
        static const int FIRST[TABS] = { ID_LANG, ID_RES, ID_KEYBTN, ID_JOYBTN };
        SetFocus(GetDlgItem(parent, FIRST[g_tab]));     // down from the tab row: first control of the open page
        return;
    }
    NavList n = { parent };
    EnumChildWindows(parent, NavEnum, (LPARAM)&n);
    RECT c;
    NavRect(cur, &c);
    long cx = (c.left + c.right) / 2, cy = (c.top + c.bottom) / 2;
    HWND best = NULL;
    long bestScore = 0x7FFFFFFF;
    for (size_t i = 0; i < n.items.size(); i++) {
        HWND h = n.items[i];
        if (h == cur) continue;
        RECT r;
        NavRect(h, &r);
        long rx = (r.left + r.right) / 2, ry = (r.top + r.bottom) / 2, gap, side;
        if (dir == 0) {
            if (ry >= cy - 4) continue;
            gap = c.top - r.bottom; side = NavGap(c.left, c.right, r.left, r.right);
        } else if (dir == 2) {
            if (ry <= cy + 4) continue;
            gap = r.top - c.bottom; side = NavGap(c.left, c.right, r.left, r.right);
        } else if (dir == 1) {
            if (rx >= cx - 4) continue;
            gap = c.left - r.right; side = NavGap(c.top, c.bottom, r.top, r.bottom);
        } else {
            if (rx <= cx + 4) continue;
            gap = r.left - c.right; side = NavGap(c.top, c.bottom, r.top, r.bottom);
        }
        if ((dir == 1 || dir == 3) && side > 0) continue;   // left / right stays on the same row
        if (gap < 0) gap = 0;
        long score = gap * 4 + side;
        if (score < bestScore) { bestScore = score; best = h; }
    }
    if (!best) return;
    int id = GetDlgCtrlID(best);
    if (dir == 0 && g_settings == parent && id >= ID_TAB && id < ID_TAB + TABS)
        best = GetDlgItem(parent, ID_TAB + g_tab);      // moving up into the tab row lands on the active tab
    SetFocus(best);
}
static void ComboStep(HWND c, int delta) {
    int n = ComboBox_GetCurSel(c) + delta;
    if (n >= 0 && n < ComboBox_GetCount(c)) ComboBox_SetCurSel(c, n);
}

// Closes an open dropdown and then applies the selection, so closing the list cannot change it.
static void ComboClose(HWND c, int sel) {
    SendMessageW(c, CB_SHOWDROPDOWN, FALSE, 0);
    if (sel >= 0) ComboBox_SetCurSel(c, sel);
}

static void NavTick() {
    if (g_launching) { g_navPrimed = false; return; }       // the game is starting or running: leave the pad alone
    static bool present[16];
    static DWORD lastScan, prevB, prevD, ignoreD, heldSince[4], lastFire[4];
    HWND fg = GetForegroundWindow();
    DWORD pid = 0;
    if (fg) GetWindowThreadProcessId(fg, &pid);
    if (!fg || pid != GetCurrentProcessId()) { g_navPrimed = false; return; }     // game or another app has the focus

    DWORD now = GetTickCount(), b = 0, d = 0;
    bool rescan = !g_navPrimed || now - lastScan >= 1000;   // controllers that were not there are looked for once a second
    if (rescan) lastScan = now;
    for (int i = 0; i < 16; i++) {
        if (!rescan && !present[i]) continue;
        DWORD pb = 0, pd = 0;
        present[i] = ReadPad(i, &pb, &pd);
        if (present[i]) { b |= pb; d |= pd; }
    }
    if (!g_navPrimed) {                                     // start from the current state, so a held button does nothing
        g_navPrimed = true;
        prevB = b; prevD = d;
        ignoreD = d;                                        // a held direction does nothing until released
        return;
    }

    DWORD pressed = b & ~prevB;
    ignoreD &= d;
    int dir = -1;                                           // 0 up, 1 left, 2 down, 3 right (same bits as ReadPad)
    for (int k = 0; k < 4; k++) {
        DWORD bit = 1u << k;
        if (!(d & bit) || (ignoreD & bit)) continue;
        if (!(prevD & bit)) {
            heldSince[k] = lastFire[k] = now;
            if (dir < 0) dir = k;
        } else if (now - heldSince[k] > 400 && now - lastFire[k] > 110) {     // auto-repeat
            lastFire[k] = now;
            if (dir < 0) dir = k;
        }
    }
    prevB = b; prevD = d;
    if (g_capture >= 0 || (!pressed && dir < 0)) return;

    HWND target = g_settings ? g_settings : g_main;
    if (fg != target) {                                     // a message box is open: any confirm / back button closes it
        if (pressed & (g_navOK | g_navCancel)) PostMessageW(fg, WM_COMMAND, IDOK, 0);
        return;
    }
    SendMessageW(target, WM_CHANGEUISTATE, MAKEWPARAM(UIS_CLEAR, UISF_HIDEFOCUS), 0);   // show the focus mark

    HWND cur = GetFocus();
    if (!cur || cur == target || GetParent(cur) != target || !IsWindowVisible(cur)) {
        SetFocus(g_settings ? GetDlgItem(g_settings, ID_TAB + g_tab) : GetDlgItem(g_main, ID_PLAY));
        return;
    }
    bool combo = IsCombo(cur), dropped = combo && SendMessageW(cur, CB_GETDROPPEDSTATE, 0, 0);

    if (g_settings && !dropped && (pressed & (g_navPrevTab | g_navNextTab))) {
        int t = (g_tab + ((pressed & g_navNextTab) ? 1 : TABS - 1)) % TABS;
        HWND tab = GetDlgItem(g_settings, ID_TAB + t);
        SendMessageW(g_settings, WM_COMMAND, MAKEWPARAM(ID_TAB + t, BN_CLICKED), (LPARAM)tab);
        SetFocus(tab);
        return;
    }
    if (pressed & g_navOK) {
        if (dropped) ComboClose(cur, ComboBox_GetCurSel(cur));          // confirm the highlighted entry
        else if (combo) SendMessageW(cur, CB_SHOWDROPDOWN, TRUE, 0);
        else SendMessageW(cur, BM_CLICK, 0, 0);            // may start the game, open Settings or quit: touch nothing after it
        return;
    }
    if (pressed & g_navCancel) {
        if (dropped) ComboClose(cur, g_comboOrig);                      // keep the previous entry
        else if (g_settings) PostMessageW(g_settings, WM_COMMAND, IDCANCEL, 0);
        return;
    }
    if (dir < 0) return;
    if (dropped) {
        if (dir == 0 || dir == 2) ComboStep(cur, dir == 0 ? -1 : 1);
    } else if (combo && (dir == 1 || dir == 3)) {
        ComboStep(cur, dir == 1 ? -1 : 1);                  // left / right changes a closed combo box
    } else {
        MoveFocus(target, cur, dir);
    }
}

// ----- Main Window -----
static void DrawButton(const DRAWITEMSTRUCT* d) {
    bool down = (d->itemState & ODS_SELECTED) != 0, focus = (d->itemState & ODS_FOCUS) != 0;
    FillRectColor(d->hDC, d->rcItem, down ? RGB(70, 80, 110) : RGB(28, 28, 32));
    FrameColor(d->hDC, d->rcItem, focus ? RGB(130, 200, 190) : RGB(100, 100, 110));
    wchar_t text[64];
    GetWindowTextW(d->hwndItem, text, 64);
    SetBkMode(d->hDC, TRANSPARENT);
    SetTextColor(d->hDC, RGB(240, 240, 240));
    HGDIOBJ old = SelectObject(d->hDC, d->CtlID == ID_PLAY ? g_big : g_font);
    RECT r = d->rcItem;
    DrawTextW(d->hDC, text, -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    SelectObject(d->hDC, old);
}

static LRESULT CALLBACK MainProc(HWND w, UINT m, WPARAM wp, LPARAM lp) {
    switch (m) {
    case WM_CREATE:
        Add(w, L"BUTTON", L"PLAY", BS_OWNERDRAW | WS_TABSTOP, 345, 225, 275, 58, ID_PLAY);
        Add(w, L"BUTTON", L"SETTINGS", BS_OWNERDRAW | WS_TABSTOP, 345, 296, 275, 44, ID_SETTINGS);
        Add(w, L"BUTTON", L"QUIT", BS_OWNERDRAW | WS_TABSTOP, 345, 348, 275, 44, ID_QUIT);
        return 0;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(w, &ps);
        RECT r;
        GetClientRect(w, &r);
        if (g_bg) {
            Gdiplus::Graphics g(dc);
            g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
            g.DrawImage(g_bg, 0, 0, r.right, r.bottom);
        } else {
            FillRect(dc, &r, (HBRUSH)GetStockObject(BLACK_BRUSH));
            SetBkMode(dc, TRANSPARENT);
            SetTextColor(dc, RGB(235, 235, 235));
            HGDIOBJ old = SelectObject(dc, g_title);
            RECT t = { 0, 80, r.right, 160 };
            DrawTextW(dc, L"FINAL FANTASY VII", -1, &t, DT_CENTER | DT_SINGLELINE);
            SelectObject(dc, old);
        }
        EndPaint(w, &ps);
        return 0;
    }
    case WM_DRAWITEM: DrawButton((const DRAWITEMSTRUCT*)lp); return TRUE;
    case WM_TIMER:
        if (wp == 2) NavTick();
        else if (wp == 3) SwitchToGame();
        else if (wp == 4) ApplyBorderless();
        return 0;
    case WM_GAME_STARTED:
        g_gamePid = (DWORD)wp;
        g_gameStart = GetTickCount();
        g_focusTries = 0;
        SetTimer(w, 3, 100, NULL);
        if (g_makeBorderless) SetTimer(w, 4, 200, NULL);
        return 0;
    case WM_COMMAND:
        if (LOWORD(wp) == ID_PLAY) Play();
        else if (LOWORD(wp) == ID_SETTINGS && !g_settings) {
            if (!LoadInput()) {
                MessageBoxW(w, L"ff7input.cfg has an unexpected size or cannot be read. It was left unchanged.",
                            L"FF7 Launcher", MB_ICONERROR);
                return 0;
            }
            memcpy(g_edit, g_input, CFG_SIZE);
            LoadVideo();
            HWND s = CreateSized(L"FF7Settings", L"Settings", WS_POPUP | WS_CAPTION | WS_SYSMENU, 650, 500, w);
            EnableWindow(w, FALSE);
            ShowWindow(s, SW_SHOW);
        } else if (LOWORD(wp) == ID_QUIT || LOWORD(wp) == IDCANCEL) DestroyWindow(w);
        return 0;
    case WM_GAME_DONE:
        g_launching = false;
        KillTimer(w, 3);
        KillTimer(w, 4);
        if (g_error.empty() && !g_cfg.returnAfterGame) DestroyWindow(w);
        else {
            ShowWindow(w, SW_RESTORE);
            TakeForeground(w);
            SetFocus(GetDlgItem(w, ID_PLAY));
            if (!g_error.empty()) MessageBoxW(w, g_error.c_str(), L"FF7 Launcher", MB_ICONERROR);
        }
        return 0;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(w, m, wp, lp);
}

static HFONT Font(int h, int weight) {
    return CreateFontW(-h, 0, 0, 0, weight, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
}

// launcher_bg.png / .jpg / .bmp next to the exe (or in the game folder), else an embedded RCDATA 101.
static Gdiplus::Image* ImageFromBytes(const void* data, size_t size) {
    IStream* stream = SHCreateMemStream((const BYTE*)data, (UINT)size);     // copies the bytes
    if (!stream) return NULL;
    Gdiplus::Image* img = Gdiplus::Image::FromStream(stream);               // the stream must outlive the image
    if (!img || img->GetLastStatus() != Gdiplus::Ok) {
        delete img;
        stream->Release();
        return NULL;
    }
    return img;
}
static Gdiplus::Image* LoadBackground() {
    static const wchar_t* NAMES[] = { L"launcher_bg.png", L"launcher_bg.jpg", L"launcher_bg.bmp" };
    for (int i = 0; i < 3; i++) {
        wstring p = g_dir + L"\\" + NAMES[i];
        HANDLE f = CreateFileW(p.c_str(), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        if (f == INVALID_HANDLE_VALUE) continue;
        DWORD size = GetFileSize(f, NULL), got = 0;
        std::vector<BYTE> buf(size ? size : 1);
        BOOL ok = size && ReadFile(f, &buf[0], size, &got, NULL) && got == size;
        CloseHandle(f);
        if (!ok) continue;
        Gdiplus::Image* img = ImageFromBytes(&buf[0], size);
        if (img) return img;
    }
    HRSRC res = FindResourceW(g_inst, MAKEINTRESOURCEW(101), MAKEINTRESOURCEW(10));  // 10 = RCDATA, IDs are listed in app.rc
    if (res) {
        HGLOBAL mem = LoadResource(g_inst, res);
        if (mem) {
            Gdiplus::Image* img = ImageFromBytes(LockResource(mem), SizeofResource(g_inst, res));
            if (img) return img;
        }
    }
    return NULL;
}

// FF7.ico next to the exe if present, else the standard application icon.
static HICON LoadAppIcon(int cx, int cy) {
    HICON icon = (HICON)LoadImageW(NULL, (g_dir + L"\\FF7.ico").c_str(), IMAGE_ICON, cx, cy, LR_LOADFROMFILE);
    return icon ? icon : LoadIcon(NULL, IDI_APPLICATION);
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, PWSTR, int show) {
    g_inst = inst;
    HANDLE once = CreateMutexW(NULL, TRUE, L"ff7_offlineLauncherOnlyInstance");
    if (once && GetLastError() == ERROR_ALREADY_EXISTS) return 0;
    SetProcessDPIAware();

    wchar_t path[MAX_PATH];
    GetModuleFileNameW(NULL, path, MAX_PATH);
    g_dir = path;
    g_dir.erase(g_dir.find_last_of(L'\\'));
    SetCurrentDirectoryW(g_dir.c_str());
    g_ini = g_dir + L"\\FF7AltLauncher.ini";
    LoadConfig();
    LoadVideo();

    CoInitialize(NULL);
    INITCOMMONCONTROLSEX icc = { sizeof(icc), ICC_BAR_CLASSES | ICC_STANDARD_CLASSES };
    InitCommonControlsEx(&icc);
    Gdiplus::GdiplusStartupInput gsi;
    ULONG_PTR token = 0;
    Gdiplus::GdiplusStartup(&token, &gsi, NULL);
    g_bg = LoadBackground();
    g_font = Font(15, FW_NORMAL);
    g_big = Font(26, FW_BOLD);
    g_title = Font(44, FW_BOLD);
    g_bgBrush = CreateSolidBrush(C_BG);

    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.hInstance = inst;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hIcon = LoadAppIcon(GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON));
    wc.hIconSm = LoadAppIcon(GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON));
    wc.lpfnWndProc = MainProc;
    wc.lpszClassName = L"FF7Launcher";
    RegisterClassExW(&wc);
    wc.lpfnWndProc = SettingsProc;
    wc.lpszClassName = L"FF7Settings";
    RegisterClassExW(&wc);

    g_main = CreateSized(L"FF7Launcher", L"FINAL FANTASY VII Launcher",
                         WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN, 650, 500, NULL);
    ShowWindow(g_main, show);
    SetFocus(GetDlgItem(g_main, ID_PLAY));
    UpdateNavMap();
    SetTimer(g_main, 2, 30, NULL);          // controller navigation (NavTick)

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        if (CaptureKey(msg)) continue;
        HWND dlg = g_settings ? g_settings : g_main;
        if (!IsDialogMessageW(dlg, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }

    delete g_bg;
    DeleteObject(g_bgBrush);
    Gdiplus::GdiplusShutdown(token);
    CoUninitialize();
    return 0;
}