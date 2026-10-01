// c3: internal const K1 between f2 and f3, used by f1 (via a pointer-returning helper is impossible
// for internal linkage before definition, so f1 uses it through f3's callee chain: K1 used by f3 only).
__declspec(noinline) int f1(int i) { return "S1_lit"[i]; }
__declspec(noinline) int f2(int i) { return "S2_lit"[i]; }
const int K1[2] = {0x4B1, 0x4B1};
__declspec(noinline) int f3(int i) { return "S3_lit"[i] + K1[i]; }
