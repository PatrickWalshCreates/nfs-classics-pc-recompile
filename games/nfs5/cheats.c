/* SPDX-License-Identifier: GPL-3.0-or-later
 * Porsche Unleashed: the overlay's Cheats page.
 * Cars: 0x4f3e40 makes the car lists; the game's own CHEATALLCARS flag (0x691a04) puts every car in them.
 * Tracks: 0x4fbc10 makes the track lists from every track (0x691d00, a vector of pointers); a track of type 3 (+0x6c) is
 * left out until its tournament is open in the evolution, except in multiplayer. With the row on, the type reads 0 while
 * the lists are made.
 * Money: the open evolution's (0x691d90), 50,000 as the game's own CHEATCASH (0x50fd90).
 * The first two are settings of the port (settings.ini): the player's save is not touched. */
#include "../../runtime/win32/win32.h"
#include "../../runtime/host/host.h"
#include "overlay_options.h"

static int all_cars, all_tracks;

void orig_f_004f3e40(X86 *c);
void f_004f3e40(X86 *c) {
    M[0x691a04] = (uint8_t)all_cars;
    orig_f_004f3e40(c);
}

void orig_f_004fbc10(X86 *c);
void f_004fbc10(X86 *c) {
    static uint32_t opened[64];
    int n = 0;
    uint32_t v = rd32(0x691d00);
    if (all_tracks && v)
        for (uint32_t p = rd32(v), end = rd32(v + 4); p < end && n < 64; p += 4) {
            uint32_t t = rd32(p);
            if (rd16(t + 0x6c) != 3) continue;
            wr16(t + 0x6c, 0);
            opened[n++] = t;
        }
    orig_f_004fbc10(c);
    while (n) wr16(opened[--n] + 0x6c, 3);
}

static void cars_apply(int choice, int at_start) { (void)at_start; all_cars = choice == 1; }
static void tracks_apply(int choice, int at_start) { (void)at_start; all_tracks = choice == 1; }
static int added;
static void money(void) {
    int32_t m = (int32_t)rd32(0x691d90);
    if (m >= 900000000) return;
    wr32(0x691d90, (uint32_t)(m + 50000));
    added = 1;
}
static const char *money_text(void) { return added ? "Added. Add 50,000 more" : "Add 50,000"; }

void nfs5_cheats_setup(void) {
    static const char *const off_on[] = { "Off", "On" }, *const values[] = { "off", "on" };
    static const OverlayOption rows[] = {
        { .page = "Cheats", .label = "All Cars", .help = "Every car, whatever you have won. Your save is not changed.", .where = "The next time a car screen opens.",
          .choices = off_on, .n = 2, .key = "cheat_cars", .values = values, .apply = cars_apply },
        { .page = "Cheats", .label = "All Tracks", .help = "Every track, whatever you have reached in Evolution. Your save is not changed.", .where = "The next time a track screen opens.",
          .choices = off_on, .n = 2, .key = "cheat_tracks", .values = values, .apply = tracks_apply },
        { .page = "Cheats", .label = "Evolution Money", .help = "50,000 more for the Evolution you have open. Open it first.", .where = "Evolution.",
          .action = money, .action_text = money_text },
    };
    for (unsigned i = 0; i < sizeof rows / sizeof rows[0]; i++) host_add_option(&rows[i]);
}
