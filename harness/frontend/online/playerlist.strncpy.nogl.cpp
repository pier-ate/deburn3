// Non-LTCG stand-in for the CRT strncpy 0x243880: opaque to the caller, pointers escape.
static void (*volatile g_ac0f0Fp)();
static const void *volatile g_ac0f0Esc[4];
static volatile int g_ac0f0R;
extern "C" char *__cdecl strncpy(char *dst, const char *src, unsigned int n)
{
    g_ac0f0Esc[0] = dst;
    g_ac0f0Esc[1] = src;
    g_ac0f0R = (int)n;
    g_ac0f0Fp();
    return dst;
}
