// xcu/b: header consts (via common.h), a file-level runtime float, an object with ctor/dtor.
#include "common.h"
float b_g1 = HK_MPH * 3.0f;              // file-level dynamic init
Obj b_obj;                               // ctor + atexit(dtor)
float b_g2 = HK_TWICE + 1.0f;            // after the object
int b_static_ok = 0xB1;               // constant init (.data), control
__declspec(noinline) float b_use(int i) { return b_g1 + b_g2 + b_obj.v + HK_PLAIN + HK_MPH * i + b_static_ok; }
