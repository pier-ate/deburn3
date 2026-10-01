// c7: c1 with K1 writable (.data) and an extra .rdata string referenced only by data.
int K1[2] = {0x4B1, 0x4B1};
const char *const Kp[1] = {"SD_from_rdata_ptr"};
__declspec(noinline) int f1(int i) { return "S1_lit"[i] + K1[i] + Kp[0][i]; }
__declspec(noinline) int f2(int i) { return "S2_lit"[i]; }
__declspec(noinline) int f3(int i) { return "S3_lit"[i]; }
