// Front-end icon helpers (config/tu_split.csv tu 340, 0xF9170-0xF9650, .CRT$XCU segment 321:
// headers H1 H2 H3 H5 H4).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/maths.h"
#include "core/rdataconst.h"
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

// FUNCTION: 0x000f9320
// (id=EBX direct, ret 0x14: esc10 R7d. The pos.x store lands before the pos.y spill only with the `off` local
// and 1.0 read from the incomplete array g_k3B168C[] (ddc project's form; esc240): literal 1.0f scores 8.)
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
    CVec2 off = *pivot * *size;
    pos = *anchor - off;
    this->size = *size;
    this->colour = *colour;
    float one = g_k3B168C[0];           // the pool's 1.0f through an incomplete array (a literal moves the pos.x store)
    draw = DrawFeIconSprite;
    invSize = CVec2(one, one) / this->size;
}

// The strip's origin is an expression temporary in the game (w50i: by-reference parameter, then the address).
static __forceinline void IconStrip(const CVec4 *colour, const CVec2 &origin, const CVec2 *pts, int count,
                                    const CVec2 *uvs)
{
    Draw2DTexturedStrip(colour, &origin, pts, count, uvs);
}

// The icon's rotation (twin of 0xC7CF0's helper). Built field by field and returned by value: constructor
// temporaries get slots of their own.
static __forceinline CMatrix2D IconRotation(float angle)
{
    float s = Sin(angle);
    float co = Cos(angle);
    CMatrix2D r;
    r.y.x = s;
    r.y.y = co;
    r.x.x = co;
    r.x.y = -s;
    r.t.x = 0.0f;
    r.t.y = 0.0f;
    return r;
}

// Binds the texture with one of its palettes. The index is widened before the flush test, as in the game.
static __forceinline void SetIconTexture(C2DTexture *tex, signed char pal)
{
    if (pal == 0) {
        Set2DTexture(tex);
    } else {
        int n = pal;
        if (g_2dBatchCount > 0)
            Flush2D();
        D3DDevice_SetPalette(0, (&tex->palette)[n]);
        g_2dBoundTexture = tex;
        g_2dTexture = tex;
    }
}

// FUNCTION: 0x000f9410
// h8p 117 -> 0. TransformPoints 0x48090 is an `extern inline` COMDAT (render_024.cpp), so the zero is re-xored after the call.
// Draw callback: a (possibly rotated) textured quad centred in the sprite rectangle.
void DrawFeIconSprite(CFeSpriteDef *spr, void *ctx)
{
    CFeIconCtx *c = (CFeIconCtx *) ctx;
    CVec2 quad[4];
    CVec2 half;
    half = spr->size * 0.5f;
    float angle = (c->rotValid >= 0 ? (float) c->rot : 0.0f) * 0.0174532924f;
    CMatrix2D m;
    m = IconRotation(angle);
    m.t = CVec2(spr->pos.x + half.x, spr->pos.y + half.y);
    float nx = 0.0f - half.x;
    float ny = 0.0f - half.y;
    quad[0].x = 0.0f - half.x;
    quad[0].y = half.y;
    quad[1] = CVec2(nx, 0.0f - half.y);
    quad[2] = half;
    quad[3] = CVec2(0.0f - quad[0].x, ny);
    g_2dCorners[4].x = 0.0f; g_2dCorners[4].y = 1.0f;
    g_2dCorners[5].x = 0.0f; g_2dCorners[5].y = 0.0f;
    g_2dCorners[6].x = 1.0f; g_2dCorners[6].y = 1.0f;
    g_2dCorners[7].x = 1.0f; g_2dCorners[7].y = 0.0f;
    TransformPoints(g_2dCorners, quad, m, 4);
    C2DTexture *tex = c->texture;
    if (!tex)
        return;
    SetIconTexture(tex, c->palette);
    IconStrip(&spr->colour, CVec2(0.0f, 0.0f), g_2dCorners, 4, &g_2dCorners[4]);
}
