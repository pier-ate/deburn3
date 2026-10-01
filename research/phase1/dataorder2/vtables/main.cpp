int a_use(int); int b_use(int);
extern "C" __declspec(dllexport) int HarnessEntry(int i) { return a_use(i) + b_use(i); }
