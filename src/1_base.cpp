// Grundlagen: Einstellungen und Hilfen.

#include <windows.h>
#include <windowsx.h>
#include <objidl.h>
#include <shellapi.h>
#include <shlwapi.h>
#include <uiautomation.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <map>
#include <mutex>
#include <set>
#include <string>
#include <thread>
#include <utility>
#include <vector>

using std::max;
using std::min;
#include <gdiplus.h>

using ull = unsigned long long;
using u32 = unsigned int;
using std::string;
using std::vector;
using std::wstring;

// ───────────────────────────── Einstellungen ─────────────────────────────

struct SettingDef {
    PCWSTR key;
    bool isInt;
    int defInt;
    PCWSTR defStr, name, nameEn;
};
static const SettingDef kSettings[] = {
//@@SETTINGS_CPP@@
};

static std::atomic<bool> g_english{PRIMARYLANGID(GetUserDefaultUILanguage()) != LANG_GERMAN};
static PCWSTR T(PCWSTR de, PCWSTR en) { return g_english ? en : de; }

static std::mutex g_setMx;
static std::map<wstring, wstring> g_set;

static wstring IniPath() {
    WCHAR p[MAX_PATH];
    GetModuleFileNameW(nullptr, p, MAX_PATH);
    wstring s = p;
    return s.substr(0, s.rfind(L'\\') + 1) + L"NeonBase.ini";
}
static void WriteDefaultIni() {
    wstring path = IniPath();
    HANDLE h = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return;
    wstring t = wstring(L"\xFEFF") + T(L"; Neon Base. Speichern genügt, Änderungen gelten sofort.", L"; Neon Base. Just save, changes apply immediately.") + L"\r\n[NeonBase]\r\n";
    for (auto& d : kSettings)
        t += wstring(L"; ") + T(d.name, d.nameEn) + L"\r\n" + d.key + L"=" + (d.isInt ? std::to_wstring(d.defInt) : wstring(d.defStr)) + L"\r\n";
    DWORD n;
    WriteFile(h, t.data(), (DWORD)(t.size() * 2), &n, nullptr);
    CloseHandle(h);
}
static void UpgradeIni() {  // ini einer älteren Fassung: neue Schlüssel ergänzen, neue Räume anhängen
    wstring path = IniPath();
    WCHAR buf[2048];
    auto get = [&](PCWSTR k) { GetPrivateProfileStringW(L"NeonBase", k, L"\x01", buf, 2048, path.c_str()); return wstring(buf); };
    auto put = [&](PCWSTR k, const wstring& v) { WritePrivateProfileStringW(L"NeonBase", k, v.c_str(), path.c_str()); };
    wstring known = get(L"knownRooms"), rooms = get(L"rooms"), all;
    if (known == L"\x01") {
        known = L"pc,lounge,bedroom,toilet,gaming,plants,lab,armory,datacenter";
        if (get(L"daytime") != L"\x01") known += L",cinema";
        if (get(L"daytime") == L"night") put(L"daytime", L"auto");  // ab dieser Fassung folgen die Fenster der Uhr
    }
    for (auto& d : kSettings) {
        if (!wcscmp(d.key, L"knownRooms")) all = d.defStr;
        if (get(d.key) == L"\x01") put(d.key, d.isInt ? std::to_wstring(d.defInt) : wstring(d.defStr));
    }
    if (rooms == L"\x01" || known == all) return;
    for (size_t a = 0; a < all.size();) {
        size_t e = min(all.size(), all.find(L',', a));
        wstring r = all.substr(a, e - a);
        a = e + 1;
        if ((L"," + known + L",").find(L"," + r + L",") == wstring::npos && (L"," + rooms + L",").find(L"," + r + L",") == wstring::npos) rooms += (rooms.empty() ? L"" : L",") + r;
    }
    put(L"rooms", rooms);
    put(L"knownRooms", all);
}
static wstring ReadSetting(const SettingDef& d) {
    WCHAR buf[1024];
    wstring def = d.isInt ? std::to_wstring(d.defInt) : wstring(d.defStr);
    GetPrivateProfileStringW(L"NeonBase", d.key, def.c_str(), buf, 1024, IniPath().c_str());
    return buf;
}
static void StoreSetting(const SettingDef& d, const wstring& v) {
    WritePrivateProfileStringW(L"NeonBase", d.key, v.c_str(), IniPath().c_str());
}

static void LoadSettings() {
    std::map<wstring, wstring> m;
    for (auto& d : kSettings) m[d.key] = ReadSetting(d);
    const wstring& lang = m[L"language"];
    g_english = lang == L"en" || (lang != L"de" && PRIMARYLANGID(GetUserDefaultUILanguage()) != LANG_GERMAN);
    std::lock_guard<std::mutex> l(g_setMx);
    g_set = std::move(m);
}
static wstring S(PCWSTR k) {
    std::lock_guard<std::mutex> l(g_setMx);
    return g_set[k];
}
static int I(PCWSTR k) { return _wtoi(S(k).c_str()); }
static void SetSetting(PCWSTR k, const wstring& v) {
    for (auto& d : kSettings)
        if (!wcscmp(d.key, k)) StoreSetting(d, v);
    LoadSettings();
}

// ───────────────────────────── Hilfen ─────────────────────────────

static std::atomic<bool> g_stop{false};

static ull FtMs(FILETIME f) { return (((ull)f.dwHighDateTime << 32 | f.dwLowDateTime) - 116444736000000000ULL) / 10000; }
static ull EpochMs() {
    FILETIME f;
    GetSystemTimeAsFileTime(&f);
    return FtMs(f);
}
static u32 Hash(const wstring& s) {
    u32 h = 2166136261u;
    for (WCHAR c : s) h = (h ^ c) * 16777619u;
    return h;
}
