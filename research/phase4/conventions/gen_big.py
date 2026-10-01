"""E16: a large program (M modules x F functions, random call graph) to see whether program size changes
LTCG conventions. Probe functions: WStrNCpy (module 0 or last), Setup3 (3 int params, simple body)."""
import os, random, sys
M, F = int(sys.argv[1]), int(sys.argv[2])
where = sys.argv[3] if len(sys.argv) > 3 else "first"
random.seed(1)
d = os.path.join(os.path.dirname(os.path.abspath(__file__)), "e16_big")
for fn in os.listdir(d):
    os.remove(os.path.join(d, fn))
hdr = ["typedef unsigned short UTF16;", "UTF16 *WStrNCpy(UTF16 *dst, const UTF16 *src, int size);",
       "void Setup3(int a, int b, int c);", "extern volatile int g_v[256];", "extern UTF16 g_ws[64][32];",
       "extern const UTF16 *g_text[8];"]
for m in range(M):
    for f in range(F):
        hdr.append(f"int f{m}_{f}(int a, int b);")
open(os.path.join(d, "big.h"), "w").write("\n".join(hdr) + "\n")
probe = r'''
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
void Setup3(int a, int b, int c) { g_v[1] = a; g_v[2] = b; g_v[3] = c; }
volatile int g_v[256]; UTF16 g_ws[64][32]; const UTF16 *g_text[8];
'''
pm = 0 if where == "first" else M - 1
for m in range(M):
    L = ['#include "big.h"']
    if m == pm:
        L.append(probe)
    for f in range(F):
        body = [f"int r = a * {f + 3} + b;"]
        if f + 1 < F:
            body.append(f"if (g_v[{random.randrange(256)}] & 1) r += f{m}_{f + 1}(b, r);")
        for _ in range(random.randint(0, 3)):
            tm, tf = random.randrange(M), random.randrange(F)
            if (tm, tf) > (m, f):  # acyclic: only call "later" functions
                body.append(f"if (g_v[{random.randrange(256)}]) r += f{tm}_{tf}(r, a);")
        if random.random() < 0.05:
            body.append(f"WStrNCpy(g_ws[{f % 64}], g_text[a & 7], {random.choice([9, 0x20, 0x40])});")
        if random.random() < 0.05:
            body.append("Setup3(r, b, a ^ b);")
        body.append(f"g_v[{random.randrange(256)}] = r; return r ^ b;")
        L.append(f"int f{m}_{f}(int a, int b) {{ " + " ".join(body) + " }")
    if m == 0:
        L.append('extern "C" __declspec(dllexport) int HarnessEntry(int k) { int s = 0; ' +
                 " ".join(f"s += f{mm}_{0}(k, s);" for mm in range(M)) + " return s; }")
    open(os.path.join(d, f"m{m:03d}.cpp"), "w").write("\n".join(L) + "\n")
print(" ".join(os.path.join(d, f"m{m:03d}.cpp") for m in range(M)))
