/* SPDX-License-Identifier: GPL-3.0-or-later
 * NFS III: the menus' mouse pointer follows the real one.
 *
 * The game keeps the pointer it draws itself: DirectInput gives it movements, which it adds up from wherever the pointer
 * was (in 1998 the system's own pointer was hidden, so nothing showed the difference). In a window the two started apart
 * and stayed apart, and the keyboard's menu moves, which place the game's pointer, added to it. Now each movement of the
 * real mouse puts the game's pointer where the mouse is; until it moves, the keyboard's place stands.
 * While the game draws a pointer the system's one is an empty picture over the window; in the port's own menu (F1) and
 * outside the window it is the usual arrow. */
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include "x86.h"

/* the few SDL3 calls used here (a game's files are compiled on the player's Mac, without SDL's headers) */
enum { SDL_EVENT_MOUSE_MOTION_ = 0x400 };
extern bool SDL_AddEventWatch(bool (*filter)(void *, void *), void *userdata);
extern void *SDL_CreateCursor(const uint8_t *data, const uint8_t *mask, int w, int h, int hot_x, int hot_y);
extern void *SDL_GetDefaultCursor(void);
extern bool SDL_SetCursor(void *cursor);
extern uint64_t SDL_GetTicks(void);

enum { G_MIN_X = 0x5f38e0, G_MIN_Y = 0x5f38e4, G_MAX_X = 0x5f38e8, G_MAX_Y = 0x5f38ec, G_PTR_X = 0x5f38f0, G_PTR_Y = 0x5f38f4 };

int overlay_is_open(void);                              /* the port's own menu (F1) */
void win32_cursor(int *x, int *y, uint32_t *buttons);   /* user32.c: the real mouse in the game's 640 x 480 */

float nfs3_wide_ext(void);                              /* render.c */

static uint64_t last_poll_ms;                           /* the game asked for its pointer: it is in a menu */

static uint32_t clamp(int v, uint32_t lo, uint32_t hi) {
    return v < (int)rd32(lo) ? rd32(lo) : v > (int)rd32(hi) ? rd32(hi) : (uint32_t)v;
}

/* the event watch runs on the main thread as SDL reads the mouse */
static bool watch(void *user, void *event) {
    static void *blank, *arrow;
    static int is_blank;
    (void)user;
    if (*(uint32_t *)event != SDL_EVENT_MOUSE_MOTION_) return true;
    if (!blank) {
        static const uint8_t none[8];
        blank = SDL_CreateCursor(none, none, 8, 8, 0, 0);
        arrow = SDL_GetDefaultCursor();
        if (!blank) return true;
    }
    uint64_t at = __atomic_load_n(&last_poll_ms, __ATOMIC_RELAXED);
    int want = at && SDL_GetTicks() - at < 500 && !overlay_is_open();
    if (want != is_blank) SDL_SetCursor(want ? blank : arrow);
    is_blank = want;
    return true;
}

extern void orig_f_00435310(X86 *c);
void f_00435310(X86 *c) {           /* read the pointer: eax buttons, edx x, ebx y, ecx wheel (each NULL or an int *) */
    static int seen_x, seen_y, ready, again;
    uint32_t px = c->r[EDX], py = c->r[EBX], b;
    int x, y;
    orig_f_00435310(c);
    win32_cursor(&x, &y, &b);
    __atomic_store_n(&last_poll_ms, SDL_GetTicks() | 1, __ATOMIC_RELAXED);
    if (!ready) {                   /* the mouse has not moved yet: the game's own place for its pointer stands */
        ready = 1;
        seen_x = x;
        seen_y = y;
        SDL_AddEventWatch(watch, 0);
    }
    int moved = x != seen_x || y != seen_y;
    if (!moved && !again) return;
    again = moved;                  /* a movement made since the game read the device is added by its next call */
    seen_x = x;
    seen_y = y;
    /* the runtime spreads 0..639 over the whole picture; in a 16:9 race the pause menus are its 4:3 middle */
    float e = nfs3_wide_ext();
    if (e > 0) x = (int)lrintf((float)x * (640 + 2 * e) / 640 - e);
    wr32(G_PTR_X, clamp(x, G_MIN_X, G_MAX_X));
    wr32(G_PTR_Y, clamp(y, G_MIN_Y, G_MAX_Y));
    if (px) wr32(px, rd32(G_PTR_X));
    if (py) wr32(py, rd32(G_PTR_Y));
}
