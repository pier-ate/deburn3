// xcu5/e_dyn: like e, but with a non-constant initialiser between g1 and g2.
#include "common.h"
int ext_value(int);
float e_g1 = HK_MPH * 3.0f;
int e_dyn = ext_value(2);
float e_g2 = HK_TWICE + 1.0f;
__declspec(noinline) float e_use(int i) { return e_g1 + e_g2 * i + e_dyn; }
