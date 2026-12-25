/* SPDX-License-Identifier: GPL-3.0-or-later
 * NFS II SE, NFS III and High Stakes: the menus' mouse pointer follows the real one.
 *
 * These games keep the pointer they draw themselves: DirectInput gives them movements, which they add up from wherever
 * the pointer was (in 1998 the system's own pointer was hidden, so nothing showed the difference). In a window the two
 * started apart and stayed apart, and the keyboard's menu moves, which place the game's pointer, added to it. Now each
 * movement of the real mouse puts the game's pointer where the mouse is; until it moves, the keyboard's place stands.
 * A new screen or box also moves the game's pointer, onto its default button, for the keyboard. With the mouse in use
 * that made the pointer leave the hand and jump back at the next movement, so the move waits: it is made when a key or a
 * pad button is pressed, and dropped when the mouse moves on.
 *
 * The including file defines, for its executable: G_PTR (min x, min y, max x, max y, x, y: six ints in a row),
 * MP_READ / MP_READ_ORIG (read the pointer: eax buttons, edx x, ebx y, ecx wheel (not in NFS II SE), each NULL or an int *), MP_MOVE_ORIG
 * (place the pointer: eax x, edx y) and MP_WIDE_EXT() (the extra width on each side of the picture shown now). */
#include <math.h>
#include <string.h>
#include "x86.h"
#include "menu_pointer.h"

enum { G_MIN_X = G_PTR, G_MIN_Y = G_PTR + 4, G_MAX_X = G_PTR + 8, G_MAX_Y = G_PTR + 12, G_PTR_X = G_PTR + 16, G_PTR_Y = G_PTR + 20 };

static uint32_t mp_clamp(int v, uint32_t lo, uint32_t hi) {
    return v < (int)rd32(lo) ? rd32(lo) : v > (int)rd32(hi) ? rd32(hi) : (uint32_t)v;
}

static int waiting;                 /* a move of the pointer to a default button, not made yet: to these places */
static uint32_t wait_x, wait_y;
extern void MP_MOVE_ORIG(X86 *c);
static void menu_pointer_move(X86 *c) {     /* in place of the game's own move */
    if (!menu_pointer_mouse_used()) { waiting = 0; MP_MOVE_ORIG(c); return; }
    waiting = 1;
    wait_x = c->r[EAX];
    wait_y = c->r[EDX];
    c->r[ESP] += 4;                 /* the return address, as the game's ret pops it */
}
static void make_waiting_move(X86 *c) {
    uint32_t keep[8];
    waiting = 0;
    memcpy(keep, c->r, sizeof keep);
    c->r[EAX] = wait_x;
    c->r[EDX] = wait_y;
    c->r[ESP] -= 4;
    wr32(c->r[ESP], 0);
    MP_MOVE_ORIG(c);
    memcpy(c->r, keep, sizeof keep);
}

extern void MP_READ_ORIG(X86 *c);
void MP_READ(X86 *c) {
    static int seen_x, seen_y, ready, again;
    uint32_t px = c->r[EDX], py = c->r[EBX], b;
    int x, y;
    if (waiting && !menu_pointer_mouse_used()) make_waiting_move(c);
    MP_READ_ORIG(c);
    win32_cursor(&x, &y, &b);
    menu_pointer_polled();
    if (!ready) {                   /* the mouse has not moved yet: the game's own place for its pointer stands */
        ready = 1;
        seen_x = x;
        seen_y = y;
    }
    int moved = x != seen_x || y != seen_y;
    if (!moved && !again) return;
    if (moved) waiting = 0;
    again = moved;                  /* a movement made since the game read the device is added by its next call */
    seen_x = x;
    seen_y = y;
    /* the runtime spreads 0..639 over the whole picture; in a 16:9 race the pause menus are its 4:3 middle */
    float e = MP_WIDE_EXT();
    if (e > 0) x = (int)lrintf((float)x * (640 + 2 * e) / 640 - e);
    wr32(G_PTR_X, mp_clamp(x, G_MIN_X, G_MAX_X));
    wr32(G_PTR_Y, mp_clamp(y, G_MIN_Y, G_MAX_Y));
    if (px) wr32(px, rd32(G_PTR_X));
    if (py) wr32(py, rd32(G_PTR_Y));
}
