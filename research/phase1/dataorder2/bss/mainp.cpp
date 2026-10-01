int p_use(int);
extern "C" __declspec(dllexport) int HarnessEntry(int i) { return p_use(i); }
