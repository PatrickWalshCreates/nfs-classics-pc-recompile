/* SPDX-License-Identifier: GPL-3.0-or-later
 * For a game that draws its own mouse pointer in its menus (every game here): the system's
 * pointer is an empty picture over the window while the game draws one, and the usual arrow in the port's own menu (F1)
 * and outside the window. Also says whether the last input was the mouse's.
 * A header, not a runtime file: a game's files are compiled on the player's Mac, without SDL's headers. */
#ifndef MENU_POINTER_H
#define MENU_POINTER_H
#include <stdbool.h>
#include <stdint.h>

/* the few SDL3 calls used here */
enum { SDL_EVENT_KEY_DOWN_ = 0x300, SDL_EVENT_MOUSE_MOTION_ = 0x400, SDL_EVENT_MOUSE_BUTTON_DOWN_ = 0x401,
       SDL_EVENT_GAMEPAD_BUTTON_DOWN_ = 0x651 };
extern bool SDL_AddEventWatch(bool (*filter)(void *, void *), void *userdata);
extern void *SDL_CreateCursor(const uint8_t *data, const uint8_t *mask, int w, int h, int hot_x, int hot_y);
extern void *SDL_GetDefaultCursor(void);
extern bool SDL_SetCursor(void *cursor);
extern uint64_t SDL_GetTicks(void);
int overlay_is_open(void);                              /* the port's own menu (F1) */
void win32_cursor(int *x, int *y, uint32_t *buttons);   /* user32.c: the real mouse over the picture, in the game's screen size (640 x 480 in most menus) */

static int mp_mouse_used;           /* the last input was the mouse's, not a key's or the pad's */
static uint64_t mp_poll_ms;         /* the game asked for its pointer: it is in a menu */
static int mp_always;               /* the game draws one wherever it shows a menu, and says no more than that */

static inline int menu_pointer_mouse_used(void) { return __atomic_load_n(&mp_mouse_used, __ATOMIC_RELAXED); }

/* the event watch runs on the main thread as SDL reads the mouse */
static bool mp_watch(void *user, void *event) {
    static void *blank, *arrow;
    static int is_blank;
    (void)user;
    uint32_t type = *(uint32_t *)event;
    if (type == SDL_EVENT_KEY_DOWN_ || type == SDL_EVENT_GAMEPAD_BUTTON_DOWN_) __atomic_store_n(&mp_mouse_used, 0, __ATOMIC_RELAXED);
    if (type == SDL_EVENT_MOUSE_MOTION_ || type == SDL_EVENT_MOUSE_BUTTON_DOWN_) __atomic_store_n(&mp_mouse_used, 1, __ATOMIC_RELAXED);
    if (type != SDL_EVENT_MOUSE_MOTION_) return true;
    if (!blank) {
        static const uint8_t none[8];
        blank = SDL_CreateCursor(none, none, 8, 8, 0, 0);
        arrow = SDL_GetDefaultCursor();
        if (!blank) return true;
    }
    uint64_t at = __atomic_load_n(&mp_poll_ms, __ATOMIC_RELAXED);
    int want = at && (mp_always || SDL_GetTicks() - at < 500) && !overlay_is_open();
    if (want != is_blank) SDL_SetCursor(want ? blank : arrow);
    is_blank = want;
    return true;
}

/* call it each time the game reads its pointer */
static inline void menu_pointer_polled(void) {
    static int ready;
    __atomic_store_n(&mp_poll_ms, SDL_GetTicks() | 1, __ATOMIC_RELAXED);
    if (!ready) { ready = 1; SDL_AddEventWatch(mp_watch, 0); }
}
#endif
