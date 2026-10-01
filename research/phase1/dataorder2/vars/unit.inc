// vars: one translation unit's worth of variables. Included by a/b/c.cpp with
// P (name prefix) and M (marker high byte, e.g. 0xA0) defined.
// Initialised variables carry marker values M+k; zero-initialised ones have a
// distinct size (k ints) so they can be recognised when the map omits them
// (LTCG maps list no static symbols).
// Definition order is interleaved; the function references them in REVERSE
// order, so definition order and first-use order disagree.
#define CAT2(x, y) x##y
#define CAT(x, y) CAT2(x, y)
#define V(n) CAT(P, n)

int V(_i1) = M + 1;              // initialised global
int V(_z1)[1];                   // zero global, 1 int
static int V(_si) = M + 2;       // file-static initialised
static int V(_sz)[3];            // file-static zero, 3 ints
int V(_i2) = M + 3;
int V(_z2)[2];                   // 2 ints
int V(_zinit)[7] = {0};          // explicitly zero-initialised, 7 ints
int V(_unused_i) = M + 0xF;      // never referenced
int V(_unused_z)[6];             // never referenced, 6 ints
static int V(_unused_si) = M + 0xE;  // never referenced, static
int V(_z3)[4];                   // 4 ints

__declspec(noinline) int V(_use)(int i)
{
    static int ls = M + 5;       // function-local static, initialised
    static int lsz[5];           // function-local static, zero, 5 ints
    lsz[i & 3] += i;
    ls ^= i;
    V(_z3)[i & 3] = i;
    V(_zinit)[i & 3] += i;
    V(_z2)[i & 1] = i;
    V(_i2) += V(_sz)[i & 1];
    V(_sz)[i & 1] = i;
    V(_si) += i;
    V(_z1)[0] = V(_si);
    return V(_i1) + ls + lsz[1] + V(_z2)[1];
}

// Probes: exported `return &var;` functions so the runner can label statics
// (`mov eax, imm32; ret`). They come after every other definition and only add
// references, never definitions.
#define PROBE(n) __declspec(dllexport) __declspec(noinline) void* CAT(probe_, V(n))() { return &V(n); }
PROBE(_si) PROBE(_sz) PROBE(_unused_si)
