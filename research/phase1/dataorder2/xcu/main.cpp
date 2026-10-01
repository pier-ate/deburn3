// xcu/main: defines Obj's members and the entry point; also includes common.h.
#include "common.h"
int ext_value(int i) { return i * 7; }
Obj::Obj() { v = ext_value(3); }
Obj::~Obj() { v = 0; }
float a_use(int); float b_use(int); float c_use(int);
float m_g = HK_TWICE * 5.0f;
extern "C" __declspec(dllexport) float HarnessEntry(int i) { return a_use(i) + b_use(i) + c_use(i) + m_g; }
