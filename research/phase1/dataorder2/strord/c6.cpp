// c6: three internal consts spread out: K1 top (used by f3), K2 between f1/f2 (used by f1), K3 bottom (unused-by-code but address-exported).
const int K1[2] = {0x4B1, 0x4B1};
__declspec(noinline) int f1(int i);
const int K2[2] = {0x4B2, 0x4B2};
__declspec(noinline) int f1(int i) { return "S1_lit"[i] + K2[i]; }
__declspec(noinline) int f2(int i) { return "S2_lit"[i]; }
__declspec(noinline) int f3(int i) { return "S3_lit"[i] + K1[i]; }
const int K3[2] = {0x4B3, 0x4B3};
__declspec(dllexport) const int *probe_K3() { return K3; }
