int a_f(int); int b_f(int);
extern "C" __declspec(dllexport) int HarnessEntry(int i) { return a_f(i) + b_f(i); }
