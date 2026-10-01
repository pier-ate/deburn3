// vtables/a: uses HdrCls (header vtable) and defines ACls (vtable local to a). String before/after.
#include "shapes.h"
const int a_k[2] = {0xA1, 0xA1};
struct ACls { int v; ACls() : v(0xA2) {} virtual int f(int i); virtual int g(int i); };
int ACls::f(int i) { return v + i + "A_in_f"[i]; }
int ACls::g(int i) { return v - i; }
__declspec(noinline) int call_hdr(HdrCls *p, int i) { return p->f(i) + p->g(i); }
__declspec(noinline) int a_use(int i) { HdrCls h; ACls x; ACls *px = &x; return call_hdr(&h, i) + px->f(i) + px->g(i) + a_k[i] + "A_lit"[i]; }
