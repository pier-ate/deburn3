// c5: like c3 (K1 between f2 and f3, used by f3) but extern const.
__declspec(noinline) int f1(int i) { return "S1_lit"[i]; }
__declspec(noinline) int f2(int i) { return "S2_lit"[i]; }
extern const int K1[2] = {0x4B1, 0x4B1};
__declspec(noinline) int f3(int i) { return "S3_lit"[i] + K1[i]; }
