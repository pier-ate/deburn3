// E02: WStrNCpy (0x1B2E20) copied: game = dst EAX, src ECX, size on stack (caller-pop).
typedef unsigned short UTF16;
UTF16 *WStrNCpy(UTF16 *dst, const UTF16 *src, int size)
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
UTF16 g_buf[4][0x80];
const UTF16 *g_text[8];
int g_sink;
extern "C" __declspec(dllexport) void HarnessEntry()
{
    WStrNCpy(g_buf[2], g_text[1], 0x20);
}
