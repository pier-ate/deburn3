float f1(int); float f2(int); float f3(int);
extern "C" __declspec(dllexport) float HarnessEntry(int i) { return f1(i) + f2(i) + f3(i); }
