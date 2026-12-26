/* SPDX-License-Identifier: GPL-3.0-or-later
 * NFS2 SE: the overlay's Cheats page. The game takes typed letters in its menus (0x404e34, letter in eax) and compares
 * them with 17 codes (0x4d0064, each letter stored + 9). Unlocks: 0x510b8d bonus cars (1..3), 0x510b8c bit 0 the bonus
 * track, both in config.dat. The others are for the next race: 0x405dc4 puts them into the race and clears them. */
#include "../../runtime/win32/cheats.h"

void orig_f_00404e34(X86 *c);
void f_00404e34(X86 *c) {
    orig_f_00404e34(c);
    cheats_type(c, orig_f_00404e34);
}

static int cars(void) { return M[0x510b8d] >= 3; }
static int track(void) { return M[0x510b8c] & 1; }
static int pioneer(void) { return rd32(0x4e3508) != 0; }
static int slip(void) { return rd32(0x4e3514) != 0; }
static int chase(void) { return rd32(0x4e34f8) != 0; }
static int rush(void) { return rd32(0x4e34fc) != 0; }
static int trex(void) { return M[0x4cfef4] == 0x2b; }
static int rage(void) { return rd32(0x4e3500) != 0; }
static int cows(void) { return rd32(0x4e350c) != 0; }
static int rainbow(void) { return rd32(0x4e3504) != 0; }

#define NEXT "Choose it in the menus: the next race only."
static const Cheat list[] = {
    { "FZR2000", "Unlock All Cars", "The three bonus cars: Bomber BFS, Tombstone and FZR 2000. Saved with your game.", "The car menu.", cars, .do_text = "Unlock", .on_text = "Unlocked" },
    { "HOLLYWOOD", "Unlock All Tracks", "The bonus track, Monolithic Studios. Saved with your game.", "The track menu.", track, .do_text = "Unlock", .on_text = "Unlocked" },
    { "PIONEER", "Pioneer Engine", "More power for your car (the game's code PIONEER).", NEXT, pioneer },
    { "SLIP", "Slippery Roads", "Much less grip (SLIP).", NEXT, slip },
    { "RUSHHOUR", "Rush Hour", "More traffic (RUSHHOUR).", NEXT, rush },
    { "CHASE", "Chase", "The opponents chase you while you lead (CHASE).", NEXT, chase },
    { "ROADRAGE", "Road Rage", "Your horn makes the cars ahead crash (ROADRAGE).", NEXT, rage },
    { "REXHOUR", "T. Rex Traffic", "Dinosaurs instead of cars, yours too (REXHOUR).", NEXT, trex },
    { "MAD", "Flying Cows", "Cows instead of dust behind the wheels (MAD).", NEXT, cows },
    { "KCJONES", "Rainbow Cars", "Cars in changing colours (KCJONES).", NEXT, rainbow },
};
void nfs2_cheats_setup(void) { cheats_add(list, sizeof list / sizeof list[0]); }
