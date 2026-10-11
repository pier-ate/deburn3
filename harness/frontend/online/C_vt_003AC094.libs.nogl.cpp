// Non-LTCG library stand-ins for COnlineScreen3AC094::Slot0 (0xAE320): atol (0x243A41, cdecl) and
// LobbyTrackerGetString (0x21BE40, cdecl, five stack arguments). Pointers escape, out-buffers are
// written, EAX/ECX/EDX/XMM are clobbered.
static void (*volatile g_lbFp)();
static const void *volatile g_lbPtr[2];
static volatile int g_lbR;
extern "C" long __cdecl atol(const char *s)
{
    g_lbPtr[0] = s;
    g_lbFp();
    return g_lbR;
}
extern "C" int LobbyTrackerGetString(void *tracker, int a, int index, char *buf, int size)
{
    g_lbPtr[1] = tracker;
    buf[0] = 0;
    g_lbR = a + index + size + (int)buf;
    g_lbFp();
    return g_lbR;
}
