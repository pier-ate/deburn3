// Widget C_vt_003AB4F0 (g_widgetMgr+0x0000), the screen fader/overlay (config/tu_split.csv
// tu 285, 0xB9620-0xBAB00, .CRT$XCU segment 270: headers H1 H2 H3 H5 H4 H6). Only Release is
// decompiled so far.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"
#include "frontend/C_vt_003AB5D8.h"

// FUNCTION: 0x000ba980
void C_vt_003AB4F0::Release()
{
    m_active = false;
    Close();
}

extern float g_fe_56FD1C;               // 0x0056FD1C
extern float g_fe_56FD78;               // 0x0056FD78
extern float g_fe_56FDD8;               // 0x0056FDD8
extern float g_fe_56FDEC;               // 0x0056FDEC
extern float g_fe_56FDFC;               // 0x0056FDFC
extern CTexture *g_feTexture464660;     // 0x00464660
extern CVec4 g_fe_557970;               // 0x00557970

// FUNCTION: 0x000ba100 ?Update@C_vt_003AB4F0@@QAEXXZ (NONMATCHING only scheduling: game loads g_feTextureId into ECX before the movsx of m_layer, and sinks the m_38 store and the g_feTexture464660 load to just before the SetImage argument pushes; frame/locals/stores match; tried: local layer/texId, tex local, store at the end/after uv0/directly after Alloc)
// Builds the fader's image sprite (+0x38) from the texture the front end loaded.
void C_vt_003AB4F0::Update()
{
    CFeSprite *spr = (CFeSprite *)g_feTexDict.Alloc(m_layer + 2, g_feTextureId);
    float base = g_fe_56FD1C;
    CVec2 uv0(base, base);
    Raw<CFeSprite *>(0x38) = spr;
    CVec2 uv1(g_fe_56FDD8 - base, g_fe_56FDFC - base);
    CVec2 size(g_fe_56FD78, g_fe_56FDEC);
    CVec2 pivot(0.0f, 0.0f);
    CVec2 pos(0.0f, 0.0f);
    spr->SetImage(&pos, &pivot, &size, &g_fe_557970, g_feTexture464660, &uv0, &uv1, 0);
}
