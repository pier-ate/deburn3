float a_f(int); float x_f(int);
extern "C" __declspec(dllexport) float HarnessEntry(int i) { return a_f(i) + x_f(i); }
