int f1(int); int f2(int); int f3(int);
extern "C" __declspec(dllexport) int HarnessEntry(int i) { return f1(i) + f2(i) + f3(i); }
