// FF8 Alt Launcher for FINAL FANTASY VIII Steam 2013 release.
// License: GPL-3.0-or-later.
//
// Build (MVSC - x86 Native Tools Command Prompt):
//     cl /EHsc /O2 /utf-8 ff8_main.cpp /Fe:FF8_Launcher.exe /link /SUBSYSTEM:WINDOWS
//
// Build (MinGW-W64 g++):
//     g++ -O2 -municode -mwindows -static ff8_main.cpp -o ff8_launcher.exe -lgdiplus -lcomctl32 -lshlwapi -lwinmm -lole32 -luuid -lshell32 -ladvapi32 -lgdi32 -luser32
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
#define DIRECTINPUT_VERSION 0x0700
#include <dinput.h>
#include <tlhelp32.h>
#include <shlwapi.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include <string>
#include <vector>

#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "uuid.lib")
#pragma comment(lib, "dinput8.lib")
#pragma comment(lib, "dxguid.lib")
#pragma comment(lib, "shlwapi.lib")
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "gdiplus.lib")

using std::wstring;

// Text the original launcher hands to the game (message 14), in id order.
// Ids 23..166 are key names; their DirectInput codes are in KEY_TEXT_CODES.
static const int FIRST_KEY_TEXT = 23, LAST_KEY_TEXT = 166, TEXTS = 169;
static const wchar_t* GAME_TEXT[TEXTS] = {
    L"Achievement Unlocked", L"Failed to sync the saves with the cloud", L"Saves have been synced with the cloud", L"Your saves are being synchronized, please wait.",
    L"Do you want to quit the game ?", L"Yes", L"No", L"Keyboard",
    L"To exit the game press 'Escape' and select 'Quit'", L"Select", L"Cancel", L"Menu",
    L"Up", L"Left", L"Right", L"Down",
    L"Pause", L"Card game", L"Rotation left", L"Rotation right",
    L"Switch POV", L"Escape Battle", L"Toggle", L"DIK_ESCAPE",
    L"DIK_1", L"DIK_2", L"DIK_3", L"DIK_4",
    L"DIK_5", L"DIK_6", L"DIK_7", L"DIK_8",
    L"DIK_9", L"DIK_0", L"DIK_MINUS", L"DIK_EQUALS",
    L"DIK_BACK", L"DIK_TAB", L"DIK_Q", L"DIK_W",
    L"DIK_E", L"DIK_R", L"DIK_T", L"DIK_Y",
    L"DIK_U", L"DIK_I", L"DIK_O", L"DIK_P",
    L"DIK_LBRACKET", L"DIK_RBRACKET", L"DIK_RETURN", L"DIK_LCONTROL",
    L"DIK_A", L"DIK_S", L"DIK_D", L"DIK_F",
    L"DIK_G", L"DIK_H", L"DIK_J", L"DIK_K",
    L"DIK_L", L"DIK_SEMICOLON", L"DIK_APOSTROPHE", L"DIK_GRAVE",
    L"DIK_LSHIFT", L"DIK_BACKSLASH", L"DIK_Z", L"DIK_X",
    L"DIK_C", L"DIK_V", L"DIK_B", L"DIK_N",
    L"DIK_M", L"DIK_COMMA", L"DIK_PERIOD", L"DIK_SLASH",
    L"DIK_RSHIFT", L"DIK_MULTIPLY", L"DIK_LMENU", L"DIK_SPACE",
    L"DIK_CAPITAL", L"DIK_F1", L"DIK_F2", L"DIK_F3",
    L"DIK_F4", L"DIK_F5", L"DIK_F6", L"DIK_F7",
    L"DIK_F8", L"DIK_F9", L"DIK_F10", L"DIK_NUMLOCK",
    L"DIK_SCROLL", L"DIK_NUMPAD7", L"DIK_NUMPAD8", L"DIK_NUMPAD9",
    L"DIK_SUBTRACT", L"DIK_NUMPAD4", L"DIK_NUMPAD5", L"DIK_NUMPAD6",
    L"DIK_ADD", L"DIK_NUMPAD1", L"DIK_NUMPAD2", L"DIK_NUMPAD3",
    L"DIK_NUMPAD0", L"DIK_DECIMAL", L"DIK_OEM_102", L"DIK_F11",
    L"DIK_F12", L"DIK_F13", L"DIK_F14", L"DIK_F15",
    L"DIK_KANA", L"DIK_ABNT_C1", L"DIK_CONVERT", L"DIK_NOCONVERT",
    L"DIK_YEN", L"DIK_ABNT_C2", L"DIK_NUMPADEQUALS", L"DIK_PREVTRACK",
    L"DIK_AT", L"DIK_COLON", L"DIK_UNDERLINE", L"DIK_KANJI",
    L"DIK_STOP", L"DIK_AX", L"DIK_UNLABELED", L"DIK_NEXTTRACK",
    L"DIK_NUMPADENTER", L"DIK_RCONTROL", L"DIK_MUTE", L"DIK_CALCULATOR",
    L"DIK_PLAYPAUSE", L"DIK_MEDIASTOP", L"DIK_VOLUMEDOWN", L"DIK_VOLUMEUP",
    L"DIK_WEBHOME", L"DIK_NUMPADCOMMA", L"DIK_DIVIDE", L"DIK_SYSRQ",
    L"DIK_RMENU", L"DIK_PAUSE", L"DIK_HOME", L"DIK_UP",
    L"DIK_PRIOR", L"DIK_LEFT", L"DIK_RIGHT", L"DIK_END",
    L"DIK_DOWN", L"DIK_NEXT", L"DIK_INSERT", L"DIK_DELETE",
    L"DIK_LWIN", L"DIK_RWIN", L"DIK_APPS", L"DIK_POWER",
    L"DIK_SLEEP", L"DIK_WAKE", L"DIK_WEBSEARCH", L"DIK_WEBFAVORITES",
    L"DIK_WEBREFRESH", L"DIK_WEBSTOP", L"DIK_WEBFORWARD", L"DIK_WEBBACK",
    L"DIK_MYCOMPUTER", L"DIK_MAIL", L"DIK_MEDIASELECT", L"Do you want to AP Max ?",
    L"Do you want to Magic Max ?",
};
static const uint8_t KEY_TEXT_CODES[144] = {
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

enum { ID_PLAY = 100, ID_SETTINGS, ID_QUIT, ID_CONTROLS, ID_CHOCOBO,
       ID_LANG = 200, ID_FULL, ID_RES, ID_ASPECT, ID_LINEAR, ID_ORIGINAL,
       ID_VSYNC, ID_PAUSE, ID_SAVEDIR };
#define WM_GAME_DONE (WM_APP + 1)

static const int LANG_COUNT = 5;
static const wchar_t* LANGS[] = { L"en", L"fr", L"de", L"es", L"it" };
static const wchar_t* LANG_NAMES[] = { L"English", L"Fran?ais", L"Deutsch", L"Espa?ol", L"Italiano" };

struct Config {
    wstring lang, saveDir;
    int width, height, refresh, fullscreen, vsync, aspect, linear, original, pause, skipPrompt, returnAfterGame;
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
    PWSTR p = NULL;
    wstring r = g_dir;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Documents, 0, NULL, &p)))
        r = wstring(p) + L"\\Square Enix\\FINAL FANTASY VIII Steam";
    CoTaskMemFree(p);
    return r;
}
static unsigned long long NewestSave(const wstring& dir) {
    WIN32_FIND_DATAW f;
    unsigned long long best = 0;
    HANDLE h = FindFirstFileW((dir + L"\\*.ff8").c_str(), &f);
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
    return v;
}
static wstring ResolveSaveDir() {
    if (!g_cfg.saveDir.empty() && IsDir(g_cfg.saveDir)) return g_cfg.saveDir;
    std::vector<wstring> v = SaveDirs();
    if (v.empty()) return DocDir() + L"\\user_0";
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

// Video settings live in ff8video.cfg (little-endian dwords: width, height, refresh, fullscreen,
// vsync, aspect, linear, original, and the launcher's own pause flag), not in the ini.
static void LoadVideoCfg() {
    uint32_t v[9] = {};
    size_t n = 0;
    bool ok = false;
    wstring path = DocDir() + L"\\ff8video.cfg";
    unsigned long long size = FileSize(path);
    if (size == 32 || size == 36) {         // 36 bytes when the launcher's pause flag is present
        n = (size_t)(size / 4);
        FILE* f = _wfopen(path.c_str(), L"rb");
        if (f) { ok = fread(v, 4, n, f) == n; fclose(f); }
    }
    if (ok) {
        g_cfg.width = (int)v[0];
        g_cfg.height = (int)v[1];
        g_cfg.refresh = (int)v[2];
        g_cfg.fullscreen = v[3] != 0;
        g_cfg.vsync = v[4] != 0;
        g_cfg.aspect = v[5] != 0;
        g_cfg.linear = v[6] != 0;
        g_cfg.original = v[7] != 0;
        g_cfg.pause = n > 8 ? v[8] != 0 : IniInt(L"PauseInBackground", 0);
    } else {    // no usable cfg yet: take over values from an older ini once
        g_cfg.width = IniInt(L"Width", 0);
        g_cfg.height = IniInt(L"Height", 0);
        g_cfg.refresh = IniInt(L"RefreshRate", 0);
        g_cfg.fullscreen = IniInt(L"Fullscreen", 0);
        g_cfg.vsync = IniInt(L"VSync", 1);
        g_cfg.aspect = IniInt(L"KeepAspectRatio", 1);
        g_cfg.linear = IniInt(L"LinearFiltering", 0);
        g_cfg.original = IniInt(L"OriginalMode", 0);
        g_cfg.pause = IniInt(L"PauseInBackground", 0);
    }
}

static void LoadConfig() {
    g_cfg.lang = IniStr(L"Language", L"en");
    g_cfg.skipPrompt = IniInt(L"SkipKeyboardPrompt", 1);
    g_cfg.returnAfterGame = IniInt(L"ReturnToLauncher", 1);
    g_cfg.saveDir = IniStr(L"SaveDir", L"");
    LoadVideoCfg();
}
static void SaveConfig() {
    IniSet(L"Language", g_cfg.lang);
    IniSet(L"SkipKeyboardPrompt", g_cfg.skipPrompt);
    IniSet(L"ReturnToLauncher", g_cfg.returnAfterGame);
    IniSet(L"SaveDir", g_cfg.saveDir);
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
    // Nine little-endian dwords. The driver reads the first eight; the ninth is the launcher's.
    uint32_t video[9] = { w, h, r, (uint32_t)g_cfg.fullscreen, (uint32_t)g_cfg.vsync, (uint32_t)g_cfg.aspect,
                          (uint32_t)g_cfg.linear, (uint32_t)g_cfg.original, (uint32_t)g_cfg.pause };
    return WriteDwords(doc + L"\\ff8video.cfg", video, 9);
}

// ----- Controls (ff8input.cfg) -----
// A text file: "Keyboard", 14 numbered lines, "Joystick", 14 numbered lines.
// Keyboard values are DirectInput codes. Joystick values are 224 + button index,
// and 252..255 for up, down, left and right.
static const int ACTIONS = 14;
static const char* CFG_NAMES[ACTIONS] = { "Select", "Exit", "Misc", "Menu", "Toggle", "Trigger", "RotLt",
    "RotRt", "Start", "Select", "Up", "Down", "Left", "Right" };
static const wchar_t* ACTION_NAMES[ACTIONS] = { L"Menu", L"Select", L"Card game", L"Cancel", L"Rotation left", L"Rotation right",
    L"Escape battle", L"Switch POV", L"Pause", L"Toggle display", L"Up", L"Down", L"Left", L"Right" };
static const int UI_ORDER[ACTIONS] = { 1, 3, 0, 8, 2, 4, 5, 7, 6, 9, 10, 11, 12, 13 };
static const uint8_t KEY_DEF[ACTIONS] = { 47, 45, 31, 46, 35, 34, 32, 33, 30, 36, 200, 208, 203, 205 };
static const uint8_t JOY_DEF[ACTIONS] = { 226, 225, 224, 227, 228, 229, 230, 231, 232, 233, 252, 253, 254, 255 };
static const int JOY_SLOT[ACTIONS] = { 0, 1, 2, 3, 4, 5, 6, 7, 9, 8, 10, 11, 12, 13 };
struct Input { uint8_t key[ACTIONS], joy[ACTIONS]; };

static HWND g_controls;
static Input g_edit;
static int g_capture = -1;          // button id being captured, or -1
static DWORD g_captureStart, g_baseButtons[16], g_baseDirs[16];

static wstring InputPath() { return DocDir() + L"\\ff8input.cfg"; }

static void DefaultInput(Input& in) {
    memcpy(in.key, KEY_DEF, ACTIONS);
    memcpy(in.joy, JOY_DEF, ACTIONS);
}
static bool LoadInput(Input& in) {
    DefaultInput(in);
    if (!Exists(InputPath())) return true;
    FILE* f = _wfopen(InputPath().c_str(), L"rb");
    if (!f) return false;
    char line[128];
    uint8_t* section = NULL;
    int found = 0;
    while (fgets(line, sizeof(line), f)) {
        if (!strncmp(line, "Keyboard", 8)) section = in.key;
        else if (!strncmp(line, "Joystick", 8)) section = in.joy;
        else if (section) {
            int n = 0, value = 0;
            char name[32];
            if (sscanf(line, "%d. \"%31[^\"]\" %d", &n, name, &value) == 3 && n >= 1 && n <= ACTIONS &&
                value >= 0 && value <= 255) { section[n - 1] = (uint8_t)value; found++; }
        }
    }
    fclose(f);
    return found == ACTIONS * 2;
}
static bool SaveInput(const Input& in) {
    wstring path = InputPath();
    SHCreateDirectoryExW(NULL, DocDir().c_str(), NULL);
    CopyFileW(path.c_str(), (path + L".bak").c_str(), TRUE);    // keeps the first backup only
    FILE* f = _wfopen(path.c_str(), L"wb");
    if (!f) return false;
    for (int s = 0; s < 2; s++) {
        fputs(s ? "Joystick\n" : "Keyboard\n", f);
        for (int i = 0; i < ACTIONS; i++) {
            char quoted[16];
            snprintf(quoted, sizeof(quoted), "\"%s\"", CFG_NAMES[i]);
            fprintf(f, "%d. %-*s%d\n", i + 1, i < 9 ? 11 : 10, quoted, s ? in.joy[i] : in.key[i]);
        }
    }
    bool ok = !ferror(f);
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
    if (v == 252) return L"Up";
    if (v == 253) return L"Down";
    if (v == 254) return L"Left";
    if (v == 255) return L"Right";
    if (v >= 224 && v < 252) return L"Button " + std::to_wstring(v - 223);
    return L"-";
}

// Buttons: ID_KEY+action and ID_JOY+action.
enum { ID_KEY = 300, ID_JOY = 330, ID_DEF_KEY = 360, ID_DEF_JOY, ID_STATUS, ID_ESC_KEY, ID_ESC_JOY };

static void RefreshControls(HWND w) {
    for (int i = 0; i < ACTIONS; i++) {
        SetDlgItemTextW(w, ID_KEY + i, KeyName(g_edit.key[i]).c_str());
        SetDlgItemTextW(w, ID_JOY + i, JoyName(g_edit.joy[JOY_SLOT[i]]).c_str());
    }
    // "Escape battle" is slot 6 plus the Switch POV slot (7), as in the original launcher.
    SetDlgItemTextW(w, ID_ESC_KEY, (L"+ " + KeyName(g_edit.key[7])).c_str());
    SetDlgItemTextW(w, ID_ESC_JOY, (L"+ " + JoyName(g_edit.joy[7])).c_str());
}
static void ClosePads();
static void EndCapture(const wchar_t* status) {
    if (!g_controls) return;
    KillTimer(g_controls, 1);
    ClosePads();
    g_capture = -1;
    RefreshControls(g_controls);
    SetDlgItemTextW(g_controls, ID_STATUS, status);
}
// Assigns a value; an action that already used it receives the old one.
static void Assign(uint8_t* values, int action, uint8_t value) {
    uint8_t old = values[action];
    for (int i = 0; i < ACTIONS; i++)
        if (i != action && values[i] == value) values[i] = old;
    values[action] = value;
}

// ----- Controller -----
static const int MAX_PADS = 16;
static const int PAD_BUTTONS = 10;      // the original launcher binds buttons 1..10 (224..233)
typedef HRESULT (WINAPI *CreateExFn)(HINSTANCE, DWORD, REFIID, LPVOID*, LPUNKNOWN);
static IDirectInput7W* g_di;
static IDirectInputDevice7W* g_pads[MAX_PADS];
static int g_padCount;

static void SetRange(IDirectInputDevice7W* pad, DWORD axis) {
    DIPROPRANGE r = {};
    r.diph.dwSize = sizeof(r);
    r.diph.dwHeaderSize = sizeof(r.diph);
    r.diph.dwHow = DIPH_BYOFFSET;
    r.diph.dwObj = axis;
    r.lMin = -255;
    r.lMax = 255;
    pad->SetProperty(DIPROP_RANGE, &r.diph);
}
static BOOL CALLBACK AddPad(const DIDEVICEINSTANCEW* info, void* window) {
    IDirectInputDevice7W* pad = NULL;
    if (FAILED(g_di->CreateDeviceEx(info->guidInstance, IID_IDirectInputDevice7W, (void**)&pad, NULL))) return DIENUM_CONTINUE;
    if (FAILED(pad->SetDataFormat(&c_dfDIJoystick2)) ||
        FAILED(pad->SetCooperativeLevel((HWND)window, DISCL_BACKGROUND | DISCL_NONEXCLUSIVE))) {
        pad->Release();
        return DIENUM_CONTINUE;
    }
    SetRange(pad, DIJOFS_X);
    SetRange(pad, DIJOFS_Y);
    pad->Acquire();
    g_pads[g_padCount++] = pad;
    return g_padCount < MAX_PADS ? DIENUM_CONTINUE : DIENUM_STOP;
}
static void ClosePads() {
    for (int i = 0; i < g_padCount; i++) {
        g_pads[i]->Unacquire();
        g_pads[i]->Release();
    }
    g_padCount = 0;
}
// Enumerates on every capture, so a controller connected later is found too.
static int OpenPads(HWND w) {
    ClosePads();
    if (!g_di) {
        HMODULE dll = LoadLibraryW(L"dinput.dll");
        CreateExFn create = dll ? (CreateExFn)GetProcAddress(dll, "DirectInputCreateEx") : NULL;
        if (!create || FAILED(create(g_inst, 0x0700, IID_IDirectInput7W, (void**)&g_di, NULL))) {
            g_di = NULL;
            return 0;
        }
    }
    g_di->EnumDevices(DIDEVTYPE_JOYSTICK, AddPad, w, DIEDFL_ATTACHEDONLY);
    return g_padCount;
}
static bool ReadPad(int id, DWORD* buttons, DWORD* dirs) {
    IDirectInputDevice7W* pad = g_pads[id];
    if (FAILED(pad->Poll()) && FAILED(pad->Acquire())) return false;
    DIJOYSTATE2 j = {};
    if (FAILED(pad->GetDeviceState(sizeof(j), &j))) { pad->Acquire(); return false; }
    DWORD b = 0;
    for (int n = 0; n < PAD_BUTTONS; n++) if (j.rgbButtons[n] & 0x80) b |= 1u << n;
    DWORD d = 0;    // bit 0 up, 1 left, 2 down, 3 right
    if (j.lY < -128) d |= 1;
    if (j.lX < -128) d |= 2;
    if (j.lY > 128) d |= 4;
    if (j.lX > 128) d |= 8;
    *buttons = b;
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
        int found = OpenPads(w);
        for (int i = 0; i < found; i++) {
            g_baseButtons[i] = g_baseDirs[i] = 0xFFFFFFFF;     // stays so if this read fails
            ReadPad(i, &g_baseButtons[i], &g_baseDirs[i]);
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
    static const uint8_t DIR_CODE[4] = { 252, 254, 253, 255 };     // up, left, down, right
    for (int i = 0; i < g_padCount; i++) {
        DWORD b, d;
        if (!ReadPad(i, &b, &d)) continue;
        DWORD newB = b & ~g_baseButtons[i], newD = d & ~g_baseDirs[i];
        g_baseButtons[i] &= b;      // once released, an input can be detected again
        g_baseDirs[i] &= d;
        int value = 0;
        for (int n = 0; n < PAD_BUTTONS && !value; n++) if (newB & (1u << n)) value = 224 + n;
        for (int n = 0; n < 4 && !value; n++) if (newD & (1u << n)) value = DIR_CODE[n];
        if (value) {
            Assign(g_edit.joy, JOY_SLOT[g_capture - ID_JOY], (uint8_t)value);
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
        Assign(g_edit.key, g_capture - ID_KEY, (uint8_t)dik);
        EndCapture(L"");
    }
    return true;
}

// ----- Game Launch -----
struct Link {
    HANDLE gameCanRead, gameDidRead, launcherCanRead, launcherDidRead, mapping, process;
    uint8_t* view;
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
static Bytes Str(const wstring& s) { Bytes b; PutStr(b, s); return b; }

static Bytes GameText() {                       // message 14: (id, string) pairs
    Bytes b;
    for (int i = 0; i < TEXTS; i++) {
        wstring t = GAME_TEXT[i];
        if (i >= FIRST_KEY_TEXT && i <= LAST_KEY_TEXT) {
            uint8_t dik = KEY_TEXT_CODES[i - FIRST_KEY_TEXT];
            t = KeyName(dik);
        }
        Put(b, i);
        PutStr(b, t);
    }
    return b;
}
static Bytes ButtonCodes(const Input& in) {     // message 15: 14 key codes in the driver's order
    static const int LINE[ACTIONS] = { 1, 3, 0, 10, 12, 13, 11, 8, 2, 4, 5, 7, 6, 9 };
    Bytes b;
    Put(b, ACTIONS);
    for (int i = 0; i < ACTIONS; i++) Put(b, in.key[LINE[i]]);
    return b;
}
static Bytes NoAchievementText() {              // message 13: 45 x (id, three strings)
    Bytes b;
    for (int i = 0; i < 45; i++) { Put(b, i); Put(b, 0); Put(b, 0); Put(b, 0); }
    return b;
}

// Hands one message to the game, while still acknowledging anything it sends us.
static bool Send(Link& l, uint32_t id, const Bytes& data = Bytes()) {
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

static wstring GameExe(const wchar_t* lang) {
    wstring code = lang;
    CharUpperBuffW(&code[0], (DWORD)code.size());
    return g_dir + L"\\FF8_" + code + L".exe";
}

// ----- Keyboard Prompt Bypass -----
// The stock AF3DN.P keeps a one-time flag byte (initially 1) that makes it show a keyboard
// prompt. Clearing it in the running game equals the one-byte file patch, without touching
// the file. The flag is located by the code that uses it:
//   cmp [flag],bl / je / cmp [mode],bl / je / mov [flag],bl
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
    if (!base || size < 30) return false;

    std::vector<BYTE> img(size);
    SIZE_T got = 0;
    if (!ReadProcessMemory(process, base, &img[0], size, &got) || got < size) return false;

    static const int PAT[30] = { 0x38,0x1D,-1,-1,-1,-1, 0x0F,0x84,-1,-1,-1,-1,
                                 0x38,0x1D,-1,-1,-1,-1, 0x0F,0x84,-1,-1,-1,-1,
                                 0x88,0x1D,-1,-1,-1,-1 };
    for (size_t i = 0; i + 30 <= img.size(); i++) {
        int j = 0;
        while (j < 30 && (PAT[j] < 0 || img[i + j] == PAT[j])) j++;
        if (j < 30 || memcmp(&img[i + 2], &img[i + 26], 4) != 0) continue;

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

static wstring RunGame() {
    wstring exe = GameExe(g_cfg.lang.c_str());
    if (!Exists(exe)) return L"Game executable not found:\n" + exe;
    bool ffnx = FileSize(g_dir + L"\\AF3DN.P") > 1024 * 1024;

    Link l = {};
    wstring err;
    if (!ffnx) {
        if (!WriteGameConfigs()) return L"Could not write ff8video.cfg in:\n" + DocDir();
        l.mapping = CreateFileMappingW(INVALID_HANDLE_VALUE, NULL, PAGE_READWRITE, 0, 0x20000, L"ff8_sharedMemoryWithLauncher");
        if (!l.mapping || GetLastError() == ERROR_ALREADY_EXISTS) {
            if (l.mapping) CloseHandle(l.mapping);
            return L"Another FF8 launcher or game is already running.";
        }
        l.view = (uint8_t*)MapViewOfFile(l.mapping, FILE_MAP_ALL_ACCESS, 0, 0, 0);
        l.gameCanRead = CreateSemaphoreW(NULL, 0, 1, L"ff8_gameCanReadMsgSem");
        l.gameDidRead = CreateSemaphoreW(NULL, 0, 1, L"ff8_gameDidReadMsgSem");
        l.launcherCanRead = CreateSemaphoreW(NULL, 0, 1, L"ff8_launcherCanReadMsgSem");
        l.launcherDidRead = CreateSemaphoreW(NULL, 0, 1, L"ff8_launcherDidReadMsgSem");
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
                wstring save = ResolveSaveDir(), doc = DocDir();
                SHCreateDirectoryExW(NULL, save.c_str(), NULL);
                Input in;
                if (!LoadInput(in)) DefaultInput(in);
                Bytes pause;
                Put(pause, 1);
                Put(pause, g_cfg.pause);
                // Same order as the original launcher; 24 tells the game to continue.
                bool ok = Send(l, 12, Str(L"lang-" + g_cfg.lang)) && Send(l, 14, GameText()) &&
                          Send(l, 15, ButtonCodes(in)) && Send(l, 9, Str(save)) && Send(l, 10, Str(doc)) &&
                          Send(l, 11, Str(g_dir)) && Send(l, 13, NoAchievementText()) &&
                          Send(l, 17, Str(L"FF8 Alt Launcher v0.1.0")) && Send(l, 21) &&
                          Send(l, 23, pause) && Send(l, 24);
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

// ----- Chocobo World -----
static bool g_chocobo;
static DWORD WINAPI ChocoboThread(LPVOID) {
    wstring exe = g_dir + (g_cfg.lang == L"en" ? L"\\Chocobo_EN.exe" : L"\\Chocobo_FR_IT_DE_ES.exe");
    if (!Exists(exe)) exe = g_dir + L"\\Chocobo_EN.exe";      // fall back to the English one
    g_error.clear();
    if (!Exists(exe)) {
        g_error = L"Chocobo World executable not found:\n" + exe;
    } else {
        STARTUPINFOW si = {};
        si.cb = sizeof(si);
        PROCESS_INFORMATION pi = {};
        wstring cmd = L"\"" + exe + L"\"";
        if (!CreateProcessW(exe.c_str(), &cmd[0], NULL, NULL, FALSE, 0, NULL, g_dir.c_str(), &si, &pi)) {
            g_error = L"Could not start Chocobo World (error " + std::to_wstring(GetLastError()) + L").";
        } else {
            CloseHandle(pi.hThread);
            WaitForSingleObject(pi.hProcess, INFINITE);
            CloseHandle(pi.hProcess);
        }
    }
    PostMessageW(g_main, WM_GAME_DONE, 0, 0);
    return 0;
}
static void PlayChocobo() {
    g_chocobo = true;
    ShowWindow(g_main, SW_HIDE);
    HANDLE t = CreateThread(NULL, 0, ChocoboThread, NULL, 0, NULL);
    if (t) CloseHandle(t);
    else { g_chocobo = false; ShowWindow(g_main, SW_SHOW); }
}

static void Play() {
    if (!Exists(InputPath())) {
        Input data;
        DefaultInput(data);
        if (!SaveInput(data)) {
            MessageBoxW(g_main, L"Could not create ff8input.cfg.", L"FF8 Launcher", MB_ICONERROR);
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
static wstring GameExe(const wchar_t* lang);

// Shortens a save folder for display; the full path is kept separately in g_saveDirs.
static std::vector<wstring> g_saveDirs;
static wstring ShortPath(const wstring& p) {
    wstring doc = DocDir();
    const wstring* bases[2] = { &g_dir, &doc };
    const wchar_t* names[2] = { L"Game folder", L"Documents\\..." };
    for (int i = 0; i < 2; i++) {
        const wstring& b = *bases[i];
        if (p.size() > b.size() && _wcsnicmp(p.c_str(), b.c_str(), b.size()) == 0 && p[b.size()] == L'\\')
            return names[i] + p.substr(b.size());
    }
    return p;
}

struct Mode {
    int w, h, hz;
    bool operator==(const Mode& o) const { return w == o.w && h == o.h && hz == o.hz; }
    bool operator<(const Mode& o) const { return w != o.w ? w < o.w : h != o.h ? h < o.h : hz < o.hz; }
};
static std::vector<Mode> g_modes;       // index 0 is "Automatic"; the rest match the combo box rows

static void BuildSettings(HWND w) {
    Add(w, L"STATIC", L"Language", 0, 20, 23, 100, 20, 0);
    HWND lang = Add(w, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP, 130, 20, 260, 200, ID_LANG);
    for (int i = 0; i < LANG_COUNT; i++) {
        if (!Exists(GameExe(LANGS[i]))) continue;
        int n = ComboBox_AddString(lang, LANG_NAMES[i]);
        ComboBox_SetItemData(lang, n, i);
        if (g_cfg.lang == LANGS[i]) ComboBox_SetCurSel(lang, n);
    }

    Add(w, L"STATIC", L"Save folder", 0, 20, 58, 100, 20, 0);
    HWND save = Add(w, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, 130, 55, 260, 200, ID_SAVEDIR);
    ComboBox_AddString(save, L"Automatic (newest save)");
    ComboBox_SetCurSel(save, 0);
    g_saveDirs = SaveDirs();
    for (size_t i = 0; i < g_saveDirs.size(); i++) {
        int n = ComboBox_AddString(save, ShortPath(g_saveDirs[i]).c_str());
        ComboBox_SetItemData(save, n, i);
        if (g_saveDirs[i] == g_cfg.saveDir) ComboBox_SetCurSel(save, n);
    }

    // Resolution and refresh rate are one list: "1920 x 1080 @ 60 Hz".
    Add(w, L"STATIC", L"Display mode", 0, 20, 93, 100, 20, 0);
    HWND res = Add(w, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, 130, 90, 260, 250, ID_RES);
    std::vector<Mode> modes;
    DEVMODEW dm = {};
    dm.dmSize = sizeof(dm);
    for (DWORD i = 0; EnumDisplaySettingsW(NULL, i, &dm); i++) {
        Mode m = { (int)dm.dmPelsWidth, (int)dm.dmPelsHeight, (int)dm.dmDisplayFrequency };
        if (m.w < 640 || m.hz <= 1) continue;                   // 0 and 1 mean "hardware default"
        if (std::find(modes.begin(), modes.end(), m) == modes.end()) modes.push_back(m);
    }
    // Keep a value saved in the config even if the display does not list it (also covers an
    // older ini that has a resolution but no refresh rate).
    Mode cur = { g_cfg.width, g_cfg.height, g_cfg.refresh };
    if ((cur.w || cur.h) && std::find(modes.begin(), modes.end(), cur) == modes.end()) modes.push_back(cur);
    std::sort(modes.begin(), modes.end());

    g_modes.clear();
    Mode automatic = { 0, 0, 0 };
    g_modes.push_back(automatic);
    ComboBox_AddString(res, L"Automatic");
    ComboBox_SetCurSel(res, 0);
    for (size_t i = 0; i < modes.size(); i++) {
        g_modes.push_back(modes[i]);
        wstring label = std::to_wstring(modes[i].w) + L" x " + std::to_wstring(modes[i].h);
        if (modes[i].hz > 1) label += L" @ " + std::to_wstring(modes[i].hz) + L" Hz";
        int n = ComboBox_AddString(res, label.c_str());
        if (modes[i] == cur) ComboBox_SetCurSel(res, n);
    }

    AddCheck(w, L"Fullscreen", 125, ID_FULL, g_cfg.fullscreen);
    AddCheck(w, L"Vertical sync", 150, ID_VSYNC, g_cfg.vsync);
    AddCheck(w, L"Keep 4:3 aspect ratio", 175, ID_ASPECT, g_cfg.aspect);
    AddCheck(w, L"Linear filtering", 200, ID_LINEAR, g_cfg.linear);
    AddCheck(w, L"Original graphics mode", 225, ID_ORIGINAL, g_cfg.original);
    AddCheck(w, L"Pause when in background", 250, ID_PAUSE, g_cfg.pause);

    Add(w, L"BUTTON", L"OK", BS_DEFPUSHBUTTON | WS_TABSTOP, 205, 295, 90, 30, IDOK);
    Add(w, L"BUTTON", L"Cancel", WS_TABSTOP, 300, 295, 90, 30, IDCANCEL);
}

// Saves the launcher ini and immediately writes ff8video.cfg. Returns false if that file
// could not be written, so the window can stay open and report it.
static bool ApplySettings(HWND w) {
    HWND lang = GetDlgItem(w, ID_LANG), res = GetDlgItem(w, ID_RES), save = GetDlgItem(w, ID_SAVEDIR);
    int n = ComboBox_GetCurSel(lang);
    if (n >= 0) g_cfg.lang = LANGS[ComboBox_GetItemData(lang, n)];
    n = ComboBox_GetCurSel(res);
    if (n >= 0 && n < (int)g_modes.size()) {
        g_cfg.width = g_modes[n].w;
        g_cfg.height = g_modes[n].h;
        g_cfg.refresh = g_modes[n].hz;
    }
    n = ComboBox_GetCurSel(save);
    size_t di = n > 0 ? (size_t)ComboBox_GetItemData(save, n) : (size_t)-1;
    if (di < g_saveDirs.size()) g_cfg.saveDir = g_saveDirs[di];     // full path, not the shortened label
    else g_cfg.saveDir.clear();
    g_cfg.fullscreen = IsDlgButtonChecked(w, ID_FULL) == BST_CHECKED;
    g_cfg.aspect = IsDlgButtonChecked(w, ID_ASPECT) == BST_CHECKED;
    g_cfg.linear = IsDlgButtonChecked(w, ID_LINEAR) == BST_CHECKED;
    g_cfg.original = IsDlgButtonChecked(w, ID_ORIGINAL) == BST_CHECKED;
    g_cfg.vsync = IsDlgButtonChecked(w, ID_VSYNC) == BST_CHECKED;
    g_cfg.pause = IsDlgButtonChecked(w, ID_PAUSE) == BST_CHECKED;
    SaveConfig();
    if (!WriteGameConfigs()) {
        MessageBoxW(w, (L"Could not write ff8video.cfg in:\n" + DocDir()).c_str(), L"FF8 Launcher", MB_ICONERROR);
        return false;
    }
    return true;
}

static LRESULT CALLBACK SettingsProc(HWND w, UINT m, WPARAM wp, LPARAM lp) {
    switch (m) {
    case WM_CREATE: BuildSettings(w); return 0;
    case WM_COMMAND:
        if (LOWORD(wp) == IDOK) { if (ApplySettings(w)) DestroyWindow(w); }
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
    for (int row = 0; row < ACTIONS; row++) {
        int i = UI_ORDER[row], y = 38 + row * 28;
        bool esc = (i == 6);
        int bw = esc ? 70 : 150;
        Add(w, L"STATIC", ACTION_NAMES[i], 0, 20, y + 4, 105, 20, 0);
        Add(w, L"BUTTON", L"", WS_TABSTOP, 130, y, bw, 25, ID_KEY + i);
        Add(w, L"BUTTON", L"", WS_TABSTOP, 290, y, bw, 25, ID_JOY + i);
        if (esc) {
            Add(w, L"STATIC", L"", 0, 130 + bw + 6, y + 4, 80, 20, ID_ESC_KEY);
            Add(w, L"STATIC", L"", 0, 290 + bw + 6, y + 4, 80, 20, ID_ESC_JOY);
        }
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
                if (id == ID_DEF_KEY) g_edit.key[i] = KEY_DEF[i];
                else g_edit.joy[i] = JOY_DEF[i];
            }
            EndCapture(L"Defaults restored. Press OK to save.");
        } else if (id == IDOK) {
            if (SaveInput(g_edit)) DestroyWindow(w);
            else MessageBoxW(w, L"Could not save ff8input.cfg.", L"FF8 Launcher", MB_ICONERROR);
        } else if (id == IDCANCEL) DestroyWindow(w);
        return 0;
    }
    case WM_ACTIVATE:
        if (LOWORD(wp) == WA_INACTIVE && g_capture >= 0) EndCapture(L"");
        return 0;
    case WM_CLOSE: DestroyWindow(w); return 0;
    case WM_DESTROY:
        KillTimer(w, 1);
        ClosePads();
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
        Add(w, L"BUTTON", L"PLAY", BS_OWNERDRAW | WS_TABSTOP, 330, 160, 270, 70, ID_PLAY);
        Add(w, L"BUTTON", L"CHOCOBO WORLD", BS_OWNERDRAW | WS_TABSTOP, 330, 235, 270, 42, ID_CHOCOBO);
        Add(w, L"BUTTON", L"SETTINGS", BS_OWNERDRAW | WS_TABSTOP, 330, 282, 270, 42, ID_SETTINGS);
        Add(w, L"BUTTON", L"CONTROLS", BS_OWNERDRAW | WS_TABSTOP, 330, 329, 270, 42, ID_CONTROLS);
        Add(w, L"BUTTON", L"QUIT", BS_OWNERDRAW | WS_TABSTOP, 330, 376, 270, 42, ID_QUIT);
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
            DrawTextW(dc, L"FINAL FANTASY VIII", -1, &t, DT_CENTER | DT_SINGLELINE);
            SelectObject(dc, old);
        }
        EndPaint(w, &ps);
        return 0;
    }
    case WM_DRAWITEM: DrawButton((const DRAWITEMSTRUCT*)lp); return TRUE;
    case WM_COMMAND:
        if (LOWORD(wp) == ID_PLAY) Play();
        else if (LOWORD(wp) == ID_CHOCOBO) PlayChocobo();
        else if (LOWORD(wp) == ID_SETTINGS && !g_settings) {
            g_settings = CreateSized(L"FF8Settings", L"Settings", WS_POPUP | WS_CAPTION | WS_SYSMENU, 410, 340, w);
            EnableWindow(w, FALSE);
            ShowWindow(g_settings, SW_SHOW);
        } else if (LOWORD(wp) == ID_CONTROLS && !g_controls) {
            if (!LoadInput(g_edit)) {
                MessageBoxW(w, L"ff8input.cfg has an unexpected format or cannot be read. It was left unchanged.",
                            L"FF8 Launcher", MB_ICONERROR);
                return 0;
            }
            HWND c = CreateSized(L"FF8Controls", L"Controls", WS_POPUP | WS_CAPTION | WS_SYSMENU, 460, 545, w);
            EnableWindow(w, FALSE);
            ShowWindow(c, SW_SHOW);
        } else if (LOWORD(wp) == ID_QUIT || LOWORD(wp) == IDCANCEL) DestroyWindow(w);
        return 0;
    case WM_GAME_DONE:
        if (g_error.empty() && !g_cfg.returnAfterGame && !g_chocobo) DestroyWindow(w);
        else {
            g_chocobo = false;
            ShowWindow(w, SW_RESTORE);
            SetForegroundWindow(w);
            SetFocus(GetDlgItem(w, ID_PLAY));
            if (!g_error.empty()) MessageBoxW(w, g_error.c_str(), L"FF8 Launcher", MB_ICONERROR);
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

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, PWSTR, int show) {
    g_inst = inst;
    HANDLE once = CreateMutexW(NULL, TRUE, L"ff8_launcherOnlyInstance_local");
    if (once && GetLastError() == ERROR_ALREADY_EXISTS) return 0;
    SetProcessDPIAware();

    wchar_t path[MAX_PATH];
    GetModuleFileNameW(NULL, path, MAX_PATH);
    g_dir = path;
    g_dir.erase(g_dir.find_last_of(L'\\'));
    SetCurrentDirectoryW(g_dir.c_str());
    g_ini = g_dir + L"\\FF8AltLauncher.ini";

    CoInitialize(NULL);
    LoadConfig();
    INITCOMMONCONTROLSEX icc = { sizeof(icc), ICC_STANDARD_CLASSES };
    InitCommonControlsEx(&icc);
    Gdiplus::GdiplusStartupInput gsi;
    ULONG_PTR token = 0;
    Gdiplus::GdiplusStartup(&token, &gsi, NULL);
    // launcher_bg.png next to the exe
    g_bg = Gdiplus::Image::FromFile((g_dir + L"\\launcher_bg.png").c_str());
    if (g_bg && g_bg->GetLastStatus() != Gdiplus::Ok) { delete g_bg; g_bg = NULL; }
    if (!g_bg) g_bg = LoadEmbeddedImage(101);
    g_font = Font(15, FW_NORMAL);
    g_big = Font(26, FW_BOLD);
    g_title = Font(44, FW_BOLD);

    WNDCLASSW wc = {};
    wc.hInstance = inst;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    wc.lpfnWndProc = MainProc;
    wc.lpszClassName = L"FF8Launcher";
    RegisterClassW(&wc);
    wc.lpfnWndProc = SettingsProc;
    wc.lpszClassName = L"FF8Settings";
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    RegisterClassW(&wc);
    wc.lpfnWndProc = ControlsProc;
    wc.lpszClassName = L"FF8Controls";
    RegisterClassW(&wc);

    g_main = CreateSized(L"FF8Launcher", L"FINAL FANTASY VIII Launcher",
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

    if (g_di) g_di->Release();
    delete g_bg;
    Gdiplus::GdiplusShutdown(token);
    CoUninitialize();
    return 0;
}