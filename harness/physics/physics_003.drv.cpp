// Harness driver for src/physics/physics_003.cpp. The call sites are in 0x131F60 (this file's
// own overlay, not decompiled yet) and app/boottask 0x134D0 (CDebugArrow::Set).
#include "physics/physicsdebug.h"

static void (*volatile g_fp)();
CVec4 g_v[8];
float g_f[8];

extern "C" __declspec(dllexport) void HarnessEntry(CPhysicsDebug *dbg, CDebugArrow *q, int n)
{
    // 0x132192: lea edi,[verts]; lea ecx,[colour]; push d, c, b, a.
    CVec4 colour = g_v[0];
    CVec4 a = g_v[1], b = g_v[2], c = g_v[3], d = g_v[4];
    for (int i = 0; i < n; i++) {
        q->Set(colour, a, b, c, d);
        g_fp();
        DrawDebugLines(dbg->m_matrix, q->v, 6);
    }
    // 0x1322E1: push colour, z1, y1, x1, z0, y0, x0, this.
    CVec4 c2 = g_v[5];
    dbg->DrawRect(g_f[0], g_f[1], g_f[2], g_f[3], g_f[4], g_f[5], &c2);
    dbg->DrawRect(g_f[0], g_f[1], g_f[6], g_f[3], g_f[4], g_f[6], &c2);
    // 0x13293A: push ebx (this); call 0x131A80.
    dbg->DrawBoxes();
}
