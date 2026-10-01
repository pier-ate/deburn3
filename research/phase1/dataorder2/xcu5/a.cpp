// xcu5/a: identical modules except names.
#include "common.h"
float a_g1 = HK_MPH * 3.0f;
float a_g2 = HK_TWICE + 1.0f;
__declspec(noinline) float a_use(int i) { return a_g1 + a_g2 * i; }
