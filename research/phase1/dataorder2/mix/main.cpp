float a_f(int); float b_f(int); float c_f(int);
extern "C" __declspec(dllexport) float HarnessEntry(int i) { return a_f(i) + b_f(i) + c_f(i) + "M_str"[i] * 4.25f; }
