/* SPDX-License-Identifier: GPL-3.0-or-later
 * NFS III: the overlay's Cheats page. The game takes typed letters in its menus (0x4524e0, letter in eax) and compares
 * them with 21 codes (0x5594e4, each letter stored + 9); 9 of them (SLIP, CHASE, VIP...) lead nowhere in this program and
 * are left out. Unlocks, kept in config.dat: 0x6fd2a8 bits 0-4 the bonus cars, 0x6fd2ac Empire City. For the next race:
 * 0x6fd4fc (1 GOFAST, 4 MONKEY, 8 RUSHHOUR, 16 BULLHORN, 32 MADLAND), cleared by the game after it. */
#include "../../runtime/win32/cheats.h"

void f_004524e0(X86 *c);
void orig_f_0044a6b0(X86 *c);
void f_0044a6b0(X86 *c) {           /* once in each turn of the menus' loop (0x44b403), just before the game takes a key */
    orig_f_0044a6b0(c);
    cheats_type(c, f_004524e0);
}

/* the game takes codes only with a single race or hot pursuit chosen for one player or split screen: an unlock is typed as if they were */
static void any_mode(int before) {
    static uint32_t players, mode;
    if (before) { players = rd32(0x6fd3b0); mode = rd32(0x6fd3b8); wr32(0x6fd3b0, 0); wr32(0x6fd3b8, 0); }
    else { wr32(0x6fd3b0, players); wr32(0x6fd3b8, mode); }
}
static int race_mode(void) { uint32_t p = rd32(0x6fd3b0), m = rd32(0x6fd3b8); return p <= 1 && (m == 0 || m == 3); }
static int cars(void) { return (M[0x6fd2a8] & 0x1f) == 0x1f; }
static int tracks(void) { return rd32(0x6fd2ac) != 0; }
static int fast(void) { return M[0x6fd4fc] & 1; }
static int monkey(void) { return M[0x6fd4fc] & 4; }
static int rush(void) { return M[0x6fd4fc] & 8; }
static int horn(void) { return M[0x6fd4fc] & 16; }
static int madland(void) { return M[0x6fd4fc] & 32; }

#define NEXT "The next single race or hot pursuit only."
#define FUN .ready = race_mode, .not_ready_text = "Single race only"
static const Cheat list[] = {
    { "CARS", "Unlock All Cars", "El Nino, CLK GTR, Jaguar XJR-15 and the two pursuit cars. Saved with your game.", "The car menu.", cars, .around = any_mode, .do_text = "Unlock", .on_text = "Unlocked" },
    { "EMPIRE", "Unlock All Tracks", "The bonus track, Empire City. Saved with your game.", "The track menu.", tracks, .around = any_mode, .do_text = "Unlock", .on_text = "Unlocked" },
    { "GOFAST", "Go Fast", "A much faster car (the game's code GOFAST).", NEXT, fast, FUN },
    { "RUSHHOUR", "Rush Hour", "More traffic (RUSHHOUR).", NEXT, rush, FUN },
    { "MADLAND", "Fast Opponents", "Much faster opponents (MADLAND).", NEXT, madland, FUN },
    { "MONKEY", "Careless Traffic", "Traffic drives badly (MONKEY).", NEXT, monkey, FUN },
    { "BULLHORN", "Talkative Cops", "The police shout at you in a pursuit (BULLHORN).", NEXT, horn, FUN },
};
void nfs3_cheats_setup(void) { cheats_add(list, sizeof list / sizeof list[0]); }
