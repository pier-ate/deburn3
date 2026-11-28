// Stand-ins for the callees of src/eaonline/eaonline_21c5c0.cpp (non-/GL, opaque calls with distinct bodies).
// The Rtl* imports stay unresolved dllimports (opaque, as in the game).
int g_eaSink21C5C0;

extern "C" {

// the kernel imports: the unresolved __imp_ symbol is the address of a pointer holding the (opaque) body
void __stdcall EaStubEnter(void *p) { g_eaSink21C5C0 += (int)(long)p + 6; }
void __stdcall EaStubLeave(void *p) { g_eaSink21C5C0 += (int)(long)p + 7; }
void __stdcall EaStubInit(void *p) { g_eaSink21C5C0 += (int)(long)p + 8; }
void (__stdcall *g_pEaEnter)(void *) = EaStubEnter;
void (__stdcall *g_pEaLeave)(void *) = EaStubLeave;
void (__stdcall *g_pEaInit)(void *) = EaStubInit;
#pragma comment(linker, "/alternatename:__imp__RtlEnterCriticalSection@4=_g_pEaEnter")
#pragma comment(linker, "/alternatename:__imp__RtlLeaveCriticalSection@4=_g_pEaLeave")
#pragma comment(linker, "/alternatename:__imp__RtlInitializeCriticalSection@4=_g_pEaInit")

unsigned int CrtGetCurrentThreadId(void) { g_eaSink21C5C0 += 1; return g_eaSink21C5C0; }               // 0x1D191E
void __stdcall CrtSleep(unsigned int uMs) { g_eaSink21C5C0 += (int)uMs + 2; }                          // 0x1D161A
void *__stdcall CrtCreateThread(void *pAttr, unsigned int uStack, void (*pProc)(void), void *pArg,
                                unsigned int uFlags, unsigned int *pId)                                 // 0x1D18B0
{
    g_eaSink21C5C0 += (int)(long)pAttr + (int)uStack + (int)(long)pProc + (int)(long)pArg + (int)uFlags + (int)(long)pId + 3;
    return &g_eaSink21C5C0;
}
int __stdcall CrtSetThreadPriority(void *hThread, int iPriority) { g_eaSink21C5C0 += (int)(long)hThread + iPriority + 4; return g_eaSink21C5C0; }   // 0x1D1660
int __stdcall CrtCloseHandle(void *hHandle) { g_eaSink21C5C0 += (int)(long)hHandle + 5; return g_eaSink21C5C0; }                                      // 0x1D19FD

}
