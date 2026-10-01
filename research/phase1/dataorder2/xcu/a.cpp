// xcu/a: header consts (via common.h), a file-level runtime float, an object with ctor/dtor.
#include "common.h"
float a_g1 = HK_MPH * 3.0f;              // file-level dynamic init
Obj a_obj;                               // ctor + atexit(dtor)
float a_g2 = HK_TWICE + 1.0f;            // after the object
int a_static_ok = 0xA1;               // constant init (.data), control
__declspec(noinline) float a_use(int i) { return a_g1 + a_g2 + a_obj.v + HK_PLAIN + HK_MPH * i + a_static_ok; }
