// fchain/a: a_f calls c_f. Float 1.0e1 (41200000) unique, 0.5 shared by all.
float c_f(float);
__declspec(noinline) float a_f(float x) { return c_f(x * 10.0f) - 0.5f; }
__declspec(noinline) float a_leaf(float x) { return x * 13.0f; }     // 41500000, called by main only
