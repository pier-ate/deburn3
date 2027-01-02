/* The Linux build: what a HANDLE of the game points to (files.c, threads.c). In low memory, as the game keeps handles in 4 bytes. */
#ifndef B3_LINUX_HANDLES_H
#define B3_LINUX_HANDLES_H
#include "w32.h"

#include <pthread.h>

enum { HANDLE_MAGIC = 0x33424844 };
enum { H_FILE = 1, H_FIND, H_EVENT, H_SEMAPHORE, H_TIMER, H_THREAD };

typedef struct Handle {
    uint32_t magic;
    int kind, refs;
    int fd;                     /* H_FILE */
    void *rows;                 /* H_FIND: the answer */
    int at, count;              /* H_FIND; H_SEMAPHORE: count */
    /* what one can wait for: a futex word. event: 1 = set; semaphore: its count; thread: 1 = ended */
    int state;
    int manual;                 /* event, timer: stays set after a wait */
    int64_t due, period;        /* H_TIMER: CLOCK_MONOTONIC in ns, 0 = not set */
    /* H_THREAD */
    pthread_t thread;
    void *stack, *proc, *arg;
    uint32_t id, result;
    struct Handle *next;
} Handle;

Handle *b3_handle(int kind);
Handle *b3_get(void *p, int kind);      /* NULL and ERROR_INVALID_HANDLE when it is none (of that kind; 0: any) */
void b3_drop(Handle *h);
W BOOL w32_SetEvent(void *p);
W BOOL w32_CloseHandle(void *p);
#endif
