/*
 * RenderWare Audio, Xbox: semaphores and threads.
 *
 * Written from the game's code; no source of this file is known. Every name in it is a guess after what the code does.
 */
#ifndef RENDERWARE_AUDIO_RWATHREAD_H
#define RENDERWARE_AUDIO_RWATHREAD_H

#include <xtl.h>

#include "renderware/audio/rwabase.h"

/* what a thread runs. The result: NULL, or a semaphore that the thread sets free before it sleeps for ever. */
typedef HANDLE *(*RwaThreadFn)(void *data);

typedef struct RwaThread {
    HANDLE      handle;                 /* +0x00, NULL = not started */
    RwaThreadFn function;               /* +0x04 */
    void       *data;                   /* +0x08 */
    RwInt32     priority;               /* +0x0C */
    RwUInt32    stackSize;              /* +0x10 */
} RwaThread;                            /* 0x14 */

/* semaphore, or NULL if there is none left */
// EXTERN: 0x00204630
HANDLE    *_rwaSemaphoreCreate(HANDLE *semaphore, LONG count, LONG maximum);
/* TRUE = taken */
// EXTERN: 0x00204650
RwBool     _rwaSemaphoreTryWait(HANDLE *semaphore);
/* nobody calls it: the one thread there is has its values in a table (0x41CC4C) */
// EXTERN: 0x00204670
void       _rwaThreadInitialize(RwaThread *thread, RwaThreadFn function, RwInt32 priority, RwUInt32 stackSize);
/* NULL = failed */
// EXTERN: 0x002046D0
RwaThread *_rwaThreadStart(RwaThread *thread, void *data);

#endif /* RENDERWARE_AUDIO_RWATHREAD_H */
