// xcu5/d: identical modules except names.
#include "common.h"
float d_g1 = HK_MPH * 3.0f;
float d_g2 = HK_TWICE + 1.0f;
__declspec(noinline) float d_use(int i) { return d_g1 + d_g2 * i; }
