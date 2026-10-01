// xcu5/b: identical modules except names.
#include "common.h"
float b_g1 = HK_MPH * 3.0f;
float b_g2 = HK_TWICE + 1.0f;
__declspec(noinline) float b_use(int i) { return b_g1 + b_g2 * i; }
