#include "h.h"
extern "C" {
CVec4 g_a, g_b, g_c[16]; int g_f1, g_f2; float g_s, g_t;
__declspec(dllexport) void P_h()   { if (g_f1) g_a.Normalise(); if (g_f2) g_b.Normalise(); }
__declspec(dllexport) void P_heq() { if (g_f1 == 1) g_a.Normalise(); if (g_f1 == 2) g_b.Normalise(); }
__declspec(dllexport) void P_hsame() { if (g_f1) g_a.Normalise(); if (g_f1) g_b.Normalise(); }
__declspec(dllexport) void P_ie()  { if (g_f1) g_a.Normalise(); else g_b.Normalise(); }
__declspec(dllexport) void P_h3()  { if (g_f1 == 0) g_c[0].Normalise(); if (g_f1 == 1) g_c[1].Normalise(); if (g_f1 == 2) g_c[2].Normalise(); }
__declspec(dllexport) void P_hc()  { if (g_f1) g_c[0].Normalise(); if (g_f2) g_c[1].Normalise(); }
}
