/* SPDX-License-Identifier: GPL-3.0-or-later
 * NFS Porsche Unleashed: the menus' mouse pointer is where the real one is at 16:10 and 16:9.
 *
 * The game takes the pointer from the window's mouse messages. The runtime spreads the game's screen width over the whole
 * picture, while the menus are its 4:3 middle: the game's pointer was right in the centre and further off towards the
 * sides. The x of each mouse message is put on the 4:3 middle's scale, and where the game places the pointer itself, back
 * again. The width is 640 in the front end and the game's own Screen Size (up to 1600) in a race and its pause menu; up to
 * 0.2.2 it was taken as 640 there too, and the pause menu's pointer could not pass 639 of 1600. */
#include <math.h>
#include "../../runtime/win32/win32.h"
#include "../../runtime/win32/menu_pointer.h"
#include "../../runtime/glide/glide.h"

float nfs5_widen(void);             /* render.c: the picture's width / its 4:3 width */

static void message(X86 *c, void (*f)(X86 *)) {      /* (ok, hwnd, message, wParam, lParam, ...) stdcall */
    float w = nfs5_widen();
    if (w != 1) {
        uint32_t at = c->r[ESP] + 0x14, lp = rd32(at);
        int width = glide_game_width();
        long x = lrintf((float)(int16_t)(lp & 0xffff) * w - (float)width * 0.5f * (w - 1));
        wr32(at, (lp & 0xffff0000u) | (uint32_t)(x < 0 ? 0 : x > width - 1 ? width - 1 : x));
    }
    f(c);
}
extern void orig_f_0053b710(X86 *c), orig_f_0053b770(X86 *c), orig_f_0053a970(X86 *c), orig_f_005372a0(X86 *c);
void f_0053b710(X86 *c) { message(c, orig_f_0053b710); }    /* a button goes down */
void f_0053b770(X86 *c) { message(c, orig_f_0053b770); }    /* a button goes up, the mouse moves */
void f_0053a970(X86 *c) {           /* place the pointer (cdecl: window, x, y): SetCursorPos sends a mouse message */
    float w = nfs5_widen();
    uint32_t at = c->r[ESP] + 8, x = rd32(at);
    if (w != 1) wr32(at, (uint32_t)lrintf(((float)(int32_t)x + (float)glide_game_width() * 0.5f * (w - 1)) / w));
    orig_f_0053a970(c);
    wr32(at, x);
}
void f_005372a0(X86 *c) { menu_pointer_polled(); orig_f_005372a0(c); }    /* the mouse's state */
