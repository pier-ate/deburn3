/* The Linux build: Windows' threads, events, locks and clocks. */
#include "handles.h"

#include <errno.h>
#include <linux/futex.h>
#include <limits.h>
#include <sched.h>
#include <stdlib.h>
#include <string.h>
#include <sys/syscall.h>
#include <time.h>
#include <unistd.h>

enum { WAIT_OK = 0, WAIT_LATE = 258, WAIT_BAD = -1 };

static int64_t now_ns(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1000000000ll + t.tv_nsec;
}
/* sleeps while *at == value, until `until` (CLOCK_MONOTONIC, 0 = for ever) */
static void futex_wait(int *at, int value, int64_t until)
{
    struct timespec t = {until / 1000000000, until % 1000000000};
    syscall(SYS_futex, at, FUTEX_WAIT_BITSET | FUTEX_PRIVATE_FLAG, value, until ? &t : NULL, NULL, FUTEX_BITSET_MATCH_ANY);
}
static void futex_wake(int *at, int n) { syscall(SYS_futex, at, FUTEX_WAKE | FUTEX_PRIVATE_FLAG, n, NULL, NULL, 0); }

/* ---- clocks ---- */
W DWORD w32_GetTickCount(void) { return (DWORD)(now_ns() / 1000000); }
W uint64_t w32_GetTickCount64(void) { return (uint64_t)(now_ns() / 1000000); }
W BOOL w32_QueryPerformanceFrequency(int64_t *f)
{
    *f = 10000000;                      /* as on Windows */
    return 1;
}
W BOOL w32_QueryPerformanceCounter(int64_t *t)
{
    *t = now_ns() / 100;
    return 1;
}
W int64_t w32__Query_perf_frequency(void) { return 10000000; }
W int64_t w32__Query_perf_counter(void) { return now_ns() / 100; }
static void sleep_until(int64_t t)
{
    struct timespec s = {t / 1000000000, t % 1000000000};
    while (clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &s, NULL) == EINTR)
        ;
}
W void w32_Sleep(DWORD ms)
{
    if (!ms)
        sched_yield();
    else if (ms == 0xFFFFFFFF)
        for (;;)
            pause();
    else
        sleep_until(now_ns() + ms * 1000000ll);
}

/* ---- events, semaphores, timers ---- */
W void *w32_CreateEventA(void *sa, BOOL manual, BOOL set, const char *name)
{
    (void)sa; (void)name;
    Handle *h = b3_handle(H_EVENT);
    h->manual = manual;
    h->state = set != 0;
    return h;
}
W void *w32_CreateEventW(void *sa, BOOL manual, BOOL set, const WCH *name) { return w32_CreateEventA(sa, manual, set, (const char *)name); }
W BOOL w32_SetEvent(void *p)
{
    Handle *h = b3_get(p, H_EVENT);
    if (!h)
        return 0;
    if (!__atomic_exchange_n(&h->state, 1, __ATOMIC_ACQ_REL))
        futex_wake(&h->state, h->manual ? INT_MAX : 1);
    return 1;
}
W BOOL w32_ResetEvent(void *p)
{
    Handle *h = b3_get(p, H_EVENT);
    if (h)
        __atomic_store_n(&h->state, 0, __ATOMIC_RELEASE);
    return h != NULL;
}
W void *w32_CreateSemaphoreA(void *sa, int32_t n, int32_t most, const char *name)
{
    (void)sa; (void)name;
    Handle *h = b3_handle(H_SEMAPHORE);
    h->state = n;
    h->count = most;
    return h;
}
W BOOL w32_ReleaseSemaphore(void *p, int32_t n, int32_t *before)
{
    Handle *h = b3_get(p, H_SEMAPHORE);
    if (!h)
        return 0;
    int v = __atomic_load_n(&h->state, __ATOMIC_RELAXED);
    do {
        if (v + n > h->count) {
            w32_SetLastError(298);              /* ERROR_TOO_MANY_POSTS */
            return 0;
        }
    } while (!__atomic_compare_exchange_n(&h->state, &v, v + n, 0, __ATOMIC_ACQ_REL, __ATOMIC_RELAXED));
    if (before)
        *before = v;
    futex_wake(&h->state, n);
    return 1;
}
W void *w32_CreateWaitableTimerW(void *sa, BOOL manual, const WCH *name)
{
    (void)sa; (void)name;
    Handle *h = b3_handle(H_TIMER);
    h->manual = manual;
    return h;
}
W void *w32_CreateWaitableTimerExW(void *sa, const WCH *name, DWORD flags, DWORD access)
{
    (void)access;
    return w32_CreateWaitableTimerW(sa, flags & 1, name);
}
W BOOL w32_SetWaitableTimer(void *p, const int64_t *due, int32_t period, void *done, void *arg, BOOL resume)
{
    (void)done; (void)arg; (void)resume;
    Handle *h = b3_get(p, H_TIMER);
    if (!h)
        return 0;
    struct timespec t;
    if (*due > 0) {                             /* a time of day */
        clock_gettime(CLOCK_REALTIME, &t);
        h->due = now_ns() + (*due - 116444736000000000ll) * 100 - (t.tv_sec * 1000000000ll + t.tv_nsec);
    } else {
        h->due = now_ns() - *due * 100;
    }
    h->period = period * 1000000ll;
    return 1;
}

W DWORD w32_WaitForSingleObject(void *p, DWORD ms)
{
    Handle *h = b3_get(p, 0);
    if (!h || h->kind == H_FIND)
        return (DWORD)WAIT_BAD;
    if (h->kind == H_FILE)
        return WAIT_OK;
    int64_t until = ms == 0xFFFFFFFF || !ms ? 0 : now_ns() + ms * 1000000ll;
    if (h->kind == H_TIMER) {
        int64_t due = h->due;
        if (!due || (ms != 0xFFFFFFFF && due > (ms ? until : now_ns()))) {
            if (ms == 0xFFFFFFFF)
                w32_Sleep(ms);
            if (ms)
                sleep_until(until);
            return WAIT_LATE;
        }
        sleep_until(due);
        if (!h->manual)
            h->due = h->period ? due + h->period : 0;
        return WAIT_OK;
    }
    for (;;) {
        int v = __atomic_load_n(&h->state, __ATOMIC_ACQUIRE);
        if (v > 0) {
            if (h->kind == H_THREAD || (h->kind == H_EVENT && h->manual))
                return WAIT_OK;
            if (__atomic_compare_exchange_n(&h->state, &v, h->kind == H_EVENT ? 0 : v - 1, 0, __ATOMIC_ACQ_REL, __ATOMIC_RELAXED))
                return WAIT_OK;
            continue;
        }
        if (!ms || (until && now_ns() >= until))
            return WAIT_LATE;
        futex_wait(&h->state, v, until);
    }
}

/* ---- threads ---- */
static __thread Handle *t_self;
static int s_lock;
static Handle *s_ended;         /* threads whose stacks can be used again once Linux has let go of them */

static void reap(void)
{
    b3_lock(&s_lock);
    for (Handle **at = &s_ended; *at;) {
        Handle *h = *at;
        if (pthread_tryjoin_np(h->thread, NULL)) {
            at = &h->next;
            continue;
        }
        *at = h->next;
        b3_low_stack_free(h->stack);
        b3_drop(h);
    }
    b3_unlock(&s_lock);
}

static void *begin(void *p)
{
    Handle *h = t_self = p;
    b3_default_float_mode();
    b3_crash_thread();
    __atomic_store_n(&h->id, (uint32_t)gettid(), __ATOMIC_RELEASE);
    futex_wake((int *)&h->id, 1);
    h->result = ((W uint32_t (*)(void *))h->proc)(h->arg);
    __atomic_store_n(&h->state, 1, __ATOMIC_RELEASE);
    futex_wake(&h->state, INT_MAX);
    b3_lock(&s_lock);
    h->next = s_ended;
    s_ended = h;
    b3_unlock(&s_lock);
    return NULL;
}

W void *w32_CreateThread(void *sa, size_t stack, void *proc, void *arg, DWORD flags, DWORD *id)
{
    (void)sa; (void)stack; (void)flags;
    reap();
    size_t size;
    void *low = b3_low_stack(&size);
    if (!low) {
        w32_SetLastError(8);
        return NULL;
    }
    Handle *h = b3_handle(H_THREAD);
    h->refs = 2;                        /* the caller's, and the thread's until reap() */
    h->stack = low;
    h->proc = proc;
    h->arg = arg;
    pthread_attr_t a;
    pthread_attr_init(&a);
    pthread_attr_setstack(&a, low, size);
    int r = pthread_create(&h->thread, &a, begin, h);
    pthread_attr_destroy(&a);
    if (r) {
        b3_low_stack_free(low);
        h->refs = 1;
        b3_drop(h);
        w32_SetLastError(8);
        return NULL;
    }
    while (!__atomic_load_n(&h->id, __ATOMIC_ACQUIRE))
        futex_wait((int *)&h->id, 0, 0);
    if (id)
        *id = h->id;
    return h;
}
W uintptr_t w32__beginthreadex(void *sa, unsigned stack, void *proc, void *arg, unsigned flags, unsigned *id)
{
    return (uintptr_t)w32_CreateThread(sa, stack, proc, arg, flags, id);
}
W DWORD w32_GetCurrentThreadId(void)
{
    static __thread DWORD id;
    return id ? id : (id = (DWORD)gettid());
}
W void *w32_GetCurrentThread(void) { return (void *)-2; }
W void *w32_GetCurrentProcess(void) { return (void *)-1; }
W DWORD w32_GetCurrentProcessId(void) { return (DWORD)getpid(); }
W BOOL w32_SetThreadPriority(void *h, int p) { return (void)h, (void)p, 1; }
W int w32_GetThreadPriority(void *h) { return (void)h, 0; }
W BOOL w32_DuplicateHandle(void *fromProcess, void *from, void *toProcess, void **to, DWORD access, BOOL inherit, DWORD options)
{
    (void)fromProcess; (void)toProcess; (void)access; (void)inherit;
    Handle *h;
    if (from == (void *)-2) {
        if (!t_self) {                  /* the main thread, or one of a library */
            t_self = b3_handle(H_THREAD);
            t_self->id = w32_GetCurrentThreadId();
        }
        h = t_self;
    } else if (!(h = b3_get(from, 0))) {
        return 0;
    }
    if (to) {
        __atomic_add_fetch(&h->refs, 1, __ATOMIC_RELAXED);
        *to = h;
    }
    if ((options & 1) && from != (void *)-2)    /* DUPLICATE_CLOSE_SOURCE */
        b3_drop(h);
    return 1;
}

/* ---- critical sections and the game's own kind of them: 40 bytes of the caller, of which three words are used ---- */
typedef struct {
    int lock, owner, depth;
} Section;
W void w32_InitializeCriticalSection(Section *c) { memset(c, 0, 40); }
W void w32_DeleteCriticalSection(Section *c) { (void)c; }
W void w32_EnterCriticalSection(Section *c)
{
    int me = (int)w32_GetCurrentThreadId();
    if (__atomic_load_n(&c->owner, __ATOMIC_RELAXED) != me) {
        b3_lock(&c->lock);
        __atomic_store_n(&c->owner, me, __ATOMIC_RELAXED);
    }
    c->depth++;
}
W void w32_LeaveCriticalSection(Section *c)
{
    if (!--c->depth) {
        __atomic_store_n(&c->owner, 0, __ATOMIC_RELAXED);
        b3_unlock(&c->lock);
    }
}

/* ---- SRW locks: -1 = one writer, n = readers ---- */
W void w32_AcquireSRWLockExclusive(int *l)
{
    for (int c = 0; !__atomic_compare_exchange_n(l, &c, -1, 0, __ATOMIC_ACQUIRE, __ATOMIC_RELAXED); c = 0)
        futex_wait(l, c, 0);
}
W void w32_ReleaseSRWLockExclusive(int *l)
{
    __atomic_store_n(l, 0, __ATOMIC_RELEASE);
    futex_wake(l, INT_MAX);
}
W void w32_AcquireSRWLockShared(int *l)
{
    int c = __atomic_load_n(l, __ATOMIC_RELAXED);
    for (;;) {
        if (c < 0) {
            futex_wait(l, c, 0);
            c = __atomic_load_n(l, __ATOMIC_RELAXED);
        } else if (__atomic_compare_exchange_n(l, &c, c + 1, 0, __ATOMIC_ACQUIRE, __ATOMIC_RELAXED)) {
            return;
        }
    }
}
W void w32_ReleaseSRWLockShared(int *l)
{
    if (!__atomic_sub_fetch(l, 1, __ATOMIC_RELEASE))
        futex_wake(l, INT_MAX);
}

/* ---- what std::mutex and std::thread of Microsoft's C++ library stand on ---- */
typedef struct {
    int type, pad;
    int lock;                   /* (in the place of their critical section) */
} Mutex;
W int w32__Mtx_lock(Mutex *m)
{
    b3_lock(&m->lock);
    return 0;
}
W int w32__Mtx_unlock(Mutex *m)
{
    b3_unlock(&m->lock);
    return 0;
}
W void w32__Cnd_do_broadcast_at_thread_exit(void) {}
typedef struct {
    void *handle;
    unsigned id;
} Thread;
W int w32__Thrd_join(Thread t, int *result)
{
    if (w32_WaitForSingleObject(t.handle, 0xFFFFFFFF))
        return 4;
    if (result)
        *result = (int)((Handle *)t.handle)->result;
    w32_CloseHandle(t.handle);
    return 0;
}
W int w32__Thrd_detach(Thread t) { return w32_CloseHandle(t.handle) ? 0 : 4; }
W unsigned w32__Thrd_id(void) { return w32_GetCurrentThreadId(); }
W unsigned w32__Thrd_hardware_concurrency(void) { return (unsigned)sysconf(_SC_NPROCESSORS_ONLN); }
