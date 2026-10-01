// strord/s3: s1 plus const arrays between the functions (K1 before f1, K2 between f2 and f3).
const int K1[2] = {0x4B1, 0x4B1};
__declspec(noinline) int f1(int i) { return "S1_lit"[i] + K1[i]; }
__declspec(noinline) int f2(int i) { return "S2_lit"[i]; }
const int K2[2] = {0x4B2, 0x4B2};
__declspec(noinline) int f3(int i) { return "S3_lit"[i] + K2[i]; }
