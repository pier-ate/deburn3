// xcu: header constants that VC7.1 initialises at run time (float arithmetic is not folded
// by the front end), so every including TU gets its own copy plus a .CRT$XCU entry.
const float HK_MPH = 50.0f * 0.44704f;     // float expression
const float HK_TWICE = HK_MPH * 2.0f;      // depends on another runtime const
const float HK_PLAIN = 7.25f;              // plain literal: static init, no XCU entry expected
int ext_value(int);
struct Obj { int v; Obj(); ~Obj(); };
