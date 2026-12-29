// EA online SDK: the network lock and the idle-callback thread. A recursive lock (owner thread id, count, busy flag, kernel
// critical section; .bss 0x41CE70 is the default one), and a table of (callback, argument) pairs run by a polling thread
// under a second lock (.bss 0x41CF98).
// C code, compiled without /GL (see tagfield.cpp).
#include "eaonline/netthread.h"

extern "C" {

// Xbox kernel imports (xboxkrnl ordinals 277 / 291 / 294) and the CRT thread wrappers
__declspec(dllimport) void __stdcall RtlEnterCriticalSection(EaCritSecT *pCs);        // 0x36B880
__declspec(dllimport) void __stdcall RtlLeaveCriticalSection(EaCritSecT *pCs);        // 0x36B87C
__declspec(dllimport) void __stdcall RtlInitializeCriticalSection(EaCritSecT *pCs);   // 0x36B910
unsigned int CrtGetCurrentThreadId(void);                                              // 0x1D191E
void __stdcall CrtSleep(unsigned int uMs);                                             // 0x1D161A
void *__stdcall CrtCreateThread(void *pAttr, unsigned int uStack, void (*pProc)(void), void *pArg,
                                unsigned int uFlags, unsigned int *pId);               // 0x1D18B0
int __stdcall CrtSetThreadPriority(void *hThread, int iPriority);                      // 0x1D1660
int __stdcall CrtCloseHandle(void *hHandle);                                           // 0x1D19FD
long __cdecl _InterlockedExchange(long volatile *pTarget, long lValue);   // winbase.h's InterlockedExchange

#define EA_CB_MAX 32

// the initialisers must stay: with them the zero data stand in this order in memory
static EaLockT g_EaLock = { 0 };            // 0x41CE70 the default lock
static struct EaCallbackT
{
    void (*pFn)(void *pArg);
    void *pArg;
} g_aEaCallback[EA_CB_MAX] = { { 0, 0 } };  // 0x41CE98
static EaLockT g_EaPollLock = { 0 };        // 0x41CF98 held while the callbacks run
static int g_iEaCallbacks = 0;              // 0x41CFC0
static void *g_hEaThread = 0;               // 0x41CFC4
extern int g_iEaThreadRun;                  // 0x3C5E24: -1 the thread hasn't run yet, 1 it runs, 0 it has ended
int g_iEaThreadRun = -1;

#define EA_LOCK(p) ((p) ? (p) : &g_EaLock)

// release a lock: the body of EaUnlock, expanded by the compiler where the lock is a known object
#define EA_RELEASE(l)                      \
    if ((l)->uCount > 1)                   \
    {                                      \
        (l)->uCount--;                     \
        return;                            \
    }                                      \
    (l)->uOwner = 0;                       \
    (l)->uCount = 0;                       \
    (l)->iBusy = 0;                        \
    RtlLeaveCriticalSection(&(l)->cs)

// takes the lock (0 = the default one) and waits for it when another thread has it; the same thread may take it again
// FUNCTION: 0x0021C5C0 _EaLock
void EaLock(EaLockT *pLock)
{
    EaLockT *pUse = EA_LOCK(pLock);

    for (;;)
    {
        EaLockT *p = EA_LOCK(pLock);

        if (p->uOwner != CrtGetCurrentThreadId())
        {
            if (_InterlockedExchange(&p->iBusy, 1) == 0)
            {
                RtlEnterCriticalSection(&p->cs);
                p->uOwner = CrtGetCurrentThreadId();
            }
            else
            {
                RtlEnterCriticalSection(&pUse->cs);
                if (_InterlockedExchange(&pUse->iBusy, 1) != 0)
                {
                    RtlLeaveCriticalSection(&pUse->cs);
                    continue;
                }
                pUse->uOwner = CrtGetCurrentThreadId();
                pUse->uCount++;
                return;
            }
        }
        p->uCount++;
        return;
    }
}

// FUNCTION: 0x0021C650 _EaUnlock
void EaUnlock(EaLockT *pLock)
{
    if (pLock == 0)
        pLock = &g_EaLock;
    EA_RELEASE(pLock);
}

// from now on the thread calls pFn(pArg) in each poll. Nothing tests that the table has room
// FUNCTION: 0x0021C680 _EaCallbackAdd
void EaCallbackAdd(void (*pFn)(void *pArg), void *pArg)
{
    if (pFn && pArg)
    {
        g_aEaCallback[g_iEaCallbacks].pFn = pFn;
        g_aEaCallback[g_iEaCallbacks].pArg = pArg;
        g_iEaCallbacks++;
    }
}

// empties the pair's slot; the next EaNetPoll closes the gap
// FUNCTION: 0x0021C6B0 _EaCallbackRemove
void EaCallbackRemove(void (*pFn)(void *pArg), void *pArg)
{
    if (pFn && pArg)
    {
        int i;
        for (i = 0; i < g_iEaCallbacks; i++)
        {
            if (g_aEaCallback[i].pFn == pFn && g_aEaCallback[i].pArg == pArg)
            {
                g_aEaCallback[i].pFn = 0;
                g_aEaCallback[i].pArg = 0;
                return;
            }
        }
    }
}

// returns when no other thread is inside EaNetPoll
// FUNCTION: 0x0021C710 _EaNetSync
void EaNetSync(void)
{
    EaLock(&g_EaPollLock);
    EA_RELEASE(&g_EaPollLock);
}

// calls every callback; does nothing while another thread does so
// FUNCTION: 0x0021C750 _EaNetPoll
void EaNetPoll(void)
{
    int i;
    int n;

    if (g_EaPollLock.uOwner != CrtGetCurrentThreadId())
    {
        if (_InterlockedExchange(&g_EaPollLock.iBusy, 1) != 0)
            return;
        RtlEnterCriticalSection(&g_EaPollLock.cs);
        g_EaPollLock.uOwner = CrtGetCurrentThreadId();
        g_EaPollLock.uCount++;      // ONLY-MATCHING: must be counted in each arm
    }
    else
    {
        g_EaPollLock.uCount++;
    }
    for (i = 0; i < g_iEaCallbacks; i++)
    {
        void (*pFn)(void *pArg) = g_aEaCallback[i].pFn;
        void *pArg = g_aEaCallback[i].pArg;

        if (pFn != 0 && pArg != 0)
        {
            pFn(pArg);
        }
        else
        {
            // drop the empty slot: move the last entry into it
            n = g_iEaCallbacks - 1;
            g_aEaCallback[i].pFn = g_aEaCallback[n].pFn;
            g_aEaCallback[i].pArg = g_aEaCallback[n].pArg;
            g_aEaCallback[n].pFn = 0;
            g_aEaCallback[n].pArg = 0;
            g_iEaCallbacks = n;
            i--;
        }
    }
    EA_RELEASE(&g_EaPollLock);
}

// FUNCTION: 0x0021C830 _EaNetThread
void EaNetThread(void)
{
    g_iEaThreadRun = 1;
    while (g_hEaThread != 0)
    {
        EaNetPoll();
        CrtSleep(50);
    }
    g_iEaThreadRun = 0;
}

// empties the table and starts the thread. The thread runs as long as g_hEaThread isn't 0, so that is set to 1 before there is a
// handle; the handle itself is closed at once and only serves as this flag
// FUNCTION: 0x0021C870 _EaNetStart
void EaNetStart(int iPriority)
{
    unsigned int uThreadId;

    g_iEaCallbacks = 0;
    g_iEaThreadRun = -1;
    g_EaLock.uOwner = 0;
    g_EaLock.uCount = 0;
    g_EaLock.iBusy = 0;
    RtlInitializeCriticalSection(&g_EaLock.cs);
    g_EaPollLock.uOwner = 0;
    g_EaPollLock.uCount = 0;
    g_EaPollLock.iBusy = 0;
    RtlInitializeCriticalSection(&g_EaPollLock.cs);
    g_hEaThread = (void *)1;
    g_hEaThread = CrtCreateThread(0, 0, EaNetThread, 0, 0, &uThreadId);
    if (g_hEaThread != 0)
    {
        CrtSetThreadPriority(g_hEaThread, iPriority);
        CrtCloseHandle(g_hEaThread);
    }
}

// tells the thread to end and waits until it has
// FUNCTION: 0x0021C900 _EaNetStop
void EaNetStop(void)
{
    g_hEaThread = 0;
    while (g_iEaThreadRun > 0)
        CrtSleep(1);
    g_EaLock.iBusy = 0;
    g_EaPollLock.iBusy = 0;
}

}
