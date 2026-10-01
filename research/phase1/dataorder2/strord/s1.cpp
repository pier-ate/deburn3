// strord/s1: three functions, one literal each, in textual order S1, S2, S3.
__declspec(noinline) int f1(int i) { return "S1_lit"[i]; }
__declspec(noinline) int f2(int i) { return "S2_lit"[i]; }
__declspec(noinline) int f3(int i) { return "S3_lit"[i]; }
