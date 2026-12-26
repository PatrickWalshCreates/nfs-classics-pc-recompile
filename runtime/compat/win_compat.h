/* SPDX-License-Identifier: GPL-3.0-or-later
 * Windows host support: the POSIX and Apple calls the runtime uses, on Win32. Force-included into every host file on
 * Windows (CMakeLists.txt), so the shared sources stay as they are. windows.h is never included from here: the runtime
 * defines functions with Win32 names (CreateFileA...) for the guest. */
#pragma once
#ifdef _WIN32
#include <direct.h>
#include <fcntl.h>
#include <io.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>
#ifdef __cplusplus
extern "C" {
#endif
#ifndef PATH_MAX
#define PATH_MAX 1024
#endif

int compat_mkdir(const char *path);
int compat_open(const char *path, int flags, int mode);
int compat_rename(const char *from, const char *to);
char *compat_realpath(const char *path, char *out);
ssize_t compat_read(int fd, void *buf, size_t n);
ssize_t compat_pread(int fd, void *buf, size_t n, int64_t at);
int compat_setenv(const char *k, const char *v, int overwrite);
void compat_sleep_ns(uint64_t ns);
uint64_t compat_ticks_ns(void);
uint32_t compat_random32(void);
void compat_pause(void) __attribute__((noreturn));
void compat_open_folder(const char *path);
void compat_raise_thread_priority(void);
void compat_error_box(const char *title, const char *text);
int compat_beside_exe(const char *name, char *out, size_t n);   /* <folder of the .exe>/name: 1 if it exists */
int compat_is_console(int fd);                   /* isatty() also says yes to a program that has no console at all */
void compat_begin_game(void);                    /* 1 ms scheduler ticks for the whole run */
void *compat_reserve_memory(size_t size, size_t commit_now);

#define realpath(p, o) compat_realpath(p, o)
#define setenv(k, v, o) compat_setenv(k, v, o)
#define usleep(us) compat_sleep_ns((uint64_t)(us) * 1000ull)
#define arc4random() compat_random32()
#define pause() compat_pause()
#define CLOCK_UPTIME_RAW 0
#define clock_gettime_nsec_np(id) compat_ticks_ns()
#define QOS_CLASS_USER_INTERACTIVE 0
#define pthread_attr_set_qos_class_np(a, q, r) ((void)0)
#define pthread_set_qos_class_self_np(q, r) compat_raise_thread_priority()

/* one argument or two, as on POSIX */
#define COMPAT_MKDIR_(p, m, ...) compat_mkdir(p)
#define mkdir(...) COMPAT_MKDIR_(__VA_ARGS__, 0, 0)
/* files are always binary. C only: these names are members in the C++ library. */
#ifndef __cplusplus
#define COMPAT_OPEN_(p, f, m, ...) compat_open(p, f, m)
#define open(...) COMPAT_OPEN_(__VA_ARGS__, 0, 0)
#define pread(fd, b, n, at) compat_pread(fd, b, n, at)
#define read(fd, b, n) compat_read(fd, b, n)
#ifndef localtime_r
#define localtime_r(t, tm) (localtime_s((tm), (t)) ? NULL : (tm))
#endif
#ifndef gmtime_r
#define gmtime_r(t, tm) (gmtime_s((tm), (t)) ? NULL : (tm))
#endif
#endif
#ifdef __cplusplus
}
#endif
#endif
