// eatrax (config/tu_split.csv tu 57, 0x2DE40-0x2EB50 + 0x2EB50-0x2EBDA, .CRT$XCU segment 51).
// The "EA Trax" now-playing panel (include/render/eatrax.h): when a song starts, a strip with the
// artist, title and album slides in at the bottom of the screen, stays for a while and slides
// away. Split correction: 0x2EB50 (CB3EATraxDisplay::Render, which calls Update) belongs here too; the
// split put it at the start of radialblur.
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

// The file's own constants, in the game's order (row 58 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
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
const float krDiscTime       = 0.375f;                                  // seconds of the four steps
const float krBarTime        = 0.375f;
const float krTextTime       = 0.25f;
const float krHoldTime       = 0.25f;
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
const float krBarDone = krDiscTime + krBarTime;                         // 0x004D6134 0.75
const float krTextInFull = krBarDone + krTextTime;                      // 0x004D6118 1
const float krPanelEnd = krTextInFull + krHoldTime;                     // 0x004D60E0 1.25
const float krSwapSlide = krDiscTime + krBarTime * 0.5f;                // 0x004D6100 0.5625 a new song waits for this point

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
// (q8x) Those with a comment or a place in the code above stand there as numbers: the name would change the order of its instructions.
inline float UnplacedConstants58(float r) { return r * krBadgeLeftU + r * krBadgeRightU + r * krDiscLeftU + r * krDiscCentreU + r * krBarLeftU + r * krDiscCentreY + r * krDiscHalfHeight + r * krPanelRate; }

// TU-local constants (dynamically initialised; .CRT$XCU 843-863). Mostly the panel's layout in
// units of its size and UVs in the panel texture. Placeholder names.
// Overshoot coefficients of the pop-in curves (1-a)t^2 + at: peaks of 1.25 and 1.6. They are only
// read through function-local statics, which makes those statics guarded (dynamic) initialisers.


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

// Writes the next vertex of a 2D scratch array and advances the cursor. The game's expansion keeps
// the written element in its own register (`mov ecx,esi; movss [ecx],..; movss [ecx+4],..`).
static __forceinline void SetV(CVec2 *&cursor, float x, float y)
{
    CVec2 *v = cursor++;
    v->x = x;
    v->y = y;
}

// matching (i3b): the wrapper's two reference parameters are counted among DrawEATrax's symbols (see its note).
static __forceinline CVec2 AddVec2(const CVec2 &a, const CVec2 &b) { return a + b; }

// FUNCTION: 0x0002df00  (i3b 13 -> MATCH: every spr->size.x / .y read through the by-value Get() (i2p's find), which gives the operand roles of `end + endWidth` (13 -> 6); then the logo's x product, which loads kLogoSizeX first in the game: only a product through operator*(CVec2, CVec2) can turn round, and which of them does depends on the number of symbols (locals, inline parameters) of the function modulo 8. The logo size as a CVec2 product plus AddVec2 at the two far corners gives the right number; the same product with N dead int locals matches at N = 2, 4 or 3 depending on its form. Older notes: h16b 51 -> 13: one `size` for the logo and the text (they share a slot in the game), the text position in one expression, the SetPalette stand-in opaque. Left: the operand roles of `end + endWidth` (0x2E26D) and kLogoSizeX loaded before size.x (0x2E403); ~45 forms and 285 mutations all 13. h14b 455 -> 51 (~1,200 climber builds): vectors declared, then assigned from CVec2(..), and scaled in place (`r = r * discScale`: the game's stack temporaries); x and the segment width stepped before the vertex that uses them; one scale per text line; the disc's middle y and y radius named right before their vertex, so its two y sums are computed again as in the game (181 -> 51, and the XMM4-XMM7 roles agree); older: w60c 500 unchanged: kTexV0 / kTexV1 copied into locals (`float texV1 = kTexV1;` after centre, `float texV0 = kTexV0;` before the bar test, either or both) 498-500, same XMM numbering (the game loads kTexV1 right after the first centre product and kTexV0 between the barWidth comiss and its jbe; ours loads both before the first compare whatever the declaration point); the game's disc / logo arms use the literals 0.984375 / 0.015625 from the pool ([0x3865F0] / [0x38845C]), as the draft; w53b 609 -> 500 (insns 465 of 487): the game's `mov ecx,esi; movss [ecx],..; movss [ecx+4],..` pointer copy IS reproduced: SetV takes the cursor by reference and writes through a named local, `CVec2 *v = cursor++; v->x = x; v->y = y;` (a by-pointer SetV(corner++, ..) or CVec2::Set stores straight through the cursor register; the named copy keeps its own register, the cursor add sinks past the stores) 609 -> 523; the segment length is a phi of capWidth and barWidth: `float segWidth = capWidth; if (barWidth > capWidth) {cap} else {segWidth = barWidth;}` (the game's cap arm ends with `jmp`, the else arm is `movaps xmm3,xmm0`) 523 -> 500; tried (worse): segWidth = barWidth before the test 512, if/else assigning in both arms 524, placement new in SetV (null tests) 661, an out-of-module SetV body (not expanded, custom convention) 715, `CVec2(kBarLeft, 0.5f) * spr->size` 506; left: xmm numbering (game 0 in xmm7, kTexV1 xmm6, kTexV0 loaded after the first compare into xmm5; ours 0 in xmm5, kTexV0 early in xmm7), the cap arm's store order; older: w49a 683 -> 609 (insns 451 of 487): `if (slide <= 0.0f) return;` (the game's `comiss 0,slide; jae` epilogue jump; the nested `if (slide > 0)` gave `comiss slide,0; jbe`) 683 -> 680; the end-cap arm is four SetV(corner++/uv++) calls like the bar arm (the game adds 8 to the pointer between the two corner stores) 680 -> 648; the disc arm writes `*corner++ = ..` (CVec2 copy through the slot, as the game) with SetV(uv++, ..) for the UVs 648 -> 625; the logo arm `*corner++ = ..` + `uv[i].Set(..)` 625 -> 609 (skeleton diff 257 -> 176). Left: the 36 missing instructions are the game's `mov ecx,esi; movss [ecx],..; movss [ecx+4],..` pointer copy at every SetV (one per call, 12 sites + the uv stores): tried `CVec2::Set` (identical code), a non-inline / __fastcall / `inline __fastcall` SetV (not inlined or no copy), -inlT56 in the driver (no change): the copy is not reproduced by any inline form tried; plus the xmm assignment (the game keeps 0 in xmm7, kTexV1 in xmm6, bar scale xmm5 then kTexV0 loaded after the compare; ours 0 in xmm5, kTexV0 early in xmm7)); rectangle stores go through a copied pointer (`mov ecx,esi`) in the game
// The panel's draw callback. `slide` runs from 0 to kSlideMax: first a disc pops out (overshooting),
// then the bar grows to the right with an end cap, the logo pops in, and the text fades in last.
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
            if (slide > krBarDone) {
                static float s_barOvershoot = krBarOvershoot();
                static float s_barSquare = 1.0f - s_barOvershoot;
                float t = (slide - krBarDone) * 4.0f;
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

    CVec2 size;                         // the logo's full size, later the text's (the game's one slot)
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
            // (q37x) The game reads the file's eight texture coordinates (0x003865E0-0x00386608) by name. Here every pair of them can be read by name, but no
            // larger set that was tried (33 of 219; all eight: 103), so they stay numbers for now.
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
        Draw2DRects(colour, pos, g_2dCorners, (corner - g_2dCorners) / 2, g_2dUVs);
}

// FUNCTION: 0x0002ea40
// Slides the panel: out when the song info is cleared (after the timer runs out), in when it is
// shown, and down to the swap point first when the song changes while it is visible.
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
// The view's scale follows the safe area of the current screen mode (640x480 units). The named CVec2
// local (not a temporary) is what gives the EBP frame without `and esp` under an aligned caller (R7b).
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
// (esc230) hud/hudwidget.h's CHudView::Render is a __forceinline view of CSpriteView::Render now; the MVP
// forwarder that was here is gone.

// (q33x: from game/gameobj.cpp.) The display and the memory it is built in.
extern char g_eaTraxMem[];
char g_eaTraxMem[240];                                   // 0x0045B9E0
CB3EATraxDisplay g_eaTraxDisplay;                        // 0x0045BAD0
