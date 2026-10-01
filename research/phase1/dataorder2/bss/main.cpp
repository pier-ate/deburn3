int p_use(int); int q_use(int); int r_use(int); int s_use(int);
extern "C" __declspec(dllexport) int HarnessEntry(int i) { return p_use(i) + q_use(i) + r_use(i) + s_use(i); }
