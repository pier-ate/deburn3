// esc27 probe: research/esc27/e1's P_top (a Dot then a Normalise at top level). Its Normalise is called at
// effective -inlT 77 and inlined at 79 (e1: /d2:-inlT62 calls, 64 inlines, small program = +15), so the
// -inlT at which it flips tells the program-size adjustment c2 applied to a link.
#include "core/vec4.h"
CVec4 g_esc27A, g_esc27B;
float g_esc27S;
extern "C" __declspec(dllexport) void P_esc27Probe() { g_esc27S = g_esc27A.Dot(g_esc27B); g_esc27A.Normalise(); }
