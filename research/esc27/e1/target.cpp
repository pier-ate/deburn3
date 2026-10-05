// e1: where in one function do sites lose their inline expansion? (sites: top level, in if, nested if, loop)
#include "h.h"
extern "C" {
CVec4 g_a, g_b, g_c[16]; int g_f1, g_f2; float g_s;
__declspec(dllexport) void P_top()   { g_s = g_a.Dot(g_b); g_a.Normalise(); }
__declspec(dllexport) void P_if()    { if (g_f1) { g_s = g_a.Dot(g_b); g_a.Normalise(); } }
__declspec(dllexport) void P_if2()   { if (g_f1) { if (g_f2) { g_s = g_a.Dot(g_b); g_a.Normalise(); } } }
__declspec(dllexport) void P_loop()  { for (int i = 0; i < g_f1; i++) { g_c[i].Normalise(); } }
}
