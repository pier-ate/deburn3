int big_use(int); int let_use(int);
extern "C" __declspec(dllexport) int HarnessEntry(int i) { return big_use(i) + let_use(i); }
