#include "h.h"
extern "C" {
CVec4 g_a, g_b, g_c[16]; int g_f1, g_f2; float g_s, g_t;
__declspec(dllexport) void P_a() { if (g_f1) { g_s = g_a.Dot(g_b); g_a.Normalise(); } }
__declspec(dllexport) void P_b() { if (g_f1) { g_a.Normalise(); g_s = g_a.Dot(g_b); } }
__declspec(dllexport) void P_c() { if (g_f1) { g_a.Normalise(); g_b.Normalise(); } }
__declspec(dllexport) void P_d() { if (g_f1) { g_s = g_b.x; g_a.Normalise(); } }
__declspec(dllexport) void P_e() { g_s = g_a.Dot(g_b); g_a.Normalise(); }
__declspec(dllexport) void P_f() { if (g_f1) { g_s = g_a.Dot(g_b); } g_a.Normalise(); }
__declspec(dllexport) void P_g() { if (g_f1) { g_s = g_a.Dot(g_b); g_t = g_b.Dot(g_a); g_s += g_c[1].Dot(g_c[2]); } }
__declspec(dllexport) void P_h() { if (g_f1) g_a.Normalise(); if (g_f2) g_b.Normalise(); }
__declspec(dllexport) void P_i() { if (g_f1) { g_c[0].Normalise(); g_c[1].Normalise(); g_c[2].Normalise(); g_c[3].Normalise(); } }
__declspec(dllexport) void P_j() { g_c[0].Normalise(); g_c[1].Normalise(); g_c[2].Normalise(); g_c[3].Normalise(); g_c[4].Normalise(); g_c[5].Normalise(); g_c[6].Normalise(); g_c[7].Normalise(); g_c[8].Normalise(); g_c[9].Normalise(); g_c[10].Normalise(); g_c[11].Normalise(); }
}
