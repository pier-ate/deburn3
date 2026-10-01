// E31: which callee-saved register each long-lived param gets (FindSound-like loop).
struct Node { Node *next; int ok; };
void (*volatile g_fp)();
volatile int g_r;
int __stdcall SinkAB(int *a, Node *n, int b) { g_fp(); return g_r + *a + b + n->ok; }
int __stdcall SinkBA(int b, Node *n, int *a) { g_fp(); return g_r + *a + b + n->ok; }
Node *g_head;
__declspec(noinline) int F_ab(int *a, int b) { for (Node *n = g_head; n; n = n->next) if (n->ok) { int r = SinkAB(a, n, b); if (r) return r; } return 0; }
__declspec(noinline) int F_ba(int *a, int b) { for (Node *n = g_head; n; n = n->next) if (n->ok) { int r = SinkBA(b, n, a); if (r) return r; } return 0; }
__declspec(noinline) int G_ab(int b, int *a) { for (Node *n = g_head; n; n = n->next) if (n->ok) { int r = SinkAB(a, n, b); if (r) return r; } return 0; }
int g_x;
extern "C" __declspec(dllexport) int HarnessEntry(int k) { return F_ab(&g_x, k) + F_ba(&g_x, k + 1) + G_ab(k + 2, &g_x); }
__declspec(noinline) int H_zab(int z, int *a, int b) { g_r = z; for (Node *n = g_head; n; n = n->next) if (n->ok) { int r = SinkAB(a, n, b); if (r) return r; } return 0; }
struct L { int pad[13]; Node *head; int M_ab(int *a, int b); };
int L::M_ab(int *a, int b) { for (Node *n = head; n; n = n->next) if (n->ok) { int r = SinkAB(a, n, b); if (r) return r; } return 0; }
L g_l;
extern "C" __declspec(dllexport) int HarnessEntry2(int k) { return H_zab(k, &g_x, k + 1) + g_l.M_ab(&g_x, k + 3); }
