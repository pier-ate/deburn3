// Front-end icon helpers (config/tu_split.csv tu 340, 0xF9170-0xF9650, .CRT$XCU segment 321:
// headers H1 H2 H3 H5 H4).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/maths.h"
#include "assets/idlist.h"
#include "cg1/cgsid.h"
#include "render/matrix2d.h"
#include "frontend/feicons.h"
#include "frontend/fesprite.h"

// FUNCTION: 0x000f9170
// The icon texture named after the n-th vehicle of class `cls` (n=EAX, cls on the stack).
C2DTexture *GetVehicleIcon(int n, int cls)
{
    if (n == -1)
        return g_feIconTextures[FEICON_MISSING];
    CgsID id = g_vehicleList.GetNthOfClass(cls, n);
    if (id == 0)
        return 0;
    char name[16];
    CgsIDToTrimmedString(id, name);
    C2DTexture *tex = g_feTextures->Find(name);
    if (!tex)
        tex = g_feIconTextures[FEICON_VEHICLE_FALLBACK];
    return tex;
}

// FUNCTION: 0x000f91d0
// The default case reads `index` uninitialised (`mov eax,[esp]` from the push ecx slot); the
// game has no kind above 3.
C2DTexture *GetFeIcon(int id, int kind)
{
    if (id == -1)
        return g_feIconTextures[FEICON_MISSING];
    int index;
    switch (kind) {
    case 0: index = id + 0x15; break;
    case 1: index = id + 0x25; break;
    case 2: index = g_feIconRemap[id]; break;
    case 3: index = id + 0x20; break;
    }
    return g_feIconTextures[index];
}

// FUNCTION: 0x000f9240
// Callers 0xBCE89, 0xD659C.
void CFeSpriteDef::SetupIcon(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, int id,
                             int kind, const CVec4 *colour, bool flag)
{
    this->kind = (unsigned char)kind;
    this->id = (unsigned char)id;
    mode = kind == 1 ? 0xF : 0;
    m_28 = (int)GetFeIcon(id, kind);
    m_31 = flag;
    pos = *anchor - *pivot * *size;
    this->size = *size;
    this->colour = *colour;
    draw = DrawFeIconSprite;
    invSize = CVec2(1.0f, 1.0f) / this->size;
}

// FUNCTION: 0x000f9320  (NONMATCHING: convention now right (id=EBX direct, ret 0x14: esc10 R7d, unaligned HarnessEntry); remaining: only the pos.x store is scheduled after the pos.y temp spill instead of before it; draw-after-colour + `invSize = CVec2(1,1) / size` as in SetupIcon 0xF9240 fixed the draw store (16 -> 8); tried: pos local, pos.x/.y from a local (28), off local, size copy local, sv81_06: m_30/m_31 order, texture local, size reference, anchor copy block (28), size*pivot, non-constant flag in the driver (all 8 or worse); next to try: declare size before id (game caller 0xBCDC8 sets EBX id up first and EDI size last = R9 esc101 says size is the earlier-declared register param; needs feicons.h + 0xBCBA0 call site + driver); suspect: scheduler tie from context, SetupIcon has the same body and matches; best score 8)
// Callers 0xBCDC8. size=EDI, id=EBX (kept as a byte at +0x30), this=ESI.
void CFeSpriteDef::SetupVehicleIcon(const CVec2 *anchor, const CVec2 *pivot, const CVec4 *colour, int cls, int id, const CVec2 *size, bool flag)
{
    mode = 0;
    kind = 4;
    this->id = 0xFF;
    m_28 = (int)GetVehicleIcon(id, cls);
    m_2F = (unsigned char)cls;
    m_31 = flag;
    m_30 = (unsigned char)id;
    pos = *anchor - *pivot * *size;
    this->size = *size;
    this->colour = *colour;
    draw = DrawFeIconSprite;
    invSize = CVec2(1.0f, 1.0f) / this->size;
}

// FUNCTION: 0x000f9410  (NONMATCHING with the real d3d8ltcg linked (SetPalette matches): same maths and calls, but the zero constant is hoisted into XMM4 and the CVec2 temporaries are scheduled differently; 6 attempts: scalar vs CVec2 half, sin/cos order, scalar neg, if-form angle; frame is 0x5c vs 0x4c)
// Draw callback: a (possibly rotated) textured quad centred in the sprite rectangle.
void DrawFeIconSprite(CFeSpriteDef *spr, void *ctx)
{
    CFeIconCtx *c = (CFeIconCtx *)ctx;
    CVec2 half = spr->size * 0.5f;
    float angle = c->rotValid < 0 ? 0.0f : (float)c->rot;
    angle = angle * DEG_TO_RAD;
    float s = Sin(angle);
    float co = Cos(angle);
    CMatrix2D m;
    m.x = CVec2(co, -s);
    m.y = CVec2(s, co);
    m.t = CVec2(spr->pos.x + half.x, spr->pos.y + half.y);
    CVec2 quad[4];
    CVec2 neg = CVec2(0.0f - half.x, 0.0f - half.y);
    quad[0] = CVec2(neg.x, half.y);
    quad[1] = neg;
    quad[2] = half;
    quad[3] = CVec2(half.x, neg.y);
    g_2dCorners[4].x = 0.0f; g_2dCorners[4].y = 1.0f;
    g_2dCorners[5].x = 0.0f; g_2dCorners[5].y = 0.0f;
    g_2dCorners[6].x = 1.0f; g_2dCorners[6].y = 1.0f;
    g_2dCorners[7].x = 1.0f; g_2dCorners[7].y = 0.0f;
    TransformPoints(g_2dCorners, quad, 4, m);
    C2DTexture *tex = c->texture;
    if (!tex)
        return;
    if (c->palette == 0) {
        Set2DTexture(tex);
    } else {
        if (g_2dBatchCount > 0)
            Flush2D();
        D3DDevice_SetPalette(0, (&tex->palette)[c->palette]);
        g_2dBoundTexture = tex;
        g_2dTexture = tex;
    }
    CVec2 origin(0.0f, 0.0f);
    Draw2DTexturedStrip(&spr->colour, &origin, g_2dCorners, 4, &g_2dCorners[4]);
}
