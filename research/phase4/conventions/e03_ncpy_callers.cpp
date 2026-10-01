// E03: WStrNCpy with various caller populations (select with /DV=n).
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
struct CWideSlot { UTF16 s[0x20]; };
CWideSlot g_w[32];
const UTF16 *g_text[8];
int g_sink;
#define NCPY(n) WStrNCpy(g_w[n].s, g_text[n & 7], 9)
#define X8(M, b) M(b); M(b + 1); M(b + 2); M(b + 3); M(b + 4); M(b + 5); M(b + 6); M(b + 7)
#if V == 1   // 24 constant callers in one function
extern "C" __declspec(dllexport) void HarnessEntry() { X8(NCPY, 0); X8(NCPY, 8); X8(NCPY, 16); }
#elif V == 2 // 16 caller functions, one call each
#define FN(n) extern "C" __declspec(dllexport) void H##n() { NCPY(n); }
FN(0) FN(1) FN(2) FN(3) FN(4) FN(5) FN(6) FN(7) FN(8) FN(9) FN(10) FN(11) FN(12) FN(13) FN(14) FN(15)
#elif V == 3 // non-exported callers, called from the entry
#define FN(n) __declspec(noinline) void H##n() { NCPY(n); g_sink++; }
FN(0) FN(1) FN(2) FN(3) FN(4) FN(5) FN(6) FN(7)
extern "C" __declspec(dllexport) void HarnessEntry() { H0(); H1(); H2(); H3(); H4(); H5(); H6(); H7(); }
#elif V == 4 // caller passes its own stack arg
extern "C" __declspec(dllexport) void HarnessEntry(int n) { WStrNCpy(g_w[0].s, g_text[0], n); }
#elif V == 5 // a caller needs EDX live? (caller value used after, via 64-bit mul)
extern "C" __declspec(dllexport) __int64 HarnessEntry(__int64 a, int b) { WStrNCpy(g_w[0].s, g_text[0], b); return a * b; }
#endif
