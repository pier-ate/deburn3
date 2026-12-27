/*
 * RenderWare Audio, Xbox: semaphores and threads.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 */
#include "renderware/audio/rwathread.h"

// FUNCTION: 0x00204630
HANDLE *_rwaSemaphoreCreate(HANDLE *semaphore, LONG count, LONG maximum)
{
    *semaphore = CreateSemaphore(NULL, count, maximum, NULL);
    return *semaphore ? semaphore : NULL;
}

// FUNCTION: 0x00204650
RwBool _rwaSemaphoreTryWait(HANDLE *semaphore)
{
    RwBool taken = FALSE;

    if (WaitForSingleObject(*semaphore, 0) != WAIT_TIMEOUT) {
        taken = TRUE;
    }
    return taken;
}

// FUNCTION: 0x00204670
RwaThread *_rwaThreadInitialize(RwaThread *thread, RwaThreadFn function, RwInt32 priority, RwUInt32 stackSize)
{
    thread->handle = NULL;
    thread->function = function;
    thread->data = NULL;
    thread->priority = priority;
    thread->stackSize = stackSize;
    return thread;
}

/* Returns, and so ends the thread, only if the function gave NULL. It has neither the calling convention nor the result that CreateThread
   asks for; the thread's first function does not mind. */
// FUNCTION: 0x002046A0
static void ThreadEntry(RwaThread *thread)
{
    HANDLE *finished = thread->function(thread->data);

    if (finished) {
        ReleaseSemaphore(*finished, 1, NULL);
        Sleep(INFINITE);
    }
}

// FUNCTION: 0x002046D0
RwaThread *_rwaThreadStart(RwaThread *thread, void *data)
{
    DWORD  threadID;
    HANDLE handle;

    thread->data = data;
    handle = CreateThread(NULL, thread->stackSize, (LPTHREAD_START_ROUTINE)ThreadEntry, thread, 0, &threadID);
    if (!handle) {
        return NULL;
    }
    thread->handle = handle;
    SetThreadPriority(handle, thread->priority);
    return thread;
}
