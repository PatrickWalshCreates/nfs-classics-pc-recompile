/* SPDX-License-Identifier: GPL-3.0-or-later. Windows only: the one mmap the runtime does (the guest address space). */
#pragma once
#define PROT_READ 1
#define PROT_WRITE 2
#define MAP_PRIVATE 2
#define MAP_ANON 0x20
#define MAP_NORESERVE 0
#define MAP_FAILED ((void *)-1)
/* the image, its .bss and the DLLs lie below 0x20000000: committed at once. The rest is committed on first touch. */
#define mmap(a, n, p, f, fd, o) compat_reserve_memory((n), 0x20000000u)
