// eatrax (config/tu_split.csv tu 57, 0x2DE40-0x2EB50 + 0x2EB50-0x2EBDA, .CRT$XCU segment 51).
// The "EA Trax" now-playing panel (include/render/eatrax.h): when a song starts, a strip with the
// artist, title and album slides in at the bottom of the screen, stays for a while and slides
// away. Split correction: 0x2EB50 (CEATrax::Render, which calls Update) belongs here too; the
// split put it at the start of radialblur.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/maths.h"
#include "game/input.h"              // g_timeNow
#include "render/eatrax.h"

// TU-local constants (dynamically initialised; .CRT$XCU 843-863). Mostly the panel's layout in
// units of its size and UVs in the panel texture. Placeholder names.
static float kTexV0         = 0.015625f;        // 0x004D6108
static float kTexV1         = 0.984375f;        // 0x004D612C
static float kBarLeft       = 0.0969696939f;    // 0x004D6154 (32/330: the disc's centre)
static float kLogoSize      = 0.403225809f;     // 0x004D60D8
static float kLogoSizeX     = kLogoSize * 0.193939388f;         // 0x004D6148 (64/330: square)
static float kDiscRadius    = 0.0969696939f;    // 0x004D6104
static float kCapWidth      = 0.0203323551f;    // 0x004D6114
static float kEndWidth      = 0.0406647101f;    // 0x004D60E8
static float kBarWidth      = 1.0f - kBarLeft - kEndWidth;      // 0x004D60EC
static float kTextLeft      = 0.203030303f;     // 0x004D60E4
static float kTextWidth     = 1.0f - kTextLeft - kEndWidth - kCapWidth * 0.75f;    // 0x004D6130
static float kLine1Y        = 0.078125f;        // 0x004D6124
static float kLine1Scale    = 0.34375f;         // 0x004D60F0
static float kLine2Y        = 0.375f;           // 0x004D614C
static float kLine2Scale    = 0.28125f;         // 0x004D6144
static float kLine3Y        = 0.609375f;        // 0x004D60F8
static float kLine3Scale    = 0.28125f;         // 0x004D60C4
static float kSlideIn       = 0.75f;            // 0x004D6134
static float kSlideText     = kSlideIn + 0.25f; // 0x004D6118
static float kSlideMax      = kSlideText + 0.25f;   // 0x004D60E0
// Overshoot coefficients of the pop-in curves (1-a)t^2 + at: peaks of 1.25 and 1.6. They are only
// read through function-local statics, which makes those statics guarded (dynamic) initialisers.
const float kBarOvershoot = 3.618f;
const float kLogoOvershoot = 5.1595917f;

static float kSlideSwap     = 0.5625f;          // 0x004D6100

// FUNCTION: 0x0002de40
// Called once the view has allocated the sprite (0x163B1).
void InitEATraxSprite(CEATraxSprite *spr)
{
    CVec4 white;
    white.x = 1.0f;
    white.y = 1.0f;
    white.z = 1.0f;
    white.w = 1.0f;
    spr->Set(CVec2(26.0f, 400.0f), CVec2(330.0f, 64.0f), white);
    spr->draw = DrawEATrax;
    spr->info.texture = g_hudTextures->Find("EATrax");
    spr->info.lines[0] = NULL;
    spr->info.lines[1] = NULL;
    spr->info.lines[2] = NULL;
    spr->info.slide = 0.0f;
}

static inline void SetV(CVec2 *v, float x, float y)
{
    v->x = x;
    v->y = y;
}

// FUNCTION: 0x0002df00  (NONMATCHING: rectangle stores go through a copied pointer (`mov ecx,esi`) in the game; scheduling of the UV/corner stores)
// The panel's draw callback. `slide` runs from 0 to kSlideMax: first a disc pops out (overshooting),
// then the bar grows to the right with an end cap, the logo pops in, and the text fades in last.
void DrawEATrax(CEATraxSprite *spr, CEATraxInfo *info)
{
    float slide = info->slide;
    if (slide > 0.0f) {
        float logoScale = 1.0f;
        float discScale = 1.0f;
        float textAlpha = 1.0f;
        float barScale = 1.0f;
        if (slide < kSlideMax) {
            if (slide > kSlideText) {
                textAlpha = (slide - kSlideText) * 4.0f;
            } else {
                textAlpha = 0.0f;
                if (slide > kSlideIn) {
                    static float s_barOvershoot = kBarOvershoot;
                    static float s_barSquare = 1.0f - s_barOvershoot;
                    float t = (slide - kSlideIn) * 4.0f;
                    float sq = s_barSquare * t * t;
                    barScale = sq + s_barOvershoot * t;
                } else {
                    barScale = 0.0f;
                    if (slide < 0.375f) {
                        if (slide < 0.3f) {
                            static float s_logoOvershoot = kLogoOvershoot;
                            static float s_logoSquare = 1.0f - s_logoOvershoot;
                            float t = slide * 3.3333333f;
                            float sq = s_logoSquare * t * t;
                            logoScale = sq + s_logoOvershoot * t;
                        }
                        discScale = slide * 2.6666667f;
                    }
                }
            }
        }

        CVec2 centre = spr->size * CVec2(kBarLeft, 0.5f);
        float barWidth = spr->size.x * kBarWidth * barScale;
        CVec2 *corner = g_2dCorners;
        CVec2 *uv = g_2dUVs;
        float x = centre.x;
        if (barWidth > 0.0f) {
            float capWidth = spr->size.x * kCapWidth;
            if (barWidth > capWidth) {
                SetV(corner++, x, 0.0f);
                SetV(uv++, 0.6796875f, kTexV0);
                SetV(corner++, barWidth - capWidth + x, spr->size.y);
                SetV(uv++, 0.78125f, kTexV1);
                x = barWidth - capWidth + x;
                barWidth = capWidth;
            }
            SetV(corner++, x, 0.0f);
            SetV(uv++, 0.78125f, kTexV0);
            SetV(corner++, barWidth + x, spr->size.y);
            SetV(uv++, 0.83203125f, kTexV1);
            x = barWidth + x;
        }
        if (discScale > 0.5f) {
            float end = MaxF(x, (discScale * discScale - 0.125f) * (kDiscRadius * 0.98f) * spr->size.x + centre.x);
            corner[0] = CVec2(end, 0.0f);
            uv[0] = CVec2(0.83203125f, kTexV0);
            corner[1] = CVec2(spr->size.x * kEndWidth + end, spr->size.y);
            uv[1] = CVec2(0.93359375f, kTexV1);
            corner += 2;
            uv += 2;
        }
        if (discScale > 0.0f) {
            CVec2 r = CVec2(spr->size.x * kDiscRadius, spr->size.y * 0.5f) * discScale;
            corner[0] = centre - r;
            uv[0] = CVec2(0.4296875f, 0.015625f);
            corner[1] = CVec2(centre.x, r.y + centre.y);
            uv[1] = CVec2(0.671875f, 0.984375f);
            corner[2] = CVec2(centre.x, centre.y - r.y);
            uv[2] = CVec2(0.671875f, 0.984375f);
            corner[3] = r + centre;
            uv[3] = CVec2(0.4296875f, 0.015625f);
            corner += 4;
            uv += 4;
        }
        if (logoScale > 0.0f) {
            CVec2 r = CVec2(kLogoSizeX * spr->size.x, spr->size.y * kLogoSize) * logoScale;
            corner[0] = centre - r;
            uv[0] = CVec2(0.0078125f, 0.109375f);
            corner[1] = r + centre;
            uv[1] = CVec2(0.3984375f, 0.890625f);
            corner += 2;
            uv += 2;
        }
        Set2DTexture(info->texture);
        Draw2DRects(g_2dCorners, (const C2DColour *)&spr->colour, &spr->pos, (corner - g_2dCorners) / 2,
                    g_2dUVs);

        if (textAlpha > 0.0f) {
            CFont *font = g_font;
            CVec2 textSize = CVec2(spr->size.x * 0.23272729f, spr->size.y);
            float maxWidth = spr->size.x * kTextWidth;
            CVec4 colour;
            colour.v = _mm_setzero_ps();
            colour.w = spr->colour.w * textAlpha;
            Set2DTexture(font->texture);
            CVec2 pos = CVec2(spr->size.x * kTextLeft, spr->size.y * kLine1Y) + spr->pos;
            CVec2 scale = textSize * kLine1Scale;
            DrawFontText(&scale, font, (const C2DColour *)&colour, &pos, info->lines[0], maxWidth);
            pos.y = (kLine2Y - kLine1Y) * spr->size.y + pos.y;
            scale = textSize * kLine2Scale;
            DrawFontText(&scale, font, (const C2DColour *)&colour, &pos, info->lines[1], maxWidth);
            pos.y = (kLine3Y - kLine2Y) * spr->size.y + pos.y;
            scale = textSize * kLine3Scale;
            DrawFontText(&scale, font, (const C2DColour *)&colour, &pos, info->lines[2], maxWidth);
        }
    }
}

// FUNCTION: 0x0002e7a0
// Draws one line of text at `pos`, glyphs scaled by `scale` (in texels), squeezed horizontally to
// fit `maxWidth`.
void DrawFontText(const CVec2 *scale, CFont *font, const C2DColour *colour, const CVec2 *pos,
                  const wchar_t *text, float maxWidth)
{
    CVec2 texSize;
    texSize = font->texSize;
    const CVec2 *scale_0 = scale;
    CVec2 size = *scale * texSize;
    CVec2 *corner = g_2dCorners;
    CVec2 *uv = g_2dUVs;
    const wchar_t *p = text;
    float width = font->Find(*p)->advance;
    p++;
    while (*p) {
        const CFontGlyph *tmp0 = font->Find(*p);
        width = tmp0->advance + width;
        p++;
    }
    if (size.x * width > maxWidth)
        size.x = maxWidth / width;
    p = text;
    const CFontGlyph *g = font->Find(*p);
    float x = 0.0f - g->offset.x * size.x;
    while (true) {
        if (g->uv.x >= 0.0f) {
            CVec2 topLeft = g->offset * size + CVec2(x, 0.0f);
            *corner++ = topLeft;
            *uv++ = g->uv;
            *corner++ = topLeft + g->uvSize * size;
            *uv++ = g->uvSize + g->uv;
        }
        p++;
        if (!*p)
            break;
        x = g->advance * size.x + x;
        g = font->Find(*p);
    }
    if (corner > g_2dCorners)
        Draw2DRects(g_2dCorners, colour, pos, (corner - g_2dCorners) / 2, g_2dUVs);
}

// FUNCTION: 0x0002ea40
// Slides the panel: out when the song info is cleared (after the timer runs out), in when it is
// shown, and down to the swap point first when the song changes while it is visible.
void CEATrax::Update()
{
    CEATraxInfo &info = m_sprite->info;
    float now = g_timeNow;
    float dt = MaxF(now - m_lastTime, 0.0f);
    m_lastTime = now;
    m_timer -= dt;
    if (m_timer <= 0.0f) {
        m_title = NULL;
        m_artist = NULL;
        m_album = NULL;
    }
    if (m_title != info.lines[1]) {
        if (m_title == NULL) {
            info.slide -= dt;
            if (info.slide < 0.0f) {
                info.lines[1] = NULL;
                info.lines[0] = NULL;
                info.lines[2] = NULL;
                info.slide = 0.0f;
            }
            return;
        }
        if (info.slide > kSlideSwap) {
            info.slide -= dt;
            if (info.slide < kSlideSwap)
                info.slide = kSlideSwap;
        }
        if (info.slide <= kSlideSwap) {
            info.lines[1] = m_title;
            info.lines[0] = m_artist;
            info.lines[2] = m_album;
        }
    } else if (m_title != NULL) {
        if (info.slide < 0.0f)
            info.slide = 0.0f;
        info.slide += dt;
        if (info.slide > kSlideMax)
            info.slide = kSlideMax;
    }
}

// FUNCTION: 0x0002eb50
// The view's scale follows the safe area of the current screen mode (640x480 units). The named CVec2
// local (not a temporary) is what gives the EBP frame without `and esp` under an aligned caller (R7b).
void CEATrax::Render()
{
    Update();
    if (m_sprite->info.slide != 0.0f) {
        CVec2 size((float)(g_screenWidth - g_safeAreaLeft - g_safeAreaRight) * (1.0f / 640.0f),
                   (float)(g_screenHeight - 2 * g_safeAreaTop) * (1.0f / 480.0f));
        root->size = size;
        CSpriteView::Render(0, numPools);
    }
}

#ifdef B3_MVP
// MVP only (mvploop16): hud/hudwidget.h's CHudView::Render is CSpriteView::Render 0x1C67D0 under a second
// name (no VA on its declaration, so it trapped). Forwarded here because the two headers' CFonts clash; the
// class is redeclared with just the method (same decorated name). MERGE ITEM: one class.
struct CHudView { void Render(int firstPool, int count); };
void CHudView::Render(int firstPool, int count)
{
    ((CSpriteView *)this)->Render(firstPool, count);
}
#endif
