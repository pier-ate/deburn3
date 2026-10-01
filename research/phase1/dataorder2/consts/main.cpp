int a_use(int); int b_use(int);
const int m_k[4] = {0xD1, 0xD1, 0xD1, 0xD1};
extern "C" __declspec(dllexport) int HarnessEntry(int i) { return b_use(i) + a_use(i) + m_k[i]; }
