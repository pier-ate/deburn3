// p245: non-LTCG XAPI stand-ins for CRaceObj::Init (0x15A60): GetCurrentThreadId 0x1D191E, DuplicateHandle 0x1D1A1B.
static void (*volatile g_fp)();
static const void *volatile g_esc[8];
extern "C" unsigned long __stdcall GetCurrentThreadId(void) { g_fp(); return 1; }
extern "C" int __stdcall DuplicateHandle(void *a, void *b, void *c, void **d, unsigned e, int f, unsigned g)
{
    g_esc[0] = a; g_esc[1] = b; g_esc[2] = c; g_esc[3] = d; g_esc[4] = (void *)e; g_esc[5] = (void *)f; g_esc[6] = (void *)g;
    *d = (void *)1;
    g_fp();
    return 1;
}
