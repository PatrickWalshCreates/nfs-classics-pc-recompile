/* SPDX-License-Identifier: GPL-3.0-or-later
 * NFS SE: the freeze in or after a race (2026-12-26), a race in the game's own music streaming.
 *
 * The music comes from the disc in blocks through a ring buffer. Two of the game's threads take blocks from it (the race
 * loop's service 0x4640d0, and 0x46417c / 0x464240 from the loader and timer work), all with 0x48bcfc. As made, that
 * function reads the block's size, then takes the stream's mutex, then reads the read pointer again and moves it by the
 * size it read before. When the other thread took a block in between, the pointer moves by the wrong block's size: from
 * then on it points into the middle of a block, no block is ever found, the last one repeats for good, and 0x4640d0,
 * which waits until the queue is full or empty, never comes back. Seen in memory: a pointer 11 bytes short (moved by
 * 0x5ce, the block was 0x5d9).
 *
 * Here the mutex is taken first, and the block is looked at and taken while it is held. The rest is the game's own. */
#include "../../runtime/win32/win32.h"

enum {
    G_AUDIO = 0x52ee54,                 /* +0x80: the object the service call signals, +0x9c its argument */
    FN_SERVICE = 0x476bb8, FN_LOCK = 0x476c78, FN_UNLOCK = 0x476cfc,
    /* the stream */
    S_START = 0, S_END = 4, S_WRITE = 0xc, S_READ = 0x10, S_FREE = 0x14, S_STATE = 0x1c, S_MUTEX = 0xa0
};

static uint32_t take(uint32_t s) {
    uint32_t rd = rd32(s + S_READ), wr = rd32(s + S_WRITE);
    if (wr == rd) return 0;
    if (rd32(rd) == 0xffffffffu) {      /* the end mark: on from the start of the buffer */
        rd = rd32(s + S_START);
        wr32(s + S_READ, rd);
        if (wr == rd) return 0;
    }
    uint32_t size = rd32(rd + 4);
    int32_t there = (int32_t)((rd > wr ? rd32(s + S_END) : wr) - rd);
    if (there < (int32_t)size) return 0;
    wr32(s + S_READ, rd + size);
    if (rd32(rd) != 0xfffffffdu) return rd;
    if (rd == rd32(s + S_FREE)) wr32(s + S_FREE, rd + size);
    else wr32(rd, 0xfffffffeu);
    return 0xffffffffu;
}

static X86 *inside;                     /* the thread in one of the services below, and since when */
static uint64_t since;

/* 0x48bcfc(stream): the next block, 0 when there is none yet, -1 at a track's end, -2 when the stream failed */
void f_0048bcfc(X86 *c) {
    uint32_t s = rd32(c->r[ESP] + 4), audio = rd32(G_AUDIO), r;
    uint32_t service[2] = { audio + 0x80, rd32(audio + 0x9c) };
    if (inside == c) since = host_ticks_ns();
    x86_callback(c, FN_SERVICE, 2, service);
    uint32_t state = rd32(s + S_STATE);
    if (state == 1 || state == 2) r = 0;
    else if (state == 14) r = 0xfffffffeu;
    else {
        uint32_t mutex = rd32(s + S_MUTEX);
        x86_callback(c, FN_LOCK, 1, &mutex);
        r = take(s);
        x86_callback(c, FN_UNLOCK, 1, &mutex);
    }
    c->r[EAX] = r;
    c->r[ESP] += 4;
}

/* The services keep the block they took in one global (0x52481c) while they call on: with two threads in them, one queues
 * the other's block a second time and its own never. One thread at a time: 0x46417c and 0x464240, called again and again,
 * leave the block for their next call; the race loop's 0x4640d0 waits its turn. A thread the game ended inside counts as
 * gone after a second without taking a block. */
static int free_for(X86 *c) { return !inside || inside == c || host_ticks_ns() - since > 1000000000ull; }
static void one_at_a_time(X86 *c, void (*service)(X86 *)) {
    X86 *outer = inside;
    inside = c;
    since = host_ticks_ns();
    service(c);
    if (inside == c && outer != c) inside = NULL;
}
void orig_f_0046417c(X86 *c);
void f_0046417c(X86 *c) { if (free_for(c)) one_at_a_time(c, orig_f_0046417c); else c->r[ESP] += 4; }
void orig_f_00464240(X86 *c);
void f_00464240(X86 *c) { if (free_for(c)) one_at_a_time(c, orig_f_00464240); else c->r[ESP] += 4; }
void orig_f_004640d0(X86 *c);
void nfs1_music_service(X86 *c) {       /* fps60.c calls it for 0x4640d0 */
    while (!free_for(c)) win32_unlocked_sleep_ns(200000);
    one_at_a_time(c, orig_f_004640d0);
}
