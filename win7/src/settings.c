/* settings.c - persistent settings in an INI file.
 * Portable mode: rkt.ini next to the exe is used if it exists,
 * otherwise %APPDATA%\RetroKeyboardTester\rkt.ini. */
#include "app.h"
#include <wchar.h>

Settings g_set = { -1, "", (int)KT_DEFAULT_CHATTER_MS, 0, 0, 1, 1, 0 };

static WCHAR s_path[MAX_PATH];

static const WCHAR *ini_path(void)
{
    WCHAR *p;
    if (s_path[0]) return s_path;
    GetModuleFileNameW(NULL, s_path, MAX_PATH);
    if ((p = wcsrchr(s_path, L'\\')) != NULL) {
        lstrcpyW(p + 1, L"rkt.ini");
        if (GetFileAttributesW(s_path) != INVALID_FILE_ATTRIBUTES) return s_path;
    }
    if (GetEnvironmentVariableW(L"APPDATA", s_path, MAX_PATH - 40)) {
        lstrcatW(s_path, L"\\RetroKeyboardTester");
        CreateDirectoryW(s_path, NULL);
        lstrcatW(s_path, L"\\rkt.ini");
    } else {
        lstrcpyW(s_path, L"rkt.ini");
    }
    return s_path;
}

static int get_int(const WCHAR *key, int def)
{
    return (int)GetPrivateProfileIntW(L"rkt", key, def, ini_path());
}

static void put_int(const WCHAR *key, int v)
{
    WCHAR b[16];
    wsprintfW(b, L"%d", v);
    WritePrivateProfileStringW(L"rkt", key, b, ini_path());
}

void settings_load(void)
{
    WCHAR w[32];
    g_set.lang = get_int(L"lang", -1);
    g_set.chatter_ms = get_int(L"chatter_ms", (int)KT_DEFAULT_CHATTER_MS);
    if (g_set.chatter_ms < 1 || g_set.chatter_ms > 500) g_set.chatter_ms = (int)KT_DEFAULT_CHATTER_MS;
    g_set.sound = get_int(L"sound", 0);
    g_set.blink = get_int(L"blink", 0);
    g_set.autodev = get_int(L"autodev", 1);
    g_set.capture = get_int(L"capture", 1);
    g_set.theme = get_int(L"theme", 0);
    GetPrivateProfileStringW(L"rkt", L"layout", L"", w, 32, ini_path());
    WideCharToMultiByte(CP_UTF8, 0, w, -1, g_set.layout, sizeof(g_set.layout), NULL, NULL);
}

void settings_save(void)
{
    WCHAR w[32];
    put_int(L"lang", g_set.lang);
    put_int(L"chatter_ms", g_set.chatter_ms);
    put_int(L"sound", g_set.sound);
    put_int(L"blink", g_set.blink);
    put_int(L"autodev", g_set.autodev);
    put_int(L"capture", g_set.capture);
    put_int(L"theme", g_set.theme);
    utf8_to_w(g_set.layout, w, 32);
    WritePrivateProfileStringW(L"rkt", L"layout", w, ini_path());
}
