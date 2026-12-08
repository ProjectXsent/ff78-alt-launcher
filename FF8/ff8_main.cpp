// FF8 Alt Launcher - for the FINAL FANTASY VIII Steam 2013 release.
// License: GPL-3.0-or-later.
//
// Build (x86, MSVC):   cl /EHsc /O2 /DUNICODE /D_UNICODE ff8_main.cpp /Fe:FF8_Launcher.exe /link /SUBSYSTEM:WINDOWS
//
// Put the resulting exe next to FF8_EN.exe / AF3DN.P. Optional: launcher_bg.png (650x500)
// next to the exe is used as the main-window background (jpg/bmp or an embedded RCDATA 101 also work).
// Optional: FF8.ico next to the exe (the game folder) is used as the window icon.
//
// LAUNCHER ONLY: Play / Chocobo World / Settings / Quit. No Achievements, Magic Booster or account features.
//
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
#define DIRECTINPUT_VERSION 0x0700
#include <dinput.h>
#include <shlwapi.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wctype.h>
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
#pragma comment(lib, "dinput8.lib")
#pragma comment(lib, "dxguid.lib")
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "gdiplus.lib")

using std::wstring;
using std::string;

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

enum { ID_PLAY = 100, ID_SETTINGS, ID_QUIT, ID_CHOCOBO };
enum { ID_TAB = 500, ID_LANG = 518, ID_SAVEDIR = 519, ID_RES = 520, ID_CHK = 530, ID_KEYBTN = 600, ID_JOYBTN = 630,
       ID_ESCLINK_K = 660, ID_ESCLINK_J, ID_STATUS, ID_DEF_KB, ID_DEF_JS };
#define WM_GAME_DONE (WM_APP + 1)
#define WM_GAME_STARTED (WM_APP + 2)    // wParam = process id of the game / Chocobo World

static const wchar_t* LANGS[] = { L"en", L"fr", L"de", L"es", L"it" };
static const wchar_t* LANG_NAMES[] = { L"English", L"Fran\u00e7ais", L"Deutsch", L"Espa\u00f1ol", L"Italiano" };

struct Config {
    wstring lang, saveDir;
    int width, height, refresh;
    int fullscreen, vsync, aspect, linear, original, pauseBg;
    int borderless;                     // launcher-only (not in ff8video.cfg): the launcher removes the window frame
    int skipPrompt, returnAfterGame, handshake;
};

static HINSTANCE g_inst;
static HWND g_main, g_settings;
static bool g_launching;                // from Play / Chocobo World until the program has exited
static DWORD g_gamePid, g_gameStart, g_gameSeen;   // process id, launch time, when its window first appeared
static Config g_cfg;
static wstring g_dir, g_ini, g_error;
static Gdiplus::Image* g_bg;
static wstring g_bgInfo;           // why the background was not loaded (shown in the window)
static HFONT g_font, g_big, g_title;

// ----- Files -----
static bool Exists(const wstring& p) { return GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES; }
static bool IsDir(const wstring& p) {
    DWORD a = GetFileAttributesW(p.c_str());
    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY);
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
    if (NewestSave(doc) > 0) v.push_back(doc);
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
static wstring GameExe(const wstring& lang) {
    wstring up = lang;
    for (size_t i = 0; i < up.size(); i++) up[i] = (wchar_t)towupper(up[i]);
    return g_dir + L"\\FF8_" + up + L".exe";
}

// ----- Config (ini) -----
static int IniInt(const wchar_t* sec, const wchar_t* k, int def) { return (int)GetPrivateProfileIntW(sec, k, def, g_ini.c_str()); }
static wstring IniStr(const wchar_t* sec, const wchar_t* k, const wchar_t* def) {
    wchar_t b[1024];
    GetPrivateProfileStringW(sec, k, def, b, 1024, g_ini.c_str());
    return b;
}
static void IniSet(const wchar_t* k, const wstring& v) { WritePrivateProfileStringW(L"Launcher", k, v.c_str(), g_ini.c_str()); }
static void IniSet(const wchar_t* k, int v) { IniSet(k, std::to_wstring(v)); }

static void LoadConfig() {
    const wchar_t* L_ = L"Launcher";
    g_cfg.lang = IniStr(L_, L"Language", L"en");
    g_cfg.skipPrompt = IniInt(L_, L"SkipKeyboardPrompt", 1);
    g_cfg.returnAfterGame = IniInt(L_, L"ReturnToLauncher", 1);
    g_cfg.saveDir = IniStr(L_, L"SaveDir", L"");
    g_cfg.borderless = IniInt(L_, L"BorderlessWindow", 0);
    const wchar_t* P = L"Protocol";
    g_cfg.handshake = IniInt(P, L"Handshake", 1);
}
static void SaveConfig() {
    IniSet(L"Language", g_cfg.lang);
    IniSet(L"SkipKeyboardPrompt", g_cfg.skipPrompt);
    IniSet(L"ReturnToLauncher", g_cfg.returnAfterGame);
    IniSet(L"SaveDir", g_cfg.saveDir);
    IniSet(L"BorderlessWindow", g_cfg.borderless);
}

static bool ReadFileBytes(const wstring& path, string& out);

// ff8video.cfg (verified from AF3DN.P and a real sample): the GAME reads it, not the launcher link.
// 36 bytes, nine little-endian int32:
//   width, height, refresh Hz, fullscreen, enable_vsync, preserve_aspect, linear_filter,
//   original_graphics, pause-in-background (9th is not read by the startup code; assumed pause flag).
// Every flag must be 0 or 1 or the game asserts.
static wstring VideoPath() { return DocDir() + L"\\ff8video.cfg"; }
static bool ReadVideoCfg(int (&v)[9]) {
    string data;
    if (!ReadFileBytes(VideoPath(), data) || data.size() != sizeof(v)) return false;
    memcpy(v, data.data(), sizeof(v));
    return true;
}
// ff8video.cfg is the storage for the video settings. Without a valid file, the keys that older
// versions kept in the ini (or the defaults) are used until the file is first written.
static void LoadVideo() {
    g_cfg.width = IniInt(L"Launcher", L"Width", 0);
    g_cfg.height = IniInt(L"Launcher", L"Height", 0);
    g_cfg.refresh = IniInt(L"Launcher", L"RefreshRate", 0);
    g_cfg.fullscreen = IniInt(L"Launcher", L"Fullscreen", 0);
    g_cfg.aspect = IniInt(L"Launcher", L"KeepAspectRatio", 1);
    g_cfg.linear = IniInt(L"Launcher", L"LinearFiltering", 0);
    g_cfg.original = IniInt(L"Launcher", L"OriginalMode", 0);
    g_cfg.vsync = IniInt(L"Launcher", L"VSync", 1);
    g_cfg.pauseBg = IniInt(L"Launcher", L"PauseInBackground", 0);
    int v[9];
    if (!ReadVideoCfg(v)) return;
    g_cfg.width = v[0]; g_cfg.height = v[1]; g_cfg.refresh = v[2];
    g_cfg.fullscreen = v[3] != 0; g_cfg.vsync = v[4] != 0;  g_cfg.aspect = v[5] != 0;
    g_cfg.linear = v[6] != 0;     g_cfg.original = v[7] != 0; g_cfg.pauseBg = v[8] != 0;
}
static bool WriteVideoCfg() {
    SHCreateDirectoryExW(NULL, DocDir().c_str(), NULL);
    int w = g_cfg.width, h = g_cfg.height, hz = g_cfg.refresh;
    DEVMODEW dm = {}; dm.dmSize = sizeof(dm);
    EnumDisplaySettingsW(NULL, ENUM_CURRENT_SETTINGS, &dm);
    // Nothing chosen yet: windowed 640x480@60, or the desktop mode when fullscreen (as the reference does).
    if (w <= 0 || h <= 0) { w = g_cfg.fullscreen ? (int)dm.dmPelsWidth : 640; h = g_cfg.fullscreen ? (int)dm.dmPelsHeight : 480; }
    if (hz <= 0) hz = (g_cfg.fullscreen && dm.dmDisplayFrequency > 1) ? (int)dm.dmDisplayFrequency : 60;
    int v[9] = { w, h, hz, g_cfg.fullscreen ? 1 : 0, g_cfg.vsync ? 1 : 0, g_cfg.aspect ? 1 : 0, g_cfg.linear ? 1 : 0,
                 g_cfg.original ? 1 : 0, g_cfg.pauseBg ? 1 : 0 };
    HANDLE f = CreateFileW(VideoPath().c_str(), GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE) return false;
    DWORD n = 0;
    BOOL ok = WriteFile(f, v, sizeof(v), &n, NULL) && n == sizeof(v);
    CloseHandle(f);
    if (!ok) return false;
    static const wchar_t* OLD_KEYS[] = { L"Width", L"Height", L"RefreshRate", L"Fullscreen", L"KeepAspectRatio", L"LinearFiltering", L"OriginalMode", L"VSync", L"PauseInBackground" };
    for (size_t i = 0; i < sizeof(OLD_KEYS) / sizeof(OLD_KEYS[0]); i++)
        WritePrivateProfileStringW(L"Launcher", OLD_KEYS[i], NULL, g_ini.c_str());
    return true;
}
// Before launch: an existing ff8video.cfg is left as it is; a missing or invalid one is created.
static bool WriteGameConfigs() {
    int v[9];
    return ReadVideoCfg(v) || WriteVideoCfg();
}

// ----- Controls (ff8input.cfg) -----
// Plain text, LF line ends, 512 bytes in the sample:
//   Keyboard\n  1. "Select"   47\n ... 14. "Right"   205\n  Joystick\n ... 14 lines
// Entry text is padded so the number starts at column 14. Keyboard values are DirectInput DIK
// codes (decimal). Joystick values: 224 + (button-1) for buttons, 252/253/254/255 = up/down/left/right.
static const int NIDX = 14;
static const char* CFG_NAMES[NIDX] = { "Select", "Exit", "Misc", "Menu", "Toggle", "Trigger", "RotLt", "RotRt",
                                       "Start", "Select", "Up", "Down", "Left", "Right" };
// Defaults = the values in the supplied ff8input.cfg. Verify against the original "Reset to default".
static const int KB_DEF[NIDX] = { 47, 45, 31, 46, 35, 34, 32, 33, 30, 36, 200, 208, 203, 205 };
static const int JS_DEF[NIDX] = { 226, 225, 224, 227, 228, 229, 230, 231, 232, 233, 252, 253, 254, 255 };

struct Input { int kb[NIDX + 1], js[NIDX + 1]; };   // 1-based, as in the file
static Input g_edit;

// One row of the settings UI. idx = entry number in ff8input.cfg (1..14).
struct Row { const wchar_t* name; int idx; };
// Left column (both pages): Select Cancel Menu Up Left Right Down. Mapping inferred from the sample
// file + the original launcher screenshots: Select="Exit"(2), Cancel="Menu"(4), Menu="Select"(1).
static const Row KB_ROWS[14] = {
    { L"Select", 2 }, { L"Cancel", 4 }, { L"Menu", 1 }, { L"Up", 11 }, { L"Down", 12 }, { L"Left", 13 }, { L"Right", 14 }, 
    { L"Pause", 9 }, { L"Card game", 3 }, { L"Rotation left", 5 }, { L"Rotation right", 6 },
    { L"Switch POV", 8 }, { L"Escape battle", 7 }, { L"Toggle display", 10 } };
// The original controller page lists Toggle display / Pause in swapped positions compared with the
// keyboard page (Button 9 / Button 10). Followed here as in the screenshot; verify in game.
static const Row JS_ROWS[14] = {
    { L"Select", 2 }, { L"Cancel", 4 }, { L"Menu", 1 }, { L"Up", 11 }, { L"Down", 12 }, { L"Left", 13 }, { L"Right", 14 }, 
    { L"Toggle display", 9 }, { L"Card game", 3 }, { L"Rotation left", 5 }, { L"Rotation right", 6 },
    { L"Switch POV", 8 }, { L"Escape battle", 7 }, { L"Pause", 10 } };
static const int ESCAPE_ROW = 12;   // second key of "Escape battle" is the Switch POV entry (idx 8), shown read-only

static wstring InputPath() { return DocDir() + L"\\ff8input.cfg"; }

static void DefaultInput(Input& in) {
    memset(&in, 0, sizeof(in));
    for (int i = 0; i < NIDX; i++) { in.kb[i + 1] = KB_DEF[i]; in.js[i + 1] = JS_DEF[i]; }
}
static bool ReadFileBytes(const wstring& path, string& out) {
    FILE* f = _wfopen(path.c_str(), L"rb");
    if (!f) return false;
    char buf[4096];
    size_t n;
    out.clear();
    while ((n = fread(buf, 1, sizeof(buf), f)) > 0) out.append(buf, n);
    fclose(f);
    return true;
}
static void ParseInput(const string& txt, Input& in) {
    DefaultInput(in);
    int sect = 0;
    size_t pos = 0;
    while (pos < txt.size()) {
        size_t e = txt.find('\n', pos);
        if (e == string::npos) e = txt.size();
        string line = txt.substr(pos, e - pos);
        pos = e + 1;
        while (!line.empty() && (line[line.size() - 1] == '\r' || line[line.size() - 1] == ' ')) line.erase(line.size() - 1);
        if (line.empty()) continue;
        if (line == "Keyboard") sect = 1;
        else if (line == "Joystick") sect = 2;
        else if (sect && line[0] >= '0' && line[0] <= '9') {
            int idx = atoi(line.c_str());
            size_t q = line.rfind(' ');
            if (q == string::npos || idx < 1 || idx > NIDX) continue;
            (sect == 1 ? in.kb : in.js)[idx] = atoi(line.c_str() + q + 1);
        }
    }
}
static string BuildInput(const Input& in) {
    string s;
    for (int sect = 1; sect <= 2; sect++) {
        s += sect == 1 ? "Keyboard\n" : "Joystick\n";
        for (int i = 1; i <= NIDX; i++) {
            char head[64];
            snprintf(head, sizeof(head), "%d. \"%s\"", i, CFG_NAMES[i - 1]);
            string h = head;
            while (h.size() < 14) h += ' ';
            s += h + std::to_string(sect == 1 ? in.kb[i] : in.js[i]) + "\n";
        }
    }
    return s;
}
static bool LoadInput(Input& in) {
    if (!Exists(InputPath())) { DefaultInput(in); return true; }
    string txt;
    if (!ReadFileBytes(InputPath(), txt)) return false;
    ParseInput(txt, in);
    return true;
}
static bool SaveInput(const Input& in) {
    wstring path = InputPath();
    SHCreateDirectoryExW(NULL, DocDir().c_str(), NULL);
    CopyFileW(path.c_str(), (path + L".bak").c_str(), TRUE);    // keeps the first backup only
    string s = BuildInput(in);
    FILE* f = _wfopen(path.c_str(), L"wb");
    if (!f) return false;
    bool ok = fwrite(s.data(), 1, s.size(), f) == s.size();
    return fclose(f) == 0 && ok;
}

static wstring KeyName(int dik) {
    if (dik <= 0) return L"-";
    if (dik == 0xC5) return L"Pause";
    if (dik == 0x45) return L"Num Lock";
    LONG lp = (LONG)(dik & 0x7F) << 16;
    if (dik & 0x80) lp |= 1 << 24;
    wchar_t b[64] = {};
    if (GetKeyNameTextW(lp, b, 64) > 0) return b;
    swprintf(b, 64, L"Key %d", dik);
    return b;
}
static wstring JoyName(int v) {
    if (v == 252) return L"Up";
    if (v == 253) return L"Down";
    if (v == 254) return L"Left";
    if (v == 255) return L"Right";
    if (v >= 224 && v <= 239) return L"Button " + std::to_wstring(v - 223);
    return L"-";
}

// ----- Capture -----
static int g_capture = -1;          // button id being captured, or -1
static bool g_navPrimed;            // controller navigation baseline (see NavTick)
static void UpdateNavMap();          // reloads the pad buttons used for navigation from ff8input.cfg
static DWORD g_captureStart, g_baseButtons[16], g_baseDirs[16];
static void ClosePads();

static void RefreshControls(HWND w) {
    for (int i = 0; i < 14; i++) {
        SetDlgItemTextW(w, ID_KEYBTN + i, KeyName(g_edit.kb[KB_ROWS[i].idx]).c_str());
        SetDlgItemTextW(w, ID_JOYBTN + i, JoyName(g_edit.js[JS_ROWS[i].idx]).c_str());
    }
    SetDlgItemTextW(w, ID_ESCLINK_K, KeyName(g_edit.kb[8]).c_str());
    SetDlgItemTextW(w, ID_ESCLINK_J, JoyName(g_edit.js[8]).c_str());
}
static void EndCapture(const wchar_t* status) {
    if (!g_settings) return;
    KillTimer(g_settings, 1);
    ClosePads();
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
// Assigns a value; an entry that already used it receives the old one (swap).
static void Assign(int* table, int idx, int value) {
    int old = table[idx];
    for (int i = 1; i <= NIDX; i++)
        if (i != idx && table[i] == value) table[i] = old;
    table[idx] = value;
}
// ---- Controller detection: DirectInput 7 (what the game itself uses), so button numbers match in game.
static const int MAX_PADS = 16;
static const int PAD_BUTTONS = 10;      // the original launcher binds buttons 1..10 (224..233)
typedef HRESULT (WINAPI *CreateExFn)(HINSTANCE, DWORD, REFIID, LPVOID*, LPUNKNOWN);
static IDirectInput7W* g_di;
static IDirectInputDevice7W* g_pads[MAX_PADS];
static GUID g_padGuid[MAX_PADS];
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
    for (int i = 0; i < g_padCount; i++)
        if (IsEqualGUID(g_padGuid[i], info->guidInstance)) return DIENUM_CONTINUE;     // already open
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
    g_padGuid[g_padCount] = info->guidInstance;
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
// Opens the controllers that are not open yet (a controller connected later is found too).
static int ScanPads(HWND w) {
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
// Every capture starts from freshly opened devices.
static int OpenPads(HWND w) {
    ClosePads();
    return ScanPads(w);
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
    if (LOWORD(j.rgdwPOV[0]) != 0xFFFF) {           // hat switch, in 1/100 degrees
        DWORD p = j.rgdwPOV[0];
        if (p >= 31500 || p <= 4500) d |= 1;
        else if (p >= 22500) d |= 2;
        else if (p >= 13500) d |= 4;
        else d |= 8;
    }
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
    if (id >= ID_JOYBTN) {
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
    if (g_capture < ID_JOYBTN) return;
    if (GetTickCount() - g_captureStart > 8000) { FinishCapture(L"Timed out."); return; }
    static const int DIR_CODE[4] = { 252, 254, 253, 255 };      // up, left, down, right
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
            Assign(g_edit.js, JS_ROWS[g_capture - ID_JOYBTN].idx, value);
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
        Assign(g_edit.kb, KB_ROWS[g_capture - ID_KEYBTN].idx, dik);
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
// AF3DN.P holds a one-time flag byte (initially 1; your patched copy differs from the original in
// exactly this byte). The code that uses it is:
//   cmp [flag],bl / je / cmp [other],bl / je / mov [flag],bl        (38 1D a  0F 84 x  38 1D b  0F 84 y  88 1D a)
// This clears the byte inside the running game, same as the file patch, without touching the file.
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

// ----- Borderless Window -----
// The game and AF3DN.P only know "windowed" or "fullscreen" (ff8video.cfg has no borderless flag), so the
// launcher does it from outside: it finds the game's top-level window, removes the caption and frame and
// centres the client area on the monitor; a size within 10% of the monitor's is stretched to cover it exactly
// (needed for the window to go above the taskbar).
// Re-applied if the game puts the frame back (e.g. after a mode change).
struct FindGameWnd { DWORD pid; HWND best; long area; };
static BOOL CALLBACK FindGameWndProc(HWND h, LPARAM lp) {
    FindGameWnd* f = (FindGameWnd*)lp;
    DWORD pid = 0;
    GetWindowThreadProcessId(h, &pid);
    if (pid != f->pid || !IsWindowVisible(h) || GetWindow(h, GW_OWNER)) return TRUE;
    if (GetWindowLongW(h, GWL_EXSTYLE) & WS_EX_TOOLWINDOW) return TRUE;
    RECT c;
    GetClientRect(h, &c);
    long area = (c.right - c.left) * (c.bottom - c.top);
    if (c.right < 320 || c.bottom < 200 || area <= f->area) return TRUE;   // skips small prompt / splash windows
    f->best = h;
    f->area = area;
    return TRUE;
}
static void MakeBorderless(HWND h) {
    LONG style = GetWindowLongW(h, GWL_STYLE);
    if (!(style & WS_CAPTION) && !(style & WS_THICKFRAME)) return;         // already borderless (or fullscreen)
    RECT c;
    GetClientRect(h, &c);
    int cw = c.right - c.left, ch = c.bottom - c.top;
    style &= ~(WS_CAPTION | WS_THICKFRAME | WS_SYSMENU | WS_MINIMIZEBOX | WS_MAXIMIZEBOX);
    style |= WS_POPUP;
    SetWindowLongW(h, GWL_STYLE, style);
    LONG ex = GetWindowLongW(h, GWL_EXSTYLE);
    SetWindowLongW(h, GWL_EXSTYLE, ex & ~(WS_EX_DLGMODALFRAME | WS_EX_CLIENTEDGE | WS_EX_STATICEDGE | WS_EX_WINDOWEDGE));
    MONITORINFO mi = {};
    mi.cbSize = sizeof(mi);
    GetMonitorInfoW(MonitorFromWindow(h, MONITOR_DEFAULTTONEAREST), &mi);
    int mw = mi.rcMonitor.right - mi.rcMonitor.left, mh = mi.rcMonitor.bottom - mi.rcMonitor.top;
    // A window close to the monitor size (the desktop resolution, which the game may have trimmed by a few
    // pixels) is stretched to the exact monitor bounds: Windows only puts a window above the taskbar
    // when it covers the whole monitor. Smaller sizes stay as chosen and are centred.
    if (cw >= mw * 9 / 10 && ch >= mh * 9 / 10) { cw = mw; ch = mh; }
    int x = mi.rcMonitor.left + (mw - cw) / 2, y = mi.rcMonitor.top + (mh - ch) / 2;
    SetWindowPos(h, NULL, x, y, cw, ch, SWP_FRAMECHANGED | SWP_NOZORDER | SWP_NOACTIVATE | SWP_SHOWWINDOW);
}
static DWORD WINAPI BorderlessThread(LPVOID process) {
    DWORD pid = GetProcessId((HANDLE)process);
    while (WaitForSingleObject((HANDLE)process, 0) == WAIT_TIMEOUT) {
        FindGameWnd f = { pid, NULL, 0 };
        EnumWindows(FindGameWndProc, (LPARAM)&f);
        if (f.best) MakeBorderless(f.best);
        Sleep(250);
    }
    return 0;
}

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

static Bytes GameText() {                       // message 14: 169 x (id, string)
    Bytes b;
    for (int i = 0; i < TEXTS; i++) {
        wstring t = GAME_TEXT[i];
        if (i >= FIRST_KEY_TEXT && i <= LAST_KEY_TEXT) t = KeyName(KEY_TEXT_CODES[i - FIRST_KEY_TEXT]);
        Put(b, i);
        PutStr(b, t);
    }
    return b;
}
static Bytes ButtonCodes(const Input& in) {     // message 15: 14 keyboard codes in the driver's order
    static const int LINE[NIDX] = { 1, 3, 0, 10, 12, 13, 11, 8, 2, 4, 5, 7, 6, 9 };   // 0-based file lines
    Bytes b;
    Put(b, NIDX);
    for (int i = 0; i < NIDX; i++) Put(b, (uint32_t)in.kb[LINE[i] + 1]);
    return b;
}
static Bytes NoAchievementText() {              // message 13: 45 x (id, three empty strings)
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

// Same messages and order as the original launcher; 24 tells the game to continue.
// 12 language folder, 14 text table, 15 key codes, 9 save folder, 10 settings folder, 11 game folder,
// 13 achievement text (left empty), 17 launcher version, 21 (no payload), 23 pause flag, 24 go.
// Never send 22: it makes the game close itself.
static bool SendStartup(Link& l) {
    wstring save = ResolveSaveDir(), doc = DocDir();
    SHCreateDirectoryExW(NULL, save.c_str(), NULL);
    Input in;
    if (!LoadInput(in)) DefaultInput(in);
    Bytes pause;
    Put(pause, 1);
    Put(pause, (uint32_t)g_cfg.pauseBg);
    return Send(l, 12, Str(L"lang-" + g_cfg.lang)) && Send(l, 14, GameText()) &&
           Send(l, 15, ButtonCodes(in)) && Send(l, 9, Str(save)) && Send(l, 10, Str(doc)) &&
           Send(l, 11, Str(g_dir)) && Send(l, 13, NoAchievementText()) &&
           Send(l, 17, Str(L"FF8 Alt Launcher v0.3.0")) && Send(l, 21) &&
           Send(l, 23, pause) && Send(l, 24);
}

static wstring RunGame() {
    wstring exe = GameExe(g_cfg.lang);
    if (!Exists(exe)) {
        exe.clear();
        for (int i = 0; i < 5 && exe.empty(); i++)
            if (Exists(GameExe(LANGS[i]))) { g_cfg.lang = LANGS[i]; exe = GameExe(LANGS[i]); }
        if (exe.empty()) return L"No FF8_xx.exe found in:\n" + g_dir;
    }
    bool replacementDriver = false;     // a large AF3DN.P is a replacement driver that does not use the launcher link
    WIN32_FILE_ATTRIBUTE_DATA fa;
    if (GetFileAttributesExW((g_dir + L"\\AF3DN.P").c_str(), GetFileExInfoStandard, &fa))
        replacementDriver = fa.nFileSizeHigh != 0 || fa.nFileSizeLow > 1024 * 1024;

    Link l = {};
    wstring err;
    bool link = !replacementDriver;
    if (link) {
        if (!WriteGameConfigs()) return L"Could not write the game configuration in:\n" + DocDir();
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
        wstring cmd = L"\"" + exe + L"\"";
        if (!CreateProcessW(exe.c_str(), &cmd[0], NULL, NULL, FALSE, 0, NULL, g_dir.c_str(), &si, &pi)) {
            err = L"Could not start the game (error " + std::to_wstring(GetLastError()) + L").";
        } else {
            CloseHandle(pi.hThread);
            l.process = pi.hProcess;
            AllowSetForegroundWindow(pi.dwProcessId);
            PostMessageW(g_main, WM_GAME_STARTED, pi.dwProcessId, 0);
            HANDLE bypass = NULL, borderless = NULL;
            if (link && g_cfg.skipPrompt)
                bypass = CreateThread(NULL, 0, PromptBypassThread, l.process, 0, NULL);
            if (g_cfg.borderless && !g_cfg.fullscreen)
                borderless = CreateThread(NULL, 0, BorderlessThread, l.process, 0, NULL);
            if (link) {
                bool ok = true;
                if (g_cfg.handshake) ok = SendStartup(l);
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
            if (borderless) {
                WaitForSingleObject(borderless, INFINITE);  // it stops once the game has exited
                CloseHandle(borderless);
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
    LoadVideo();
    if (!Exists(InputPath())) {
        Input in;
        DefaultInput(in);
        if (!SaveInput(in)) {
            MessageBoxW(g_main, L"Could not create ff8input.cfg.", L"FF8 Launcher", MB_ICONERROR);
            return;
        }
    }
    // The launcher hides at once. A controller press gives no right to hand the focus over, so
    // SwitchToGame (timer 3) takes the focus for the game window when it appears.
    g_launching = true;
    ShowWindow(g_main, SW_HIDE);
    HANDLE t = CreateThread(NULL, 0, GameThread, NULL, 0, NULL);
    if (t) CloseHandle(t);
    else { g_launching = false; ShowWindow(g_main, SW_SHOW); }
}

// ----- Chocobo World -----
static DWORD WINAPI ChocoboThread(LPVOID) {
    wstring exe = g_dir + (g_cfg.lang == L"en" ? L"\\Chocobo_EN.exe" : L"\\Chocobo_FR_IT_DE_ES.exe");
    if (!Exists(exe)) exe = g_dir + L"\\Chocobo_EN.exe";          // fall back to the English one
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
            AllowSetForegroundWindow(pi.dwProcessId);
            PostMessageW(g_main, WM_GAME_STARTED, pi.dwProcessId, 0);
            WaitForSingleObject(pi.hProcess, INFINITE);
            CloseHandle(pi.hProcess);
        }
    }
    PostMessageW(g_main, WM_GAME_DONE, 0, 0);
    return 0;
}
static void PlayChocobo() {
    g_launching = true;
    ShowWindow(g_main, SW_HIDE);
    HANDLE t = CreateThread(NULL, 0, ChocoboThread, NULL, 0, NULL);
    if (t) CloseHandle(t);
    else { g_launching = false; ShowWindow(g_main, SW_SHOW); }
}

// Timer 3 (SwitchToGame, below): once the game window is up, take the focus for it.
struct FindGame { DWORD pid; HWND best; long area; };
static BOOL CALLBACK FindGameWindow(HWND h, LPARAM lp) {
    FindGame* f = (FindGame*)lp;
    DWORD pid = 0;
    GetWindowThreadProcessId(h, &pid);
    RECT r;
    wchar_t cls[32] = L"";
    GetClassNameW(h, cls, 32);
    if (pid != f->pid || !IsWindowVisible(h) || !GetWindowRect(h, &r) || r.right - r.left < 200 ||
        wcscmp(cls, L"ConsoleWindowClass") == 0)
        return TRUE;
    long area = (r.right - r.left) * (r.bottom - r.top);
    if (area > f->area) { f->best = h; f->area = area; }
    return TRUE;
}
// Brings the launcher back after the game. A plain SetForegroundWindow is usually refused here
// (the launcher is in the background by then), which only makes the taskbar button flash.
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

// Runs every 100 ms from the game's start. Retries for a few seconds after its window appears, because
// the launcher is hidden by then and Windows may refuse the first attempts.
static void SwitchToGame() {
    DWORD now = GetTickCount();
    FindGame f = { g_gamePid, NULL, 0 };
    EnumWindows(FindGameWindow, (LPARAM)&f);
    if (!f.best) {
        if (now - g_gameStart >= 60000) KillTimer(g_main, 3);
        return;
    }
    if (!g_gameSeen) g_gameSeen = now;
    TakeForeground(f.best);
    if (GetForegroundWindow() == f.best || now - g_gameSeen > 5000) KillTimer(g_main, 3);
}

// ----- Settings Window -----
static const COLORREF C_BG = RGB(14, 14, 18), C_ROW = RGB(30, 30, 36), C_BOX = RGB(0, 0, 0), C_TXT = RGB(235, 235, 235);
static HBRUSH g_bgBrush;
enum { PAGE_GAME, PAGE_VIDEO, PAGE_KEYBOARD, PAGE_CONTROLLER, PAGES };
static std::vector<HWND> g_page[PAGES];
static std::vector<wstring> g_saveChoices;     // save folder dropdown entries; "" = automatic
static int g_tab;
static int g_comboOrig = -1;            // selection when the open dropdown was opened (restored on cancel)
static const int NCHK = 7;
static int g_chk[NCHK];                 // fullscreen, borderless, vsync, linear, aspect, original, pause in background
struct Mode { int w, h, hz; };
static std::vector<Mode> g_modes;
static const wchar_t* CHK_NAMES[NCHK] = { L"Fullscreen", L"Borderless window", L"Vertical sync", L"Linear filtering", L"Keep 4:3 aspect ratio",
                                       L"Original graphic mode", L"Pause game while in background" };

static HWND Add(HWND p, const wchar_t* cls, const wchar_t* text, DWORD style, int x, int y, int w, int h, int id, int page = -1) {
    HWND c = CreateWindowExW(0, cls, text, WS_CHILD | WS_VISIBLE | style, x, y, w, h, p, (HMENU)(INT_PTR)id, g_inst, NULL);
    SendMessageW(c, WM_SETFONT, (WPARAM)g_font, TRUE);
    if (page >= 0) g_page[page].push_back(c);
    return c;
}
static void ShowTab(int t) {
    g_tab = t;
    for (int p = 0; p < PAGES; p++)
        for (size_t i = 0; i < g_page[p].size(); i++) ShowWindow(g_page[p][i], p == t ? SW_SHOW : SW_HIDE);
    if (g_settings) InvalidateRect(g_settings, NULL, TRUE);
}

// Short name for a save folder: relative to the Documents or game folder when inside one of them.
static wstring SaveDirLabel(const wstring& dir) {
    const wstring roots[2] = { DocDir(), g_dir };
    static const wchar_t* ROOT_NAMES[2] = { L"Documents", L"Game folder" };
    for (int i = 0; i < 2; i++) {
        size_t n = roots[i].size();
        if (_wcsnicmp(dir.c_str(), roots[i].c_str(), n) != 0) continue;
        if (dir.size() == n) return ROOT_NAMES[i];
        if (dir[n] == L'\\') return ROOT_NAMES[i] + dir.substr(n);
    }
    return dir;
}
static void FillSaveDirs(HWND combo) {
    g_saveChoices.assign(1, L"");
    std::vector<wstring> found = SaveDirs();
    g_saveChoices.insert(g_saveChoices.end(), found.begin(), found.end());
    int sel = 0;
    if (!g_cfg.saveDir.empty()) {
        for (size_t i = 1; i < g_saveChoices.size() && !sel; i++)
            if (_wcsicmp(g_saveChoices[i].c_str(), g_cfg.saveDir.c_str()) == 0) sel = (int)i;
        if (!sel) {                                     // a folder set by hand in the ini: keep it selectable
            sel = (int)g_saveChoices.size();
            g_saveChoices.push_back(g_cfg.saveDir);
        }
    }
    HDC dc = GetDC(combo);
    HGDIOBJ old = SelectObject(dc, g_font);
    int widest = 270;                                   // widen the open list so long paths are readable
    for (size_t i = 0; i < g_saveChoices.size(); i++) {
        wstring label = i ? SaveDirLabel(g_saveChoices[i]) : wstring(L"Automatic (newest saves)");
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
    for (int p = 0; p < PAGES; p++) g_page[p].clear();
    g_tab = PAGE_GAME;
    g_chk[0] = g_cfg.fullscreen; g_chk[1] = g_cfg.borderless; g_chk[2] = g_cfg.vsync;
    g_chk[3] = g_cfg.linear;     g_chk[4] = g_cfg.aspect;     g_chk[5] = g_cfg.original; g_chk[6] = g_cfg.pauseBg;

    const wchar_t* tabs[PAGES] = { L"GAME", L"VIDEO", L"KEYBOARD", L"CONTROLLER" };
    for (int i = 0; i < PAGES; i++) Add(w, L"BUTTON", tabs[i], BS_OWNERDRAW | WS_TABSTOP, 20 + i * 120, 70, 120, 38, ID_TAB + i);

    // --- Game page
    Add(w, L"STATIC", L"LANGUAGE", 0, 40, 124, 200, 20, 0, PAGE_GAME);
    HWND lang = Add(w, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP, 340, 120, 270, 200, ID_LANG, PAGE_GAME);
    for (int i = 0; i < 5; i++) {
        if (!Exists(GameExe(LANGS[i]))) continue;          // only languages that are installed
        int n = ComboBox_AddString(lang, LANG_NAMES[i]);
        ComboBox_SetItemData(lang, n, i);
        if (g_cfg.lang == LANGS[i]) ComboBox_SetCurSel(lang, n);
    }
    if (ComboBox_GetCurSel(lang) < 0 && ComboBox_GetCount(lang) > 0) ComboBox_SetCurSel(lang, 0);
    Add(w, L"STATIC", L"SAVE FOLDER", 0, 40, 164, 200, 20, 0, PAGE_GAME);
    FillSaveDirs(Add(w, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, 340, 160, 270, 300, ID_SAVEDIR, PAGE_GAME));

    // --- Video page
    Add(w, L"STATIC", L"RESOLUTION", 0, 40, 124, 200, 20, 0, PAGE_VIDEO);
    HWND res = Add(w, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, 340, 120, 270, 300, ID_RES, PAGE_VIDEO);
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
    for (int i = 0; i < NCHK; i++)
        Add(w, L"BUTTON", CHK_NAMES[i], BS_OWNERDRAW | WS_TABSTOP, 40, 160 + i * 38, 570, 32, ID_CHK + i, PAGE_VIDEO);

    // --- Keyboard / Controller pages
    for (int page = PAGE_KEYBOARD; page <= PAGE_CONTROLLER; page++) {
        bool kb = page == PAGE_KEYBOARD;
        const Row* rows = kb ? KB_ROWS : JS_ROWS;
        int base = kb ? ID_KEYBTN : ID_JOYBTN;
        for (int i = 0; i < 14; i++) {
            int col = i / 7, r = i % 7;
            int x = col ? 340 : 30, y = 125 + r * 36;
            Add(w, L"STATIC", rows[i].name, 0, x + 8, y + 7, 150, 20, 0, page);
            int bx = col ? 490 : 190, bw = (i == ESCAPE_ROW) ? 72 : 125;
            Add(w, L"BUTTON", L"", BS_OWNERDRAW | WS_TABSTOP, bx, y, bw, 28, base + i, page);
            if (i == ESCAPE_ROW) {
                Add(w, L"STATIC", L"+", SS_CENTER, bx + 74, y + 5, 14, 20, 0, page);
                Add(w, L"STATIC", L"", 0, bx + 92, y + 5, 62, 20, kb ? ID_ESCLINK_K : ID_ESCLINK_J, page);
            }
        }
        Add(w, L"BUTTON", L"RESET TO DEFAULT", BS_OWNERDRAW | WS_TABSTOP, 235, 384, 180, 28, kb ? ID_DEF_KB : ID_DEF_JS, page);
    }
    Add(w, L"STATIC", L"", 0, 30, 420, 590, 20, ID_STATUS);
    Add(w, L"BUTTON", L"OK", BS_OWNERDRAW | BS_DEFPUSHBUTTON | WS_TABSTOP, 190, 448, 130, 40, IDOK);
    Add(w, L"BUTTON", L"CANCEL", BS_OWNERDRAW | WS_TABSTOP, 335, 448, 130, 40, IDCANCEL);
    RefreshControls(w);
    ShowTab(PAGE_GAME);
}

static bool ApplySettings(HWND w) {
    int n = ComboBox_GetCurSel(GetDlgItem(w, ID_RES));
    if (n >= 0 && n < (int)g_modes.size()) { g_cfg.width = g_modes[n].w; g_cfg.height = g_modes[n].h; g_cfg.refresh = g_modes[n].hz; }
    g_cfg.fullscreen = g_chk[0]; g_cfg.borderless = g_chk[1]; g_cfg.vsync = g_chk[2];
    g_cfg.linear = g_chk[3];     g_cfg.aspect = g_chk[4];     g_cfg.original = g_chk[5]; g_cfg.pauseBg = g_chk[6];
    int ln = ComboBox_GetCurSel(GetDlgItem(w, ID_LANG));
    if (ln >= 0) { int li = (int)ComboBox_GetItemData(GetDlgItem(w, ID_LANG), ln); if (li >= 0 && li < 5) g_cfg.lang = LANGS[li]; }
    int sn = ComboBox_GetCurSel(GetDlgItem(w, ID_SAVEDIR));
    if (sn >= 0 && sn < (int)g_saveChoices.size()) g_cfg.saveDir = g_saveChoices[sn];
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
    if (id >= ID_CHK && id < ID_CHK + NCHK) {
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
    } else if (id >= ID_TAB && id < ID_TAB + PAGES) {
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
        bool keyBox = (id >= ID_KEYBTN && id < ID_KEYBTN + 14) || (id >= ID_JOYBTN && id < ID_JOYBTN + 14);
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
        } else if (id >= ID_TAB && id < ID_TAB + PAGES) {
            if (g_capture >= 0) EndCapture(L"");
            ShowTab(id - ID_TAB);
            InvalidateRect(w, NULL, TRUE);
        } else if (id >= ID_CHK && id < ID_CHK + NCHK) {
            g_chk[id - ID_CHK] ^= 1;
            InvalidateRect(GetDlgItem(w, id), NULL, FALSE);
        } else if ((id >= ID_KEYBTN && id < ID_KEYBTN + 14) || (id >= ID_JOYBTN && id < ID_JOYBTN + 14)) {
            StartCapture(w, id);
        } else if (id == ID_DEF_KB || id == ID_DEF_JS) {
            for (int i = 1; i <= NIDX; i++) {
                if (id == ID_DEF_KB) g_edit.kb[i] = KB_DEF[i - 1];
                else g_edit.js[i] = JS_DEF[i - 1];
            }
            EndCapture(L"Defaults restored. Press OK to save.");
        } else if (id == IDOK) {
            if (g_capture >= 0) EndCapture(L"");
            if (!ApplySettings(w)) MessageBoxW(w, L"Could not save ff8video.cfg.", L"FF8 Launcher", MB_ICONERROR);
            else if (SaveInput(g_edit)) { UpdateNavMap(); DestroyWindow(w); }
            else MessageBoxW(w, L"Could not save ff8input.cfg.", L"FF8 Launcher", MB_ICONERROR);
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
        ClosePads();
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
// Uses the same DirectInput devices and button numbers as the Controller page and the game. The D-pad /
// left stick moves the focus; the buttons assigned to Select, Cancel, Rotation left and Rotation right
// in ff8input.cfg act as confirm / back / previous tab / next tab (their default buttons when one of
// them is unassigned or bound to a direction).
static DWORD g_navOK = 1u << 1, g_navCancel = 1u << 3, g_navPrevTab = 1u << 4, g_navNextTab = 1u << 5;

static void UpdateNavMap() {
    Input in;
    if (!LoadInput(in)) DefaultInput(in);
    static const int ENTRY[4] = { 2, 4, 5, 6 };         // Select, Cancel, Rotation left, Rotation right
    DWORD m[4];
    for (int i = 0; i < 4; i++) {
        int v = in.js[ENTRY[i]];
        if (v < 224 || v >= 224 + PAD_BUTTONS) v = JS_DEF[ENTRY[i] - 1];
        m[i] = 1u << (v - 224);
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
    NavList n = { parent };
    EnumChildWindows(parent, NavEnum, (LPARAM)&n);
    RECT c;
    NavRect(cur, &c);
    long cx = (c.left + c.right) / 2, cy = (c.top + c.bottom) / 2;
    int curId = GetDlgCtrlID(cur);
    bool fromTab = dir == 2 && g_settings == parent && curId >= ID_TAB && curId < ID_TAB + PAGES;
    HWND best = NULL;
    long bestScore = 0x7FFFFFFF;
    for (size_t i = 0; i < n.items.size(); i++) {
        HWND h = n.items[i];
        if (h == cur) continue;
        RECT r;
        NavRect(h, &r);
        if (fromTab) {                                      // down from a tab: first control of the page (top, then left)
            int hid = GetDlgCtrlID(h);
            if (hid >= ID_TAB && hid < ID_TAB + PAGES) continue;
            long score = r.top * 4096 + r.left;
            if (r.top > c.bottom - 4 && score < bestScore) { bestScore = score; best = h; }
            continue;
        }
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
    if (dir == 0 && g_settings == parent && id >= ID_TAB && id < ID_TAB + PAGES)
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
    static DWORD lastScan, prevB, prevD, ignoreD, heldSince[4], lastFire[4];
    if (g_launching) {                                      // the game is starting: leave the controllers to it
        g_navPrimed = false;
        if (g_capture < 0) ClosePads();
        return;
    }
    HWND fg = GetForegroundWindow();
    DWORD pid = 0;
    if (fg) GetWindowThreadProcessId(fg, &pid);
    // The game (the launcher is hidden while it runs), another app, or a key capture has the pads / focus.
    if (!fg || pid != GetCurrentProcessId() || !IsWindowVisible(g_main) || g_capture >= 0) {
        g_navPrimed = false;
        if (g_capture < 0) ClosePads();                     // do not hold the controllers while the game runs
        return;
    }

    DWORD now = GetTickCount(), b = 0, d = 0;
    if (!g_navPrimed || now - lastScan >= 1000) {           // controllers that were not there are looked for once a second
        lastScan = now;
        int before = g_padCount;
        ScanPads(g_settings ? g_settings : g_main);
        if (g_padCount != before) g_navPrimed = false;      // new controller: start from its current state
    }
    for (int i = 0; i < g_padCount; i++) {
        DWORD pb = 0, pd = 0;
        if (ReadPad(i, &pb, &pd)) { b |= pb; d |= pd; }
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
    if (!pressed && dir < 0) return;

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
        int t = (g_tab + ((pressed & g_navNextTab) ? 1 : PAGES - 1)) % PAGES;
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
        Add(w, L"BUTTON", L"CHOCOBO WORLD", BS_OWNERDRAW | WS_TABSTOP, 345, 296, 275, 44, ID_CHOCOBO);
        Add(w, L"BUTTON", L"SETTINGS", BS_OWNERDRAW | WS_TABSTOP, 345, 348, 275, 44, ID_SETTINGS);
        Add(w, L"BUTTON", L"QUIT", BS_OWNERDRAW | WS_TABSTOP, 345, 400, 275, 44, ID_QUIT);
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
            DrawTextW(dc, L"FINAL FANTASY VIII", -1, &t, DT_CENTER | DT_SINGLELINE);
            SelectObject(dc, g_font);
            SetTextColor(dc, RGB(150, 150, 150));
            RECT n = { 10, r.bottom - 40, 330, r.bottom - 4 };
            DrawTextW(dc, g_bgInfo.c_str(), -1, &n, DT_LEFT | DT_WORDBREAK | DT_END_ELLIPSIS);
            SelectObject(dc, old);
        }
        EndPaint(w, &ps);
        return 0;
    }
    case WM_DRAWITEM: DrawButton((const DRAWITEMSTRUCT*)lp); return TRUE;
    case WM_TIMER:
        if (wp == 2) NavTick();
        else if (wp == 3) SwitchToGame();
        return 0;
    case WM_GAME_STARTED:
        g_gamePid = (DWORD)wp;
        g_gameStart = GetTickCount();
        g_gameSeen = 0;
        SetTimer(w, 3, 100, NULL);
        return 0;
    case WM_COMMAND:
        if (g_launching) return 0;                      // ignore a second Play / Settings / Quit
        if (LOWORD(wp) == ID_PLAY) Play();
        else if (LOWORD(wp) == ID_CHOCOBO) PlayChocobo();
        else if (LOWORD(wp) == ID_SETTINGS && !g_settings) {
            if (!LoadInput(g_edit)) {
                MessageBoxW(w, L"ff8input.cfg cannot be read. It was left unchanged.", L"FF8 Launcher", MB_ICONERROR);
                return 0;
            }
            LoadVideo();
            HWND s = CreateSized(L"FF8Settings", L"Settings", WS_POPUP | WS_CAPTION | WS_SYSMENU, 650, 500, w);
            EnableWindow(w, FALSE);
            ShowWindow(s, SW_SHOW);
        } else if (LOWORD(wp) == ID_QUIT || LOWORD(wp) == IDCANCEL) DestroyWindow(w);
        return 0;
    case WM_GAME_DONE:
        KillTimer(w, 3);
        g_launching = false;
        if (g_error.empty() && !g_cfg.returnAfterGame) DestroyWindow(w);
        else {
            ShowWindow(w, SW_RESTORE);
            TakeForeground(w);
            SetFocus(GetDlgItem(w, ID_PLAY));
            if (!g_error.empty()) MessageBoxW(w, g_error.c_str(), L"FF8 Launcher", MB_ICONERROR);
        }
        return 0;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(w, m, wp, lp);
}

// FF8.ico next to the exe (the game folder) if present, else the standard application icon.
static HICON LoadAppIcon(int cx, int cy) {
    HICON icon = (HICON)LoadImageW(NULL, (g_dir + L"\\FF8.ico").c_str(), IMAGE_ICON, cx, cy, LR_LOADFROMFILE);
    return icon ? icon : LoadIcon(NULL, IDI_APPLICATION);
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
        g_bgInfo = L"Image found but could not be decoded (GDI+ status " +
                   std::to_wstring(img ? (int)img->GetLastStatus() : -1) + L").";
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
        if (!ok) { g_bgInfo = L"Could not read " + p; continue; }
        Gdiplus::Image* img = ImageFromBytes(&buf[0], size);
        if (img) return img;
    }
    HRSRC res = FindResourceW(g_inst, MAKEINTRESOURCEW(101), MAKEINTRESOURCEW(10));
    if (res) {
        HGLOBAL mem = LoadResource(g_inst, res);
        if (mem) {
            Gdiplus::Image* img = ImageFromBytes(LockResource(mem), SizeofResource(g_inst, res));
            if (img) return img;
        }
    }
    return NULL;
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, PWSTR, int show) {
    g_inst = inst;
    HANDLE once = CreateMutexW(NULL, TRUE, L"ff8_offlineLauncherOnlyInstance");
    if (once && GetLastError() == ERROR_ALREADY_EXISTS) return 0;
    SetProcessDPIAware();

    wchar_t path[MAX_PATH];
    GetModuleFileNameW(NULL, path, MAX_PATH);
    g_dir = path;
    g_dir.erase(g_dir.find_last_of(L'\\'));
    SetCurrentDirectoryW(g_dir.c_str());
    g_ini = g_dir + L"\\FF8AltLauncher.ini";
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
    wc.lpszClassName = L"FF8Launcher";
    RegisterClassExW(&wc);
    wc.lpfnWndProc = SettingsProc;
    wc.lpszClassName = L"FF8Settings";
    RegisterClassExW(&wc);

    g_main = CreateSized(L"FF8Launcher", L"FINAL FANTASY VIII Launcher",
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

    ClosePads();
    delete g_bg;
    DeleteObject(g_bgBrush);
    Gdiplus::GdiplusShutdown(token);
    CoUninitialize();
    return 0;
}