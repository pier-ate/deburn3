// net_r341: the game's source file of row 341 of config/xcu/header_profiles.csv. Part of net_002.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
#include <string.h>
#include "net/fesprites.h"
#include "frontend/feview.h"
#include "frontend/C_vt_003AB5D8.h"

// FUNCTION: 0x000fac70
// esc160: the entry push ebx needs an aligned entry: FeViewPassA/B are NEED (ALIGN_NEED in their stand-ins) and
// the address is taken in aligned code (ALIGN_TAKE in the driver), as CB3SatNavComponent does in the game.
// m10l (whole-program link 20 -> 0): the entry push also depends on how Func_DDCF0 takes the address: inside one
// inline helper that calls four CVec2 inlines (FeEndViewQuad, src/frontend/widgets/C_vt_003AB4D0.cpp).
void FeEndView(int unused, const CFeBounds *bounds)
{
    CFeViewRecord *rec = g_feViewRecord;
    if (g_2dBatchCount > 0)
        Flush2D();
    HudEndBatch();
    rec->header[0] = g_feViewHeader[0];
    rec->header[1] = g_feViewHeader[1];
    rec->bounds.v[0] = bounds->v[0];
    rec->bounds.v[1] = bounds->v[1];
    rec->bounds.v[2] = bounds->v[2];
    rec->bounds.v[3] = bounds->v[3];
    rec->bounds.v[4] = bounds->v[4];
    rec->bounds.v[5] = bounds->v[5];
    rec->m_20 = 0.0f;
    rec->m_24 = 0.0f;
    rec->m_28 = 0.0f;
    rec->m_30 = true;
    if (g_graphicsManager.m_feViewPasses && g_game.current != &g_special) {
        FeViewPassA(rec);
        FeViewPassB(rec);
    }
    RwObjectRelease((int)g_feView->handle);
    g_feView = 0;
    g_feViewRecord = 0;
    g_graphicsManager.RenderWater(0);
    Present2D();
}
