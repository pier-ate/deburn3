// xcu5/c: identical modules except names.
#include "common.h"
float c_g1 = HK_MPH * 3.0f;
float c_g2 = HK_TWICE + 1.0f;
__declspec(noinline) float c_use(int i) { return c_g1 + c_g2 * i; }
