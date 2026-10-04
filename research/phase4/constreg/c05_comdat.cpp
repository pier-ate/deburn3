// C05: is a value kept in EDX across a call to an out-of-line *inline* function (inline_depth(0) COMDAT)
// vs a plain function? (0x136C50: the game keeps the voice in EDX across the CSoundParams ctor call.)
struct P { int a, b; float c; P() { a = 0; b = 0; c = 1.0f; } P(int) ; };
P::P(int) { a = 0; b = 0; c = 2.0f; }
void (*volatile g_fp)();
struct V { int id; __declspec(noinline) void Set(P *p) { g_fp(); id += p->a; } };
int g_r;
struct O { V *voice; int id; int k;
  void F0(); void F1(); };
#pragma inline_depth(0)
void O::F0() { if (voice) { g_fp(); V *v = voice; if (v->id != id) return; P p; v->Set(&p); return; } voice = 0; id = 0; }
#pragma inline_depth()
void O::F1() { if (voice) { g_fp(); V *v = voice; if (v->id != id) return; P p(1); v->Set(&p); return; } voice = 0; id = 0; }
O g_o[2];
extern "C" __declspec(dllexport) void HarnessEntry() { g_o[0].F0(); g_o[1].F1(); }
