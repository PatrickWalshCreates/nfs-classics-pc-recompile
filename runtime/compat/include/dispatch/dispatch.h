/* SPDX-License-Identifier: GPL-3.0-or-later. Windows only: dispatch_apply_f on a small thread pool. */
#pragma once
#include <stddef.h>
typedef int dispatch_queue_t;
#define dispatch_get_global_queue(c, f) 0
void dispatch_apply_f(size_t n, dispatch_queue_t q, void *ctx, void (*fn)(void *, size_t));
