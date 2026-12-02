/* devices.c - enumerate keyboards via Raw Input and classify the interface */
#include "app.h"
#include <wchar.h>

KbDevice g_dev[MAX_DEVICES];
int g_ndev;

/* hid.dll and cfgmgr32.dll are loaded on demand */
typedef BOOLEAN (WINAPI *PFN_HidString)(HANDLE, PVOID, ULONG);
typedef DWORD (WINAPI *PFN_CM_Locate)(DWORD *, WCHAR *, ULONG);
typedef DWORD (WINAPI *PFN_CM_GetProp)(DWORD, ULONG, ULONG *, PVOID, ULONG *, ULONG);

static PFN_HidString pHidProduct, pHidManufacturer;
static PFN_CM_Locate pCMLocate;
static PFN_CM_GetProp pCMGetProp;

#define CM_DRP_DEVICEDESC_   0x00000001
#define CM_DRP_FRIENDLYNAME_ 0x0000000D

static void load_apis(void)
{
    static int done;
    HMODULE m;
    if (done) return;
    done = 1;
    if ((m = LoadLibraryW(L"hid.dll")) != NULL) {
        pHidProduct = (PFN_HidString)(void *)GetProcAddress(m, "HidD_GetProductString");
        pHidManufacturer = (PFN_HidString)(void *)GetProcAddress(m, "HidD_GetManufacturerString");
    }
    if ((m = LoadLibraryW(L"cfgmgr32.dll")) != NULL) {
        pCMLocate = (PFN_CM_Locate)(void *)GetProcAddress(m, "CM_Locate_DevNodeW");
        pCMGetProp = (PFN_CM_GetProp)(void *)GetProcAddress(m, "CM_Get_DevNode_Registry_PropertyW");
    }
}

static int hexval(WCHAR c)
{
    if (c >= L'0' && c <= L'9') return c - L'0';
    if (c >= L'A' && c <= L'F') return c - L'A' + 10;
    if (c >= L'a' && c <= L'f') return c - L'a' + 10;
    return -1;
}

static unsigned short parse_hex4(const WCHAR *p)
{
    unsigned v = 0;
    int i, d;
    for (i = 0; i < 4; i++) {
        if ((d = hexval(p[i])) < 0) return 0;
        v = v * 16 + (unsigned)d;
    }
    return (unsigned short)v;
}

static int classify(const WCHAR *path, unsigned short *vid, unsigned short *pid)
{
    WCHAR up[260];
    const WCHAR *p;
    int i;
    for (i = 0; path[i] && i < 259; i++) up[i] = towupper(path[i]);
    up[i] = 0;

    *vid = *pid = 0;
    if ((p = wcsstr(up, L"VID_")) != NULL) *vid = parse_hex4(p + 4);
    if ((p = wcsstr(up, L"PID_")) != NULL) *pid = parse_hex4(p + 4);

    if (wcsstr(up, L"{00001124-") || wcsstr(up, L"{00001812-") || wcsstr(up, L"BTHENUM") ||
        wcsstr(up, L"BTHLEDEVICE"))
        return DEV_BT;
    if (wcsstr(up, L"RDP_KBD") || wcsstr(up, L"TERMINPUT")) return DEV_RDP;
    if (wcsstr(up, L"\\HID#") || wcsstr(up, L"HID#"))
        return (*vid || *pid) ? DEV_USB : DEV_HID;
    if (wcsstr(up, L"ACPI#") || wcsstr(up, L"PNP030") || wcsstr(up, L"*PNP03"))
        return DEV_PS2;
    if (wcsstr(up, L"ROOT#") || wcsstr(up, L"SWD#")) return DEV_VIRTUAL;
    return DEV_UNKNOWN;
}

/* "\\?\HID#VID_x&PID_y#7&abc&0&0000#{guid}" -> "HID\VID_x&PID_y\7&abc&0&0000" */
static void instance_id(const WCHAR *path, WCHAR *out, int n)
{
    const WCHAR *s = path;
    int i = 0;
    const WCHAR *end = wcsrchr(path, L'#');
    if (wcsncmp(s, L"\\\\?\\", 4) == 0 || wcsncmp(s, L"\\??\\", 4) == 0) s += 4;
    while (*s && s != end && i < n - 1) {
        out[i++] = (*s == L'#') ? L'\\' : *s;
        s++;
    }
    out[i] = 0;
}

static BOOL devnode_desc(const WCHAR *path, WCHAR *out, int n)
{
    WCHAR inst[260];
    DWORD dn;
    ULONG type, len;
    if (!pCMLocate || !pCMGetProp) return FALSE;
    instance_id(path, inst, 260);
    if (pCMLocate(&dn, inst, 0) != 0) return FALSE;
    len = (ULONG)(n * sizeof(WCHAR));
    if (pCMGetProp(dn, CM_DRP_FRIENDLYNAME_, &type, out, &len, 0) == 0 && out[0]) return TRUE;
    len = (ULONG)(n * sizeof(WCHAR));
    if (pCMGetProp(dn, CM_DRP_DEVICEDESC_, &type, out, &len, 0) == 0 && out[0]) return TRUE;
    return FALSE;
}

/* product string of a HID keyboard: switch the interface GUID to the HID one */
static BOOL hid_product(const WCHAR *path, WCHAR *out, int n)
{
    WCHAR hidpath[300], prod[127], manu[127];
    const WCHAR *brace = wcsrchr(path, L'{');
    HANDLE h;
    BOOL ok = FALSE;
    if (!pHidProduct || !brace) return FALSE;
    lstrcpynW(hidpath, path, (int)(brace - path) + 1);
    lstrcatW(hidpath, L"{4d1e55b2-f16f-11cf-88cb-001111000030}");
    h = CreateFileW(hidpath, 0, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
    if (h == INVALID_HANDLE_VALUE)
        h = CreateFileW(path, 0, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
    if (h == INVALID_HANDLE_VALUE) return FALSE;
    prod[0] = manu[0] = 0;
    if (pHidProduct(h, prod, sizeof(prod)) && prod[0]) {
        if (pHidManufacturer && pHidManufacturer(h, manu, sizeof(manu)) && manu[0] &&
            wcsncmp(prod, manu, wcslen(manu)) != 0)
            _snwprintf(out, n, L"%s %s", manu, prod);
        else
            lstrcpynW(out, prod, n);
        out[n - 1] = 0;
        ok = TRUE;
    }
    CloseHandle(h);
    return ok;
}

void devices_refresh(void)
{
    RAWINPUTDEVICELIST list[64];
    UINT n = 64, i;
    int counts[2][8] = {{0}};
    load_apis();
    g_ndev = 0;
    if (GetRawInputDeviceList(list, &n, sizeof(RAWINPUTDEVICELIST)) == (UINT)-1) return;
    for (i = 0; i < n && g_ndev < MAX_DEVICES; i++) {
        KbDevice *d;
        UINT len;
        if (list[i].dwType != RIM_TYPEKEYBOARD && list[i].dwType != RIM_TYPEMOUSE) continue;
        d = &g_dev[g_ndev];
        ZeroMemory(d, sizeof(*d));
        d->kind = list[i].dwType == RIM_TYPEMOUSE;
        d->h = list[i].hDevice;
        len = 260;
        if (GetRawInputDeviceInfoW(d->h, RIDI_DEVICENAME, d->path, &len) == (UINT)-1) d->path[0] = 0;
        d->path[259] = 0;
        d->type = classify(d->path, &d->vid, &d->pid);
        d->name[0] = 0;
        if (d->type == DEV_USB || d->type == DEV_BT || d->type == DEV_HID)
            hid_product(d->path, d->name, 128);
        if (!d->name[0] && d->type == DEV_PS2 && !d->kind)
            lstrcpynW(d->name, S(S_PS2_NAME), 128);
        if (!d->name[0]) devnode_desc(d->path, d->name, 128);
        if (!d->name[0]) lstrcpynW(d->name, dev_type_name(d->type), 128);
        d->num = ++counts[d->kind][d->type];
        if (d->vid || d->pid) adapter_lookup(d->vid, d->pid, d->name, d->adapter, 300);
        g_ndev++;
    }
}

int devices_find(HANDLE h)
{
    int i;
    for (i = 0; i < g_ndev; i++)
        if (g_dev[i].h == h) return i;
    return -1;
}

const WCHAR *dev_type_name(int type)
{
    switch (type) {
    case DEV_USB: return S(S_DEV_USB);
    case DEV_PS2: return S(S_DEV_PS2);
    case DEV_BT: return S(S_DEV_BT);
    case DEV_HID: return S(S_DEV_HID);
    case DEV_RDP: return S(S_DEV_RDP);
    case DEV_VIRTUAL: return S(S_DEV_VIRTUAL);
    default: return S(S_DEV_UNKNOWN);
    }
}

void dev_short(int idx, WCHAR *buf, int n)
{
    if (idx < 0 || idx >= g_ndev) {
        lstrcpynW(buf, S(S_DEV_INJECTED), n);
        return;
    }
    if (g_dev[idx].kind)
        _snwprintf(buf, n, L"%s %s #%d", S(S_MOUSE), dev_type_name(g_dev[idx].type), g_dev[idx].num);
    else
        _snwprintf(buf, n, L"%s #%d", dev_type_name(g_dev[idx].type), g_dev[idx].num);
    buf[n - 1] = 0;
}

void dev_long(int idx, WCHAR *buf, int n)
{
    const KbDevice *d;
    if (idx < 0 || idx >= g_ndev) { buf[0] = 0; return; }
    d = &g_dev[idx];
    if (d->adapter[0]) {
        /* "PS/2→USB-Adapter: Name – note" -> "... (VID:PID) · PS/2→USB-Adapter: Name" */
        WCHAR a[300];
        WCHAR *dash;
        lstrcpynW(a, d->adapter, 300);
        if ((dash = wcsstr(a, L" – ")) != NULL) *dash = 0;
        _snwprintf(buf, n, L"[%s #%d] %s (%04X:%04X) · %s", dev_type_name(d->type), d->num,
                   d->name, d->vid, d->pid, a);
    } else if (d->vid || d->pid)
        _snwprintf(buf, n, L"[%s #%d] %s (%04X:%04X)", dev_type_name(d->type), d->num,
                   d->name, d->vid, d->pid);
    else
        _snwprintf(buf, n, L"[%s #%d] %s", dev_type_name(d->type), d->num, d->name);
    buf[n - 1] = 0;
}
