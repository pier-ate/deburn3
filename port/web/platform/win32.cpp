// deburn3 web build: the Win32 subset of port/web/include/windows.h on POSIX (Emscripten pthreads; files through the
// Emscripten file system: NODERAWFS under Node.js, docs/research/pc-port-web.md "Win32 on POSIX").
//
// Handles are pointers to Obj records (kind-tagged); GetCurrentProcess() = -1 and GetCurrentThread() = -2 as on
// Windows. Every waitable object shares one mutex and one condition variable: a signal broadcasts, a waiter re-checks
// its objects. Overlapped file reads complete at once (positioned pread), as Windows may: ReadFile returns TRUE and
// the event is set, so callers never see ERROR_IO_PENDING.
#include <windows.h>
#include <mmsystem.h>

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <sched.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>

#include <algorithm>
#include <string>
#include <vector>

static_assert(sizeof(pthread_mutex_t) <= sizeof(CRITICAL_SECTION), "a pthread mutex must fit a CRITICAL_SECTION");

// the browser build's files over HTTP (port/web/platform/browserfs.cpp); inert under Node.js
bool BrowserIsRemotePath(const char *path);
bool BrowserRemoteOpen(const char *path, int *id, unsigned long long *size);
long BrowserRemoteRead(int id, unsigned long long off, void *buf, size_t n);
void BrowserSaveChanged(const char *path);
void BrowserSaveDeleted(const char *path);

namespace {

enum Kind { K_EVENT = 0x45564E54, K_SEM, K_MUTEX, K_THREAD, K_FILE, K_FIND, K_TIMER };

struct Obj {
    Kind kind;
    int refs = 1;
    // waitable state (under g_mx)
    bool signalled = false, manual = false;
    long count = 0, max = 0;                      // semaphores
    unsigned long long due = 0;                   // timers: monotonic ns; 0 = not set
    // threads
    pthread_t th{};
    LPTHREAD_START_ROUTINE fn = nullptr;
    void *arg = nullptr;
    DWORD exitCode = STILL_ACTIVE;
    bool started = true;
    // files
    int fd = -1;
    std::string path;
    int remote = -1;                              // browser: a read-only file served over HTTP (BrowserRemote*)
    unsigned long long rsize = 0, rpos = 0;
    bool written = false;                         // closed -> BrowserSaveChanged
    // finds
    std::vector<WIN32_FIND_DATAA> entries;
    size_t next = 0;
};

pthread_mutex_t g_mx = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t g_cv = PTHREAD_COND_INITIALIZER;
thread_local DWORD t_lastError;
thread_local DWORD t_threadId;
thread_local Obj *t_self;
DWORD g_nextThreadId = 0x100;

Obj *Get(HANDLE h, Kind k)
{
    if (!h || h == INVALID_HANDLE_VALUE || (LONG_PTR)h == -2)
        return nullptr;
    Obj *o = (Obj *)h;
    return o->kind == k ? o : nullptr;
}

Obj *Any(HANDLE h)
{
    if (!h || h == INVALID_HANDLE_VALUE || (LONG_PTR)h == -2)
        return nullptr;
    Obj *o = (Obj *)h;
    return o->kind >= K_EVENT && o->kind <= K_TIMER ? o : nullptr;
}

unsigned long long NowNs()
{
    timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (unsigned long long)ts.tv_sec * 1000000000ull + (unsigned long long)ts.tv_nsec;
}

DWORD FromErrno(int e)
{
    switch (e) {
    case 0: return ERROR_SUCCESS;
    case ENOENT: return ERROR_FILE_NOT_FOUND;
    case ENOTDIR: return ERROR_PATH_NOT_FOUND;
    case EEXIST: return ERROR_ALREADY_EXISTS;
    case EACCES: case EPERM: case EROFS: return ERROR_ACCESS_DENIED;
    case ENOSPC: return ERROR_DISK_FULL;
    case EBADF: return ERROR_INVALID_HANDLE;
    case EINVAL: return ERROR_INVALID_PARAMETER;
    case ENOMEM: return ERROR_NOT_ENOUGH_MEMORY;
    case ENOTEMPTY: return ERROR_DIR_NOT_EMPTY;
    case EMFILE: return ERROR_TOO_MANY_OPEN_FILES;
    default: return ERROR_GEN_FAILURE;
    }
}

// A Windows path for the POSIX file system: backslashes become slashes (Xbox paths come through PortMapPath with
// backslashes)
std::string P(const char *in)
{
    std::string s(in ? in : "");
    for (char &c : s)
        if (c == '\\')
            c = '/';
    return s;
}

// is the object signalled (for a wait)? consumes it for auto-reset objects when `take`
bool Ready(Obj *o, bool take)
{
    switch (o->kind) {
    case K_THREAD:
        return o->signalled;   // a finished thread stays signalled
    case K_SEM:
        if (o->count > 0) {
            if (take)
                o->count--;
            return true;
        }
        return false;
    case K_TIMER:
        if (!o->signalled && o->due && NowNs() >= o->due) {
            o->signalled = true;
            o->due = 0;
        }
        if (o->signalled) {
            if (take && !o->manual)
                o->signalled = false;
            return true;
        }
        return false;
    case K_FILE:
    case K_MUTEX:
        return true;
    default:
        return true;
    }
}

// events: signalled; an auto-reset event is consumed by the wait that sees it
bool ReadyEvent(Obj *o, bool take)
{
    if (!o->signalled)
        return false;
    if (take && !o->manual)
        o->signalled = false;
    return true;
}

bool Check(Obj *o, bool take) { return o->kind == K_EVENT ? ReadyEvent(o, take) : Ready(o, take); }

unsigned long long NextTimerDue(Obj *const *objs, DWORD n)
{
    unsigned long long d = 0;
    for (DWORD i = 0; i < n; i++)
        if (objs[i] && objs[i]->kind == K_TIMER && objs[i]->due && (!d || objs[i]->due < d))
            d = objs[i]->due;
    return d;
}

// (wb8) per-thread time blocked in waits and Sleep, for $B3_WEB_PROF (b3_prof_wait)
thread_local double t_waitMs, t_sleepMs;
thread_local unsigned t_waitN;

DWORD WaitImpl(DWORD n, const HANDLE *hs, BOOL all, DWORD ms);
thread_local double t_timerLateMax;   // the latest wake-up after a waitable timer's due time (ms)
thread_local unsigned t_timerLate;     // timer waits that woke more than 2 ms late
DWORD Wait(DWORD n, const HANDLE *hs, BOOL all, DWORD ms)
{
    unsigned long long t0 = NowNs(), due = 0;
    if (n == 1)
        if (Obj *o = Any(hs[0]))
            if (o->kind == K_TIMER)
                due = o->due;
    DWORD r = WaitImpl(n, hs, all, ms);
    unsigned long long t1 = NowNs();
    t_waitMs += (t1 - t0) / 1e6;
    t_waitN++;
    if (due && r == WAIT_OBJECT_0 && t1 > due) {
        double late = (t1 - due) / 1e6;
        if (late > t_timerLateMax)
            t_timerLateMax = late;
        if (late > 2.0)
            t_timerLate++;
    }
    return r;
}

DWORD WaitImpl(DWORD n, const HANDLE *hs, BOOL all, DWORD ms)
{
    Obj *objs[MAXIMUM_WAIT_OBJECTS];
    if (n == 0 || n > MAXIMUM_WAIT_OBJECTS) {
        t_lastError = ERROR_INVALID_PARAMETER;
        return WAIT_FAILED;
    }
    for (DWORD i = 0; i < n; i++) {
        objs[i] = Any(hs[i]);
        if (!objs[i]) {
            t_lastError = ERROR_INVALID_HANDLE;
            return WAIT_FAILED;
        }
    }
    unsigned long long deadline = ms == INFINITE ? 0 : NowNs() + (unsigned long long)ms * 1000000ull;
    pthread_mutex_lock(&g_mx);
    for (;;) {
        if (all) {
            bool ok = true;
            for (DWORD i = 0; i < n && ok; i++)
                ok = Check(objs[i], false);
            if (ok) {
                for (DWORD i = 0; i < n; i++)
                    Check(objs[i], true);
                pthread_mutex_unlock(&g_mx);
                return WAIT_OBJECT_0;
            }
        } else {
            for (DWORD i = 0; i < n; i++)
                if (Check(objs[i], true)) {
                    pthread_mutex_unlock(&g_mx);
                    return WAIT_OBJECT_0 + i;
                }
        }
        unsigned long long now = NowNs();
        if (deadline && now >= deadline) {
            pthread_mutex_unlock(&g_mx);
            return WAIT_TIMEOUT;
        }
        unsigned long long until = deadline;
        unsigned long long td = NextTimerDue(objs, n);
        if (td && (!until || td < until))
            until = td;
        if (until) {
            timespec ts;
            clock_gettime(CLOCK_REALTIME, &ts);
            unsigned long long rel = until > now ? until - now : 0;
            unsigned long long abs_ns = (unsigned long long)ts.tv_sec * 1000000000ull + ts.tv_nsec + rel;
            ts.tv_sec = (time_t)(abs_ns / 1000000000ull);
            ts.tv_nsec = (long)(abs_ns % 1000000000ull);
            pthread_cond_timedwait(&g_cv, &g_mx, &ts);
        } else {
            pthread_cond_wait(&g_cv, &g_mx);
        }
    }
}

void Signal() { pthread_cond_broadcast(&g_cv); }

void *ThreadMain(void *p)
{
    Obj *o = (Obj *)p;
    t_self = o;
    pthread_mutex_lock(&g_mx);
    if (!t_threadId)
        t_threadId = g_nextThreadId++;
    while (!o->started)
        pthread_cond_wait(&g_cv, &g_mx);
    pthread_mutex_unlock(&g_mx);
    DWORD rc = o->fn(o->arg);
    pthread_mutex_lock(&g_mx);
    o->exitCode = rc;
    o->signalled = true;
    Signal();
    pthread_mutex_unlock(&g_mx);
    return nullptr;
}

void Release(Obj *o)
{
    pthread_mutex_lock(&g_mx);
    bool last = --o->refs == 0;
    pthread_mutex_unlock(&g_mx);
    if (!last)
        return;
    if (o->kind == K_FILE && o->fd >= 0) {
        close(o->fd);
        if (o->written)
            BrowserSaveChanged(o->path.c_str());
    }
    if (o->kind == K_THREAD)
        return;   // detached threads keep their record (a finished thread's exit code may still be asked for)
    delete o;
}

// FILETIME (100 ns since 1601-01-01) <-> Unix time
const unsigned long long kEpochDiff = 116444736000000000ull;
FILETIME ToFileTime(time_t t, long ns)
{
    unsigned long long v = (unsigned long long)t * 10000000ull + (unsigned long long)(ns / 100) + kEpochDiff;
    FILETIME f;
    f.dwLowDateTime = (DWORD)v;
    f.dwHighDateTime = (DWORD)(v >> 32);
    return f;
}

void FillFind(WIN32_FIND_DATAA *d, const char *name, const struct stat &st)
{
    memset(d, 0, sizeof *d);
    d->dwFileAttributes = S_ISDIR(st.st_mode) ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_ARCHIVE;
    d->ftCreationTime = d->ftLastWriteTime = ToFileTime(st.st_mtim.tv_sec, st.st_mtim.tv_nsec);
    d->ftLastAccessTime = ToFileTime(st.st_atim.tv_sec, st.st_atim.tv_nsec);
    unsigned long long sz = S_ISDIR(st.st_mode) ? 0 : (unsigned long long)st.st_size;
    d->nFileSizeLow = (DWORD)sz;
    d->nFileSizeHigh = (DWORD)(sz >> 32);
    snprintf(d->cFileName, sizeof d->cFileName, "%s", name);
}

bool Match(const char *pat, const char *s)
{
    // Windows wildcards, case-insensitive; "*.*" matches names without a dot too
    if (!strcmp(pat, "*.*"))
        return true;
    for (; *pat; pat++, s++) {
        if (*pat == '*') {
            while (*pat == '*')
                pat++;
            if (!*pat)
                return true;
            for (; *s; s++)
                if (Match(pat, s))
                    return true;
            return false;
        }
        if (!*s)
            return false;
        if (*pat != '?' && tolower((unsigned char)*pat) != tolower((unsigned char)*s))
            return false;
    }
    return !*s;
}

}  // namespace

extern "C" {

DWORD WINAPI GetLastError(void) { return t_lastError; }
void WINAPI SetLastError(DWORD e) { t_lastError = e; }

// ---- handles ----
BOOL WINAPI CloseHandle(HANDLE h)
{
    Obj *o = Any(h);
    if (!o) {
        t_lastError = ERROR_INVALID_HANDLE;
        return FALSE;
    }
    Release(o);
    return TRUE;
}

BOOL WINAPI DuplicateHandle(HANDLE, HANDLE src, HANDLE, LPHANDLE out, DWORD, BOOL, DWORD)
{
    if ((LONG_PTR)src == -2) {   // the current thread's pseudo handle -> a real one
        if (!t_self) {
            Obj *o = new Obj();
            o->kind = K_THREAD;
            o->th = pthread_self();
            t_self = o;
        }
        src = t_self;
    }
    Obj *o = Any(src);
    if (!o || !out) {
        t_lastError = ERROR_INVALID_HANDLE;
        return FALSE;
    }
    pthread_mutex_lock(&g_mx);
    o->refs++;
    pthread_mutex_unlock(&g_mx);
    *out = o;
    return TRUE;
}

// ---- events, semaphores, mutexes, timers ----
HANDLE WINAPI CreateEventA(LPSECURITY_ATTRIBUTES, BOOL manual, BOOL initial, LPCSTR)
{
    Obj *o = new Obj();
    o->kind = K_EVENT;
    o->manual = manual != 0;
    o->signalled = initial != 0;
    return o;
}
HANDLE WINAPI CreateEventW(LPSECURITY_ATTRIBUTES a, BOOL manual, BOOL initial, LPCWSTR)
{
    return CreateEventA(a, manual, initial, NULL);
}

static BOOL SetState(HANDLE h, bool on)
{
    Obj *o = Get(h, K_EVENT);
    if (!o) {
        t_lastError = ERROR_INVALID_HANDLE;
        return FALSE;
    }
    pthread_mutex_lock(&g_mx);
    o->signalled = on;
    if (on)
        Signal();
    pthread_mutex_unlock(&g_mx);
    return TRUE;
}
BOOL WINAPI SetEvent(HANDLE h) { return SetState(h, true); }
BOOL WINAPI ResetEvent(HANDLE h) { return SetState(h, false); }
BOOL WINAPI PulseEvent(HANDLE h)
{
    // approximate: wake the waiters, leave the event non-signalled
    SetState(h, true);
    sched_yield();
    return SetState(h, false);
}

HANDLE WINAPI CreateSemaphoreA(LPSECURITY_ATTRIBUTES, LONG initial, LONG maximum, LPCSTR)
{
    Obj *o = new Obj();
    o->kind = K_SEM;
    o->count = initial;
    o->max = maximum;
    return o;
}
BOOL WINAPI ReleaseSemaphore(HANDLE h, LONG n, LPLONG prev)
{
    Obj *o = Get(h, K_SEM);
    if (!o)
        return FALSE;
    pthread_mutex_lock(&g_mx);
    if (prev)
        *prev = o->count;
    bool ok = o->count + n <= o->max;
    if (ok) {
        o->count += n;
        Signal();
    }
    pthread_mutex_unlock(&g_mx);
    if (!ok)
        t_lastError = ERROR_INVALID_PARAMETER;   // ERROR_TOO_MANY_POSTS
    return ok;
}

HANDLE WINAPI CreateMutexA(LPSECURITY_ATTRIBUTES, BOOL, LPCSTR)
{
    Obj *o = new Obj();
    o->kind = K_MUTEX;   // not used by the game or the port: a placeholder that is always free
    return o;
}
BOOL WINAPI ReleaseMutex(HANDLE) { return TRUE; }

HANDLE WINAPI CreateWaitableTimerW(LPSECURITY_ATTRIBUTES, BOOL manual, LPCWSTR)
{
    Obj *o = new Obj();
    o->kind = K_TIMER;
    o->manual = manual != 0;
    return o;
}
HANDLE WINAPI CreateWaitableTimerExW(LPSECURITY_ATTRIBUTES a, LPCWSTR, DWORD flags, DWORD)
{
    return CreateWaitableTimerW(a, (flags & CREATE_WAITABLE_TIMER_MANUAL_RESET) != 0, NULL);
}
BOOL WINAPI SetWaitableTimer(HANDLE h, const LARGE_INTEGER *due, LONG, PTIMERAPCROUTINE, LPVOID, BOOL)
{
    Obj *o = Get(h, K_TIMER);
    if (!o || !due)
        return FALSE;
    unsigned long long now = NowNs(), at;
    if (due->QuadPart < 0) {
        at = now + (unsigned long long)(-due->QuadPart) * 100ull;
    } else {
        timespec ts;   // absolute FILETIME (UTC)
        clock_gettime(CLOCK_REALTIME, &ts);
        unsigned long long realNow = (unsigned long long)ts.tv_sec * 10000000ull + ts.tv_nsec / 100 + kEpochDiff;
        unsigned long long d = (unsigned long long)due->QuadPart;
        at = now + (d > realNow ? (d - realNow) * 100ull : 0);
    }
    pthread_mutex_lock(&g_mx);
    o->signalled = false;
    o->due = at ? at : 1;
    Signal();
    pthread_mutex_unlock(&g_mx);
    return TRUE;
}
BOOL WINAPI CancelWaitableTimer(HANDLE h)
{
    Obj *o = Get(h, K_TIMER);
    if (!o)
        return FALSE;
    pthread_mutex_lock(&g_mx);
    o->due = 0;
    pthread_mutex_unlock(&g_mx);
    return TRUE;
}

DWORD WINAPI WaitForSingleObject(HANDLE h, DWORD ms) { return Wait(1, &h, FALSE, ms); }
DWORD WINAPI WaitForSingleObjectEx(HANDLE h, DWORD ms, BOOL) { return Wait(1, &h, FALSE, ms); }
DWORD WINAPI WaitForMultipleObjects(DWORD n, const HANDLE *hs, BOOL all, DWORD ms) { return Wait(n, hs, all, ms); }
DWORD WINAPI WaitForMultipleObjectsEx(DWORD n, const HANDLE *hs, BOOL all, DWORD ms, BOOL)
{
    return Wait(n, hs, all, ms);
}

// ---- threads ----
HANDLE WINAPI CreateThread(LPSECURITY_ATTRIBUTES, SIZE_T stack, LPTHREAD_START_ROUTINE fn, LPVOID arg, DWORD flags,
                           LPDWORD id)
{
    Obj *o = new Obj();
    o->kind = K_THREAD;
    o->fn = fn;
    o->arg = arg;
    o->started = !(flags & CREATE_SUSPENDED);
    o->refs = 2;   // the caller's handle and the running thread
    pthread_attr_t at;
    pthread_attr_init(&at);
    pthread_attr_setstacksize(&at, stack > 0x100000 ? stack : 0x100000);
    pthread_attr_setdetachstate(&at, PTHREAD_CREATE_DETACHED);
    pthread_mutex_lock(&g_mx);
    DWORD tid = g_nextThreadId++;
    pthread_mutex_unlock(&g_mx);
    if (pthread_create(&o->th, &at, ThreadMain, o) != 0) {
        pthread_attr_destroy(&at);
        delete o;
        t_lastError = ERROR_NOT_ENOUGH_MEMORY;
        return NULL;
    }
    pthread_attr_destroy(&at);
    if (id)
        *id = tid;
    return o;
}
DWORD WINAPI ResumeThread(HANDLE h)
{
    Obj *o = Get(h, K_THREAD);
    if (!o)
        return (DWORD)-1;
    pthread_mutex_lock(&g_mx);
    DWORD was = o->started ? 0 : 1;
    o->started = true;
    Signal();
    pthread_mutex_unlock(&g_mx);
    return was;
}
DWORD WINAPI SuspendThread(HANDLE) { return (DWORD)-1; }
BOOL WINAPI SetThreadPriority(HANDLE, int) { return TRUE; }
int WINAPI GetThreadPriority(HANDLE) { return THREAD_PRIORITY_NORMAL; }
BOOL WINAPI SetThreadPriorityBoost(HANDLE, BOOL) { return TRUE; }
DWORD_PTR WINAPI SetThreadAffinityMask(HANDLE, DWORD_PTR) { return 1; }
HANDLE WINAPI GetCurrentThread(void) { return (HANDLE)(LONG_PTR)-2; }
DWORD WINAPI GetCurrentThreadId(void)
{
    if (!t_threadId) {
        pthread_mutex_lock(&g_mx);
        t_threadId = g_nextThreadId++;
        pthread_mutex_unlock(&g_mx);
    }
    return t_threadId;
}
HANDLE WINAPI GetCurrentProcess(void) { return (HANDLE)(LONG_PTR)-1; }
DWORD WINAPI GetCurrentProcessId(void) { return 1; }
BOOL WINAPI GetExitCodeThread(HANDLE h, LPDWORD code)
{
    Obj *o = Get(h, K_THREAD);
    if (!o || !code)
        return FALSE;
    pthread_mutex_lock(&g_mx);
    *code = o->exitCode;
    pthread_mutex_unlock(&g_mx);
    return TRUE;
}
void WINAPI ExitThread(DWORD code)
{
    if (Obj *o = t_self) {
        pthread_mutex_lock(&g_mx);
        o->exitCode = code;
        o->signalled = true;
        Signal();
        pthread_mutex_unlock(&g_mx);
    }
    pthread_exit(nullptr);
}
BOOL WINAPI TerminateThread(HANDLE, DWORD) { return FALSE; }

void WINAPI Sleep(DWORD ms)
{
    if (!ms) {
        sched_yield();
        return;
    }
    unsigned long long t0 = NowNs();
    timespec ts = {(time_t)(ms / 1000), (long)(ms % 1000) * 1000000L};
    while (nanosleep(&ts, &ts) != 0 && errno == EINTR) {
    }
    t_sleepMs += (NowNs() - t0) / 1e6;
}

// (wb8) the calling thread's time in WaitFor* (count) and Sleep so far, for $B3_WEB_PROF
extern "C" void b3_prof_wait(double *waitMs, unsigned *waits, double *sleepMs)
{
    *waitMs = t_waitMs;
    *waits = t_waitN;
    *sleepMs = t_sleepMs;
}

// (wb8) waitable-timer wake-up lateness of the calling thread since the last call (max ms, waits > 2 ms late)
extern "C" void b3_prof_timer(double *lateMaxMs, unsigned *late)
{
    *lateMaxMs = t_timerLateMax;
    *late = t_timerLate;
    t_timerLateMax = 0;
    t_timerLate = 0;
}
DWORD WINAPI SleepEx(DWORD ms, BOOL) { Sleep(ms); return 0; }
BOOL WINAPI SwitchToThread(void) { sched_yield(); return TRUE; }

DWORD WINAPI TlsAlloc(void)
{
    pthread_key_t k;
    return pthread_key_create(&k, nullptr) == 0 ? (DWORD)k : 0xFFFFFFFF;
}
LPVOID WINAPI TlsGetValue(DWORD i) { t_lastError = 0; return pthread_getspecific((pthread_key_t)i); }
BOOL WINAPI TlsSetValue(DWORD i, LPVOID v) { return pthread_setspecific((pthread_key_t)i, v) == 0; }
BOOL WINAPI TlsFree(DWORD i) { return pthread_key_delete((pthread_key_t)i) == 0; }

// ---- critical sections and slim reader / writer locks ----
void WINAPI InitializeCriticalSection(LPCRITICAL_SECTION cs)
{
    pthread_mutexattr_t a;
    pthread_mutexattr_init(&a);
    pthread_mutexattr_settype(&a, PTHREAD_MUTEX_RECURSIVE);
    pthread_mutex_init((pthread_mutex_t *)cs, &a);
    pthread_mutexattr_destroy(&a);
}
BOOL WINAPI InitializeCriticalSectionAndSpinCount(LPCRITICAL_SECTION cs, DWORD)
{
    InitializeCriticalSection(cs);
    return TRUE;
}
void WINAPI EnterCriticalSection(LPCRITICAL_SECTION cs) { pthread_mutex_lock((pthread_mutex_t *)cs); }
BOOL WINAPI TryEnterCriticalSection(LPCRITICAL_SECTION cs) { return pthread_mutex_trylock((pthread_mutex_t *)cs) == 0; }
void WINAPI LeaveCriticalSection(LPCRITICAL_SECTION cs) { pthread_mutex_unlock((pthread_mutex_t *)cs); }
void WINAPI DeleteCriticalSection(LPCRITICAL_SECTION cs) { pthread_mutex_destroy((pthread_mutex_t *)cs); }

static pthread_rwlock_t *Rw(PSRWLOCK l)
{
    pthread_rwlock_t *p = (pthread_rwlock_t *)__atomic_load_n(&l->Ptr, __ATOMIC_ACQUIRE);
    if (p)
        return p;
    pthread_rwlock_t *n = (pthread_rwlock_t *)malloc(sizeof *n);
    pthread_rwlock_init(n, nullptr);
    void *expect = nullptr;
    if (__atomic_compare_exchange_n(&l->Ptr, &expect, (void *)n, false, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE))
        return n;
    pthread_rwlock_destroy(n);
    free(n);
    return (pthread_rwlock_t *)expect;
}
void WINAPI InitializeSRWLock(PSRWLOCK l) { l->Ptr = nullptr; }
void WINAPI AcquireSRWLockExclusive(PSRWLOCK l) { pthread_rwlock_wrlock(Rw(l)); }
void WINAPI ReleaseSRWLockExclusive(PSRWLOCK l) { pthread_rwlock_unlock(Rw(l)); }
void WINAPI AcquireSRWLockShared(PSRWLOCK l) { pthread_rwlock_rdlock(Rw(l)); }
void WINAPI ReleaseSRWLockShared(PSRWLOCK l) { pthread_rwlock_unlock(Rw(l)); }

// ---- time ----
BOOL WINAPI QueryPerformanceFrequency(LARGE_INTEGER *f)
{
    f->QuadPart = 10000000;   // 100 ns units, as current Windows reports
    return TRUE;
}
BOOL WINAPI QueryPerformanceCounter(LARGE_INTEGER *c)
{
    c->QuadPart = (LONGLONG)(NowNs() / 100ull);
    return TRUE;
}
DWORD WINAPI GetTickCount(void) { return (DWORD)(NowNs() / 1000000ull); }
ULONGLONG WINAPI GetTickCount64(void) { return NowNs() / 1000000ull; }
DWORD WINAPI timeGetTime(void) { return GetTickCount(); }

static void ToSystemTime(const struct tm &t, long ms, LPSYSTEMTIME s)
{
    s->wYear = (WORD)(t.tm_year + 1900);
    s->wMonth = (WORD)(t.tm_mon + 1);
    s->wDayOfWeek = (WORD)t.tm_wday;
    s->wDay = (WORD)t.tm_mday;
    s->wHour = (WORD)t.tm_hour;
    s->wMinute = (WORD)t.tm_min;
    s->wSecond = (WORD)t.tm_sec;
    s->wMilliseconds = (WORD)ms;
}
void WINAPI GetSystemTime(LPSYSTEMTIME s)
{
    timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    struct tm t;
    gmtime_r(&ts.tv_sec, &t);
    ToSystemTime(t, ts.tv_nsec / 1000000, s);
}
void WINAPI GetLocalTime(LPSYSTEMTIME s)
{
    timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    struct tm t;
    localtime_r(&ts.tv_sec, &t);
    ToSystemTime(t, ts.tv_nsec / 1000000, s);
}
void WINAPI GetSystemTimeAsFileTime(LPFILETIME f)
{
    timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    *f = ToFileTime(ts.tv_sec, ts.tv_nsec);
}
BOOL WINAPI SystemTimeToFileTime(const SYSTEMTIME *s, LPFILETIME f)
{
    struct tm t = {};
    t.tm_year = s->wYear - 1900;
    t.tm_mon = s->wMonth - 1;
    t.tm_mday = s->wDay;
    t.tm_hour = s->wHour;
    t.tm_min = s->wMinute;
    t.tm_sec = s->wSecond;
    time_t v = timegm(&t);
    *f = ToFileTime(v, (long)s->wMilliseconds * 1000000L);
    return TRUE;
}
BOOL WINAPI FileTimeToSystemTime(const FILETIME *f, LPSYSTEMTIME s)
{
    unsigned long long v = ((unsigned long long)f->dwHighDateTime << 32 | f->dwLowDateTime);
    if (v < kEpochDiff) {
        memset(s, 0, sizeof *s);
        s->wYear = 1601;
        s->wMonth = s->wDay = 1;
        return TRUE;
    }
    v -= kEpochDiff;
    time_t sec = (time_t)(v / 10000000ull);
    struct tm t;
    gmtime_r(&sec, &t);
    ToSystemTime(t, (long)((v % 10000000ull) / 10000ull), s);
    return TRUE;
}
BOOL WINAPI FileTimeToLocalFileTime(const FILETIME *in, LPFILETIME out) { *out = *in; return TRUE; }
LONG WINAPI CompareFileTime(const FILETIME *a, const FILETIME *b)
{
    unsigned long long x = ((unsigned long long)a->dwHighDateTime << 32) | a->dwLowDateTime;
    unsigned long long y = ((unsigned long long)b->dwHighDateTime << 32) | b->dwLowDateTime;
    return x < y ? -1 : x > y ? 1 : 0;
}

// ---- files ----
HANDLE WINAPI CreateFileA(LPCSTR name, DWORD access, DWORD, LPSECURITY_ATTRIBUTES, DWORD disposition, DWORD flags,
                          HANDLE)
{
    std::string p = P(name);
    bool wr = (access & (GENERIC_WRITE | GENERIC_ALL | FILE_WRITE_DATA | FILE_APPEND_DATA)) != 0;
    bool rd = (access & (GENERIC_READ | GENERIC_ALL | FILE_READ_DATA)) != 0 || !wr;
    int of = wr ? (rd ? O_RDWR : O_WRONLY) : O_RDONLY;
    if (!wr && BrowserIsRemotePath(p.c_str())) {
        int id;
        unsigned long long size;
        if (!BrowserRemoteOpen(p.c_str(), &id, &size)) {
            t_lastError = ERROR_FILE_NOT_FOUND;
            return INVALID_HANDLE_VALUE;
        }
        Obj *o = new Obj();
        o->kind = K_FILE;
        o->remote = id;
        o->rsize = size;
        o->path = p;
        o->signalled = true;
        t_lastError = 0;
        return o;
    }
    struct stat st;
    bool exists = stat(p.c_str(), &st) == 0;
    switch (disposition) {
    case CREATE_NEW: of |= O_CREAT | O_EXCL; break;
    case CREATE_ALWAYS: of |= O_CREAT | O_TRUNC; break;
    case OPEN_ALWAYS: of |= O_CREAT; break;
    case TRUNCATE_EXISTING: of |= O_TRUNC; break;
    default: break;
    }
    if (exists && S_ISDIR(st.st_mode)) {
        if (!(flags & FILE_FLAG_BACKUP_SEMANTICS)) {
            t_lastError = ERROR_ACCESS_DENIED;
            return INVALID_HANDLE_VALUE;
        }
        of = O_RDONLY;
    }
    int fd = open(p.c_str(), of, 0666);
    if (fd < 0) {
        int e = errno;
        t_lastError = e == EEXIST ? ERROR_FILE_EXISTS : FromErrno(e);
        if (e == ENOENT) {
            std::string dir = p.substr(0, p.find_last_of('/') == std::string::npos ? 0 : p.find_last_of('/'));
            if (!dir.empty() && stat(dir.c_str(), &st) != 0)
                t_lastError = ERROR_PATH_NOT_FOUND;
        }
        return INVALID_HANDLE_VALUE;
    }
    Obj *o = new Obj();
    o->kind = K_FILE;
    o->fd = fd;
    o->path = p;
    o->signalled = true;
    // Windows: CREATE_ALWAYS / OPEN_ALWAYS on an existing file succeed with ERROR_ALREADY_EXISTS
    t_lastError = exists && (disposition == CREATE_ALWAYS || disposition == OPEN_ALWAYS) ? ERROR_ALREADY_EXISTS : 0;
    return o;
}

BOOL WINAPI ReadFile(HANDLE h, LPVOID buf, DWORD n, LPDWORD got, LPOVERLAPPED ov)
{
    Obj *o = Get(h, K_FILE);
    if (!o) {
        t_lastError = ERROR_INVALID_HANDLE;
        return FALSE;
    }
    char *p = (char *)buf;
    DWORD done = 0;
    if (o->remote >= 0) {
        unsigned long long off = ov ? ((unsigned long long)ov->OffsetHigh << 32 | ov->Offset) : o->rpos;
        long r = BrowserRemoteRead(o->remote, off, p, n);
        if (r < 0) {
            t_lastError = ERROR_READ_FAULT;
            return FALSE;
        }
        done = (DWORD)r;
        if (!ov)
            o->rpos = off + done;
        else {
            ov->Internal = 0;
            ov->InternalHigh = done;
            if (ov->hEvent)
                SetEvent(ov->hEvent);
        }
        if (got)
            *got = done;
        if (ov && !done && n) {
            t_lastError = ERROR_HANDLE_EOF;
            return FALSE;
        }
        return TRUE;
    }
    if (ov) {
        long long off = (long long)((unsigned long long)ov->OffsetHigh << 32 | ov->Offset);
        while (done < n) {
            ssize_t r = pread(o->fd, p + done, n - done, (off_t)(off + done));
            if (r < 0 && errno == EINTR)
                continue;
            if (r <= 0)
                break;
            done += (DWORD)r;
        }
        ov->Internal = 0;
        ov->InternalHigh = done;
        if (ov->hEvent)
            SetEvent(ov->hEvent);
    } else {
        while (done < n) {
            ssize_t r = read(o->fd, p + done, n - done);
            if (r < 0 && errno == EINTR)
                continue;
            if (r <= 0)
                break;
            done += (DWORD)r;
        }
    }
    if (got)
        *got = done;
    if (ov && !done && n) {
        t_lastError = ERROR_HANDLE_EOF;   // an overlapped read at the end fails with EOF
        return FALSE;
    }
    return TRUE;
}

BOOL WINAPI WriteFile(HANDLE h, LPCVOID buf, DWORD n, LPDWORD put, LPOVERLAPPED ov)
{
    Obj *o = Get(h, K_FILE);
    if (!o) {
        t_lastError = ERROR_INVALID_HANDLE;
        return FALSE;
    }
    if (o->remote >= 0) {
        t_lastError = ERROR_ACCESS_DENIED;
        return FALSE;
    }
    o->written = true;
    const char *p = (const char *)buf;
    DWORD done = 0;
    long long off = ov ? (long long)((unsigned long long)ov->OffsetHigh << 32 | ov->Offset) : -1;
    while (done < n) {
        ssize_t r = off >= 0 ? pwrite(o->fd, p + done, n - done, (off_t)(off + done)) : write(o->fd, p + done, n - done);
        if (r < 0 && errno == EINTR)
            continue;
        if (r <= 0) {
            t_lastError = FromErrno(errno);
            if (put)
                *put = done;
            return FALSE;
        }
        done += (DWORD)r;
    }
    if (put)
        *put = done;
    if (ov) {
        ov->Internal = 0;
        ov->InternalHigh = done;
        if (ov->hEvent)
            SetEvent(ov->hEvent);
    }
    return TRUE;
}

BOOL WINAPI GetOverlappedResult(HANDLE, LPOVERLAPPED ov, LPDWORD n, BOOL)
{
    if (n)
        *n = (DWORD)ov->InternalHigh;
    return TRUE;
}
BOOL WINAPI CancelIo(HANDLE) { return TRUE; }

BOOL WINAPI SetFilePointerEx(HANDLE h, LARGE_INTEGER d, PLARGE_INTEGER out, DWORD method)
{
    Obj *o = Get(h, K_FILE);
    if (!o) {
        t_lastError = ERROR_INVALID_HANDLE;
        return FALSE;
    }
    if (o->remote >= 0) {
        long long p = method == FILE_BEGIN ? d.QuadPart
                      : method == FILE_CURRENT ? (long long)o->rpos + d.QuadPart : (long long)o->rsize + d.QuadPart;
        if (p < 0) {
            t_lastError = ERROR_NEGATIVE_SEEK;
            return FALSE;
        }
        o->rpos = (unsigned long long)p;
        if (out)
            out->QuadPart = p;
        return TRUE;
    }
    int wh = method == FILE_BEGIN ? SEEK_SET : method == FILE_CURRENT ? SEEK_CUR : SEEK_END;
    if (method == FILE_CURRENT || method == FILE_END) {
        off_t cur = lseek(o->fd, 0, wh);
        if (cur + d.QuadPart < 0) {
            t_lastError = ERROR_NEGATIVE_SEEK;
            return FALSE;
        }
    } else if (d.QuadPart < 0) {
        t_lastError = ERROR_NEGATIVE_SEEK;
        return FALSE;
    }
    off_t r = lseek(o->fd, (off_t)d.QuadPart, wh);
    if (r < 0) {
        t_lastError = FromErrno(errno);
        return FALSE;
    }
    if (out)
        out->QuadPart = r;
    return TRUE;
}

DWORD WINAPI SetFilePointer(HANDLE h, LONG lo, PLONG hi, DWORD method)
{
    LARGE_INTEGER d, r;
    d.QuadPart = hi ? ((long long)*hi << 32 | (DWORD)lo) : (long long)lo;
    if (!SetFilePointerEx(h, d, &r, method))
        return INVALID_SET_FILE_POINTER;
    if (hi)
        *hi = (LONG)(r.QuadPart >> 32);
    t_lastError = 0;
    return (DWORD)r.QuadPart;
}

BOOL WINAPI GetFileSizeEx(HANDLE h, PLARGE_INTEGER size)
{
    Obj *o = Get(h, K_FILE);
    struct stat st;
    if (o && o->remote >= 0) {
        size->QuadPart = (long long)o->rsize;
        return TRUE;
    }
    if (!o || fstat(o->fd, &st) != 0) {
        t_lastError = ERROR_INVALID_HANDLE;
        return FALSE;
    }
    size->QuadPart = st.st_size;
    return TRUE;
}
DWORD WINAPI GetFileSize(HANDLE h, LPDWORD hi)
{
    LARGE_INTEGER s;
    if (!GetFileSizeEx(h, &s))
        return INVALID_FILE_SIZE;
    if (hi)
        *hi = (DWORD)(s.QuadPart >> 32);
    return (DWORD)s.QuadPart;
}
BOOL WINAPI SetEndOfFile(HANDLE h)
{
    Obj *o = Get(h, K_FILE);
    if (!o)
        return FALSE;
    off_t cur = lseek(o->fd, 0, SEEK_CUR);
    return ftruncate(o->fd, cur) == 0;
}
BOOL WINAPI FlushFileBuffers(HANDLE h)
{
    Obj *o = Get(h, K_FILE);
    return o && fsync(o->fd) == 0;
}
BOOL WINAPI GetFileTime(HANDLE h, LPFILETIME c, LPFILETIME a, LPFILETIME w)
{
    Obj *o = Get(h, K_FILE);
    struct stat st;
    if (!o || fstat(o->fd, &st) != 0)
        return FALSE;
    if (c) *c = ToFileTime(st.st_mtim.tv_sec, st.st_mtim.tv_nsec);
    if (a) *a = ToFileTime(st.st_atim.tv_sec, st.st_atim.tv_nsec);
    if (w) *w = ToFileTime(st.st_mtim.tv_sec, st.st_mtim.tv_nsec);
    return TRUE;
}
BOOL WINAPI SetFileTime(HANDLE, const FILETIME *, const FILETIME *, const FILETIME *) { return TRUE; }
BOOL WINAPI GetFileInformationByHandle(HANDLE h, LPBY_HANDLE_FILE_INFORMATION info)
{
    Obj *o = Get(h, K_FILE);
    struct stat st;
    if (!o || fstat(o->fd, &st) != 0)
        return FALSE;
    memset(info, 0, sizeof *info);
    info->dwFileAttributes = S_ISDIR(st.st_mode) ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_ARCHIVE;
    info->ftCreationTime = info->ftLastWriteTime = ToFileTime(st.st_mtim.tv_sec, st.st_mtim.tv_nsec);
    info->ftLastAccessTime = ToFileTime(st.st_atim.tv_sec, st.st_atim.tv_nsec);
    info->nFileSizeLow = (DWORD)st.st_size;
    info->nFileSizeHigh = (DWORD)((unsigned long long)st.st_size >> 32);
    info->nNumberOfLinks = 1;
    return TRUE;
}
DWORD WINAPI GetFileType(HANDLE) { return FILE_TYPE_DISK; }

BOOL WINAPI DeleteFileA(LPCSTR name)
{
    if (unlink(P(name).c_str()) != 0) {
        t_lastError = FromErrno(errno);
        return FALSE;
    }
    BrowserSaveDeleted(name);
    return TRUE;
}
BOOL WINAPI MoveFileExA(LPCSTR from, LPCSTR to, DWORD flags)
{
    std::string f = P(from), t = P(to);
    struct stat st;
    if (!(flags & MOVEFILE_REPLACE_EXISTING) && stat(t.c_str(), &st) == 0) {
        t_lastError = ERROR_ALREADY_EXISTS;
        return FALSE;
    }
    if (rename(f.c_str(), t.c_str()) != 0) {
        t_lastError = FromErrno(errno);
        return FALSE;
    }
    BrowserSaveDeleted(f.c_str());
    BrowserSaveChanged(t.c_str());
    return TRUE;
}
BOOL WINAPI MoveFileA(LPCSTR from, LPCSTR to) { return MoveFileExA(from, to, 0); }
BOOL WINAPI CopyFileA(LPCSTR from, LPCSTR to, BOOL failIfExists)
{
    std::string f = P(from), t = P(to);
    struct stat st;
    if (failIfExists && stat(t.c_str(), &st) == 0) {
        t_lastError = ERROR_FILE_EXISTS;
        return FALSE;
    }
    FILE *a = fopen(f.c_str(), "rb");
    if (!a) {
        t_lastError = FromErrno(errno);
        return FALSE;
    }
    FILE *b = fopen(t.c_str(), "wb");
    if (!b) {
        fclose(a);
        t_lastError = FromErrno(errno);
        return FALSE;
    }
    char buf[65536];
    size_t n;
    while ((n = fread(buf, 1, sizeof buf, a)) > 0)
        fwrite(buf, 1, n, b);
    fclose(a);
    fclose(b);
    return TRUE;
}
BOOL WINAPI CreateDirectoryA(LPCSTR name, LPSECURITY_ATTRIBUTES)
{
    if (mkdir(P(name).c_str(), 0777) != 0) {
        t_lastError = FromErrno(errno);
        return FALSE;
    }
    return TRUE;
}
BOOL WINAPI RemoveDirectoryA(LPCSTR name)
{
    if (rmdir(P(name).c_str()) != 0) {
        t_lastError = FromErrno(errno);
        return FALSE;
    }
    return TRUE;
}
DWORD WINAPI GetFileAttributesA(LPCSTR name)
{
    struct stat st;
    if (stat(P(name).c_str(), &st) != 0) {
        t_lastError = FromErrno(errno);
        return INVALID_FILE_ATTRIBUTES;
    }
    return S_ISDIR(st.st_mode) ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_ARCHIVE;
}
BOOL WINAPI SetFileAttributesA(LPCSTR, DWORD) { return TRUE; }
BOOL WINAPI GetFileAttributesExA(LPCSTR name, GET_FILEEX_INFO_LEVELS, LPVOID out)
{
    struct stat st;
    if (stat(P(name).c_str(), &st) != 0) {
        t_lastError = FromErrno(errno);
        return FALSE;
    }
    WIN32_FILE_ATTRIBUTE_DATA *d = (WIN32_FILE_ATTRIBUTE_DATA *)out;
    WIN32_FIND_DATAA f;
    FillFind(&f, "", st);
    d->dwFileAttributes = f.dwFileAttributes;
    d->ftCreationTime = f.ftCreationTime;
    d->ftLastAccessTime = f.ftLastAccessTime;
    d->ftLastWriteTime = f.ftLastWriteTime;
    d->nFileSizeHigh = f.nFileSizeHigh;
    d->nFileSizeLow = f.nFileSizeLow;
    return TRUE;
}

HANDLE WINAPI FindFirstFileA(LPCSTR pattern, LPWIN32_FIND_DATAA out)
{
    std::string p = P(pattern);
    size_t slash = p.find_last_of('/');
    std::string dir = slash == std::string::npos ? "." : p.substr(0, slash);
    std::string pat = slash == std::string::npos ? p : p.substr(slash + 1);
    if (dir.empty())
        dir = "/";
    DIR *d = opendir(dir.c_str());
    if (!d) {
        t_lastError = errno == ENOENT ? ERROR_PATH_NOT_FOUND : FromErrno(errno);
        return INVALID_HANDLE_VALUE;
    }
    Obj *o = new Obj();
    o->kind = K_FIND;
    while (dirent *e = readdir(d)) {
        if (!Match(pat.c_str(), e->d_name))
            continue;
        struct stat st;
        std::string full = dir + "/" + e->d_name;
        if (stat(full.c_str(), &st) != 0)
            continue;
        WIN32_FIND_DATAA f;
        FillFind(&f, e->d_name, st);
        o->entries.push_back(f);
    }
    closedir(d);
    // NTFS returns names in upper-case collation order
    std::sort(o->entries.begin(), o->entries.end(), [](const WIN32_FIND_DATAA &a, const WIN32_FIND_DATAA &b) {
        return strcasecmp(a.cFileName, b.cFileName) < 0;
    });
    if (o->entries.empty()) {
        delete o;
        t_lastError = ERROR_FILE_NOT_FOUND;
        return INVALID_HANDLE_VALUE;
    }
    *out = o->entries[0];
    o->next = 1;
    return o;
}
HANDLE WINAPI FindFirstFileExA(LPCSTR pattern, FINDEX_INFO_LEVELS, LPVOID data, FINDEX_SEARCH_OPS, LPVOID, DWORD)
{
    return FindFirstFileA(pattern, (LPWIN32_FIND_DATAA)data);
}
BOOL WINAPI FindNextFileA(HANDLE h, LPWIN32_FIND_DATAA out)
{
    Obj *o = Get(h, K_FIND);
    if (!o || o->next >= o->entries.size()) {
        t_lastError = ERROR_NO_MORE_FILES;
        return FALSE;
    }
    *out = o->entries[o->next++];
    return TRUE;
}
BOOL WINAPI FindClose(HANDLE h)
{
    Obj *o = Get(h, K_FIND);
    if (!o)
        return FALSE;
    delete o;
    return TRUE;
}
BOOL WINAPI GetDiskFreeSpaceExA(LPCSTR, PULARGE_INTEGER avail, PULARGE_INTEGER total, PULARGE_INTEGER freeBytes)
{
    // no portable query (and none in a browser): report a roomy disk
    if (avail) avail->QuadPart = 64ull << 30;
    if (total) total->QuadPart = 256ull << 30;
    if (freeBytes) freeBytes->QuadPart = 64ull << 30;
    return TRUE;
}
DWORD WINAPI GetCurrentDirectoryA(DWORD n, LPSTR buf)
{
    char tmp[1024];
    if (!getcwd(tmp, sizeof tmp))
        return 0;
    size_t len = strlen(tmp);
    if (len + 1 > n)
        return (DWORD)(len + 1);
    memcpy(buf, tmp, len + 1);
    return (DWORD)len;
}
DWORD WINAPI GetModuleFileNameA(HMODULE, LPSTR buf, DWORD n)
{
    char cwd[1024];
    if (!getcwd(cwd, sizeof cwd))
        snprintf(cwd, sizeof cwd, ".");
    int len = snprintf(buf, n, "%s/deburn3.wasm", cwd);
    return len < 0 ? 0 : (DWORD)len;
}
DWORD WINAPI GetFullPathNameA(LPCSTR name, DWORD n, LPSTR buf, LPSTR *filePart)
{
    std::string p = P(name);
    if (p.empty() || p[0] != '/') {
        char cwd[1024];
        if (getcwd(cwd, sizeof cwd))
            p = std::string(cwd) + "/" + p;
    }
    if (p.size() + 1 > n)
        return (DWORD)(p.size() + 1);
    memcpy(buf, p.c_str(), p.size() + 1);
    if (filePart) {
        char *s = strrchr(buf, '/');
        *filePart = s ? s + 1 : buf;
    }
    return (DWORD)p.size();
}

// ---- memory ----
LPVOID WINAPI VirtualAlloc(LPVOID addr, SIZE_T size, DWORD type, DWORD)
{
    if (addr)
        return (type & MEM_COMMIT) ? addr : NULL;   // committing inside a reservation: already there
    void *p = NULL;
    if (posix_memalign(&p, 4096, size ? size : 1) != 0)
        return NULL;
    memset(p, 0, size);
    return p;
}
BOOL WINAPI VirtualFree(LPVOID p, SIZE_T, DWORD type)
{
    if (type & MEM_RELEASE)
        free(p);
    return TRUE;
}
BOOL WINAPI VirtualProtect(LPVOID, SIZE_T, DWORD, PDWORD old)
{
    if (old)
        *old = PAGE_READWRITE;
    return TRUE;
}
BOOL WINAPI FlushInstructionCache(HANDLE, LPCVOID, SIZE_T) { return TRUE; }
BOOL WINAPI IsBadReadPtr(const void *p, UINT_PTR n) { return !p && n; }
BOOL WINAPI IsBadWritePtr(LPVOID p, UINT_PTR n) { return !p && n; }

// ---- strings ----
// Windows-1252 (the ANSI code page of the native build's machines) for 0x80..0x9F; Latin-1 above
static const unsigned short kCp1252[32] = {
    0x20AC, 0x0081, 0x201A, 0x0192, 0x201E, 0x2026, 0x2020, 0x2021, 0x02C6, 0x2030, 0x0160, 0x2039, 0x0152, 0x008D,
    0x017D, 0x008F, 0x0090, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2013, 0x2014, 0x02DC, 0x2122, 0x0161, 0x203A,
    0x0153, 0x009D, 0x017E, 0x0178};

int WINAPI MultiByteToWideChar(UINT cp, DWORD, LPCCH in, int inLen, LPWSTR out, int outLen)
{
    if (!in) {
        t_lastError = ERROR_INVALID_PARAMETER;
        return 0;
    }
    size_t n = inLen < 0 ? strlen(in) + 1 : (size_t)inLen;
    std::vector<unsigned short> w;
    const unsigned char *s = (const unsigned char *)in;
    for (size_t i = 0; i < n;) {
        unsigned c = s[i];
        if (cp == CP_UTF8 && c >= 0x80) {
            unsigned need = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
            unsigned v = need == 3 ? c & 7 : need == 2 ? c & 15 : c & 31;
            if (!need || i + need >= n + 0 + (i + need < n ? 0 : 1)) {
                w.push_back(0xFFFD);
                i++;
                continue;
            }
            for (unsigned k = 1; k <= need && i + k < n; k++)
                v = v << 6 | (s[i + k] & 63);
            i += need + 1;
            if (v >= 0x10000) {
                v -= 0x10000;
                w.push_back((unsigned short)(0xD800 | (v >> 10)));
                w.push_back((unsigned short)(0xDC00 | (v & 0x3FF)));
            } else {
                w.push_back((unsigned short)v);
            }
            continue;
        }
        w.push_back(c >= 0x80 && c < 0xA0 ? kCp1252[c - 0x80] : (unsigned short)c);
        i++;
    }
    if (!outLen)
        return (int)w.size();
    if ((int)w.size() > outLen) {
        memcpy(out, w.data(), outLen * 2);
        t_lastError = ERROR_INSUFFICIENT_BUFFER;
        return 0;
    }
    memcpy(out, w.data(), w.size() * 2);
    return (int)w.size();
}

int WINAPI WideCharToMultiByte(UINT cp, DWORD, LPCWCH in, int inLen, LPSTR out, int outLen, LPCCH def,
                               LPBOOL usedDef)
{
    if (!in) {
        t_lastError = ERROR_INVALID_PARAMETER;
        return 0;
    }
    const unsigned short *s = (const unsigned short *)in;
    size_t n = 0;
    if (inLen < 0) {
        while (s[n])
            n++;
        n++;
    } else {
        n = (size_t)inLen;
    }
    std::string o;
    bool used = false;
    for (size_t i = 0; i < n; i++) {
        unsigned v = s[i];
        if (cp == CP_UTF8) {
            if (v >= 0xD800 && v < 0xDC00 && i + 1 < n && s[i + 1] >= 0xDC00 && s[i + 1] < 0xE000) {
                v = 0x10000 + ((v - 0xD800) << 10) + (s[i + 1] - 0xDC00);
                i++;
            }
            if (v < 0x80) o += (char)v;
            else if (v < 0x800) { o += (char)(0xC0 | v >> 6); o += (char)(0x80 | (v & 63)); }
            else if (v < 0x10000) { o += (char)(0xE0 | v >> 12); o += (char)(0x80 | ((v >> 6) & 63)); o += (char)(0x80 | (v & 63)); }
            else { o += (char)(0xF0 | v >> 18); o += (char)(0x80 | ((v >> 12) & 63)); o += (char)(0x80 | ((v >> 6) & 63)); o += (char)(0x80 | (v & 63)); }
            continue;
        }
        if (v < 0x80 || (v >= 0xA0 && v < 0x100)) {
            o += (char)v;
            continue;
        }
        int k = -1;
        for (int j = 0; j < 32; j++)
            if (kCp1252[j] == v)
                k = j;
        if (k >= 0) {
            o += (char)(0x80 + k);
        } else {
            o += def ? *def : '?';
            used = true;
        }
    }
    if (usedDef)
        *usedDef = used;
    if (!outLen)
        return (int)o.size();
    if ((int)o.size() > outLen) {
        memcpy(out, o.data(), outLen);
        t_lastError = ERROR_INSUFFICIENT_BUFFER;
        return 0;
    }
    memcpy(out, o.data(), o.size());
    return (int)o.size();
}

int WINAPI wvsprintfA(LPSTR out, LPCSTR fmt, va_list ap) { return _vsnprintf(out, 1024, fmt, ap); }
int WINAPIV wsprintfA(LPSTR out, LPCSTR fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    int n = wvsprintfA(out, fmt, ap);
    va_end(ap);
    return n;
}
int WINAPI wvsprintfW(LPWSTR out, LPCWSTR fmt, va_list ap) { return _vsnwprintf(out, 1024, fmt, ap); }

int WINAPI lstrlenA(LPCSTR s) { return s ? (int)strlen(s) : 0; }
int WINAPI lstrlenW(LPCWSTR s) { return s ? (int)PortWcslen16(s) : 0; }
LPSTR WINAPI lstrcpyA(LPSTR d, LPCSTR s) { return strcpy(d, s); }
LPWSTR WINAPI lstrcpyW(LPWSTR d, LPCWSTR s)
{
    size_t i = 0;
    do d[i] = s[i]; while (s[i++]);
    return d;
}
LPSTR WINAPI lstrcpynA(LPSTR d, LPCSTR s, int n)
{
    if (n <= 0)
        return d;
    int i = 0;
    for (; i < n - 1 && s[i]; i++)
        d[i] = s[i];
    d[i] = 0;
    return d;
}
LPWSTR WINAPI lstrcpynW(LPWSTR d, LPCWSTR s, int n)
{
    if (n <= 0)
        return d;
    int i = 0;
    for (; i < n - 1 && s[i]; i++)
        d[i] = s[i];
    d[i] = 0;
    return d;
}
LPSTR WINAPI lstrcatA(LPSTR d, LPCSTR s) { return strcat(d, s); }
LPWSTR WINAPI lstrcatW(LPWSTR d, LPCWSTR s)
{
    lstrcpyW(d + PortWcslen16(d), s);
    return d;
}
int WINAPI lstrcmpA(LPCSTR a, LPCSTR b) { return strcmp(a, b); }
int WINAPI lstrcmpiA(LPCSTR a, LPCSTR b) { return strcasecmp(a, b); }
int WINAPI lstrcmpW(LPCWSTR a, LPCWSTR b)
{
    for (;; a++, b++)
        if (*a != *b || !*a)
            return (int)*a - (int)*b;
}
int WINAPI lstrcmpiW(LPCWSTR a, LPCWSTR b) { return _wcsicmp(a, b); }

// ---- debugging, process, modules ----
void WINAPI OutputDebugStringA(LPCSTR s) { fputs(s, stderr); }
void WINAPI OutputDebugStringW(LPCWSTR s)
{
    for (; *s; s++)
        fputc(*s < 128 ? (int)*s : '?', stderr);
}
void WINAPI DebugBreak(void) { abort(); }
BOOL WINAPI IsDebuggerPresent(void) { return FALSE; }
void WINAPI ExitProcess(UINT code) { exit((int)code); }
DWORD WINAPI GetEnvironmentVariableA(LPCSTR name, LPSTR buf, DWORD n)
{
    const char *v = getenv(name);
    if (!v) {
        t_lastError = 203;   // ERROR_ENVVAR_NOT_FOUND
        return 0;
    }
    size_t len = strlen(v);
    if (len + 1 > n)
        return (DWORD)(len + 1);
    memcpy(buf, v, len + 1);
    return (DWORD)len;
}
BOOL WINAPI SetEnvironmentVariableA(LPCSTR name, LPCSTR value)
{
    return (value ? setenv(name, value, 1) : unsetenv(name)) == 0;
}
HMODULE WINAPI LoadLibraryA(LPCSTR) { t_lastError = ERROR_FILE_NOT_FOUND; return NULL; }
HMODULE WINAPI GetModuleHandleA(LPCSTR name) { return name ? NULL : (HMODULE)(size_t)0x10000; }
FARPROC WINAPI GetProcAddress(HMODULE, LPCSTR) { return NULL; }
BOOL WINAPI FreeLibrary(HMODULE) { return TRUE; }

MMRESULT WINAPI timeBeginPeriod(UINT) { return TIMERR_NOERROR; }
MMRESULT WINAPI timeEndPeriod(UINT) { return TIMERR_NOERROR; }

}  // extern "C"
