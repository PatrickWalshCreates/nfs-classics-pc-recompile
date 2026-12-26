/* SPDX-License-Identifier: GPL-3.0-or-later
 * High Stakes: the overlay's Cheats page. The game takes typed letters in its menus (0x49ff10, letter in eax) and compares
 * them with 22 codes (0x5b856c, each letter stored + 9), but only when 0x7c4808 is set: EA gave that out as a config.dat
 * of its own. Here it is set only while a code is typed. Unlocks, kept in config.dat: 0x7c480c bits 0-5 the bonus cars,
 * 0x7c4810 the tracks. For the next race: 0x7c4d30 (1 GOFAST, 4 MONKEY, 8 MOON, 16 MADLAND, 32 SKYVIEW, 64 OUTMYWAY,
 * 128 RESETYA). GATES and ALLTIERS work on the open career (0x7c4b80, mode 0x7c4bf4 = 4). */
#include "../../runtime/win32/cheats.h"

void f_0049ff10(X86 *c);
void orig_f_00491990(X86 *c);
void f_00491990(X86 *c) {           /* once in each turn of the menus' loop (0x4929df), just before the game takes a key */
    orig_f_00491990(c);
    cheats_type(c, f_0049ff10);
}

static uint32_t enabled, players, mode;
static void enable(int before) {
    if (before) { enabled = rd32(0x7c4808); wr32(0x7c4808, 1); }
    else wr32(0x7c4808, enabled);
}
/* the game takes codes only in some modes: an unlock is typed as if a single race for one player were chosen */
static void any_mode(int before) {
    enable(before);
    if (before) { players = rd32(0x7c4bec); mode = rd32(0x7c4bf4); wr32(0x7c4bec, 0); wr32(0x7c4bf4, 0); }
    else { wr32(0x7c4bec, players); wr32(0x7c4bf4, mode); }
}
static int race_mode(void) { uint32_t p = rd32(0x7c4bec), m = rd32(0x7c4bf4); return p <= 1 && (m == 0 || m == 3); }
static int career(void) { return rd32(0x7c4bec) <= 1 && rd32(0x7c4bf4) == 4; }
static int cars(void) { return (M[0x7c480c] & 0x3f) == 0x3f; }
static int tracks(void) { return rd32(0x7c4810) == 0xffffffffu; }
#define FLAG(name, bit) static int name(void) { return M[0x7c4d30] & bit; }
FLAG(fast, 1) FLAG(moon, 8) FLAG(madland, 16) FLAG(sky, 32) FLAG(outmyway, 64) FLAG(resetya, 128)

#define NEXT "The next single race or hot pursuit only."
#define FUN .ready = race_mode, .around = enable, .not_ready_text = "Single race only"
#define CAREER .ready = career, .around = enable, .not_ready_text = "Open your career"
static const Cheat list[] = {
    { "CARS", "Unlock All Cars", "The three bonus cars and the three pursuit cars. Saved with your game.", "The car menu.", cars, .around = any_mode, .do_text = "Unlock", .on_text = "Unlocked" },
    { "TRACKS", "Unlock All Tracks", "Every track. Saved with your game.", "The track menu.", tracks, .around = any_mode, .do_text = "Unlock", .on_text = "Unlocked" },
    { "ALLTIERS", "Open All Career Tiers", "Every tier of the career you have open. To see them, go back to the main menu and load your career again.", "Career.", 0, CAREER, .do_text = "Open" },
    { "GATES", "Career Money", "$5,000,000 more for the career you have open (the game's code GATES).", "Career.", 0, CAREER, .do_text = "Add $5,000,000" },
    { "GOFAST", "Go Fast", "A much faster car (GOFAST).", NEXT, fast, FUN },
    { "MOON", "Moon Gravity", "Low gravity (MOON).", NEXT, moon, FUN },
    { "MADLAND", "Fast Opponents", "Tougher opponents (MADLAND).", NEXT, madland, FUN },
    { "OUTMYWAY", "Out Of My Way", "Your horn takes the tyres off the cars ahead (OUTMYWAY).", NEXT, outmyway, FUN },
    { "RESETYA", "Reset Ya", "Your horn puts the cars ahead back on the road from standing (RESETYA).", NEXT, resetya, FUN },
    { "SKYVIEW", "Helicopter View", "A camera from above (SKYVIEW).", NEXT, sky, FUN },
};
void nfs4_cheats_setup(void) { cheats_add(list, sizeof list / sizeof list[0]); }
