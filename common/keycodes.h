/*
 * keycodes.h - key identifiers shared by all frontends (C89).
 *
 * A key id is the scan code set 1 make code as the system sees it
 * (i.e. after 8042 translation):
 *   0x00xx  plain make code (0x01..0x7F)
 *   0xE0xx  E0-prefixed make code
 *   0xE11D  Pause (E1 1D 45)
 *   0xF0xx  "VK only" (Windows: key without scan code, xx = virtual key)
 */
#ifndef RKT_KEYCODES_H
#define RKT_KEYCODES_H

#define KC_PAUSE        0xE11Du
#define KC_VKONLY(vk)   (0xF000u | ((vk) & 0xFFu))
#define KC_IS_VKONLY(id) (((id) & 0xFF00u) == 0xF000u)

/* number of distinct trackable keys (index space of kc_index) */
#define KC_INDEX_COUNT  257

/* map key id to 0..KC_INDEX_COUNT-1, or -1 if not trackable */
int kc_index(unsigned id);
/* inverse of kc_index */
unsigned kc_from_index(int idx);

/* Alternative codes that belong to another physical key:
   E0 46 (Ctrl+Pause = Break) -> Pause, 54 (Alt+PrintScreen = SysRq) -> E0 37,
   E0 45 -> Num Lock.
   Returns 0 if there is no alias. */
unsigned kc_alias(unsigned id);

/* Format make/break bytes as hex text ("E0 48", "E0 F0 75").
   buf must hold at least 32 chars. Returns buf. "--" if unknown. */
char *kc_set1_str(unsigned id, int down, char *buf);
char *kc_set2_str(unsigned id, int down, char *buf);

/* English key name, or 0 if unknown */
const char *kc_name(unsigned id);

#endif
