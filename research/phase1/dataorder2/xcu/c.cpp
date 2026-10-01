// xcu/c: header consts (via common.h), a file-level runtime float, an object with ctor/dtor.
#include "common.h"
float c_g1 = HK_MPH * 3.0f;              // file-level dynamic init
Obj c_obj;                               // ctor + atexit(dtor)
float c_g2 = HK_TWICE + 1.0f;            // after the object
int c_static_ok = 0xC1;               // constant init (.data), control
__declspec(noinline) float c_use(int i) { return c_g1 + c_g2 + c_obj.v + HK_PLAIN + HK_MPH * i + c_static_ok; }
