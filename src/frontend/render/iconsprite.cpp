// The icon sprite of the front-end: which texture belongs to an icon number or a car, setting the sprite up, drawing it.
#include "core/maths.h"
#include "core/rdataconst.h"
#include "assets/idlist.h"
#include "cg1/cgsid.h"
#include "render/matrix2d.h"
#include "frontend/feicons.h"
#include "frontend/fesprite.h"

// FUNCTION: 0x000f9170
// The icon texture named after the n-th vehicle of class `cls`.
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
// The texture of icon `id` of a kind (EFeIconKind, not the cars). For another kind `index` is unset, in the original too.
C2DTexture *GetFeIcon(int id, int kind)
{
    if (id == -1)
        return g_feIconTextures[FEICON_MISSING];
    int index;
    switch (kind) {
    case FEICONKIND_HEADLINE:  index = id + FEICON_FIRST_HEADLINE; break;
    case FEICONKIND_POSTCARD:  index = id + FEICON_FIRST_POSTCARD; break;
    case FEICONKIND_SIGNATURE: index = g_feIconRemap[id]; break;
    case FEICONKIND_SKILL:     index = id + FEICON_FIRST_SKILL; break;
    }
    return g_feIconTextures[index];
}

// FUNCTION: 0x000f9240
// Sets the sprite up as an icon; `pivot` is the part of the size that lies before `anchor`. Callers 0xBCE89, 0xD659C.
void CFeSpriteDef::SetupIcon(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, int kind, int id, const CVec4 *colour, bool secondPalette)
{
    this->kind = (unsigned char)kind;
    this->id = (unsigned char)id;
    mode = kind == FEICONKIND_POSTCARD ? 0xF : 0;       // a postcard hangs 15 degrees askew
    drawData = (int)GetFeIcon(id, kind);
    palette = secondPalette;
    pos = *anchor - *pivot * *size;
    this->size = *size;
    this->colour = *colour;
    draw = DrawFeIconSprite;
    invSize = CVec2(1.0f, 1.0f) / this->size;
}

// FUNCTION: 0x000f9320
// The same for the icon of a car (class `cls`, number `id`). The local `off` must stay. Caller 0xBCDC8.
void CFeSpriteDef::SetupVehicleIcon(const CVec2 *anchor, const CVec2 *pivot, const CVec4 *colour, int cls, const CVec2 *size, int id, bool secondPalette)
{
    mode = 0;
    kind = FEICONKIND_CAR;
    this->id = 0xFF;
    drawData = (int)GetVehicleIcon(id, cls);
    vehicleClass = (unsigned char)cls;
    palette = secondPalette;
    vehicleId = (unsigned char)id;
    CVec2 off = *pivot * *size;
    pos = *anchor - off;
    this->size = *size;
    this->colour = *colour;
    float one = kUnity;                 // 1.0f; ONLY-MATCHING: not a literal
    draw = DrawFeIconSprite;
    invSize = CVec2(one, one) / this->size;
}

// Draws a strip. `origin` must be taken by reference here.
static __forceinline void IconStrip(const CVec4 *colour, const CVec2 &origin, const CVec2 *pts, int count,
                                    const CVec2 *uvs)
{
    Draw2DTexturedStrip(colour, &origin, pts, count, uvs);
}

// The icon's rotation. Must be built field by field and returned by value.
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

// Binds the texture with one of its palettes. The local `n` must stay.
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
