/* SPDX-License-Identifier: GPL-3.0-or-later
 * NFS III: the menus' mouse pointer follows the real one (runtime/win32/menu_pointer_dinput.h). */
float nfs3_wide_ext(void);          /* render.c */
#define G_PTR 0x5f38e0
#define MP_READ f_00435310
#define MP_READ_ORIG orig_f_00435310
#define MP_MOVE_ORIG orig_f_0049bfc0
#define MP_WIDE_EXT nfs3_wide_ext
#include "../../runtime/win32/menu_pointer_dinput.h"
void f_0049bfc0(X86 *c) { menu_pointer_move(c); }
