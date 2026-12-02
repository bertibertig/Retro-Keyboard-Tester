/* adapters.c - known PS/2 / AT / XT -> USB adapters, converters and KVMs.
 *
 * Sources (checked 2026-12):
 *   linux-usb ID database   http://www.linux-usb.org/usb.ids
 *   Linux drivers/hid/hid-ids.h, hid-quirks.c
 *   TMK / QMK converter firmware (config.h), tmk descriptor dumps
 *   deskthority.net wiki (Belkin F5U119, Adapter, Converter), vogons.org
 * Names of generic chips (Holtek, FTDI, Cypress) may also appear in other
 * products, so they are reported as "probably" an adapter. */
#include "app.h"
#include <wchar.h>

typedef struct {
    unsigned short vid, pid;
    const char *name;
    int kind;               /* 0 cheap adapter, 1 active converter, 2 KVM, 3 generic chip */
    const char *note_en, *note_de;
    const char *product;    /* required product string substring, 0 = any */
} Adapter;

#define N6_EN "USB boot keyboard: max. 6 keys at once (6KRO)."
#define N6_DE "USB-Boot-Tastatur: max. 6 Tasten gleichzeitig (6KRO)."

static const Adapter adapters[] = {
    { 0x0a81, 0x0205, "Chesen PS/2 Keyboard+Mouse Adapter (e.g. Belkin F5U119vE1)", 0,
      "Cheap adapter; the F5U119 family is known for controllers that reset periodically (keyboard stops, LEDs flash). " N6_EN,
      "Billig-Adapter; die F5U119-Familie ist für Controller bekannt, die sich zeitweise zurücksetzen (Tastatur hängt, LEDs blinken). " N6_DE, 0 },
    { 0x0518, 0x0001, "EzKEY USB to PS/2 adaptor", 0, N6_EN, N6_DE, 0 },
    { 0x13ba, 0x0017, "PCPlay PS/2 Keyboard+Mouse Adapter", 0, N6_EN, N6_DE, 0 },
    { 0x0e8f, 0x0020, "GreenAsia PS/2 adapter", 0, N6_EN, N6_DE, 0 },
    { 0x0b39, 0x0001, "Omnidirectional Control Tech Composite USB PS2 Converter", 0, N6_EN, N6_DE, 0 },
    { 0x0d3d, 0x0040, "Tangtop PS/2 Adapter", 0, N6_EN, N6_DE, 0 },
    { 0x10d5, 0x0004, "Uni Class PS/2 Converter", 0, N6_EN, N6_DE, 0 },
    { 0x074e, 0x0001, "Digital Stream PS/2 Adapter", 0, N6_EN, N6_DE, 0 },
    { 0x074e, 0x0002, "Digital Stream PS/2 Adapter", 0, N6_EN, N6_DE, 0 },
    { 0x0711, 0x0240, "Magic Control Tech PS/2 to USB Converter", 0, N6_EN, N6_DE, 0 },
    { 0x0711, 0x0260, "Magic Control Tech PS/2 Keyboard and Mouse adapter", 0, N6_EN, N6_DE, 0 },
    { 0x108b, 0x0005, "Grand-tek HID Keyboard/Mouse PS/2 Translator", 0, N6_EN, N6_DE, 0 },
    { 0x04d9, 0x1400, "Holtek PS/2 keyboard + mouse controller", 3,
      "Generic chip, probably a PS/2 adapter (also used inside keyboards).",
      "Generischer Chip, vermutlich PS/2-Adapter (steckt auch in Tastaturen).", 0 },
    { 0x0403, 0x8371, "FTDI PS/2 Keyboard and Mouse", 3,
      "Generic chip, probably a PS/2 adapter.", "Generischer Chip, vermutlich PS/2-Adapter.", 0 },
    { 0x04b4, 0x8329, "Cypress USB to keyboard/mouse converter", 3,
      "Cypress based adapters are reported to be among the more compatible ones.",
      "Cypress-basierte Adapter gelten als vergleichsweise kompatibel.", 0 },
    { 0x0557, 0x2004, "ATEN UC-100KM PS/2 adapter", 0,
      "Reported to mishandle multiple key presses on some units: watch the rollover test.",
      "Bei manchen Exemplaren Probleme mit mehreren gleichzeitigen Tasten: Rollover-Test beachten.", 0 },
    { 0x050d, 0x0119, "Belkin F5U120-PC dual PS/2 port adapter", 0, N6_EN, N6_DE, 0 },
    { 0x085a, 0x000b, "Xircom Portstation dual PS/2 port", 0, N6_EN, N6_DE, 0 },
    { 0x05f3, 0x020b, "PI Engineering PS/2 adapter", 0, "", "", 0 },
    { 0x16c0, 0x047d, "Soarer's Keyboard Converter (XT/AT/PS/2/Terminal)", 1,
      "Active converter, handles all scan code sets; configurable.",
      "Aktiver Konverter für alle Scancode-Sets, konfigurierbar.", "Soarer" },
    { 0xfeed, 0x6512, "TMK/QMK PS/2 or XT keyboard converter", 1,
      "Active converter with NKRO support.", "Aktiver Konverter mit NKRO.", 0 },
    { 0xfeed, 0x1bee, "TMK IBM PC keyboard converter (XT/AT/PS/2/Terminal)", 1,
      "Active converter, scan code sets 1/2/3, NKRO.", "Aktiver Konverter, Scancode-Set 1/2/3, NKRO.", 0 },
    { 0xfeed, 0x6535, "TMK/QMK IBM Terminal (122 keys, set 3) converter", 1,
      "Active converter for terminal keyboards.", "Aktiver Konverter für Terminal-Tastaturen.", 0 },
    { 0x1d50, 0x60c0, "Nucular keyboard adapter (open hardware)", 1, "", "", 0 },
    { 0x0557, 0x2202, "ATEN CS124U Miniview II KVM", 2, "", "", 0 },
    { 0x0557, 0x2204, "ATEN 2-port KVM", 2, "", "", 0 },
    { 0x0557, 0x2205, "ATEN 4-port KVM", 2, "", "", 0 },
    { 0x0557, 0x2208, "ATEN 4-port KVM", 2, "", "", 0 },
    { 0x0557, 0x2213, "ATEN CS682 2-port USB DVI KVM", 2, "", "", 0 },
    { 0x0557, 0x2220, "ATEN CS1758 KVM", 2, "", "", 0 },
    { 0x0557, 0x8021, "ATEN CS692 KVM", 2, "", "", 0 },
    { 0x050d, 0x3201, "Belkin Flip KVM (F1DF102U/F1DG102U)", 2, "", "", 0 },
    { 0x050d, 0x0102, "Belkin Flip KVM", 2, "", "", 0 },
    { 0x050d, 0x0108, "Belkin F1DE108B KVM", 2, "", "", 0 },
    { 0x0430, 0xcdab, "Raritan KVM dongle", 2, "", "", 0 },
    { 0x0430, 0x0406, "Fujitsu Component KVM switch", 2, "", "", 0 },
    { 0x14dd, 0x1007, "Raritan D2CIM-VUSB KVM connector", 2, "", "", 0 },
    { 0x0624, 0x0294, "Avocent (Dell 03R874) KVM dongle", 2, "", "", 0 },
    { 0x0624, 0x0013, "Avocent SC Secure KVM", 2, "", "", 0 },
    { 0x10d5, 0x5552, "Uni Class KVM", 2, "", "", 0 },
    { 0x10d5, 0x55a2, "Uni Class 2-port KVM", 2, "", "", 0 },
    { 0x06f2, 0x0011, "Emine KVM switch", 2, "", "", 0 },
    { 0x3333, 0x3333, "InLine 60652K 2-port KVM", 2, "", "", 0 }
};

/* Describes the adapter a USB device belongs to. Returns FALSE if unknown. */
BOOL adapter_lookup(unsigned short vid, unsigned short pid, const WCHAR *product, WCHAR *buf, int n)
{
    static const WCHAR *const kinds[2][4] = {
        { L"PS/2→USB adapter", L"Converter", L"KVM", L"probably PS/2→USB adapter" },
        { L"PS/2→USB-Adapter", L"Konverter", L"KVM", L"vermutlich PS/2→USB-Adapter" }
    };
    unsigned i;
    for (i = 0; i < sizeof(adapters) / sizeof(adapters[0]); i++) {
        const Adapter *a = &adapters[i];
        WCHAR name[128], note[300], need[32];
        if (a->vid != vid || a->pid != pid) continue;
        if (a->product) {
            utf8_to_w(a->product, need, 32);
            if (!product || !wcsstr(product, need)) continue;
        }
        utf8_to_w(a->name, name, 128);
        utf8_to_w(g_lang_de ? a->note_de : a->note_en, note, 300);
        _snwprintf(buf, n, L"%s: %s%s%s", kinds[g_lang_de ? 1 : 0][a->kind], name, note[0] ? L" – " : L"", note);
        buf[n - 1] = 0;
        return TRUE;
    }
    return FALSE;
}
