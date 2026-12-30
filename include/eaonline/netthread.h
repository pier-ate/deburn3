// EA online SDK: the network lock and idle-callback thread at 0x21C5C0-0x21C930.
#ifndef EAONLINE_NETTHREAD_H
#define EAONLINE_NETTHREAD_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct EaCritSecT { unsigned char aBytes[0x1C]; } EaCritSecT;   // an Xbox RTL_CRITICAL_SECTION

// a recursive lock: a busy flag in front of the kernel critical section. When the flag is set, EaLock waits in the critical
// section and then tries again, and EaNetPoll gives up
typedef struct EaLockT
{
    unsigned int uOwner;    // +0x00 owning thread id
    unsigned int uCount;    // +0x04 recursion depth
    long iBusy;             // +0x08 1 = taken (InterlockedExchange)
    EaCritSecT cs;          // +0x0C
} EaLockT;

void EaLock(EaLockT *pLock);                                         // 0x21C5C0 (0 = the default lock)
void EaUnlock(EaLockT *pLock);                                       // 0x21C650
void EaCallbackAdd(void (*pFn)(void *pArg), void *pArg);             // 0x21C680
void EaCallbackRemove(void (*pFn)(void *pArg), void *pArg);          // 0x21C6B0
void EaNetSync(void);                                                // 0x21C710 (waits out a running poll)
void EaNetPoll(void);                                                // 0x21C750 (runs every callback under the poll lock)
void EaNetThread(void);                                              // 0x21C830 (thread: poll every 50 ms)
void EaNetStart(int iPriority);                                      // 0x21C870
void EaNetStop(void);                                                // 0x21C900

#ifdef __cplusplus
}
#endif

#endif
