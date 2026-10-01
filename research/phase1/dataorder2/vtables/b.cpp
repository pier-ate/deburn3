// vtables/b: defines KeyCls (key function here), also uses HdrCls.
#include "shapes.h"
const int b_k[2] = {0xB1, 0xB1};
KeyCls::KeyCls() : v(0xB2) {}
int KeyCls::f(int i) { return v + i + "B_in_f"[i]; }
int KeyCls::g(int i) { return v * i; }
__declspec(noinline) int call_key(KeyCls *p, int i) { return p->f(i) + p->g(i); }
__declspec(noinline) int b_use(int i) { HdrCls h; KeyCls k; return call_hdr(&h, i) + call_key(&k, i) + b_k[i] + "B_lit"[i]; }
