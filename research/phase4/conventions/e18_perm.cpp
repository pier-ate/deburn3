// E18: WStrNCpy with permuted parameter order (PARAMS / ARGS macros). Game: dst=EAX src=ECX size=stack.
typedef unsigned short UTF16;
UTF16 *WStrNCpy(PARAMS)
{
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
extern "C" __declspec(dllexport) void HarnessEntry(int k)
{
#define dst g_w[1].s
#define src g_text[k & 7]
#define size 9
    WStrNCpy(ARGS);
}
