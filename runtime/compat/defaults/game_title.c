/* SPDX-License-Identifier: GPL-3.0-or-later
 * Windows: the default for a symbol a game's own files may define. One symbol per file, in the static library: the
 * linker takes it only when the game has none (MinGW does not link weak definitions reliably). */
const char game_title[] = "The Need for Speed SE (PC)";
