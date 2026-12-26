/* SPDX-License-Identifier: GPL-3.0-or-later
 * See win_compat.h. This file alone uses windows.h. */
#ifdef _WIN32
#undef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include <shellapi.h>
#include <ctype.h>
#include <errno.h>
#include "win_compat.h"
#include <fnmatch.h>
#include <dispatch/dispatch.h>
#undef open
#undef read
#undef pread
#undef pause
#undef mkdir

static void slashes(char *p) { for (; *p; p++) if (*p == '\\') *p = '/'; }

int compat_mkdir(const char *path) { return _mkdir(path); }
int compat_open(const char *path, int flags, int mode) {
    (void)mode;
    if (!strcmp(path, "/dev/null")) path = "NUL";
    return _open(path, flags | _O_BINARY | _O_NOINHERIT, _S_IREAD | _S_IWRITE);
}
int compat_rename(const char *from, const char *to) {
    return MoveFileExA(from, to, MOVEFILE_REPLACE_EXISTING | MOVEFILE_COPY_ALLOWED) ? 0 : (errno = EACCES, -1);
}
/* NULL when the path does not exist, forward slashes, as the runtime's path compares expect */
char *compat_realpath(const char *path, char *out) {
    if (GetFileAttributesA(path) == INVALID_FILE_ATTRIBUTES) { errno = ENOENT; return NULL; }
    if (!_fullpath(out, path, PATH_MAX)) return NULL;
    slashes(out);
    size_t n = strlen(out);
    if (n > 3 && out[n - 1] == '/') out[n - 1] = 0;
    return out;
}
int compat_setenv(const char *k, const char *v, int overwrite) {
    return !overwrite && getenv(k) ? 0 : _putenv_s(k, v);
}
uint32_t compat_random32(void) { unsigned v = 0; rand_s(&v); return v; }

/* ---- time */
uint64_t compat_ticks_ns(void) {
    static LARGE_INTEGER f;
    LARGE_INTEGER t;
    if (!f.QuadPart) QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&t);
    uint64_t q = (uint64_t)t.QuadPart, hz = (uint64_t)f.QuadPart;
    return q / hz * 1000000000ull + q % hz * 1000000000ull / hz;
}
#ifndef CREATE_WAITABLE_TIMER_HIGH_RESOLUTION
#define CREATE_WAITABLE_TIMER_HIGH_RESOLUTION 2
#endif
/* Sleep() rounds up to the scheduler tick; a high-resolution timer (Windows 10 1803) does not */
void compat_sleep_ns(uint64_t ns) {
    static __thread HANDLE timer;
    if (!ns) { SwitchToThread(); return; }
    if (!timer) timer = CreateWaitableTimerExW(NULL, NULL, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
    if (!timer) timer = CreateWaitableTimerExW(NULL, NULL, 0, TIMER_ALL_ACCESS);
    LARGE_INTEGER due;
    due.QuadPart = -(LONGLONG)((ns + 99) / 100);
    if (timer && SetWaitableTimer(timer, &due, 0, NULL, NULL, FALSE)) WaitForSingleObject(timer, INFINITE);
    else Sleep((DWORD)((ns + 999999) / 1000000));
}
int compat_is_console(int fd) {
    DWORD mode;
    return GetConsoleMode((HANDLE)_get_osfhandle(fd), &mode) != 0;
}
void compat_begin_game(void) { timeBeginPeriod(1); }
void compat_raise_thread_priority(void) { SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_ABOVE_NORMAL); }
void compat_error_box(const char *title, const char *text) {
    if (getenv("NFSPC_SECONDS") || getenv("NFSPC_HEADLESS") || getenv("NFSPC_NO_ERROR_BOX")) return;   /* a test run, or the launcher tells */
    MessageBoxA(NULL, text, title, MB_OK | MB_ICONERROR);
}
int compat_beside_exe(const char *name, char *out, size_t n) {
    char p[PATH_MAX];
    DWORD l = GetModuleFileNameA(NULL, p, sizeof p);
    if (!l || l >= sizeof p) return 0;
    slashes(p);
    char *s = strrchr(p, '/');
    if (!s) return 0;
    *s = 0;
    snprintf(out, n, "%s/%s", p, name);
    return GetFileAttributesA(out) != INVALID_FILE_ATTRIBUTES;
}
void compat_pause(void) { for (;;) Sleep(INFINITE); }

void compat_open_folder(const char *path) {
    char full[PATH_MAX];
    if (!_fullpath(full, path, sizeof full)) return;
    ShellExecuteA(NULL, "explore", full, NULL, NULL, SW_SHOWNORMAL);
}

/* ---- the 4 GB guest address space: reserved, committed 64 KB at a time where it is touched (committing it all would
 * charge 4 GB to the page file) */
static uint8_t *mem_lo, *mem_hi;
static LONG CALLBACK commit_on_touch(EXCEPTION_POINTERS *e) {
    if (e->ExceptionRecord->ExceptionCode != EXCEPTION_ACCESS_VIOLATION || e->ExceptionRecord->NumberParameters < 2)
        return EXCEPTION_CONTINUE_SEARCH;
    uint8_t *a = (uint8_t *)e->ExceptionRecord->ExceptionInformation[1];
    if (a < mem_lo || a >= mem_hi) return EXCEPTION_CONTINUE_SEARCH;
    uint8_t *p = (uint8_t *)((uintptr_t)a & ~(uintptr_t)0xffff);
    return VirtualAlloc(p, 0x10000, MEM_COMMIT, PAGE_READWRITE) ? EXCEPTION_CONTINUE_EXECUTION : EXCEPTION_CONTINUE_SEARCH;
}
void *compat_reserve_memory(size_t size, size_t commit_now) {
    size = (size + 0xffff) & ~(size_t)0xffff;
    uint8_t *p = VirtualAlloc(NULL, size, MEM_RESERVE, PAGE_READWRITE);
    if (!p) return (void *)-1;
    mem_lo = p;
    mem_hi = p + size;
    AddVectoredExceptionHandler(1, commit_on_touch);
    if (!VirtualAlloc(p, commit_now, MEM_COMMIT, PAGE_READWRITE)) return (void *)-1;
    return p;
}
/* the kernel does not raise an exception for an uncommitted buffer, it fails the read: touch its pages first */
ssize_t compat_read(int fd, void *buf, size_t n) {
    uint8_t *b = buf;
    if (n && b >= mem_lo && b < mem_hi) {
        for (size_t k = 0; k < n; k += 4096) (void)*(volatile uint8_t *)(b + k);
        (void)*(volatile uint8_t *)(b + n - 1);
    }
    return _read(fd, buf, (unsigned)n);
}

ssize_t compat_pread(int fd, void *buf, size_t n, int64_t at) {
    int64_t was = _lseeki64(fd, 0, SEEK_CUR);
    if (was < 0 || _lseeki64(fd, at, SEEK_SET) < 0) return -1;
    ssize_t r = compat_read(fd, buf, n);
    _lseeki64(fd, was, SEEK_SET);
    return r;
}

/* ---- names */
int fnmatch(const char *p, const char *s, int flags) {
    for (; *p; p++, s++) {
        if (*p == '*') {
            while (*p == '*') p++;
            if (!*p) return 0;
            for (; *s; s++) if (!fnmatch(p, s, flags)) return 0;
            return 1;
        }
        if (!*s || (*p != '?' && tolower((unsigned char)*p) != tolower((unsigned char)*s))) return 1;
    }
    return *s != 0;
}

/* ---- dispatch_apply_f: the caller and up to 15 workers take indices until none is left. One call at a time. */
static pthread_mutex_t call_mu = PTHREAD_MUTEX_INITIALIZER, mu = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t cv_work = PTHREAD_COND_INITIALIZER, cv_done = PTHREAD_COND_INITIALIZER;
static void (*job_fn)(void *, size_t);
static void *job_ctx;
static size_t job_n, job_next;
static unsigned job_id;
static int job_busy, nworkers = -1;
static void take(void (*fn)(void *, size_t), void *ctx, size_t n) {
    for (size_t k; (k = __atomic_fetch_add(&job_next, 1, __ATOMIC_RELAXED)) < n;) fn(ctx, k);
}
static void *worker(void *arg) {
    unsigned seen = 0;
    (void)arg;
    compat_raise_thread_priority();
    pthread_mutex_lock(&mu);
    for (;;) {
        while (seen == job_id || !job_fn) pthread_cond_wait(&cv_work, &mu);
        seen = job_id;
        void (*fn)(void *, size_t) = job_fn;
        void *ctx = job_ctx;
        size_t n = job_n;
        job_busy++;
        pthread_mutex_unlock(&mu);
        take(fn, ctx, n);
        pthread_mutex_lock(&mu);
        if (!--job_busy) pthread_cond_signal(&cv_done);
    }
    return NULL;
}
void dispatch_apply_f(size_t n, dispatch_queue_t q, void *ctx, void (*fn)(void *, size_t)) {
    (void)q;
    pthread_mutex_lock(&call_mu);
    pthread_mutex_lock(&mu);
    if (nworkers < 0) {
        SYSTEM_INFO si;
        GetSystemInfo(&si);
        nworkers = (int)si.dwNumberOfProcessors - 1;
        if (nworkers > 15) nworkers = 15;
        for (int k = 0; k < nworkers; k++) {
            pthread_t t;
            if (pthread_create(&t, NULL, worker, NULL) == 0) pthread_detach(t);
        }
    }
    job_fn = fn; job_ctx = ctx; job_n = n;
    __atomic_store_n(&job_next, 0, __ATOMIC_RELAXED);
    job_id++;
    pthread_cond_broadcast(&cv_work);
    pthread_mutex_unlock(&mu);
    take(fn, ctx, n);
    pthread_mutex_lock(&mu);
    while (job_busy) pthread_cond_wait(&cv_done, &mu);
    job_fn = NULL;                               /* a worker that wakes late finds nothing to do */
    pthread_mutex_unlock(&mu);
    pthread_mutex_unlock(&call_mu);
}
#endif

/* ---- dispatch_after_f: a detached thread that sleeps, then calls. When no thread can be made it is called at once. */
typedef struct { uint64_t ns; void *ctx; void (*fn)(void *); } After;
static void *after_main(void *p) {
    After a = *(After *)p;
    free(p);
    struct timespec t = { (time_t)(a.ns / 1000000000u), (long)(a.ns % 1000000000u) };
    nanosleep(&t, NULL);
    a.fn(a.ctx);
    return NULL;
}
void dispatch_after_f(dispatch_time_t when, dispatch_queue_t q, void *ctx, void (*fn)(void *)) {
    (void)q;
    After *a = malloc(sizeof *a);
    pthread_t th;
    if (a) *a = (After){ when, ctx, fn };
    if (!a || pthread_create(&th, NULL, after_main, a)) { free(a); fn(ctx); return; }
    pthread_detach(th);
}
