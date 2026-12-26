/* SPDX-License-Identifier: GPL-3.0-or-later
 * NFS SE: with the automatic gearbox the car drives off when the gas is pressed (the overlay's Race page; settings.ini
 * key auto_drive).
 *
 * As made in 1996, an automatic car starts every race in neutral, and is put back in neutral after a crash: the gas only
 * revs the engine until the player shifts up once. Here that one shift up is given for the player when the gas is
 * pressed. It is the game's own shift, added to the player's input where the game has just read it (0x4397f4) and before
 * it is recorded (0x44db34), so a replay plays it like any other; the simulation is not touched, and a replay made
 * without it is not changed.
 *
 * The selector is the player's car's +0x3e9: 0 manual gearbox, 1 reverse, 2 neutral, 3 drive (the gear is +0x3ed: -2, -1,
 * 0 first...). A neutral the player chose (shifted down out of drive) stays, so reverse can be reached with the gas down.
 * The game takes shifts from 3 s of race time on (0x438c84): at the start this comes no earlier than
 * the player could shift. */
#include <stdlib.h>
#include "../../runtime/win32/win32.h"
#include "overlay_options.h"

enum {
    G_INPUT = 0x4fb704,             /* the first player's input: bits 6-11 pedals (30 none, less gas, more brake) */
    IN_UP = 0x1000, IN_DOWN = 0x2000,
    G_PLAYERS = 0x4fb7e0, G_TIME = 0x513e70 /* race time, 1/100 s */, G_CARS = 0x509e1c,
    CAR_PLAYER = 0x47d, CAR_LAST_SHIFT = 0x3d5, CAR_SELECTOR = 0x3e9,
    DRIVE = 3, NEUTRAL = 2,
    SETTLE = 6                      /* inputs in neutral before a shift: a crash puts the car there again and again */
};

static int on = 1;                  /* NFSPC_AUTO_DRIVE=0: off, whatever the setting says (tests) */

extern void orig_f_004397f4(X86 *c);
void f_004397f4(X86 *c) {           /* read every player's input for the next steps */
    static uint32_t before;
    static int chosen, still;
    orig_f_004397f4(c);
    uint32_t car = rd32(G_CARS);
    if (!on || rd32(G_PLAYERS) != 1 || !car || rd32(car + CAR_PLAYER) != 0) { before = 0; return; }
    uint32_t in = rd32(G_INPUT), sel = rd32(car + CAR_SELECTOR), t = rd32(G_TIME);
    if (sel != NEUTRAL || t < 300) { chosen = 0; still = t < 300 ? SETTLE : 0; }
    else {
        if (before == DRIVE && rd32(car + CAR_LAST_SHIFT) == 1) chosen = 1;
        if (still < SETTLE) still++;
        int gas = (int)(in >> 6 & 0x3f) < 30 - 4;
        /* the game takes a shift when the button goes down: not while its last input was a shift up */
        if (gas && !chosen && still >= SETTLE && !(in & (IN_UP | IN_DOWN)) && rd32(car + CAR_LAST_SHIFT) != 2)
            wr32(G_INPUT, in | IN_UP);
    }
    before = sel;
}

static const char *const choices[] = { "Original", "On" };
static const char *const values[] = { "0", "1" };
static void apply(int choice, int at_start) {
    if (at_start && getenv("NFSPC_AUTO_DRIVE")) return;
    on = choice != 0;
}

void nfs1_autostart_setup(void) {
    if (getenv("NFSPC_AUTO_DRIVE")) on = atoi(getenv("NFSPC_AUTO_DRIVE")) != 0;
    static const OverlayOption row = {
        .page = "Race", .label = "Automatic drives off",
        .help = "With the automatic gearbox, pressing the gas puts the car in drive at the start and after a crash. "
                "Original: the car waits in neutral until you shift up once, as in 1996.",
        .where = "Races with the automatic gearbox, at once.",
        .choices = choices, .n = 2, .def = 1, .key = "auto_drive", .values = values, .apply = apply };
    host_add_option(&row);
}
