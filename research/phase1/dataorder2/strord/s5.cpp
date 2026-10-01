// strord/s5: literals inside one function in order X1, X2, X3, then one function reusing X1 last.
__declspec(noinline) int f1(int i) { return "X1_lit"[i] + "X2_lit"[i] * 3 + "X3_lit"[i] * 5; }
__declspec(noinline) int f2(int i) { return "S2_lit"[i]; }
__declspec(noinline) int f3(int i) { return "S3_lit"[i] + "X1_lit"[i + 1]; }
