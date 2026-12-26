/* SPDX-License-Identifier: GPL-3.0-or-later. Windows only: dispatch_apply_f on a small thread pool,
 * dispatch_after_f on a thread of its own (a few short timers). */
#pragma once
#include <stddef.h>
#include <stdint.h>
typedef int dispatch_queue_t;
#define dispatch_get_global_queue(c, f) 0
void dispatch_apply_f(size_t n, dispatch_queue_t q, void *ctx, void (*fn)(void *, size_t));
typedef uint64_t dispatch_time_t;           /* here: nanoseconds from now */
#define DISPATCH_TIME_NOW 0
static inline dispatch_time_t dispatch_time(dispatch_time_t from, int64_t ns) { return from + (uint64_t)(ns > 0 ? ns : 0); }
void dispatch_after_f(dispatch_time_t when, dispatch_queue_t q, void *ctx, void (*fn)(void *));
