// The "EA Trax" now-playing panel (include/render/eatrax.h): when a song starts, a strip with the
// artist, title and album opens at the bottom of the screen, stays for a while and closes again. It does not move: a disc with the
// logo grows, a bar grows out of it to the right, and the text fades in; it closes by the same steps backwards.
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
#include "core/byval.h"
#include "core/maths.h"
#include "game/input.h"              // g_timeNow
#include "render/eatrax.h"
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory: do not rename
// or move them alone. Most are places in the panel, as shares of its size, and in its texture.
const float krPanelX         = 26.0f;
const float krPanelY         = 400.0f;
const float krPanelWidth     = 330.0f;
const float krPanelHeight    = 64.0f;
const float krBadgeLeftU     = 0.0078125f;                              // the logo in the panel's texture (128 x 64)
const float krBadgeRightU    = 0.3984375f;
const float krBadgeTopV      = 0.109375f;
const float krBadgeBottomV   = 0.890625f;
const float krDiscLeftU      = 0.4296875f;                              // the disc: half of it, mirrored
const float krDiscCentreU    = 0.671875f;
const float krDiscTopV       = 0.015625f;
const float krDiscBottomV    = 0.984375f;
const float krBarLeftU       = 0.6796875f;                              // the bar, its cap and the end piece
const float krCapLeftU       = 0.78125f;
const float krEndLeftU       = 0.83203125f;
const float krEndRightU      = 0.93359375f;
const float krDiscCentreY    = 0.5f;
const float krDiscHalfHeight = 0.5f;
const float krPanelRate      = 1.2f;
const float krDiscTime       = 0.375f;                                  // seconds of the four steps: disc, a pause, bar, text
const float krPauseTime      = 0.375f;
const float krBarTime        = 0.25f;
const float krTextTime       = 0.25f;
const float krTextMargin     = 5.0f;                                    // pixels

// Overshoot coefficients of the pop-in curves (1-a)t^2 + at: peaks of 1.25 and 1.6. The game has them as plain numbers behind guarded (dynamic) start values.
inline float krBarOvershoot() { return 3.618f; }
inline float krBadgeOvershoot() { return 5.1595917f; }
const float krBarFirstEdgeV = krDiscTopV;                               // 0x004D6108 0.015625
const float krPieceEndCoord = krDiscBottomV;                            // 0x004D612C 0.984375
const float krDiscCentreAtX = krPanelHeight * 0.5f / krPanelWidth;      // 0x004D6154 0.0969697
const float krEmblemHalfY = (krBadgeBottomV - krBadgeTopV) / (krDiscBottomV - krDiscTopV) * 0.5f; // 0x004D60D8 0.403226
const float krBadgeHalfSize = krEmblemHalfY * (krPanelHeight / krPanelWidth); // 0x004D6148 0.0782014 square on the screen
const float krDiscRadius = krPanelHeight * 0.5f / krPanelWidth;         // 0x004D6104 0.0969697
const float krBarCapWidthShare = (krEndLeftU - krCapLeftU) * 128.0f / 62.0f * (krPanelHeight / krPanelWidth); // 0x004D6114 0.0203324
const float krEndWidthOnPanel = (krEndRightU - krEndLeftU) * 128.0f / 62.0f * (krPanelHeight / krPanelWidth); // 0x004D60E8 0.0406647
const float krBarWidth = 1.0f - krDiscCentreAtX - krEndWidthOnPanel;    // 0x004D60EC 0.862366
const float krTextX = (62.0f + krTextMargin) / krPanelWidth;            // 0x004D60E4 0.20303
const float krLabelLimit = 1.0f - krTextX - krEndWidthOnPanel - krBarCapWidthShare * 0.75f; // 0x004D6130 0.741056
const float krLine1Y = krTextMargin / krPanelHeight;                    // 0x004D6124 0.078125
const float krFirstLineScale = 22.0f / krPanelHeight;                   // 0x004D60F0 0.34375
const float krLine2TopY = 24.0f / krPanelHeight;                        // 0x004D614C 0.375
const float krLine2LetterHeight = 18.0f / krPanelHeight;                // 0x004D6144 0.28125
const float krAlbumNameBaseY = 39.0f / krPanelHeight;                   // 0x004D60F8 0.609375
const float krAlbumSize = 18.0f / krPanelHeight;                        // 0x004D60C4 0.28125
const float krBarBegin = krDiscTime + krPauseTime;                      // 0x004D6134 0.75
const float krTextInFull = krBarBegin + krBarTime;                      // 0x004D6118 1 the bar is there in full and the text begins to show
const float krPanelEnd = krTextInFull + krTextTime;                     // 0x004D60E0 1.25
const float krSwapSlide = krDiscTime + krPauseTime * 0.5f;              // 0x004D6100 0.5625 in the pause: a new song's texts are swapped in here

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
// Where the code below has the same values, it must keep them as numbers.
inline float UnplacedConstants58(float r) { return r * krBadgeLeftU + r * krBadgeRightU + r * krDiscLeftU + r * krDiscCentreU + r * krBarLeftU + r * krDiscCentreY + r * krDiscHalfHeight + r * krPanelRate; }

// FUNCTION: 0x0002de40
// Called once the view has allocated the sprite (0x163B1).
void InitEATraxSprite(CEATraxSprite *spr)
{
    CVec4 white;
    white.x = 1.0f;
    white.y = 1.0f;
    white.z = 1.0f;
    white.w = 1.0f;
    spr->Set(CVec2(krPanelX, krPanelY), CVec2(krPanelWidth, krPanelHeight), white);
    spr->draw = DrawEATrax;
    spr->info.texture = g_hudTextures->Find("EATrax");
    spr->info.lines[0] = NULL;
    spr->info.lines[1] = NULL;
    spr->info.lines[2] = NULL;
    spr->info.slide = 0.0f;
}

// Writes the next vertex of a 2D scratch array and advances the cursor. The local `v` must stay.
static __forceinline void SetV(CVec2 *&cursor, float x, float y)
{
    CVec2 *v = cursor++;
    v->x = x;
    v->y = y;
}

// ONLY-MATCHING: a wrapper for its two parameters: the number of symbols in DrawEATrax decides the order of one product.
static __forceinline CVec2 AddVec2(const CVec2 &a, const CVec2 &b) { return a + b; }

// FUNCTION: 0x0002df00
// The panel's draw callback. `slide` runs from 0 to krPanelEnd (seconds): first the disc grows and the logo pops in,
// overshooting; after a pause (from 0.75) the bar grows to the right with an end piece, and the text fades in last (from 1).
// Must stay: spr->size read through Get(), and each value worked out in front of the vertex that uses it.
void DrawEATrax(CEATraxSprite *spr, CEATraxInfo *info)
{
    float slide = info->slide;
    if (slide <= 0.0f)
        return;

    float logoScale = 1.0f;
    float discScale = 1.0f;
    float textAlpha = 1.0f;
    float barScale = 1.0f;
    if (slide < krPanelEnd) {
        if (slide > krTextInFull) {
            textAlpha = (slide - krTextInFull) * 4.0f;
        } else {
            textAlpha = 0.0f;
            if (slide > krBarBegin) {
                static float s_barOvershoot = krBarOvershoot();
                static float s_barSquare = 1.0f - s_barOvershoot;
                float t = (slide - krBarBegin) * 4.0f;
                float sq = s_barSquare * t * t;
                barScale = sq + s_barOvershoot * t;
            } else {
                barScale = 0.0f;
                if (slide < 0.375f) {
                    if (slide < 0.3f) {
                        static float s_logoOvershoot = krBadgeOvershoot();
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

    CVec2 size;                         // the logo's full size, later the text's (must stay one local)
    CVec2 centre;
    centre = CVec2(Get(spr->size.x) * krDiscCentreAtX, Get(spr->size.y) * 0.5f);
    CVec2 *corner = g_2dCorners;
    CVec2 *uv = g_2dUVs;
    float barWidth = Get(spr->size.x) * krBarWidth * barScale;
    float x = centre.x;
    if (barWidth > 0.0f) {
        float segWidth = Get(spr->size.x) * krBarCapWidthShare;
        if (barWidth > segWidth) {
            SetV(corner, x, 0.0f);
            // The game reads the file's eight texture coordinates (0x003865E0-0x00386608) by name; here they must stay
            // numbers for now.
            SetV(uv, 0.6796875f, krBarFirstEdgeV);
            x = (barWidth - segWidth) + x;
            SetV(corner, x, Get(spr->size.y));
            SetV(uv, 0.78125f, krPieceEndCoord);
        } else {
            segWidth = barWidth;
        }
        SetV(corner, x, 0.0f);
        SetV(uv, 0.78125f, krBarFirstEdgeV);
        x = segWidth + x;
        SetV(corner, x, Get(spr->size.y));
        SetV(uv, 0.83203125f, krPieceEndCoord);
    }
    if (discScale > 0.5f) {
        float end = MaxF(x, (discScale * discScale - 0.125f) * (krDiscRadius * 0.98f) * Get(spr->size.x) + centre.x);
        float endWidth = Get(spr->size.x) * krEndWidthOnPanel;
        SetV(corner, end, 0.0f);
        SetV(uv, 0.83203125f, krBarFirstEdgeV);
        SetV(corner, end + endWidth, Get(spr->size.y));
        SetV(uv, 0.93359375f, krPieceEndCoord);
    }
    if (discScale > 0.0f) {
        CVec2 r;
        r = CVec2(Get(spr->size.x) * krDiscRadius, Get(spr->size.y) * 0.5f);
        r = r * discScale;
        *corner++ = centre - r;
        SetV(uv, 0.4296875f, 0.015625f);
        float midY = centre.y;
        SetV(corner, centre.x, r.y + midY);
        SetV(uv, 0.671875f, 0.984375f);
        float radiusY = r.y;
        SetV(corner, centre.x, centre.y - radiusY);
        SetV(uv, 0.671875f, 0.984375f);
        *corner++ = AddVec2(r, centre);
        SetV(uv, 0.4296875f, 0.015625f);
    }
    if (logoScale > 0.0f) {
        size = spr->size * CVec2(krBadgeHalfSize, krEmblemHalfY);
        CVec2 r;
        r = size * logoScale;
        *corner++ = centre - r;
        uv[0].Set(0.0078125f, 0.109375f);
        *corner++ = AddVec2(r, centre);
        uv[1].Set(0.3984375f, 0.890625f);
        uv += 2;
    }
    Set2DTexture(info->texture);
    Draw2DRects((const C2DColour *)&spr->colour, &spr->pos, g_2dCorners, (corner - g_2dCorners) / 2, g_2dUVs);

    if (textAlpha > 0.0f) {
        CFont *font = g_graphicsManager.m_font;
        size.x = Get(spr->size.x) * 0.23272729f;
        size.y = Get(spr->size.y);
        float maxWidth = Get(spr->size.x) * krLabelLimit;
        CVec4 colour;
        colour.v = _mm_setzero_ps();
        colour.w = spr->colour.w * textAlpha;
        Set2DTexture(font->texture);
        CVec2 pos;
        pos = CVec2(krTextX, krLine1Y) * spr->size + spr->pos;
        {
            CVec2 scale = size * krFirstLineScale;
            DrawFontText(&scale, font, (const C2DColour *)&colour, &pos, info->lines[0], maxWidth);
        }
        pos.y = (krLine2TopY - krLine1Y) * Get(spr->size.y) + pos.y;
        {
            CVec2 scale = size * krLine2LetterHeight;
            DrawFontText(&scale, font, (const C2DColour *)&colour, &pos, info->lines[1], maxWidth);
        }
        pos.y = (krAlbumNameBaseY - krLine2TopY) * Get(spr->size.y) + pos.y;
        {
            CVec2 scale = size * krAlbumSize;
            DrawFontText(&scale, font, (const C2DColour *)&colour, &pos, info->lines[2], maxWidth);
        }
    }
}

// FUNCTION: 0x0002e7a0
// Draws one line of text at `pos`, squeezed horizontally to fit `maxWidth`. `scale` times the font's texSize is
// the size on the screen, in pixels, of one unit of the glyphs' measures.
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
        Draw2DRects(colour, pos, g_2dCorners, (corner - g_2dCorners) / 2, g_2dUVs);
}

// FUNCTION: 0x0002ea40
// Moves `slide` with the time: back to 0 (closing) when the texts are cleared, by the music player or at the end of the timer; on to
// krPanelEnd (opening) while they are shown; and first back to the swap point when the song changes while the panel is visible.
void CB3EATraxDisplay::Update()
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
        if (info.slide > krSwapSlide) {
            info.slide -= dt;
            if (info.slide < krSwapSlide)
                info.slide = krSwapSlide;
        }
        if (info.slide <= krSwapSlide) {
            info.lines[1] = m_title;
            info.lines[0] = m_artist;
            info.lines[2] = m_album;
        }
    } else if (m_title != NULL) {
        if (info.slide < 0.0f)
            info.slide = 0.0f;
        info.slide += dt;
        if (info.slide > krPanelEnd)
            info.slide = krPanelEnd;
    }
}

// FUNCTION: 0x0002eb50
// The view's scale follows the safe area of the current screen mode (640x480 units). `size` must stay a named local.
void CB3EATraxDisplay::Render()
{
    Update();
    if (m_sprite->info.slide != 0.0f) {
        CVec2 size((float)(g_graphicsManager.m_displayWidth - g_graphicsManager.m_safeAreaLeft - g_graphicsManager.m_safeAreaRight) * (1.0f / 640.0f),
                   (float)(g_graphicsManager.m_displayHeight - 2 * g_graphicsManager.m_safeAreaTop) * (1.0f / 480.0f));
        root->size = size;
        CSpriteView::Render(0, numPools);
    }
}

// The display and the memory it is built in.
extern char g_eaTraxMem[];
char g_eaTraxMem[240];                                   // 0x0045B9E0
CB3EATraxDisplay g_eaTraxDisplay;                        // 0x0045BAD0
