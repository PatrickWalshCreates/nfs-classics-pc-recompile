/* SPDX-License-Identifier: GPL-3.0-or-later
 * NFS III: the menus' mouse pointer follows the real one.
 *
 * The game keeps the pointer it draws itself: DirectInput gives it movements, which it adds up from wherever the pointer
 * was (in 1998 the system's own pointer was hidden, so nothing showed the difference). In a window the two started apart
 * and stayed apart, and the keyboard's menu moves, which place the game's pointer, added to it. Now each movement of the
 * real mouse puts the game's pointer where the mouse is; until it moves, the keyboard's place stands.
 * A new screen or box also moves the game's pointer, onto its default button, for the keyboard. With the mouse in use
 * that made the pointer leave the hand and jump back at the next movement, so the move waits: it is made when a key or a
 * pad button is pressed, and dropped when the mouse moves on.
 * While the game draws a pointer the system's one is an empty picture over the window; in the port's own menu (F1) and
 * outside the window it is the usual arrow. */
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include "x86.h"

/* the few SDL3 calls used here (a game's files are compiled on the player's Mac, without SDL's headers) */
enum { SDL_EVENT_KEY_DOWN_ = 0x300, SDL_EVENT_MOUSE_MOTION_ = 0x400, SDL_EVENT_MOUSE_BUTTON_DOWN_ = 0x401,
       SDL_EVENT_GAMEPAD_BUTTON_DOWN_ = 0x651 };
extern bool SDL_AddEventWatch(bool (*filter)(void *, void *), void *userdata);
extern void *SDL_CreateCursor(const uint8_t *data, const uint8_t *mask, int w, int h, int hot_x, int hot_y);
extern void *SDL_GetDefaultCursor(void);
extern bool SDL_SetCursor(void *cursor);
extern uint64_t SDL_GetTicks(void);

enum { G_MIN_X = 0x5f38e0, G_MIN_Y = 0x5f38e4, G_MAX_X = 0x5f38e8, G_MAX_Y = 0x5f38ec, G_PTR_X = 0x5f38f0, G_PTR_Y = 0x5f38f4 };

int overlay_is_open(void);                              /* the port's own menu (F1) */
void win32_cursor(int *x, int *y, uint32_t *buttons);   /* user32.c: the real mouse in the game's 640 x 480 */

float nfs3_wide_ext(void);                              /* render.c */

static int mouse_used;                                  /* the last input was the mouse's, not a key's or the pad's */
static uint64_t last_poll_ms;                           /* the game asked for its pointer: it is in a menu */

static uint32_t clamp(int v, uint32_t lo, uint32_t hi) {
    return v < (int)rd32(lo) ? rd32(lo) : v > (int)rd32(hi) ? rd32(hi) : (uint32_t)v;
}

/* the event watch runs on the main thread as SDL reads the mouse */
static bool watch(void *user, void *event) {
    static void *blank, *arrow;
    static int is_blank;
    (void)user;
    uint32_t type = *(uint32_t *)event;
    if (type == SDL_EVENT_KEY_DOWN_ || type == SDL_EVENT_GAMEPAD_BUTTON_DOWN_) __atomic_store_n(&mouse_used, 0, __ATOMIC_RELAXED);
    if (type == SDL_EVENT_MOUSE_MOTION_ || type == SDL_EVENT_MOUSE_BUTTON_DOWN_) __atomic_store_n(&mouse_used, 1, __ATOMIC_RELAXED);
    if (type != SDL_EVENT_MOUSE_MOTION_) return true;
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

static int waiting;                 /* a move of the pointer to a default button, not made yet: to these places */
static uint32_t wait_x, wait_y;
extern void orig_f_0049bfc0(X86 *c);
void f_0049bfc0(X86 *c) {           /* move the pointer: eax x, edx y */
    if (!__atomic_load_n(&mouse_used, __ATOMIC_RELAXED)) { waiting = 0; orig_f_0049bfc0(c); return; }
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
    orig_f_0049bfc0(c);
    memcpy(c->r, keep, sizeof keep);
}

extern void orig_f_00435310(X86 *c);
void f_00435310(X86 *c) {           /* read the pointer: eax buttons, edx x, ebx y, ecx wheel (each NULL or an int *) */
    static int seen_x, seen_y, ready, again;
    uint32_t px = c->r[EDX], py = c->r[EBX], b;
    int x, y;
    if (waiting && !__atomic_load_n(&mouse_used, __ATOMIC_RELAXED)) make_waiting_move(c);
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
    if (moved) waiting = 0;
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
