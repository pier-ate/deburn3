// fchain/c: c_f calls b_f. 30.0 (41f00000), 0.5 shared.
float b_f(float);
__declspec(noinline) float c_f(float x) { return b_f(x * 30.0f) - 0.5f; }
