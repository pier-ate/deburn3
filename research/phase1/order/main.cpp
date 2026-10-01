// Phase 1.5 ordering test: entry unit
int c_f2(int); int a_f0(int); int b_f3(int);
extern "C" __declspec(dllexport) int HarnessEntry(int x) { return c_f2(x) + a_f0(x * 2) + b_f3(x + 1); }
