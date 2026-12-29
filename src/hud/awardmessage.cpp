// The big award messages of the race HUD (CB3HUDPrimaryMessageHandler): a title, with an icon and a score where the award has
// them, that spins or slides in, stays and bursts, squashes or fades out.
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
#include <xmmintrin.h>
#include "hud/awardmessage.h"
#include "game/b3game.h"
#include "game/racers.h"
#include "core/conv.h"
#include "frontend/feicons.h"
#include "frontend/fesprite.h"
#include "cg1/twod.h"
#include "cg1/twodtext.h"   // DrawRectsRef, Vec2
#include "core/maths.h"
#include "hud/hudscore.h"
#include "cg1/fenode.h"
#include "hud/hudwidget.h"
#include "track/texdict.h"
#include "audio/sfxplayer.h"
#include "core/textbank.h"
#include "hud/timerwidget.h"
#include "hud/takedownswidget.h"
#include "core/rdataconst.h"
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory: do not rename or
// move them alone.
const float krTitleTextHeight    = 44.0f;
const float krScoreTextHeight    = 32.0f;
const float krPipSize            = 72.0f;
const float krScoreTextGap       = 12.0f;
const float krPlateGrowTime      = 1.5f;
const float krSpinFadeTime       = 0.2f;
const float krSpinRiseTime       = 0.25f;
const float krSpiralTime         = 0.7f;
const float krSpiralTurnsX       = 8.5f;                                // 17 pi / 2 pi: see kSpinAngleX
const float krSpiralTurnsY       = 9.5f;                                // 19 pi / 2 pi: see kSpinAngleY
const float krSpiralRadius       = 10.0f;                               // 10 / 0.7: see kSpinSpiralRate
const float krSpinScoreStart     = 0.5f;
const float krSpinScoreFadeTime  = 0.25f;
const float krSpinShortHoldTime  = 0.125f;
const float krSpinLongHoldTime   = 2.0f;
const float krScoreShrinkStart   = 0.25f;
const float krScoreShrinkTime    = 0.25f;
const float krSquashFlashTime    = 0.06f;
const float krSquashStretchTime  = 0.2f;
const float krSquashWidthStart   = 2.4f;                                // the width factor falls from 2.4 to 0.4: (d - start) * (2.4 - 1) / 0.06, then rem * 2 / time + 0.4
const float krSquashWidthEnd     = 0.4f;
const float krSquashHeightEnd    = 0.1f;
const float krSquashTime         = 0.25f;
const float krPopOvershoot       = 1.25f;
const float krSlideFrontFadeTime = 0.05f;                               // 1 / 20
const float krSlideFrontGrowTime = 0.75f;
const float krSlideBackFadeTime  = 0.33f;
const float krSlideBackScale     = 1.5f;
const float krSlideShortHoldTime = 1.0f;
const float krSlideLongHoldTime  = 2.25f;
const float krFadeOutBackStart   = 0.25f;
const float krFadeOutBackTime    = 0.4f;                                // 0.65 - 0.25
const float krFadeOutTime        = 1.0f;
const float krFadeOutEnd         = 0.0f;

// How one kind of award message looks (0x3895E8; AwardMessageStart's `mode`, EAwardLook, is the index).
struct AwardMessageDef
{
    int          colourStyle;                     // +0x00 the title's colours (PROMPTSTYLE_)
    // How it comes; the same number is the title's PROMPTTYPE_.
    enum { COMES_NOT = 0, COMES_SPINNING = 1, COMES_SLIDING = 2 };
    // The icon, a place in g_hudIconTextures.
    enum
    {
        ICON_STAR = 2,                  // a message with it bursts at the end
        ICON_NONE = 0x11
    };
    enum
    {
        AT_LEFT_EDGE         = 1,
        STAYS_LONGER         = 8,
        ICON_PLACE           = 6,       // the mask of these four
        ICON_BEFORE_TITLE    = 0,
        ICON_BEHIND_TITLE    = 2,
        ICON_LOWER_LEFT      = 4,
        ICON_ON_FIRST_LETTER = 6
    };
    int          stages;                // +0x04 COMES_
    int          type;                  // +0x08 ICON_
    unsigned char flags;                // +0x0C (+0x0D..0x0F pad) AT_LEFT_EDGE ..
};
extern const AwardMessageDef g_awardMessageDefs[17] = {      // 0x003895E8
    { 1, 1, 0, 0 }, { 4, 2, 1, 2 }, { 1, 1, 2, 6 }, { 1, 1, 4, 0 }, { 2, 1, 5, 0 }, { 3, 1, 6, 0 }, { 1, 1, 3, 13 },
    { 4, 2, 1, 13 }, { 1, 1, 0, 0 }, { 1, 1, 8, 0 }, { 1, 1, 9, 0 }, { 1, 1, 10, 0 }, { 1, 1, 11, 0 }, { 1, 1, 12, 0 },
    { 1, 1, 13, 0 }, { 4, 1, 14, 0 }, { 5, 1, 15, 0 },
};

const float krDigitRingShare = 2.0f / krScoreTextHeight;                // 0x0054FB64 0.0625
const float krSpinAngle = krTwoPi * 0.6f;                               // 0x0054FB74 3.76991 1.2 pi
const float krIconPipPeriod = krSpiralTime * 0.75f;                     // 0x0054FB8C 0.525
const float krIconSpiralTime = krPlateGrowTime;                         // 0x0054FB90 1.5
const float krScoreOutEnd = krScoreShrinkStart;                         // 0x0054FB4C 0.25
const float krSquashFrom = krScoreShrinkStart + krScoreShrinkTime;      // 0x0054FB80 0.5
const float krBurstTotal = krSquashFrom + krSquashTime;                 // 0x0054FB84 0.75
const float krPopInEnd = krSlideBackFadeTime * 0.7f;                    // 0x0054FB48 0.231
const float krPlateEnd = krSlideFrontGrowTime;                          // 0x0054FB50 0.75

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants112(float r) { return r * krSpiralTurnsX + r * krSpiralTurnsY + r * krSpiralRadius + r * krSpinScoreFadeTime + r * krScoreShrinkStart + r * krScoreShrinkTime + r * krSquashWidthStart + r * krPopOvershoot + r * krSlideFrontFadeTime + r * krSlideFrontGrowTime + r * krSlideBackScale + r * krFadeOutBackTime + r * krFadeOutTime + r * krFadeOutEnd + r * krTwoPi; }

// Must stay: with it the callers' static floats are set at the first call, as in the game, and not at compile time.
static inline float StaticInit(float v) { return v; }
void DrawAwardIconRow(CHudSprite *spr, void *vctx);
void DrawAwardIconTrail(CHudSprite *spr, void *vctx);

// FUNCTION: 0x00054cb0 ?Setup@CAwardIcon@@QAEXPBUCVec2@@HH_N@Z
// Sets up the award's icon, 72 x 72 around `origin`: numIcons icons in a row, or with 0 one icon with a trail.
void CAwardIcon::Setup(const CVec2 *origin, int numIcons, int iconTexture, bool crossedOut)
{
    CVec2 box(krPipSize, krPipSize);
    texture = (CTexture *)iconTexture;
    time = 0.0f;
    count = numIcons;
    struckOut = crossedOut;
    HudDrawFn fn = numIcons > 0 ? DrawAwardIconRow : DrawAwardIconTrail;
    CVec4 white;
    white.x = 1.0f;
    white.y = 1.0f;
    white.z = 1.0f;
    white.w = 1.0f;
    CVec2 half(36.0f, 36.0f);
    CVec2 h2 = half;
    pos = *origin - h2;
    size = box;
    colour = white;
    draw = fn;
}

// FUNCTION: 0x00054d90
// Draw callback of an icon with count == 0 (ctx = the sprite's +0x20 block): a ghost trail of seven fading
// copies comes in from both sides, then the icon itself and one more copy that grows while it fades; at the end the
// "HUD_Strikeout" icon over it, if the award is struck out (no award of the game is). All this takes 0.525 s (krIconPipPeriod):
// ctx->time is a share of 1.5 s, and `t` below counts in units of 0.525 s.
void DrawAwardIconTrail(CHudSprite *spr, void *vctx)
{
    // ONLY-MATCHING: every literal of the function has a name here, and the names must stay inside the function.
    static const float kPipFull = 1.0f;
    static const float kPipZero = 0.0f;
    static const float kPipLife = 1.5f;
    static const float kPipTrailEnd = 0.8f;         // also the fade from one copy to the next
    static const float kPipHalf = 0.5f;
    static const float kPipTrailAlpha = 0.6f;
    static const float kPipCopies = 7.0f;
    static const float kPipBothSides = 2.0f;
    static const float kPipSideA = 3.125f;
    static const float kPipSideB = 6.25f;
    static const float kPipPopRate = 1.6f;          // how fast the growing copy fades
    static const float kPipPopScale = 3.0f;         // the size it ends with (it starts at 1.72 times the icon's)
    static const float kPipIconTime = 0.95f;        // from here on the finishing icon is drawn
    static float sideA = StaticInit(-kPipSideA);
    static float sideB = StaticInit(kPipSideB);
    CAwardIconCtx *ctx = (CAwardIconCtx *)vctx;
    Set2DTexture(ctx->tex);
    CVec2 uv[2];
    uv[1].x = kPipFull;
    uv[1].y = kPipFull;
    CVec2 corners[2];
    corners[0].x = kPipZero;
    corners[0].y = kPipZero;
    corners[1] = spr->size;
    uv[0].x = kPipZero;
    uv[0].y = kPipZero;
    float t = (kPipLife / krIconPipPeriod) * ctx->time;
    CVec4 col;
    float alpha;
    if (t < kPipTrailEnd) {
        float u = kPipHalf - t;
        col = spr->colour;
        alpha = spr->colour.w * kPipTrailAlpha;
        CVec2 origin;
        origin.y = spr->pos.y;
        for (int i = 0; i < kPipCopies; i++) {
            if (u <= kPipHalf && u > kPipZero) {
                col.w = alpha;
                float xa = sideA * kPipBothSides;       // xa and xb must stay three statements each
                xa = xa * u;
                origin.x = xa * spr->size.x + spr->pos.x;
                Draw2DRects((const C2DColour *)&col, &origin, corners, 1, uv);
                float xb = sideB * kPipBothSides;
                xb = xb * u;
                origin.x = xb * spr->size.x + spr->pos.x;
                Draw2DRects((const C2DColour *)&col, &origin, corners, 1, uv);
            }
            u = u + kTwentieth;
            alpha = alpha * kPipTrailEnd;
        }
    }
    if (t >= kPipHalf) {
        col = spr->colour;
        Draw2DRects((const C2DColour *)&col, &spr->pos, corners, 1, uv);
        if (t < kPipFull) {
            alpha = kPipTrailEnd - (t - kPipHalf) * kPipPopRate;
            float m = kPipPopScale - alpha * alpha * kPipBothSides;
            col.w = col.w * alpha;
            corners[0] = spr->size * ((kPipFull - m) * kPipHalf);
            corners[1] = spr->size * ((m + kPipFull) * kPipHalf);
            Draw2DRects((const C2DColour *)&col, &spr->pos, corners, 1, uv);
        }
    }
    if (ctx->struckOut && t >= kPipIconTime) {
        Set2DTexture(g_hudTextures->Find("HUD_Strikeout"));
        col = spr->colour;
        Draw2DRects((const C2DColour *)&col, &spr->pos, corners, 1, uv);
    }
}

// FUNCTION: 0x00055150
// Draw callback of an icon with count > 0 (ctx = the sprite's +0x20 block): the icon `count` times in a row, each half a width
// from the next. They come in one after the other from the left: each shrinks from 2.5 times its size, turns once about its upright
// axis and fades in. ctx->time and the times here are shares of 1.5 s, so that takes 0.375 s, and the next one starts after 0.28 s.
void DrawAwardIconRow(CHudSprite *spr, void *vctx)
{
    static float step = StaticInit(0.1875f);
    CAwardIconCtx *ctx = (CAwardIconCtx *)vctx;
    Set2DTexture(ctx->tex);
    CVec2 corners[2];
    CVec2 uv[2];
    corners[1] = spr->size;
    uv[1].x = 1.0f;
    uv[1].y = 1.0f;
    corners[0].x = 0.0f;
    corners[0].y = 0.0f;
    int n = *(MATCH_VOLATILE int *)&ctx->count;     // ONLY-MATCHING: volatile, the count is read again below
    uv[0].x = 0.0f;
    uv[0].y = 0.0f;
    float one = 1.0f;
    float hx = spr->size.x * 0.5f;
    CVec2 half = spr->size * 0.5f;
    CVec2 origin = spr->pos + half;
    origin.x = (float)ctx->count * hx + origin.x;
    float f = ctx->time - (float)n * step;
    do {
        origin.x -= hx;
        f = step + f;
        if (f > 0.0f) {
            CVec4 col;
            col = spr->colour;
            // must stay written out, not `spr->size * 0.5f`
            CVec2 h;
            h = CVec2(spr->size.x * 0.5f, spr->size.y * 0.5f);
            if (f < 0.25f) {
                col.w = f * 4.0f;
                float scale = 2.5f - f * 6.0f;
                h.x = h.x * scale;
                h.y = h.y * scale;
                float a = 0.25f - f;
                a = a * a * 100.530968f;    // 32 pi (0x3B1FD4)
                h.x = (h.x * one) * Cos(a);     // ONLY-MATCHING: `* one` keeps h.x the first factor
            }
            corners[0] = CVec2(0.0f - h.x, 0.0f - h.y);
            corners[1] = h;
            Draw2DRects((const C2DColour *)&col, &origin, corners, 1, uv);
        }
    } while (--n);
}

extern int            g_hudIconTextures[];     // 0x004608F0 (indexed by type)

// The score text's draw context (the sprite's +0x20 block; +0x2C/+0x30 are CAwardText's timer and scale).
struct CAwardTextCtx
{
    CFont *font;                        // +0x00
    const unsigned short *text;         // +0x04
    float  invWidth;                    // +0x08
    float  flash;                       // +0x0C
    float  scale;                       // +0x10
};

// FUNCTION: 0x00055400 ?AwardScoreDraw@@YAXPAUCHudSprite@@PAX@Z
// Draw callback of the score text (cdecl): the digits are drawn four times offset to the corners (black, the
// outline), once in the sprite colour, then scaled about their centre and drawn again in additive mode.
void AwardScoreDraw(CHudSprite *vspr, void *vctx)
{
    CFeSpriteDef *spr = (CFeSpriteDef *)vspr;
    CAwardTextCtx *ctx = (CAwardTextCtx *)vctx;
    int n = FeTextRectsB(spr, (CFeTextCtx *)ctx);
    if (!n)
        return;
    CVec4 col(_mm_setzero_ps());
    col.w = spr->colour.w;
    C2DTexture *tex = (C2DTexture *)ctx->font->texture;
    Set2DTexture(tex);
    CVec2 off(spr->size.x * (krDigitRingShare * ctx->invWidth), spr->size.y * krDigitRingShare);
    Draw2DRects((const C2DColour *)&col, &off, g_2dCorners, n, g_2dUVs);
    CVec2 neg;
    float nx = 0.0f - off.x;
    neg.x = nx;
    float ny = 0.0f - off.y;
    neg.y = ny;
    DrawRectsRef(&col, CVec2(neg), n);
    off.x = 0.0f - off.x;               // must not be nx, which has the same value
    Draw2DRects((const C2DColour *)&col, &off, g_2dCorners, n, g_2dUVs);
    DrawRectsRef(&col, Vec2(0.0f - off.x, 0.0f - off.y), n);
    off.x = 0.0f;
    off.y = 0.0f;
    Draw2DRects((const C2DColour *)&spr->colour, &off, g_2dCorners, n, g_2dUVs);
    CVec2 *p = g_2dCorners;
    CVec2 centre = spr->pos + spr->size * 0.5f;
    for (int i = 0; i < n; i++) {       // two corners per rect
        *p = (*p - centre) * ctx->scale + centre;
        p++;
        *p = (*p - centre) * ctx->scale + centre;
        p++;
    }
    col.x = 1.0f;
    col.y = 1.0f;
    col.z = 1.0f;
    col.w = ctx->flash * col.w;
    Set2DMode(1);
    Draw2DRects((const C2DColour *)&col, &off, g_2dCorners, n, g_2dUVs);
    Set2DMode(0);
}
bool AwardMessageRunning(CB3HUDPrimaryMessageHandler *icon);
bool AwardMessageFadeOut(CB3HUDPrimaryMessageHandler *icon);

// FUNCTION: 0x00055c90 ?AwardMessageStart@@YGXHPAUCB3HUDPrimaryMessageHandler@@PBUCVec2@@PAUCHudSprite@@PBGHH_N44@Z
// Starts one award message: builds the title and, where the award has one, its icon (`extra` pips), and picks the three
// stages of its animation and how long it stays. The award's kind (`mode`) selects all of it from g_awardMessageDefs.
void __stdcall AwardMessageStart(int mode, CB3HUDPrimaryMessageHandler *icon, const CVec2 *pos, CHudSprite *root,
                               const unsigned short *text, int points, int extra, bool centred, bool struckOut, bool atLeftEdge)
{
    CVec4 colour;
    colour.x = 1.0f;
    colour.y = 1.0f;
    colour.z = 1.0f;
    colour.w = 1.0f;
    // The title: left-aligned at the left edge, else centred; one that is too long gets narrower letters, not lower ones.
    icon->Free();
    wchar_t *title = icon->title;
    FormatTitleText(title, (const wchar_t *)text, 0x80, true);
    const AwardMessageDef *def = &g_awardMessageDefs[mode];
    int iconTexture = (def->type == AwardMessageDef::ICON_NONE) ? 0 : g_hudIconTextures[def->type];
    CVec2 iconPlace;                        // the icon's centre from the title's, in sizes of the title,
    float iconShift;                        // and to the right of that, pixels
    {   // the title. The block must stay: the game uses the stack place of `pivot` again below
    float maxWidth;
    CVec2 pivot;
    if (atLeftEdge) {
        pivot.x = 0.0f;
        pivot.y = 0.0f;
        maxWidth = 272.0f;
    } else if ((def->flags & AwardMessageDef::AT_LEFT_EDGE) && !centred) {
        pivot.x = 0.0f;
        pivot.y = 0.0f;
        maxWidth = 272.0f;
    } else {
        pivot.x = 0.5f;
        pivot.y = 0.0f;
        maxWidth = (g_hudManager.layoutMode == 2 && g_graphicsManager.m_splitSideBySide) ? 256.0f : 512.0f;
    }
    switch (def->flags & AwardMessageDef::ICON_PLACE) {
    case AwardMessageDef::ICON_BEFORE_TITLE:
        iconPlace.x = -0.5f;
        iconPlace.y = 0.0f;
        iconShift = -18.0f;
        break;
    case AwardMessageDef::ICON_BEHIND_TITLE:
        iconPlace.x = 0.5f;
        iconPlace.y = 0.0f;
        iconShift = 18.0f;
        break;
    case AwardMessageDef::ICON_LOWER_LEFT:
        iconPlace.x = -0.6f;
        iconPlace.y = 0.25f;
        iconShift = 0.0f;
        break;
    case AwardMessageDef::ICON_ON_FIRST_LETTER:
        iconPlace.x = -0.5f;
        iconPlace.y = 0.0f;
        iconShift = 18.0f;
        break;
    }
    CHudSprite *spr = (CHudSprite *)icon->dict->Alloc((int)root, icon->textPool);
    icon->titleSprite = spr;
    spr->SetPromptText(g_graphicsManager.m_font, pos, &pivot, &colour, def->colourStyle, 2, def->stages, krTitleTextHeight, title, 0, maxWidth);
    }
    CHudSprite *titleSpr = (CHudSprite *)icon->titleSprite;
    icon->width = titleSpr->size.x;
    icon->height = titleSpr->size.y;
    icon->base = titleSpr->pos + *(CVec2 *)&icon->width * 0.5f;    // width and height as one vector, here and below
    // The icon beside it.
    if (iconTexture) {
        CVec2 offset = *(CVec2 *)&icon->width * iconPlace;
        CVec2 centre = offset + icon->base;
        centre.x = centre.x + iconShift;
        CAwardIcon *pip = (CAwardIcon *)icon->dict->Alloc((int)root, icon->iconPool);
        icon->iconSprite = pip;
        pip->Setup(&centre, extra, iconTexture, struckOut);
        CHudSprite *iconSpr = (CHudSprite *)icon->iconSprite;
        icon->extent = iconSpr->size;
        CVec2 half = icon->extent * 0.5f;
        icon->center = iconSpr->pos + half;
    }
    // How it comes, stays and goes.
    switch (def->stages) {
    case AwardMessageDef::COMES_NOT:
        icon->stage[0] = 0;
        icon->stage[1] = 0;
        icon->stage[2] = 0;
        icon->state = AWARDSTAGE_DONE;
        break;
    case AwardMessageDef::COMES_SPINNING:
        icon->stage[0] = AwardMessageSpinIn;
        icon->stage[1] = AwardMessageRunning;
        if (def->type == AwardMessageDef::ICON_STAR)
            icon->stage[2] = AwardMessageBurstOut;
        else
            icon->stage[2] = AwardMessageSquashOut;
        if (def->flags & AwardMessageDef::STAYS_LONGER)
            icon->duration = krIconSpiralTime + krSpinLongHoldTime;
        else
            icon->duration = krIconSpiralTime + krSpinShortHoldTime;
        icon->state = AWARDSTAGE_IN;
        break;
    case AwardMessageDef::COMES_SLIDING:
        icon->stage[0] = AwardMessageSlideIn;
        icon->stage[1] = AwardMessageRunning;
        icon->stage[2] = AwardMessageFadeOut;
        if (def->flags & AwardMessageDef::STAYS_LONGER)
            icon->duration = krPlateEnd + krSlideLongHoldTime;
        else
            icon->duration = krPlateEnd + krSlideShortHoldTime;
        icon->state = AWARDSTAGE_IN;
        break;
    }
    icon->time = 0.0f;
    icon->score = points;
}

// FUNCTION: 0x00056120 ?Advance@CB3HUDPrimaryMessageHandler@@QAEXM@Z
// Per-frame step: runs the current stage (in, stay, out) and goes on to the next when it says that it has ended.
void CB3HUDPrimaryMessageHandler::Advance(float dt)
{
    if (state == AWARDSTAGE_DONE)
        return;
    time = dt + time;
    switch (state) {
    case AWARDSTAGE_IN:
        if (stage[0](this))
            return;
        state = AWARDSTAGE_STAY;
    case AWARDSTAGE_STAY:
        if (stage[1](this))
            return;
        state = AWARDSTAGE_OUT;
    case AWARDSTAGE_OUT:
        if (stage[2](this))
            return;
        state = AWARDSTAGE_DONE;
        Free();
    }
}

// FUNCTION: 0x000561a0 ?Free@CB3HUDPrimaryMessageHandler@@QAEXXZ
// Ends the message at once and gives its sprites back.
void CB3HUDPrimaryMessageHandler::Free()
{
    if (titleSprite) {
        dict->Free(textPool, titleSprite);
        titleSprite = 0;
    }
    if (pointsSprite) {
        dict->Free(textPool, pointsSprite);
        pointsSprite = 0;
    }
    if (iconSprite) {
        dict->Free(iconPool, iconSprite);
        iconSprite = 0;
    }
    state = AWARDSTAGE_DONE;
}

// FUNCTION: 0x00056200 ?CreateScoreObject@CB3HUDPrimaryMessageHandler@@QAEXH@Z
// Writes the score as digits and creates its text sprite to the right of the title.
void CB3HUDPrimaryMessageHandler::CreateScoreObject(int score)
{
    CONV_STACK_THIS();
    wchar_t *out = text;
    int      div = 10;
    if (score >= div) {
        do
            div = div * 10;
        while (div <= score);
    }
    do {
        div = div / 10;
        int digit = score / div;
        *out++ = (wchar_t)(L'0' + digit);
        score -= digit * div;
    } while (div > 1);
    *out = 0;
    CVec2 anchor = base;
    int parent = (int)((CHudSprite *)titleSprite)->parent;
    anchor.x = width * 0.5f + anchor.x + krScoreTextGap;
    CHudSprite *spr = (CHudSprite *)dict->Alloc(parent, textPool);
    pointsSprite = spr;
    CVec2 pivot(0.0f, 0.5f);
    // 0x1C1B20: the 2D library's SetupFontText (the same sprite type as CHudSprite).
    ((CFeSpriteDef *)spr)->SetupFontText(krScoreTextHeight, g_graphicsManager.m_font, &anchor, &pivot, &g_hudManager.textColour, (const unsigned short *)text, (PFN_FeSpriteDraw)AwardScoreDraw);
    CAwardText *t = (CAwardText *)spr;
    t->flash = 0.0f;
    t->scale = 1.0f;
}

CVec4 SinCosVec2(float a, float b);     // 0x000486E0 (src/render/hudboostbar.cpp)

// FUNCTION: 0x00056300 ?AwardMessageSpinIn@@YA_NPAUCB3HUDPrimaryMessageHandler@@@Z
// First stage of most awards: the title fades in and turns upright, and shakes about its place for 0.7 s (a sine of its own for x and
// y, 10 pixels wide at first and then less and less), while the icons make their own entrance, and the points fade in from half a
// second on. Runs until 1.5 s.
bool AwardMessageSpinIn(CB3HUDPrimaryMessageHandler *icon)
{
    // ONLY-MATCHING: these have names instead of being literals, and the names must stay inside the function.
    static const float kSpinRiseRate = 4.0f;            // 1 / 0.25
    static const float kSpinFull = 1.0f;
    static const float kSpinFadeRate = 5.0f;            // 1 / 0.2
    static const float kSpinPlateRate = 0.6666667f;     // 1 / 1.5
    static const float kSpinSpiralRate = 14.285714f;    // 10 / 0.7
    static const float kSpinAngleX = 53.4070778f;       // 17 pi (0x3B20E0)
    static const float kSpinAngleY = 59.6902618f;       // 19 pi (0x3B20E4)
    static const float kSpinScoreEnd = 0.75f;
    float t = icon->time;
    float angle = 0.0f;                     // the title turns back by 216 degrees in the first quarter of a second
    if (t < krSpinRiseTime) {
        angle = krSpinAngle * kSpinRiseRate;
        angle *= krSpinRiseTime - t;
    }
    CAwardSprite *front = (CAwardSprite *)icon->titleSprite;
    front->progress = angle;
    float fade = kSpinFull;
    if (t < krSpinFadeTime)
        fade = t * kSpinFadeRate;
    CVec4 c;
    front = (CAwardSprite *)icon->titleSprite;
    c = front->colour;
    c.w = fade;
    front->colour = c;
    CAwardSprite *back = (CAwardSprite *)icon->iconSprite;
    if (back) {
        float scale = kSpinFull;
        if (t < krPlateGrowTime)
            scale = t * kSpinPlateRate;
        back->time = scale;
    }
    CVec2 pos = icon->base - *(CVec2 *)&icon->width * krSpinScoreStart;       // half of width and height: the constant is just another 0.5
    if (t < krSpiralTime) {
        CVec4 sc;
        sc = SinCosVec2(t * kSpinAngleX, t * kSpinAngleY);
        float k = (krSpiralTime - t) * kSpinSpiralRate;
        sc = sc * k;
        pos.x += sc.x;
        pos.y += sc.z;
    }
    ((CAwardSprite *)icon->titleSprite)->pos = pos;
    if (icon->score && t > krSpinScoreStart) {
        if (!icon->pointsSprite)
            icon->CreateScoreObject(icon->score);
        float f = kSpinFull;
        if (t < kSpinScoreEnd)
            f = (t - krSpinScoreStart) * kSpinRiseRate;
        CAwardSprite *text = (CAwardSprite *)icon->pointsSprite;
        c = text->colour;
        c.w = f;
        text->colour = c;
    }
    if (icon->time >= krIconSpiralTime)
        return false;
    return true;
}

// FUNCTION: 0x00056550
// Second stage: nothing moves until the message's time is up.
bool AwardMessageRunning(CB3HUDPrimaryMessageHandler *icon)
{
    if (icon->duration <= icon->time)
        return false;
    return true;
}

// FUNCTION: 0x00056570 AwardMessageSquashOut
// Last stage of most awards: the points flash and fade within half a second and are freed; then title and icon stretch for a
// moment and are squashed to a line, the title turning white. Their height jumps to 1.225 times at the start of that, and from a third
// to a tenth at its end: the line for scale.y counts from krBurstTotal, 0.05 s after the end of its own 0.2 s. Surely a slip.
bool AwardMessageSquashOut(CB3HUDPrimaryMessageHandler *icon)
{
    CVec4 c;
    CVec2 size;
    float d = icon->time - icon->duration;
    if (d > krSquashFrom) {
        CVec2 scale;                    // must be one vector, not two floats
        float ramp;
        float stretchEnd = krSquashFrom + krSquashFlashTime;
        if (stretchEnd > d) {
            scale.x = (d - krSquashFrom) * 23.3333359f + 1.0f;  // 1.4 / 0.06 (0x3B1AB8; 23.333334f would be another float)
            ramp = 0.0f;
        } else {
            float rem = krBurstTotal - d;
            float inv = 1.0f / (krBurstTotal - stretchEnd);
            scale.x = rem * (inv * 2.0f) + krSquashWidthEnd;
            ramp = (d - stretchEnd) * inv;
            if (ramp > 1.0f)
                ramp = 1.0f;
        }
        ((CAwardSprite *)icon->titleSprite)->whiteness = (unsigned char)(int)(ramp * 255.99f);
        if (krSquashFrom + krSquashStretchTime > d)
            scale.y = (krBurstTotal - d) * 4.5f + krSquashHeightEnd;
        else
            scale.y = krSquashHeightEnd;
        size = CVec2(icon->width * scale.x, icon->height * scale.y);
        CVec2 half = size * 0.5f;
        CVec2 pos = icon->base - half;
        ((CAwardSprite *)icon->titleSprite)->pos = pos;
        ((CAwardSprite *)icon->titleSprite)->size = size;
        if (icon->iconSprite) {
            size = CVec2(icon->extent.x * scale.x, icon->extent.y * scale.y);
            CVec2 half2 = size * 0.5f;
            CVec2 pos2 = icon->center - half2;
            ((CAwardSprite *)icon->iconSprite)->pos = pos2;
            ((CAwardSprite *)icon->iconSprite)->size = size;
        }
    }
    if (icon->pointsSprite) {
        float flash, scale;
        if (d > 0.25f) {
            flash = 0.0f;
            scale = 1.0f;
        } else {
            float share = d * 4.0f;
            flash = 1.0f - share;
            scale = share * 2.0f + 1.0f;
        }
        CAwardText *text = (CAwardText *)icon->pointsSprite;
        text->scale = scale;
        text->flash = flash;
        if (d > krScoreOutEnd) {
            float end = krScoreOutEnd + 0.25f;
            if (end > d) {
                CAwardSprite *spr = (CAwardSprite *)icon->pointsSprite;
                c = spr->colour;
                c.w = (end - d) * 4.0f;
                spr->colour = c;
            } else {
                icon->dict->Free(icon->textPool, icon->pointsSprite);
                icon->pointsSprite = 0;
            }
        }
    }
    if (d >= krBurstTotal)
        return false;
    return true;
}

// FUNCTION: 0x000568a0
// Last stage of the boost skills (DRIFT, AIR ..): the points go as in AwardMessageSquashOut; from half a second on title and icon
// grow by a quarter while they fade out.
bool AwardMessageBurstOut(CB3HUDPrimaryMessageHandler *icon)
{
    CVec4 c;
    CVec2 size;
    float d = icon->time - icon->duration;
    if (d > krSquashFrom) {
        float share = (d - krSquashFrom) * 4.0f;
        float grown = share * share;
        float scale = grown * 0.25f + 1.0f;
        float fade = 1.0f - grown;
        size = *(CVec2 *)&icon->width * scale;
        CVec2 half = size * 0.5f;
        CVec2 pos = icon->base - half;
        ((CAwardSprite *)icon->titleSprite)->pos = pos;
        ((CAwardSprite *)icon->titleSprite)->size = size;
        CAwardSprite *front = (CAwardSprite *)icon->titleSprite;
        c = front->colour;
        c.w = fade;
        front->colour = c;
        if (icon->iconSprite) {
            size = icon->extent * scale;
            CVec2 half2 = size * 0.5f;
            CVec2 pos2 = icon->center - half2;
            ((CAwardSprite *)icon->iconSprite)->pos = pos2;
            ((CAwardSprite *)icon->iconSprite)->size = size;
            CAwardSprite *back = (CAwardSprite *)icon->iconSprite;
            c = back->colour;
            c.w = fade;
            back->colour = c;
        }
    }
    if (icon->pointsSprite) {
        float flash, scale;
        if (d > 0.25f) {
            flash = 0.0f;
            scale = 1.0f;
        } else {
            float share = d * 4.0f;
            flash = 1.0f - share;
            scale = share * 2.0f + 1.0f;
        }
        CAwardText *text = (CAwardText *)icon->pointsSprite;
        text->scale = scale;
        text->flash = flash;
        if (d > krScoreOutEnd) {
            float end = krScoreOutEnd + 0.25f;
            if (end > d) {
                CAwardSprite *spr = (CAwardSprite *)icon->pointsSprite;
                c = spr->colour;
                c.w = (end - d) * 4.0f;
                spr->colour = c;
            } else {
                icon->dict->Free(icon->textPool, icon->pointsSprite);
                icon->pointsSprite = 0;
            }
        }
    }
    if (d >= krBurstTotal)
        return false;
    return true;
}

// FUNCTION: 0x00056b30
// First stage of bad news and crashes: the icon pops in (to 1.5 times its size and back) while the title comes letter by letter
// (PROMPTTYPE_ARRIVING) within 0.75 s.
bool AwardMessageSlideIn(CB3HUDPrimaryMessageHandler *icon)
{
    CVec4 c;
    float t = icon->time;
    if (icon->iconSprite) {
        CAwardSprite *back = (CAwardSprite *)icon->iconSprite;
        back->time = 1.0f;
        float alpha = 1.0f;
        float scale = 1.0f;
        if (t < krSlideBackFadeTime) {
            alpha = t * 3.0303030f;
            if (t < krPopInEnd)
                scale = (1.5f / krPopInEnd) * t;
            else {
                float slope = -0.5f / (krSlideBackFadeTime - krPopInEnd);
                scale = slope * (t - krPopInEnd) + 1.5f;
            }
        }
        back = (CAwardSprite *)icon->iconSprite;
        c = back->colour;
        c.w = alpha;
        back->colour = c;
        CVec2 size = icon->extent * scale;
        CVec2 half = size * 0.5f;
        CVec2 pos = icon->center - half;
        ((CAwardSprite *)icon->iconSprite)->pos = pos;
        ((CAwardSprite *)icon->iconSprite)->size = size;
    }
    float fade = 1.0f;
    if (t < kTwentieth)
        fade = t * 20.0f;       // must be a literal, not kTwenty
    CAwardSprite *front = (CAwardSprite *)icon->titleSprite;
    c = front->colour;
    c.w = fade;
    front->colour = c;
    float grow = 1.0f;
    if (t < 0.75f)
        grow = t * 1.3333334f;
    ((CAwardSprite *)icon->titleSprite)->progress = grow;
    if (t >= krPlateEnd)
        return false;
    return true;
}

// FUNCTION: 0x00056cf0
// Last stage of an award that slid in: the title dissolves within a second (it changes to the draw callback for that), the icon
// fades out from 0.25 to 0.65 s.
bool AwardMessageFadeOut(CB3HUDPrimaryMessageHandler *icon)
{
    CAwardSprite *spr = (CAwardSprite *)icon->titleSprite;
    float t = icon->time - icon->duration;
    if (spr->type != PROMPTTYPE_DISSOLVING) {
        spr->type = PROMPTTYPE_DISSOLVING;
        spr->progress = 1.0f;
        __m128 keep = _mm_load_ps(&spr->colour.x);      // a self-copy of the colour: only an explicit load/store
        _mm_store_ps(&spr->colour.x, keep);             // keeps its place after the stores above
        spr->draw = PromptDrawDissolving;
    }
    spr->progress = 1.0f - t;
    CAwardSprite *back = (CAwardSprite *)icon->iconSprite;
    if (back && t > krFadeOutBackStart) {
        if (t < 0.65f) {
            CVec4 c;
            c = back->colour;
            c.w = (0.65f - t) * 2.5f;
            back->colour = c;
        } else {
            icon->dict->Free(icon->iconPool, icon->iconSprite);
            icon->iconSprite = 0;
        }
    }
    if (t >= 1.0f)
        return false;
    return true;
}
