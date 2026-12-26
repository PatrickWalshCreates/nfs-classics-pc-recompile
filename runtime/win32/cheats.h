/* SPDX-License-Identifier: GPL-3.0-or-later
 * The overlay's Cheats page for the games that take typed codes (games/nfs2..nfs4/cheats.c). A row gives its code to the
 * game's own function for typed letters, on the game's thread and where the game itself calls it (in the menus), so a
 * cheat is exactly what typing the code does: the game's sound, its flags, its lists. A row chosen in a race waits for
 * the menus. Nothing is changed until a row is chosen. */
#ifndef CHEATS_H
#define CHEATS_H
#include "win32.h"
#include "overlay_options.h"
#include "../host/host.h"

typedef struct {
    const char *code, *label, *help, *where;
    int (*on)(void);                    /* the game's own flags say it is on (or unlocked) */
    int (*ready)(void);                 /* NULL: always; 0: the code does nothing on this screen */
    void (*around)(int before);         /* NULL, or called before (1) and after (0) the letters */
    const char *do_text, *on_text, *not_ready_text;     /* what the row says */
} Cheat;

static const Cheat *cheat_list;
static int cheat_n;
static unsigned cheat_asked;            /* bit per row: chosen, not yet typed */

static const char *cheat_text(int k) {
    const Cheat *t = &cheat_list[k];
    if (__atomic_load_n(&cheat_asked, __ATOMIC_ACQUIRE) >> k & 1) return "Waits for the menus";
    if (t->on && t->on()) return t->on_text ? t->on_text : "On";
    if (t->ready && !t->ready()) return t->not_ready_text;
    return t->do_text ? t->do_text : "Turn on";
}
static void cheat_choose(int k) {
    const Cheat *t = &cheat_list[k];
    if ((t->on && t->on()) || (t->ready && !t->ready())) return;
    __atomic_fetch_or(&cheat_asked, 1u << k, __ATOMIC_RELEASE);
}
#define CHEAT_ROW(k) static void cheat_act_##k(void) { cheat_choose(k); } static const char *cheat_text_##k(void) { return cheat_text(k); }
CHEAT_ROW(0) CHEAT_ROW(1) CHEAT_ROW(2) CHEAT_ROW(3) CHEAT_ROW(4) CHEAT_ROW(5) CHEAT_ROW(6) CHEAT_ROW(7) CHEAT_ROW(8) CHEAT_ROW(9) CHEAT_ROW(10)
CHEAT_ROW(11)
#define CHEAT_FN(k) { cheat_act_##k, cheat_text_##k }
static const struct { void (*act)(void); const char *(*text)(void); } cheat_fn[] = {
    CHEAT_FN(0), CHEAT_FN(1), CHEAT_FN(2), CHEAT_FN(3), CHEAT_FN(4), CHEAT_FN(5), CHEAT_FN(6), CHEAT_FN(7), CHEAT_FN(8), CHEAT_FN(9), CHEAT_FN(10),
    CHEAT_FN(11) };

static void cheats_add(const Cheat *list, int n) {
    cheat_list = list;
    cheat_n = n;
    for (int k = 0; k < n && k < (int)(sizeof cheat_fn / sizeof cheat_fn[0]); k++) {
        OverlayOption o = { .page = "Cheats", .label = list[k].label, .help = list[k].help, .where = list[k].where,
                            .action = cheat_fn[k].act, .action_text = cheat_fn[k].text };
        host_add_option(&o);
    }
}

/* In a hook the menus' loop calls, after the game's own call. typed: the game's function for a typed letter (the letter in
 * eax, all registers kept). */
static void cheats_type(X86 *c, void (*typed)(X86 *)) {
    unsigned asked = __atomic_exchange_n(&cheat_asked, 0, __ATOMIC_ACQ_REL);
    if (!asked) return;
    X86 keep = *c;
    for (int k = 0; k < cheat_n; k++) {
        const Cheat *t = &cheat_list[k];
        if (!(asked >> k & 1) || (t->ready && !t->ready())) continue;
        if (t->around) t->around(1);
        for (const char *p = t->code; *p; p++) {
            push32(c, 0);               /* its return address: the function's ret pops it */
            c->r[EAX] = (uint8_t)*p;
            typed(c);
            c->r[ESP] = keep.r[ESP];
        }
        if (t->around) t->around(0);
        x86_log("[cheats] %s\n", t->code);
    }
    *c = keep;
}
#endif
