/* SPDX-License-Identifier: GPL-3.0-or-later
 * NFS SE: one mouse pointer, and it stays in the hand.
 *
 * The game draws its own arrow where the mouse is, so the system's one over the window goes. A new screen puts the
 * pointer on its default item, for the keyboard. With the mouse in use that took the pointer away until the next
 * movement, so the move waits: it is made when a key or a pad button is pressed, and dropped when the mouse moves on. */
#include "../../runtime/win32/win32.h"
#include "../../runtime/win32/menu_pointer.h"

#include <string.h>

enum { G_BUTTONS = 0x52cdb4, A_MOUSE_EVENT = 0x4772f8 };     /* the mouse handler (cdecl: x, y, buttons, notify) */

static int waiting;
static uint32_t wait_x, wait_y;

extern void orig_f_004772bc(X86 *c);
void f_004772bc(X86 *c) {           /* place the pointer (cdecl: x, y) */
    if (!menu_pointer_mouse_used()) { waiting = 0; orig_f_004772bc(c); return; }
    waiting = 1;
    wait_x = rd32(c->r[ESP] + 4);
    wait_y = rd32(c->r[ESP] + 8);
    c->r[ESP] += 4;                 /* the return address, as the game's ret pops it */
}

/* the move that waited: SetCursorPos sends a mouse message, but the key is acted on before that one is read, so the
 * game's own place for its pointer is set at once as well */
static void make_waiting_move(X86 *c) {
    uint32_t keep[8], a[4] = { wait_x, wait_y, rd32(G_BUTTONS), 0 };
    waiting = 0;
    memcpy(keep, c->r, sizeof keep);
    x86_callback(c, 0x4772bc, 2, a);
    memcpy(c->r, keep, sizeof keep);
    x86_callback(c, A_MOUSE_EVENT, 4, a);
    memcpy(c->r, keep, sizeof keep);
}

extern void orig_f_0049bb7c(X86 *c);
void f_0049bb7c(X86 *c) {           /* the window procedure (stdcall: window, message, wParam, lParam) */
    uint32_t msg = rd32(c->r[ESP] + 8);
    if (msg == 0x200) {             /* WM_MOUSEMOVE */
        mp_always = 1;
        menu_pointer_polled();
        if (menu_pointer_mouse_used()) waiting = 0;
    }
    if (msg == 0x100 && waiting && !menu_pointer_mouse_used()) make_waiting_move(c);     /* WM_KEYDOWN */
    orig_f_0049bb7c(c);
}
