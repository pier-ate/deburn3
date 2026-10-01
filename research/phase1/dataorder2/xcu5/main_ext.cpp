float a_use(int); float b_use(int); float c_use(int); float d_use(int); float e_use(int);
__declspec(noinline) int ext_value(int i) { return i * 7; }
extern "C" __declspec(dllexport) float HarnessEntry(int i) { return a_use(i) + b_use(i) + c_use(i) + d_use(i) + e_use(i) + ext_value(i); }
