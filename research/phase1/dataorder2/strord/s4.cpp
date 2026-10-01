// strord/s4: like s1, plus K1 referenced by f1 but defined at the end (declared extern first),
// and a literal used only from data (const char *data pointer) between f2 and f3.
extern const int K1[2];
__declspec(noinline) int f1(int i) { return "S1_lit"[i] + K1[i]; }
__declspec(noinline) int f2(int i) { return "S2_lit"[i]; }
const char *pd = "SD_data_lit";
__declspec(noinline) int f3(int i) { return "S3_lit"[i] + pd[i]; }
extern const int K1[2] = {0x4B1, 0x4B1};
