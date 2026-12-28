// Harness driver for src/physics/partdebugdraw.cpp. The call sites are in 0x131F60 (this file's
// own overlay, not decompiled yet) and app/carviewer 0x134D0 (CDebugArrow::Set).
// esc677: the whole-program inline threshold (esc419's T56; tools/tsweep.py: DrawOverlay 0x131F60 888 -> 797,
// 3/4 MATCH kept). The driver had none, so the link used the linker's default.
// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"
#include "physics/physicsdebug.h"

#include "app/racetask.h"
#include "render/graphicsmgr.h"
// esc312: re-escaped g_graphicsManager.m_currentView (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile harness_escape[] = { &g_graphicsManager.m_currentView };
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
}

// 0x1335DF (app/carviewer 0x134D0): ecx = the physics block, push the debug block (esi+0x300) and the object.
static CVec4 *volatile g_alignSink;
static __declspec(noinline) void CallOverlay(CPhysicsBody *body, CPhysicsDebug *dbg, const CMatrix *m)
{
    CVec4 loc = g_v[7];
    g_alignSink = &loc;
    body->DrawOverlay(dbg, m);
}
extern "C" __declspec(dllexport) void HarnessEntry2(CPhysicsBody *body, CPhysicsDebug *dbg, const CMatrix *m)
{
    CallOverlay(body, dbg, m);
}
