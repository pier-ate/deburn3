// xcu5/e: identical modules except names.
#include "common.h"
float e_g1 = HK_MPH * 3.0f;
float e_g2 = HK_TWICE + 1.0f;
__declspec(noinline) float e_use(int i) { return e_g1 + e_g2 * i; }
