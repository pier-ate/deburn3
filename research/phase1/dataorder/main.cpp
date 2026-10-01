// Phase 1.5b data-placement test, entry unit
int a_use(int); int b_use(int); int c_use(int); float a_flt(float); float b_flt(float); float c_flt(float);
extern "C" __declspec(dllexport) int HarnessEntry(int i) { return a_use(i) + b_use(i) + c_use(i) + (int)(a_flt(1) + b_flt(2) + c_flt(3)); }
