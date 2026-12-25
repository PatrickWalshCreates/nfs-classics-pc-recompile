/* SPDX-License-Identifier: GPL-3.0-or-later
 * NFS II SE: the menus' mouse pointer follows the real one (runtime/win32/menu_pointer_dinput.h). */
float nfs2_wide_ext(void);          /* render.c */
#define G_PTR 0x4e6700
#define MP_READ f_00420620
#define MP_READ_ORIG orig_f_00420620
#define MP_MOVE_ORIG orig_f_004208b0
#define MP_WIDE_EXT nfs2_wide_ext
#include "../../runtime/win32/menu_pointer_dinput.h"
void f_004208b0(X86 *c) { menu_pointer_move(c); }   /* only a menu item's own place comes this way (0x422350) */
