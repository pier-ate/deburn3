// Front-end widget C_vt_003AB530 (config/tu_split.csv, 0xC5B20-0xC7C60, g_widgetMgr+0x5D60): the
// globe screen's widget. Only Show (0xC6690) and the transition starter (0xC7C20) are decompiled.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"
#include "frontend/fe3d.h"

// FUNCTION: 0x000c6690
// Allocates the globe's sprite; when the globe mesh can't be built, frees it again.
bool C_vt_003AB530::Show()
{
    int layer = m_layer;
    m_active = true;
    m_0B = false;
    m_sprite = g_feTexDict.Alloc(layer, g_feTextureId);
    if (!InitGlobeSprite(m_sprite)) {
        if (g_globeMesh) {
            g_scratchLock.busy = 2;
            g_globeMesh = 0;
        }
        g_feTexDict.Free(m_sprite, m_layer);
        m_sprite = 0;
    }
    m_58 = 3;
    m_5c = 3;
    m_54 = 8;
    m_60 = 0.0f;
    m_64 = 0.0f;
    return true;
}

// FUNCTION: 0x000c7c20 (NONMATCHING the game copies target to ESI in the first branch (push esi/mov esi,edx) and forms 4-(x!=1) as neg/sbb/add 4; ours subtracts in place and uses mov edx,4/sub; tried: cur<target vs target>cur, temp d, ternary, 3+(x!=1), -(x!=1)+4, __fastcall pin)
// Starts moving from the current position m_58 to `target`; m_54 is the transition kind (3 or 4
// for a step of one, 4 or 3 plus one otherwise, by direction).
void __fastcall C_vt_003AB530::Func_C7C20(int target)
{
    int cur = m_58;
    m_60 = 0.0f;
    m_5c = target;
    if (target > cur)
        m_54 = (target - cur != 1) + 3;
    else
        m_54 = 4 - (cur - target != 1);
}

// FUNCTION: 0x000c7af0
// Release: frees the globe mesh lock and every sprite block the widget holds.
void C_vt_003AB530::Release()
{
    CGlobeMesh *mesh = g_globeMesh;
    m_active = false;
    if (mesh) {
        g_scratchLock.busy = 2;
        g_globeMesh = 0;
    }
    g_feTexDict.Free(m_sprite, m_layer);
    m_sprite = 0;
    if (m_blk[0]) {
        g_feTexDict.Free(m_blk[0], m_layer + 1);
        m_blk[0] = 0;
    }
    if (m_blk[1]) {
        g_feTexDict.Free(m_blk[1], m_layer + 2);
        m_blk[1] = 0;
    }
    if (m_blk[2]) {
        g_feTexDict.Free(m_blk[2], m_layer + 2);
        m_blk[2] = 0;
    }
    if (m_blk[3]) {
        g_feTexDict.Free(m_blk[3], m_layer + 2);
        m_blk[3] = 0;
    }
    if (m_blk[4]) {
        g_feTexDict.Free(m_blk[4], m_layer + 2);
        m_blk[4] = 0;
    }
    if (m_blk[5]) {
        g_feTexDict.Free(m_blk[5], m_layer + 2);
        m_blk[5] = 0;
    }
    if (m_blk[6]) {
        g_feTexDict.Free(m_blk[6], m_layer + 2);
        m_blk[6] = 0;
    }
    if (m_blk[7]) {
        g_feTexDict.Free(m_blk[7], m_layer + 2);
        m_blk[7] = 0;
    }
    if (m_blk[8]) {
        g_feTexDict.Free(m_blk[8], m_layer + 2);
        m_blk[8] = 0;
    }
}
