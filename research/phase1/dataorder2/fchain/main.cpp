// fchain/main: main -> a_f -> c_f -> b_f, plus a_leaf. 40.0 (42200000), 0.5 shared.
float a_f(float); float a_leaf(float);
extern "C" __declspec(dllexport) float HarnessEntry(float x) { return a_f(x) * 40.0f + a_leaf(x) - 0.5f; }
