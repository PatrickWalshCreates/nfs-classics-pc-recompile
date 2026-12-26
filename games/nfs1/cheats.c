/* SPDX-License-Identifier: GPL-3.0-or-later
 * NFS SE: the overlay's Cheats page. The game counts tournaments won (0x52ad40, in config.dat): one opens the Warrior
 * (0x4c5cc4) and the bonus track (0x4baf18), two the extra race modes (0x4baf10). Winning sets the count and 0x432e48
 * sets the rest (0x428352, 0x428385); a row does the same. */
#include "../../runtime/win32/win32.h"
#include "../../runtime/host/host.h"
#include "overlay_options.h"

static void won(uint16_t n) {
    if (rd16(0x52ad40) < n) wr16(0x52ad40, n);
    wr32(0x4baf18, 1);
    wr16(0x4c5cc4, 1);
    wr32(0x4baf0c, 1);
    if (n >= 2) wr32(0x4baf10, 1);
}
static void unlock(void) { won(1); }
static void modes(void) { won(2); }
static const char *unlock_text(void) { return rd16(0x52ad40) >= 1 && rd16(0x4c5cc4) ? "Unlocked" : "Unlock"; }
static const char *modes_text(void) { return rd16(0x52ad40) >= 2 && rd32(0x4baf10) ? "Unlocked" : "Unlock"; }

void nfs1_cheats_setup(void) {
    static const OverlayOption rows[] = {
        { .page = "Cheats", .label = "Unlock All Cars and Tracks", .help = "The Warrior and the bonus track Lost Vegas, as for winning the tournament. The Warrior: click the arrow on your car in Control Central, past the last car. Saved with your game.",
          .where = "Control Central.", .action = unlock, .action_text = unlock_text },
        { .page = "Cheats", .label = "Unlock The Extra Modes", .help = "More versions of the tracks, such as Rally and Mirror, as for winning the tournament twice: click the arrows on the location in Control Central. Unlocks the car and the track too. Saved with your game.",
          .where = "Control Central.", .action = modes, .action_text = modes_text },
    };
    for (unsigned i = 0; i < sizeof rows / sizeof rows[0]; i++) host_add_option(&rows[i]);
}
