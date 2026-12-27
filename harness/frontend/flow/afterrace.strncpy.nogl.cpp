// Non-LTCG stand-in for the CRT strncpy 0x243880 (called by AddMissingPlayers): opaque to the caller, pointers escape.
static void (*volatile g_ac150Fp)();
static const void *volatile g_ac150Esc[4];
static volatile int g_ac150R;
extern "C" char *__cdecl strncpy(char *dst, const char *src, unsigned int n)
{
    g_ac150Esc[0] = dst;
    g_ac150Esc[1] = src;
    g_ac150R = (int)n;
    g_ac150Fp();
    return dst;
}
