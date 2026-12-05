// FF7 Alt Launcher for FINAL FANTASY VII Steam 2013 release.
// License: GPL-3.0-or-later.
//
// Build (MVSC - x86 Native Tools Command Prompt):
//     cl /EHsc /O2 /utf-8 ff7_main.cpp /Fe:FF7_Launcher.exe /link /SUBSYSTEM:WINDOWS
//
// Build (MinGW-W64 g++):
//     g++ -O2 -municode -mwindows -static ff7_main.cpp -o ff7_launcher.exe -lgdiplus -lcomctl32 -lshlwapi -lwinmm -lole32 -luuid -lshell32 -ladvapi32 -lgdi32 -luser32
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

enum { ID_PLAY = 100, ID_SETTINGS, ID_QUIT, ID_CONTROLS,
       ID_LANG = 200, ID_FULL, ID_RES, ID_ASPECT, ID_LINEAR, ID_ORIGINAL,
       ID_SFX, ID_MUSIC, ID_SAVEDIR, ID_REFRESH };
#define WM_GAME_DONE (WM_APP + 1)

static const wchar_t* LANGS[] = { L"en", L"fr", L"de", L"es" };
static const wchar_t* LANG_NAMES[] = { L"English", L"Français", L"Deutsch", L"Español" };

struct Config {
    wstring lang, saveDir;
    int width, height, refresh, fullscreen, aspect, linear, original, sfx, music, skipPrompt, returnAfterGame;
};

static HINSTANCE g_inst;
static HWND g_main, g_settings;
static Config g_cfg;
static wstring g_dir, g_ini, g_error;
static Gdiplus::Image* g_bg;
static HFONT g_font, g_big, g_title;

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

// ----- Config -----
static int IniInt(const wchar_t* k, int def) { return (int)GetPrivateProfileIntW(L"Launcher", k, def, g_ini.c_str()); }
static wstring IniStr(const wchar_t* k, const wchar_t* def) {
    wchar_t b[1024];
    GetPrivateProfileStringW(L"Launcher", k, def, b, 1024, g_ini.c_str());
    return b;
}
static void IniSet(const wchar_t* k, const wstring& v) { WritePrivateProfileStringW(L"Launcher", k, v.c_str(), g_ini.c_str()); }
static void IniSet(const wchar_t* k, int v) { IniSet(k, std::to_wstring(v)); }
static int Clamp(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

static void LoadConfig() {
    g_cfg.lang = IniStr(L"Language", L"en");
    g_cfg.skipPrompt = IniInt(L"SkipKeyboardPrompt", 1);
    g_cfg.returnAfterGame = IniInt(L"ReturnToLauncher", 1);
    g_cfg.saveDir = IniStr(L"SaveDir", L"");
    g_cfg.width = IniInt(L"Width", 0);
    g_cfg.height = IniInt(L"Height", 0);
    g_cfg.refresh = IniInt(L"RefreshRate", 0);
    g_cfg.fullscreen = IniInt(L"Fullscreen", 0);
    g_cfg.aspect = IniInt(L"KeepAspectRatio", 1);
    g_cfg.linear = IniInt(L"LinearFiltering", 0);
    g_cfg.original = IniInt(L"OriginalMode", 0);
    g_cfg.sfx = Clamp(IniInt(L"SfxVolume", 100), 0, 100);
    g_cfg.music = Clamp(IniInt(L"MusicVolume", 100), 0, 100);
}
static void SaveConfig() {
    IniSet(L"Language", g_cfg.lang);
    IniSet(L"SkipKeyboardPrompt", g_cfg.skipPrompt);
    IniSet(L"ReturnToLauncher", g_cfg.returnAfterGame);
    IniSet(L"SaveDir", g_cfg.saveDir);
    IniSet(L"Width", g_cfg.width);
    IniSet(L"Height", g_cfg.height);
    IniSet(L"RefreshRate", g_cfg.refresh);
    IniSet(L"Fullscreen", g_cfg.fullscreen);
    IniSet(L"KeepAspectRatio", g_cfg.aspect);
    IniSet(L"LinearFiltering", g_cfg.linear);
    IniSet(L"OriginalMode", g_cfg.original);
    IniSet(L"SfxVolume", g_cfg.sfx);
    IniSet(L"MusicVolume", g_cfg.music);
}

static bool WriteDwords(const wstring& path, const uint32_t* v, size_t n) {
    FILE* f = _wfopen(path.c_str(), L"wb");
    if (!f) return false;
    bool ok = fwrite(v, 4, n, f) == n;
    return fclose(f) == 0 && ok;
}
static bool WriteGameConfigs() {
    wstring doc = DocDir();
    SHCreateDirectoryExW(NULL, doc.c_str(), NULL);
    DEVMODEW dm = {};
    dm.dmSize = sizeof(dm);
    EnumDisplaySettingsW(NULL, ENUM_CURRENT_SETTINGS, &dm);
    uint32_t w = g_cfg.width, h = g_cfg.height, r = g_cfg.refresh;
    if (!w || !h) {
        w = g_cfg.fullscreen ? dm.dmPelsWidth : 640;
        h = g_cfg.fullscreen ? dm.dmPelsHeight : 480;
    }
    if (!r) r = g_cfg.fullscreen ? dm.dmDisplayFrequency : 60;
    uint32_t video[8] = { w, h, r, (uint32_t)g_cfg.fullscreen, 0, (uint32_t)g_cfg.aspect,
                          (uint32_t)g_cfg.linear, (uint32_t)g_cfg.original };
    for (int i = 0; i < 8; i++) video[i] = _byteswap_ulong(video[i]);   // big-endian
    uint32_t sound[2] = { (uint32_t)g_cfg.sfx, (uint32_t)g_cfg.music }; // little-endian
    return WriteDwords(doc + L"\\ff7video.cfg", video, 8) && WriteDwords(doc + L"\\ff7sound.cfg", sound, 2);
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

static HWND g_controls;
static uint8_t g_input[CFG_SIZE], g_edit[CFG_SIZE];
static int g_capture = -1;          // button id being captured, or -1
static DWORD g_captureStart, g_baseButtons[16], g_baseDirs[16];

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

// Buttons: ID_KEY+action and ID_JOY+action.
enum { ID_KEY = 300, ID_JOY = 330, ID_DEF_KEY = 360, ID_DEF_JOY, ID_STATUS };

static void RefreshControls(HWND w) {
    for (int i = 0; i < ACTIONS; i++) {
        SetDlgItemTextW(w, ID_KEY + i, KeyName(Slot(g_edit, KEY_SLOT[i])).c_str());
        SetDlgItemTextW(w, ID_JOY + i, JoyName(Slot(g_edit, JOY_SLOT[i])).c_str());
    }
}
static void EndCapture(const wchar_t* status) {
    if (!g_controls) return;
    KillTimer(g_controls, 1);
    g_capture = -1;
    RefreshControls(g_controls);
    SetDlgItemTextW(g_controls, ID_STATUS, status);
}
// Assigns a value; an action that already used it receives the old one.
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
    if (id >= ID_JOY) {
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
    if (g_capture < ID_JOY) return;
    if (GetTickCount() - g_captureStart > 8000) { EndCapture(L"Timed out."); return; }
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
            Assign(JOY_SLOT, g_capture - ID_JOY, (uint8_t)value);
            EndCapture(L"");
            return;
        }
    }
}
// Called from the message loop so that Tab, Enter, arrows and Alt can be bound too.
static bool CaptureKey(const MSG& m) {
    if (g_capture < 0 || (m.message != WM_KEYDOWN && m.message != WM_SYSKEYDOWN)) return false;
    if (m.wParam == VK_ESCAPE) { EndCapture(L""); return true; }
    if (g_capture >= ID_JOY) return true;
    int dik = (int)((m.lParam >> 16) & 0xFF);
    if (m.lParam & (1 << 24)) dik |= 0x80;
    if (m.wParam == VK_PAUSE) dik = 0xC5;
    if (m.wParam == VK_NUMLOCK) dik = 0x45;
    if (dik & 0x7F) {
        Assign(KEY_SLOT, g_capture - ID_KEY, (uint8_t)dik);
        EndCapture(L"");
    }
    return true;
}

// ----- Game Launch -----
struct Link {
    HANDLE gameCanRead, gameDidRead, launcherCanRead, launcherDidRead, mapping, process;
    uint8_t* view;
};

// ----- Keyboard Prompt Bypass -----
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

// Hands one message to the game, while still acknowledging anything it sends us.
static bool Send(Link& l, uint32_t id, const wstring* text) {
    uint32_t* msg = (uint32_t*)(l.view + 0x10000);
    msg[0] = id;
    if (text) {
        msg[1] = (uint32_t)text->size();
        memcpy(msg + 2, text->data(), text->size() * sizeof(wchar_t));
    }
    ReleaseSemaphore(l.gameCanRead, 1, NULL);
    HANDLE h[3] = { l.gameDidRead, l.launcherCanRead, l.process };
    for (;;) {
        DWORD r = WaitForMultipleObjects(3, h, FALSE, 60000);
        if (r == WAIT_OBJECT_0) return true;
        if (r == WAIT_OBJECT_0 + 1) { ReleaseSemaphore(l.launcherDidRead, 1, NULL); continue; }
        return false;
    }
}

static wstring RunGame() {
    wstring exe = g_dir + L"\\ff7_" + g_cfg.lang + L".exe";
    if (!Exists(exe)) return L"Game executable not found:\n" + exe;
    bool ffnx = FileSize(g_dir + L"\\AF3DN.P") > 1024 * 1024;

    Link l = {};
    wstring err;
    if (!ffnx) {
        if (!WriteGameConfigs()) return L"Could not write ff7video.cfg / ff7sound.cfg in:\n" + DocDir();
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
        if (!CreateProcessW(exe.c_str(), &cmd[0], NULL, NULL, FALSE, 0, NULL, g_dir.c_str(), &si, &pi)) {
            err = L"Could not start the game (error " + std::to_wstring(GetLastError()) + L").";
        } else {
            CloseHandle(pi.hThread);
            l.process = pi.hProcess;
            HANDLE bypass = NULL;
            if (!ffnx && g_cfg.skipPrompt)
                bypass = CreateThread(NULL, 0, PromptBypassThread, l.process, 0, NULL);
            if (!ffnx) {
                wstring lang = L"lang-" + g_cfg.lang, save = ResolveSaveDir(), doc = DocDir(), ver = L"FF7 Alt Launcher v0.1.0";
                SHCreateDirectoryExW(NULL, save.c_str(), NULL);
                bool ok = Send(l, 13, &lang) && Send(l, 10, &save) && Send(l, 11, &doc) &&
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
    ShowWindow(g_main, SW_HIDE);
    HANDLE t = CreateThread(NULL, 0, GameThread, NULL, 0, NULL);
    if (t) CloseHandle(t);
    else ShowWindow(g_main, SW_SHOW);
}

// ----- Settings Window -----
static HWND Add(HWND p, const wchar_t* cls, const wchar_t* text, DWORD style, int x, int y, int w, int h, int id) {
    HWND c = CreateWindowExW(0, cls, text, WS_CHILD | WS_VISIBLE | style, x, y, w, h, p, (HMENU)(INT_PTR)id, g_inst, NULL);
    SendMessageW(c, WM_SETFONT, (WPARAM)g_font, TRUE);
    return c;
}
static void AddCheck(HWND p, const wchar_t* text, int y, int id, int value) {
    Button_SetCheck(Add(p, L"BUTTON", text, BS_AUTOCHECKBOX | WS_TABSTOP, 130, y, 260, 22, id), value ? BST_CHECKED : BST_UNCHECKED);
}
static std::vector<std::pair<int, int>> g_modes;

static void BuildSettings(HWND w) {
    Add(w, L"STATIC", L"Language", 0, 20, 23, 100, 20, 0);
    HWND lang = Add(w, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP, 130, 20, 260, 200, ID_LANG);
    for (int i = 0; i < 4; i++) {
        if (!Exists(g_dir + L"\\ff7_" + LANGS[i] + L".exe")) continue;
        int n = ComboBox_AddString(lang, LANG_NAMES[i]);
        ComboBox_SetItemData(lang, n, i);
        if (g_cfg.lang == LANGS[i]) ComboBox_SetCurSel(lang, n);
    }

    Add(w, L"STATIC", L"Resolution", 0, 20, 58, 100, 20, 0);
    HWND res = Add(w, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, 130, 55, 260, 250, ID_RES);
    g_modes.clear();
    g_modes.push_back(std::make_pair(0, 0));
    ComboBox_AddString(res, L"Automatic");
    ComboBox_SetCurSel(res, 0);
    DEVMODEW dm = {};
    dm.dmSize = sizeof(dm);
    for (DWORD i = 0; EnumDisplaySettingsW(NULL, i, &dm); i++) {
        std::pair<int, int> m((int)dm.dmPelsWidth, (int)dm.dmPelsHeight);
        bool seen = false;
        for (size_t k = 0; k < g_modes.size(); k++) seen = seen || g_modes[k] == m;
        if (seen || m.first < 640) continue;
        g_modes.push_back(m);
        int n = ComboBox_AddString(res, (std::to_wstring(m.first) + L" x " + std::to_wstring(m.second)).c_str());
        if (m.first == g_cfg.width && m.second == g_cfg.height) ComboBox_SetCurSel(res, n);
    }

    Add(w, L"STATIC", L"Refresh rate", 0, 20, 93, 100, 20, 0);
    HWND rate = Add(w, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, 130, 90, 260, 250, ID_REFRESH);
    std::vector<int> rates;
    if (g_cfg.refresh > 1) rates.push_back(g_cfg.refresh);      // keep a value typed into the ini
    dm = DEVMODEW();
    dm.dmSize = sizeof(dm);
    for (DWORD i = 0; EnumDisplaySettingsW(NULL, i, &dm); i++) {
        int hz = (int)dm.dmDisplayFrequency;
        bool seen = hz <= 1;                                    // 0 and 1 mean "hardware default"
        for (size_t k = 0; k < rates.size(); k++) seen = seen || rates[k] == hz;
        if (!seen) rates.push_back(hz);
    }
    for (size_t i = 1; i < rates.size(); i++)                   // ascending order
        for (size_t k = i; k > 0 && rates[k] < rates[k - 1]; k--) {
            int t = rates[k]; rates[k] = rates[k - 1]; rates[k - 1] = t;
        }
    ComboBox_SetItemData(rate, ComboBox_AddString(rate, L"Automatic"), 0);
    ComboBox_SetCurSel(rate, 0);
    for (size_t i = 0; i < rates.size(); i++) {
        int n = ComboBox_AddString(rate, (std::to_wstring(rates[i]) + L" Hz").c_str());
        ComboBox_SetItemData(rate, n, rates[i]);
        if (rates[i] == g_cfg.refresh) ComboBox_SetCurSel(rate, n);
    }

    AddCheck(w, L"Fullscreen", 125, ID_FULL, g_cfg.fullscreen);
    AddCheck(w, L"Keep 4:3 aspect ratio", 150, ID_ASPECT, g_cfg.aspect);
    AddCheck(w, L"Linear filtering", 175, ID_LINEAR, g_cfg.linear);
    AddCheck(w, L"Original graphics mode", 200, ID_ORIGINAL, g_cfg.original);

    const wchar_t* names[2] = { L"SFX volume", L"Music volume" };
    for (int i = 0; i < 2; i++) {
        int y = 235 + i * 40;
        Add(w, L"STATIC", names[i], 0, 20, y + 5, 100, 20, 0);
        HWND t = Add(w, TRACKBAR_CLASSW, L"", TBS_HORZ | TBS_NOTICKS | WS_TABSTOP, 125, y, 270, 30, ID_SFX + i);
        SendMessageW(t, TBM_SETRANGE, TRUE, MAKELPARAM(0, 100));
        SendMessageW(t, TBM_SETPOS, TRUE, i ? g_cfg.music : g_cfg.sfx);
    }

    Add(w, L"STATIC", L"Save folder", 0, 20, 323, 100, 20, 0);
    HWND save = Add(w, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, 130, 320, 260, 200, ID_SAVEDIR);
    SendMessageW(save, CB_SETDROPPEDWIDTH, 560, 0);
    ComboBox_AddString(save, L"Automatic (newest save)");
    ComboBox_SetCurSel(save, 0);
    std::vector<wstring> dirs = SaveDirs();
    for (size_t i = 0; i < dirs.size(); i++) {
        int n = ComboBox_AddString(save, dirs[i].c_str());
        if (dirs[i] == g_cfg.saveDir) ComboBox_SetCurSel(save, n);
    }

    Add(w, L"BUTTON", L"OK", BS_DEFPUSHBUTTON | WS_TABSTOP, 205, 370, 90, 30, IDOK);
    Add(w, L"BUTTON", L"Cancel", WS_TABSTOP, 300, 370, 90, 30, IDCANCEL);
}

static void ApplySettings(HWND w) {
    HWND lang = GetDlgItem(w, ID_LANG), res = GetDlgItem(w, ID_RES), save = GetDlgItem(w, ID_SAVEDIR);
    int n = ComboBox_GetCurSel(lang);
    if (n >= 0) g_cfg.lang = LANGS[ComboBox_GetItemData(lang, n)];
    n = ComboBox_GetCurSel(res);
    if (n >= 0) { g_cfg.width = g_modes[n].first; g_cfg.height = g_modes[n].second; }
    n = ComboBox_GetCurSel(GetDlgItem(w, ID_REFRESH));
    if (n >= 0) g_cfg.refresh = (int)ComboBox_GetItemData(GetDlgItem(w, ID_REFRESH), n);
    n = ComboBox_GetCurSel(save);
    if (n > 0) {
        wchar_t b[1024] = {};
        if (ComboBox_GetLBTextLen(save, n) < 1024) ComboBox_GetLBText(save, n, b);
        g_cfg.saveDir = b;
    } else g_cfg.saveDir.clear();
    g_cfg.fullscreen = IsDlgButtonChecked(w, ID_FULL) == BST_CHECKED;
    g_cfg.aspect = IsDlgButtonChecked(w, ID_ASPECT) == BST_CHECKED;
    g_cfg.linear = IsDlgButtonChecked(w, ID_LINEAR) == BST_CHECKED;
    g_cfg.original = IsDlgButtonChecked(w, ID_ORIGINAL) == BST_CHECKED;
    g_cfg.sfx = (int)SendDlgItemMessageW(w, ID_SFX, TBM_GETPOS, 0, 0);
    g_cfg.music = (int)SendDlgItemMessageW(w, ID_MUSIC, TBM_GETPOS, 0, 0);
    SaveConfig();
}

static LRESULT CALLBACK SettingsProc(HWND w, UINT m, WPARAM wp, LPARAM lp) {
    switch (m) {
    case WM_CREATE: BuildSettings(w); return 0;
    case WM_COMMAND:
        if (LOWORD(wp) == IDOK) { ApplySettings(w); DestroyWindow(w); }
        else if (LOWORD(wp) == IDCANCEL) DestroyWindow(w);
        return 0;
    case WM_CLOSE: DestroyWindow(w); return 0;
    case WM_DESTROY:
        g_settings = NULL;
        EnableWindow(g_main, TRUE);
        SetForegroundWindow(g_main);
        return 0;
    }
    return DefWindowProcW(w, m, wp, lp);
}

static void BuildControls(HWND w) {
    Add(w, L"STATIC", L"Action", 0, 20, 12, 100, 20, 0);
    Add(w, L"STATIC", L"Keyboard", SS_CENTER, 130, 12, 150, 20, 0);
    Add(w, L"STATIC", L"Controller", SS_CENTER, 290, 12, 150, 20, 0);
    for (int i = 0; i < ACTIONS; i++) {
        int y = 38 + i * 28;
        Add(w, L"STATIC", ACTION_NAMES[i], 0, 20, y + 4, 100, 20, 0);
        Add(w, L"BUTTON", L"", WS_TABSTOP, 130, y, 150, 25, ID_KEY + i);
        Add(w, L"BUTTON", L"", WS_TABSTOP, 290, y, 150, 25, ID_JOY + i);
    }
    Add(w, L"BUTTON", L"Default keys", WS_TABSTOP, 130, 438, 150, 28, ID_DEF_KEY);
    Add(w, L"BUTTON", L"Default buttons", WS_TABSTOP, 290, 438, 150, 28, ID_DEF_JOY);
    Add(w, L"STATIC", L"", 0, 20, 476, 420, 20, ID_STATUS);
    Add(w, L"BUTTON", L"OK", BS_DEFPUSHBUTTON | WS_TABSTOP, 255, 502, 90, 30, IDOK);
    Add(w, L"BUTTON", L"Cancel", WS_TABSTOP, 350, 502, 90, 30, IDCANCEL);
    RefreshControls(w);
}

static LRESULT CALLBACK ControlsProc(HWND w, UINT m, WPARAM wp, LPARAM lp) {
    switch (m) {
    case WM_CREATE: g_controls = w; BuildControls(w); return 0;
    case WM_TIMER: PollPad(); return 0;
    case WM_COMMAND: {
        int id = LOWORD(wp);
        if ((id >= ID_KEY && id < ID_KEY + ACTIONS) || (id >= ID_JOY && id < ID_JOY + ACTIONS)) StartCapture(w, id);
        else if (id == ID_DEF_KEY || id == ID_DEF_JOY) {
            for (int i = 0; i < ACTIONS; i++) {
                if (id == ID_DEF_KEY) Slot(g_edit, KEY_SLOT[i]) = KEY_DEF[i];
                else Slot(g_edit, JOY_SLOT[i]) = JOY_DEF[i];
            }
            EndCapture(L"Defaults restored. Press OK to save.");
        } else if (id == IDOK) {
            if (SaveInput(g_edit)) DestroyWindow(w);
            else MessageBoxW(w, L"Could not save ff7input.cfg.", L"FF7 Launcher", MB_ICONERROR);
        } else if (id == IDCANCEL) DestroyWindow(w);
        return 0;
    }
    case WM_ACTIVATE:
        if (LOWORD(wp) == WA_INACTIVE && g_capture >= 0) EndCapture(L"");
        return 0;
    case WM_CLOSE: DestroyWindow(w); return 0;
    case WM_DESTROY:
        KillTimer(w, 1);
        g_capture = -1;
        g_controls = NULL;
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

// ----- Main Window -----
static void DrawButton(const DRAWITEMSTRUCT* d) {
    bool down = (d->itemState & ODS_SELECTED) != 0, focus = (d->itemState & ODS_FOCUS) != 0;
    HBRUSH b = CreateSolidBrush(down ? RGB(70, 80, 110) : RGB(28, 28, 32));
    FillRect(d->hDC, &d->rcItem, b);
    DeleteObject(b);
    b = CreateSolidBrush(focus ? RGB(130, 200, 190) : RGB(100, 100, 110));
    FrameRect(d->hDC, &d->rcItem, b);
    DeleteObject(b);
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
        Add(w, L"BUTTON", L"PLAY", BS_OWNERDRAW | WS_TABSTOP, 330, 195, 270, 70, ID_PLAY);
        Add(w, L"BUTTON", L"SETTINGS", BS_OWNERDRAW | WS_TABSTOP, 330, 270, 270, 42, ID_SETTINGS);
        Add(w, L"BUTTON", L"CONTROLS", BS_OWNERDRAW | WS_TABSTOP, 330, 317, 270, 42, ID_CONTROLS);
        Add(w, L"BUTTON", L"QUIT", BS_OWNERDRAW | WS_TABSTOP, 330, 364, 270, 42, ID_QUIT);
        return 0;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(w, &ps);
        RECT r;
        GetClientRect(w, &r);
        if (g_bg) {
            Gdiplus::Graphics g(dc);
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
    case WM_COMMAND:
        if (LOWORD(wp) == ID_PLAY) Play();
        else if (LOWORD(wp) == ID_SETTINGS && !g_settings) {
            g_settings = CreateSized(L"FF7Settings", L"Settings", WS_POPUP | WS_CAPTION | WS_SYSMENU, 410, 415, w);
            EnableWindow(w, FALSE);
            ShowWindow(g_settings, SW_SHOW);
        } else if (LOWORD(wp) == ID_CONTROLS && !g_controls) {
            if (!LoadInput()) {
                MessageBoxW(w, L"ff7input.cfg has an unexpected size or cannot be read. It was left unchanged.",
                            L"FF7 Launcher", MB_ICONERROR);
                return 0;
            }
            memcpy(g_edit, g_input, CFG_SIZE);
            HWND c = CreateSized(L"FF7Controls", L"Controls", WS_POPUP | WS_CAPTION | WS_SYSMENU, 460, 545, w);
            EnableWindow(w, FALSE);
            ShowWindow(c, SW_SHOW);
        } else if (LOWORD(wp) == ID_QUIT || LOWORD(wp) == IDCANCEL) DestroyWindow(w);
        return 0;
    case WM_GAME_DONE:
        if (g_error.empty() && !g_cfg.returnAfterGame) DestroyWindow(w);
        else {
            ShowWindow(w, SW_RESTORE);
            SetForegroundWindow(w);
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

static Gdiplus::Image* LoadEmbeddedImage(int id) {
    HRSRC res = FindResourceW(g_inst, MAKEINTRESOURCEW(id), MAKEINTRESOURCEW(10));  // 10 = RCDATA
    if (!res) return NULL;
    HGLOBAL mem = LoadResource(g_inst, res);
    if (!mem) return NULL;
    IStream* stream = SHCreateMemStream((const BYTE*)LockResource(mem), SizeofResource(g_inst, res));
    if (!stream) return NULL;
    Gdiplus::Image* img = Gdiplus::Image::FromStream(stream);
    if (img && img->GetLastStatus() != Gdiplus::Ok) { delete img; img = NULL; }
    return img;
}

// Loads launcher_bg.png from the launcher's folder. The file is read into memory
// so it is not left locked on disk while the launcher is running.
static Gdiplus::Image* LoadExternalImage(const wstring& path) {
    HANDLE f = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE) return NULL;
    DWORD size = GetFileSize(f, NULL), got = 0;
    if (size == INVALID_FILE_SIZE || size == 0) { CloseHandle(f); return NULL; }
    std::vector<BYTE> data(size);
    BOOL ok = ReadFile(f, data.data(), size, &got, NULL);
    CloseHandle(f);
    if (!ok || got != size) return NULL;
    IStream* stream = SHCreateMemStream(data.data(), size);   // copies the bytes
    if (!stream) return NULL;
    Gdiplus::Image* img = Gdiplus::Image::FromStream(stream);
    if (img && img->GetLastStatus() != Gdiplus::Ok) { delete img; img = NULL; }
    return img;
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

    CoInitialize(NULL);
    INITCOMMONCONTROLSEX icc = { sizeof(icc), ICC_BAR_CLASSES | ICC_STANDARD_CLASSES };
    InitCommonControlsEx(&icc);
    Gdiplus::GdiplusStartupInput gsi;
    ULONG_PTR token = 0;
    Gdiplus::GdiplusStartup(&token, &gsi, NULL);
    // Prefer an external launcher_bg.png next to the exe; fall back to the embedded
    // resource (IDs are listed in app.rc), and finally to the plain black screen.
    g_bg = LoadExternalImage(g_dir + L"\\launcher_bg.png");
    if (!g_bg) g_bg = LoadEmbeddedImage(101);
    g_font = Font(15, FW_NORMAL);
    g_big = Font(26, FW_BOLD);
    g_title = Font(44, FW_BOLD);

    WNDCLASSW wc = {};
    wc.hInstance = inst;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    wc.lpfnWndProc = MainProc;
    wc.lpszClassName = L"FF7Launcher";
    RegisterClassW(&wc);
    wc.lpfnWndProc = SettingsProc;
    wc.lpszClassName = L"FF7Settings";
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    RegisterClassW(&wc);
    wc.lpfnWndProc = ControlsProc;
    wc.lpszClassName = L"FF7Controls";
    RegisterClassW(&wc);

    g_main = CreateSized(L"FF7Launcher", L"FINAL FANTASY VII Launcher",
                         WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN, 650, 450, NULL);
    ShowWindow(g_main, show);
    SetFocus(GetDlgItem(g_main, ID_PLAY));

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        if (CaptureKey(msg)) continue;
        HWND dlg = g_controls ? g_controls : g_settings ? g_settings : g_main;
        if (!IsDialogMessageW(dlg, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }

    delete g_bg;
    Gdiplus::GdiplusShutdown(token);
    CoUninitialize();
    return 0;
}
