// The picture of the direction pad in the bar of prompts (CB3PromptsComponent::AddDpadHint): four small arrows (up, down, left,
// right), each drawn bright or dim, to show which of them do something. "Arrow box" and "flag box" in the names below mean this picture.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "frontend/feicons.h"
#include "frontend/fefade.h"

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory: do not rename.
#include "render/texrect.h"
const float krArrowBoxPixels     = 32.0f;                               // the box: four arrows, up, down, left and right
const float krArrowTextureWidth  = 32.0f;
const float krArrowTextureHeight = 16.0f;

// Plain numbers, not constants: the game reads them from .data (0x3EBDA4..) and .bss (0x4A1D74..).
float g_sideArrowWidth = 12.0f;                                         // 0x003EBDA4 the left and the right arrow, in the box and in the texture
float g_sideArrowHeight = 15.0f;                                        // 0x003EBDA8
float g_sideArrowTextureX = 18.0f;                                      // 0x003EBDAC
float g_sideArrowTextureY = 0.0f;                                       // 0x004A1D74
float g_upArrowTextureX = 0.0f;                                         // 0x004A1D78
float g_upArrowTextureY = 0.0f;                                         // 0x004A1D7C
// A vector over a length. The result must be a named local.
inline CVec2 OverLength(const CVec2 &v, float length) { float inv = 1.0f / length; CVec2 r; r.x = v.x * inv; r.y = v.y * inv; return r; }
const float krArrowWidth = g_sideArrowHeight;                           // 0x005723DC 15 the up and the down arrow: the side arrow turned (0x2B4E60)
const float krArrowSizeY = g_sideArrowWidth;                            // 0x0057244C 12 (0x2B4E80)
const CTexRect kRightUV(g_sideArrowTextureX, g_sideArrowTextureY, g_sideArrowWidth, g_sideArrowHeight, 1.0f / krArrowTextureWidth, 1.0f / krArrowTextureHeight, TEX_NORMAL); // 0x005723F8
const CTexRect kPadArrowLeftUV(g_sideArrowTextureX, g_sideArrowTextureY, g_sideArrowWidth, g_sideArrowHeight, 1.0f / krArrowTextureWidth, 1.0f / krArrowTextureHeight, TEX_MIRROR_U); // 0x005723C0
const CTexRect kUpImageArea(g_upArrowTextureX, g_upArrowTextureY, krArrowWidth, krArrowSizeY, 1.0f / krArrowTextureWidth, 1.0f / krArrowTextureHeight, TEX_MIRROR_V); // 0x005723A8
const CTexRect kDownUVs(g_upArrowTextureX, g_upArrowTextureY, krArrowWidth, krArrowSizeY, 1.0f / krArrowTextureWidth, 1.0f / krArrowTextureHeight, TEX_NORMAL); // 0x00572410
const float krPadBoxSide = krArrowBoxPixels;                            // 0x00572428 32
const float krFarCellStart = krPadBoxSide - g_sideArrowWidth;           // 0x0057242C 20
const float krFarSideRatio = krFarCellStart / krPadBoxSide;             // 0x005723E0 0.625
const CVec2 kArrowRowShift(0.0f, krFarSideRatio);                       // 0x004A3560 0, 0.625
const CVec2 kArrowColumnShift(krFarSideRatio, 0.0f);                    // 0x004A3568 0.625
const CVec2 kSideSize(OverLength(CVec2(g_sideArrowWidth, g_sideArrowHeight), krPadBoxSide)); // 0x00572438
const CVec2 kUpDownShare(OverLength(CVec2(krArrowWidth, krArrowSizeY), krPadBoxSide)); // 0x005723D0
const CVec2 kFlagSideArrowPosition(OverLength(CVec2(krPadBoxSide - g_sideArrowWidth, (krPadBoxSide - g_sideArrowHeight) * 0.5f), krPadBoxSide)); // 0x00572440
const CVec2 kDownShift(OverLength(CVec2((krPadBoxSide - krArrowWidth) * 0.5f, krPadBoxSide - krArrowSizeY), krPadBoxSide)); // 0x005723E8

// Each arrow is drawn in the "on" or "off" colour by one flag byte at +0x20 of the sprite.
void DrawFeDirectionPad(CFeSpriteDef *spr, void *ctx);       // 0x000F2570

// FUNCTION: 0x000f24a0
// Sets the sprite up as the picture, 32 x 32 at anchor - pivot * size: the low four bits of flags (1, 2, 4, 8: PADARROW_UP,
// DOWN, LEFT, RIGHT of frontend/widgetmgr.h) pick the bright arrows (the four bytes at +0x20, the draw callback's context).
void CFeSpriteDef::SetupDirectionPad(const CVec2 *anchor, const CVec2 *pivot, int flags)
{
    unsigned char *f = (unsigned char *)&invSize;
    float s = krPadBoxSide;
    CVec2 boxSize(s, s);
    f[0] = 0; f[1] = 0; f[2] = 0; f[3] = 0;
    if (flags & 1) f[0] = 1;
    if (flags & 2) f[1] = 1;
    if (flags & 4) f[2] = 1;
    if (flags & 8) f[3] = 1;
    pos = *anchor - *pivot * s;
    size = boxSize;
    colour = g_frontEndShared.m_white;
    draw = DrawFeDirectionPad;
}

extern C2DTexture *g_feFlagBoxTexture;  // 0x00464688 (g_carSlots+0x670) the arrows' texture

// DrawFeDirectionPad must add through this wrapper: it decides the order of the function's float loads.
static __forceinline CVec2 AddVec2(const CVec2 &a, const CVec2 &b) { return a + b; }

// FUNCTION: 0x000f2570 DrawFeDirectionPad
// Draw callback of SetupDirectionPad: ctx points at the four flag bytes (+0x20). The cell geometry is
// computed once from the first box drawn (function statics 0x754BB8..0x754BDC, guard 0x754BE0): s_off3 the place of the right
// arrow, s_off1 of the down arrow, s_size23 the size of the side arrows, s_size01 of the other two.
// The statics, products and locals must stay as they are: their number decides the order of the float loads.
void DrawFeDirectionPad(CFeSpriteDef *spr, void *ctx)
{
    // Each static has its own guard bit (0x754BE0 bits 1..0x10), initialised where it is declared.
    static CVec2 s_off3 = spr->size * kFlagSideArrowPosition;
    static CVec2 s_off1 = kDownShift * spr->size;
    const CVec2 &k = kSideSize;    // ONLY-MATCHING: the extra name
    static CVec2 s_size23 = spr->size * k;
    static CVec2 s_size01 = kUpDownShare * spr->size;
    static CVec2 s_zero(0.0f, 0.0f);
    const signed char *flags = (const signed char *)ctx;
    CVec4 colours[2];
    colours[0].v = _mm_mul_ps(g_frontEndShared.m_promptShade.v, spr->colour.v);
    colours[1].v = _mm_mul_ps(g_frontEndShared.m_promptColour.v, spr->colour.v);
    // c[2..7] are filled and never read, in the original too
    CVec2 c[8];
    float cx = spr->pos.x + s_off1.x;
    float cy = spr->pos.y;
    c[2] = CVec2(cx, cy);
    c[3] = CVec2(cx, cy);
    c[4] = CVec2(cx, cy);
    c[5] = CVec2(cx, cy);
    c[6] = CVec2(cx, cy);
    c[7] = CVec2(cx, cy);
    Set2DTexture(g_feFlagBoxTexture);
    c[0] = CVec2(s_off1.x, 0.0f);
    c[1] = AddVec2(c[0], s_size01);
    Draw2DRects((const C2DColour *)&colours[flags[0]], &spr->pos, c, 1, &kUpImageArea.uv0);
    c[0] = s_off1;
    c[1] = AddVec2(c[0], s_size01);
    Draw2DRects((const C2DColour *)&colours[flags[1]], &spr->pos, c, 1, &kDownUVs.uv0);
    c[0] = CVec2(0.0f, s_off3.y);
    c[1] = AddVec2(c[0], s_size23);
    Draw2DRects((const C2DColour *)&colours[flags[2]], &spr->pos, c, 1, &kPadArrowLeftUV.uv0);
    c[0] = s_off3;
    c[1] = AddVec2(c[0], s_size23);
    Draw2DRects((const C2DColour *)&colours[flags[3]], &spr->pos, c, 1, &kRightUV.uv0);
}
