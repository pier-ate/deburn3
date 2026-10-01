// strord/s6: s1 with a double literal pool (floats) in each function to see float order next to strings.
__declspec(noinline) float f1(int i) { return "S1_lit"[i] * 1.25f; }
__declspec(noinline) float f2(int i) { return "S2_lit"[i] * 3.5f; }
__declspec(noinline) float f3(int i) { return "S3_lit"[i] * 0.125f; }
