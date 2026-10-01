// E28: minimal forms that keep a parameter on the stack.
typedef unsigned short UTF16;
volatile int g_dbg;
UTF16 *WStrNCpy(UTF16 *dst, const UTF16 *src, int size)
{
#if V == 1
    if (0) { int *p = &size; }
#elif V == 2
    int *p = &size;
#elif V == 3
    (void)(int *)&size;
#elif V == 4
    if (0) { int *p = &size; (void)p; }
#elif V == 5
    if (g_dbg) { int *p = &size; *p = 0; }   // live but cold debug path: body changes
#elif V == 6
    { int *p = &size; (void)p; }
#elif V == 7
    if (0) { __asm mov eax, size }
#elif V == 8
    if (0) __asm nop
    UTF16 *z = 0; if (0) z = (UTF16 *)&size;
#endif
    UTF16 *last = dst + size - 1;
    *dst = *src;
    while (dst < last) {
        if (*src == 0)
            return dst;
        *++dst = *++src;
    }
    *last = 0;
    return last;
}
struct W { UTF16 s[0x20]; }; W g_w[64]; const UTF16 *g_text[8];
extern "C" __declspec(dllexport) void HarnessEntry(int k) { WStrNCpy(g_w[1].s, g_text[k & 7], 9); WStrNCpy(g_w[2].s, g_text[3], k); }
