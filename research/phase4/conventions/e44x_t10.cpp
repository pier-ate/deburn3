volatile int g0, g1, g2;
void *volatile g_u;
void (*volatile g_fp)();
struct V2 { union { struct { float x, y; }; double d; }; V2() {} V2(float a, float b) { x = a; y = b; } };
struct __declspec(align(8)) F2 { float x, y; };
__declspec(noinline) void Setup(int *self, const V2 *a, const V2 *p, const V2 *s, int c) { self[0] = (int)(a->x - p->x * s->x); self[1] = c; self[2] = (int)s->y; }
__declspec(noinline) void Caller(int *self, int c) { V2 size(38.0f, 38.0f), pivot(0.0f, 0.0f), anchor((float)c, 0.0f); g_fp(); Setup(self, &anchor, &pivot, &size, c); }
#define W(n) __declspec(noinline) void W##n() { F2 k; k.x = (float)g0; g_u = &k; }
W(1) W(2) W(3)
int g_obj[4];
extern "C" __declspec(dllexport) void HarnessEntry() {
#ifdef PROV
  W1(); W2(); W3();
#endif
  Caller(g_obj, g1); }
