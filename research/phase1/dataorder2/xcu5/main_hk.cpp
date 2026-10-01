// main that also includes the header (so it owns a copy) and is placed first.
#include "common.h"
float m_g = HK_TWICE * 5.0f;
float a_use(int); float b_use(int); float c_use(int); float d_use(int); float e_use(int);
extern "C" __declspec(dllexport) float HarnessEntry(int i) { return a_use(i) + b_use(i) + c_use(i) + d_use(i) + e_use(i) + m_g; }
