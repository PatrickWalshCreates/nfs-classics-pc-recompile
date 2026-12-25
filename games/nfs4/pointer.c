/* SPDX-License-Identifier: GPL-3.0-or-later
 * NFS4: the menus' mouse pointer follows the real one (runtime/win32/menu_pointer_dinput.h). The addresses were found
 * from the one place that reads the mouse device's buffered data (IDirectInputDevice::GetDeviceData) and its globals. */
float nfs4_wide_ext(void);          /* render.c */
#define G_PTR 0x689500
#define MP_READ f_0046d730
#define MP_READ_ORIG orig_f_0046d730
#define MP_MOVE_ORIG orig_f_0046d630
#define MP_WIDE_EXT nfs4_wide_ext
#include "../../runtime/win32/menu_pointer_dinput.h"
/* place the pointer: a menu item's own place (0x4ec710), or the same place again inside new limits (0x46d6e0) */
void f_0046d630(X86 *c) {
    if (rd32(c->r[ESP]) == 0x4ec784) menu_pointer_move(c);
    else orig_f_0046d630(c);
}
