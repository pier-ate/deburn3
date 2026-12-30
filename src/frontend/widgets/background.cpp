// The background of the menus (g_widgetMgr+0x0000): the looping movie in a strip 352 pixels high, a picture that darkens it,
// the bars above and below with soft edges, and a fine pattern over them. Each screen picks a variant (Open's `mode`).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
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
// This file's krLayoutSizeY (0x0056FDE8) has a name of its own because backgroundopen.h, loadingscreen.cpp and
// playvideo.cpp read it too, and have a krLayoutSizeY themselves. The name must stay: it decides the order in memory.
extern const float krBackgroundMenuExtentY;
#define krLayoutSizeY krBackgroundMenuExtentY
#include "core/consts/layout.h"
#include "core/inobject.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"
#include "frontend/scrollbar.h"
#include "frontend/feicons.h"
#include "core/conv.h"

#include "core/vec4init.h"

#include "app/feloader.h"
#include "frontend/fesprite.h"
#include "frontend/femisc.h"

#include "app/feloader.h"
#include "frontend/femisc.h"

// The file's own constants, in the game's order. The names of the derived ones must stay: they decide the order in memory.
#include "core/vec4init.h"
const float krBoxTop        = 64.0f;
const float krBoxHeight     = 352.0f;
const float krBoxLeft       = 0.0f;
const float krPictureHeight = 480.0f;
const float krFadeTime     = 0.4f;
const float krFadeStep      = 0.04f;
const float krBoxFade       = 0.8f;
const float krFadeLimit     = 0.8f;

#include "core/startvalue.h"
#include "render/texrect.h"
const float krFadeRow = StartValue(6.0f);                               // 0x0056FD88 6
const float krBoxLines = krLayoutRows - krFadeRow * 2.0f;               // 0x0056FD50 18
extern const CTexRect kTitleRect(0.0f, 0.0f, krLayoutColumns / 64.0f, 4.0f / 32.0f); // 0x0056FD98
extern const CTexRect kHelpRowArea(0.0f, krBodyRows / 32.0f, krLayoutColumns / 64.0f, (krBodyRows + 4.0f) / 32.0f); // 0x0056FDB0
extern const CTexRect kFadeUpperShadeRegion(0.0f, krBodyTopRow / 32.0f, krLayoutColumns / 64.0f, (krBodyTopRow + 2.0f) / 32.0f); // 0x0056FD30
extern const CTexRect kBottomFadeArea(0.0f, krContentTextRows / 32.0f, krLayoutColumns / 64.0f, (krContentTextRows + 2.0f) / 32.0f); // 0x0056FE08
const CTexRect kBackdropMiddleRect(0.0f, krFadeRow / 32.0f, krLayoutColumns / 64.0f, (krBoxLines + krFadeRow) / 32.0f); // 0x0056FD68
const float krBoxY = krTitleBarHeight + krHelpBarRowHeight;             // 0x0056FD0C 96 (set at 0x2A2960)
const float krBoxSizeY = krLayoutSizeY - krBoxY * 2.0f;                 // 0x0056FD54 288
const float krBoxFullHeightOnScreen = krLayoutSizeY - krTitleBarHeight * 2.0f; // 0x0056FE04 352
const float krInvFadeWindow = 1.0f / krFadeTime;                       // 0x0056FDCC 2.5
const CVec4F kHalfWhite(1.0f, 1.0f, 1.0f, 0.5f);                        // 0x00406670
const CVec4F kFullWhite(1.0f, 1.0f, 1.0f, 1.0f);                        // 0x00406680
const CVec4F kDarkGrey(0.25f, 0.25f, 0.25f, 1.0f);                      // 0x00406690 no reader known, as the next
const CVec2 kLogoPosition(65.0f, 97.0f);                                // 0x004066A0
const CVec2 kLogoSize(512.0f, 192.0f);                                  // 0x004066A8
const CVec2 kLoadingPosition(krMenuTotalWidth * 0.5f, 276.0f);          // 0x004066B0 320
const CVec2 kLoadingPivot(0.5f, 0.5f);                                  // 0x004066B8
const CVec2 kWarningPosition(krMenuTotalWidth * 0.5f, 176.0f);          // 0x004066C0 320
const CVec2 kWarningPivot(0.5f, 0.5f);                                  // 0x004066C8
const CVec2 kWarningSize(128.0f, 128.0f);                               // 0x004066D0

// Never called: it only keeps constants in the file that the game's file has too.
inline float UnplacedConstants284(float r) { return r * krBoxTop + r * krBoxHeight + r * krBoxLeft + r * krPictureHeight + r * krFadeStep + r * krFadeLimit; }
#define g_movieNumber IN_OBJECT(g_game, 0x2d0a8, int *)  // 0x004D4248 (g_frontEnd+0x240): number of the movie; 0x1A = the one behind the menus
#define g_stillPictureTexture IN_OBJECT(g_carSlots, 0x700, CGtTexture **)  // 0x00464718

// inline_depth(0) must stay: Open calls CVec4's operator= (0x116A0).
#pragma inline_depth(0)
static __forceinline void CopyTint(CVec4 &dst, const CVec4 &src)
{
    dst = src;
}
#pragma inline_depth()

// FUNCTION: 0x000b9620 ?Open@CB3BackgroundComponent@@
// Opens the background in the style `mode` (STYLE_). Each case must build its own vectors.
bool CB3BackgroundComponent::Open(int mode)
{
    CONV_STACK_THIS();
    CONV_STACK(mode);
    int layer = m_layer;
    int borderLayer = m_layer + 1;
    int patternLayer = m_layer + 2;
    // BeginOpen (frontend/widgetmgr.h) written out: here the layers must be read through `this`.
    CFeWidget::Prepare();
    int texId = g_frontEndShared.m_spritePool.m_rootNode;
    m_style = (char)mode;
    m_loadingShown = g_frontEndShared.m_loading;
    m_fade = -1.0f;
    m_fadeTime = -1.0f;
    m_68 = false;
    g_frontEndShared.m_spritePool.m_layers[patternLayer].mode = 16;
    g_frontEndShared.m_spritePool.m_layers[borderLayer].mode = 8;
    switch (mode) {
    case STYLE_BLACK:
    case STYLE_LOADING_SCREEN: {
        m_picture = g_frontEndShared.m_spritePool.Alloc(texId, layer);
        CVec2 size(krMenuTotalWidth, krLayoutSizeY);
        CVec2 pivot(0.0f, 0.0f);
        CVec2 anchor(0.0f, 0.0f);
        m_picture->SetupRect(&anchor, &pivot, &size, &g_frontEndShared.m_black);
        return true;
    }
    case STYLE_MOVIE: {
        // the movie when it is open already, else a black strip until UpdateFrame has opened it
        m_picture = g_frontEndShared.m_spritePool.Alloc(texId, layer);
        g_movieNumber = FEMOVIE_MENU_BACKGROUND;
        CopyTint(m_movieColour, g_frontEndShared.m_white);
        if (g_movieState == MOVIESTATE_DONE) {
            CVec2 size(krMenuTotalWidth, krBoxHeight);
            CVec2 pivot(0.0f, 0.0f);
            CVec2 anchor(0.0f, 64.0f);
            SetupMovieSprite(m_picture, &anchor, &m_movieColour, &pivot, &size, &g_frontEnd.m_movie);
        } else {
            m_movieStarted = false;
            m_movieLoaded = false;
            m_movieBoxPending = true;
            CVec2 size(krMenuTotalWidth, krBoxHeight);
            CVec2 pivot(0.0f, 0.0f);
            CVec2 anchor(0.0f, 64.0f);
            m_picture->SetupRect(&anchor, &pivot, &size, &g_frontEndShared.m_black);
        }
        FadeTo(-1.0f);
        LayPattern();
        return true;
    }
    case STYLE_DARK_MOVIE: {
        // the same, after closing another movie, and with the dark picture over it
        m_picture = g_frontEndShared.m_spritePool.Alloc(texId, layer);
        if (g_movieNumber != FEMOVIE_MENU_BACKGROUND) {
            g_frontEnd.CloseMovie();
            g_movieNumber = FEMOVIE_MENU_BACKGROUND;
        }
        CopyTint(m_movieColour, g_frontEndShared.m_white);
        if (g_movieState == MOVIESTATE_DONE) {
            CVec2 size(krMenuTotalWidth, krBoxHeight);
            CVec2 pivot(0.0f, 0.0f);
            CVec2 anchor(0.0f, 64.0f);
            SetupMovieSprite(m_picture, &anchor, &m_movieColour, &pivot, &size, &g_frontEnd.m_movie);
        } else {
            m_movieStarted = false;
            m_movieLoaded = false;
            m_movieBoxPending = true;
            CVec2 size(krMenuTotalWidth, krBoxHeight);
            CVec2 pivot(0.0f, 0.0f);
            CVec2 anchor(0.0f, 64.0f);
            m_picture->SetupRect(&anchor, &pivot, &size, &g_frontEndShared.m_black);
        }
        FadeTo(krBoxFade);
        LayPattern();
        return true;
    }
    case STYLE_FADING_MOVIE: {
        m_movieStarted = true;
        m_movieLoaded = true;
        m_fade = 0.0f;
        m_picture = g_frontEndShared.m_spritePool.Alloc(texId, layer);
        CVec2 size(krMenuTotalWidth, krBoxHeight);
        CVec2 pivot(0.0f, 0.0f);
        CVec2 anchor(0.0f, 64.0f);
        SetupMovieSprite(m_picture, &anchor, &g_frontEndShared.m_white, &pivot, &size, &g_frontEnd.m_movie);
        FadeTo(-1.0f);
        LayPattern();
        return true;
    }
    case STYLE_FULL_MOVIE: {
        m_picture = g_frontEndShared.m_spritePool.Alloc(texId, layer);
        {
            CVec2 size(krMenuTotalWidth, 480.0f);
            CVec2 pivot(0.0f, 0.0f);
            CVec2 anchor(0.0f, 0.0f);
            SetupMovieSprite(m_picture, &anchor, &g_frontEndShared.m_white, &pivot, &size, &g_frontEnd.m_movie);
        }
        CFeSprite *mark = (CFeSprite *)g_frontEndShared.m_spritePool.Alloc(texId, patternLayer);
        m_pattern[0] = (CFeSpriteDef *)mark;
        {
            // a sprite one cannot see (alpha 0); must be a block of its own
            CVec4 colour;
            colour.x = 0.0f;
            colour.y = 0.0f;
            colour.z = 0.0f;
            colour.w = 0.0f;
            CVec2 size(10.0f, 10.0f);
            CVec2 pivot(0.0f, 0.0f);
            CVec2 anchor(0.0f, 0.0f);
            mark->SetImage(&anchor, &pivot, &size, &colour, g_backdropTexture, &g_iconRects[0].uv0, &g_iconRects[0].uv1, 0);   // from 0x5576B0
        }
        return true;
    }
    case STYLE_STILL_PICTURE: {
        CFeSprite *spr = (CFeSprite *)g_frontEndShared.m_spritePool.Alloc(texId, layer);
        m_picture = (CFeSpriteDef *)spr;
        CVec2 size(krMenuTotalWidth, 384.0f);
        CVec2 pivot(0.0f, 0.0f);
        CVec2 anchor(0.0f, 64.0f);
        spr->SetImage(&anchor, &pivot, &size, &g_frontEndShared.m_white, g_stillPictureTexture, &g_iconRects[0].uv0,
                      &g_iconRects[0].uv1, 0);
        break;
    }
    case STYLE_LOADING:
        if (!m_loadingShown)
            return true;
        // fall through
    case STYLE_PATTERN:
    default:
        Start(0);
        LayPattern();
        return true;
    case STYLE_NOTHING:
        return true;
    case STYLE_DARK_MIDDLE:
        if (m_loadingShown) {
            FadeTo(1.0f);
            LayPattern();
            return true;
        }
        FadeTo(0.8f);
        LayPattern();
        return true;
    case STYLE_BARS:
        m_picture = 0;
        CopyTint(m_movieColour, g_frontEndShared.m_white);
        break;
    }
    FadeTo(-1.0f);
    FadePatternTo(-1.0f);
    return true;
}

// FUNCTION: 0x000b9c30
// Covers the whole screen with the tiled background picture, half transparent when `mode` is set. The statements
// that change nothing must stay.
void CB3BackgroundComponent::Start(int mode)
{
    CVec4 colour;
    int texId = g_frontEndShared.m_spritePool.m_rootNode;
    CVec4 base;
    CVec4 unused;
    CFeSprite *spr = (CFeSprite *)g_frontEndShared.m_spritePool.Alloc(texId, m_layer + 1);
    CFeSprite *sameSprite = spr;
    {
        sameSprite = sameSprite;
        {
            m_borders[0] = (CFeSpriteDef *)spr;
            if ((char) mode)
                base = kHalfWhite;
            else
                base = kFullWhite;
            colour = base * g_frontEndShared.m_white;
        }
    }
    CVec2 uv1(krTiledWidthU, krGridHeightV);
    CVec2 uv0(0.0f, 0.0f);
    CVec2 size(krMenuTotalWidth, krLayoutSizeY);
    CVec2 pivot(0.0f, 0.0f);
    CVec2 pos(0.0f, 0.0f);
    spr->SetImage(&pos, &pivot, &size, &colour, g_backdropTexture, &uv0, &uv1, 0);
}


// One of the two bars, as wide as the screen, with its part of the background picture.
static __forceinline void FadeImage(CFeSprite *s, float anchorY, const int *uv, const CVec4 &colour)
{
    int *raw = (int *)s;
    raw[0xC] = (int)g_backdropTexture;
    raw[0xD] = 0;
    raw[8] = uv[0];
    raw[9] = uv[1];
    raw[0xA] = uv[2];
    raw[0xB] = uv[3];
    s->Place(CVec2(0.0f, anchorY), CVec2(0.0f, 0.0f), CVec2(krMenuTotalWidth, krTitleBarHeight), colour,
             (PFN_FeSpriteFn)Draw2DImage);
}

// The soft edge of a bar, fading from alpha f0 to f1 (which stand in place of the texture).
static __forceinline void FadeIcon(CFeSprite *s, float anchorY, float f0, float f1, const int *uv,
                                   const CVec4 &colour, const CVec2 &sz)
{
    ((float *)s)[0xC] = f0;
    ((float *)s)[0xD] = f1;
    int *raw = (int *)s;
    raw[8] = uv[0];
    raw[9] = uv[1];
    raw[0xA] = uv[2];
    raw[0xB] = uv[3];
    s->Place(CVec2(0.0f, anchorY), CVec2(0.0f, 0.0f), sz, colour, (PFN_FeSpriteFn)DrawFeBackgroundQuad);
}
// The first edge must read the height between its two uv pairs and hand it to the second.
static __forceinline float FadeIconSized(CFeSprite *s, float anchorY, float f0, float f1, const int *uv,
                                         const CVec4 &colour)
{
    ((float *)s)[0xC] = f0;
    ((float *)s)[0xD] = f1;
    CVec2 *uvs = (CVec2 *)s->context;
    uvs[0] = ((const CVec2 *)uv)[0];
    float h = krHelpBarRowHeight;
    uvs[1] = ((const CVec2 *)uv)[1];
    s->Place(CVec2(0.0f, anchorY), CVec2(0.0f, 0.0f), CVec2(krMenuTotalWidth, h), colour, (PFN_FeSpriteFn)DrawFeBackgroundQuad);
    return h;
}
static __forceinline void FadeIconSized(float h, CFeSprite *s, float anchorY, float f0, float f1, const int *uv,
                                        const CVec4 &colour)
{
    ((float *)s)[0xC] = f0;
    ((float *)s)[0xD] = f1;
    int *raw = (int *)s;
    raw[8] = uv[0];
    raw[9] = uv[1];
    raw[0xA] = uv[2];
    raw[0xB] = uv[3];
    s->Place(CVec2(0.0f, anchorY), CVec2(0.0f, 0.0f), CVec2(krMenuTotalWidth, h), colour, (PFN_FeSpriteFn)DrawFeBackgroundQuad);
}
static __forceinline void FadeIcon(CFeSprite *s, float anchorY, float f0, float f1, const int *uv,
                                   const CVec4 &colour)
{
    ((float *)s)[0xC] = f0;
    ((float *)s)[0xD] = f1;
    int *raw = (int *)s;
    raw[8] = uv[0];
    raw[9] = uv[1];
    raw[0xA] = uv[2];
    raw[0xB] = uv[3];
    s->Place(CVec2(0.0f, anchorY), CVec2(0.0f, 0.0f), CVec2(krMenuTotalWidth, krHelpBarRowHeight), colour,
             (PFN_FeSpriteFn)DrawFeBackgroundQuad);
}

// FUNCTION: 0x000b9d10 ?FadeTo@CB3BackgroundComponent@@QAEXM@Z
// Lays out the bars (m_borders[0], [3]), their soft edges ([1], [2]) and the picture over the movie between them ([4]),
// which covers it by `target` (0..1). With target < 0 the picture is left alone and the edges fade to nothing.
void CB3BackgroundComponent::FadeTo(float target)
{
    int layer = m_layer + 1;
    int texId = g_frontEndShared.m_spritePool.m_rootNode;
    if (!m_borders[0]) {
        for (int i = 0; i < 4; i++)
            m_borders[i] = g_frontEndShared.m_spritePool.Alloc(texId, layer);
    }
    if (target < 0.0f) {
        target = 0.0f;
    } else {
        CVec4 tint = g_frontEndShared.m_white;
        tint.w = target;
        if (!m_borders[4])
            m_borders[4] = g_frontEndShared.m_spritePool.Alloc(texId, layer);
        CVec2 size(krMenuTotalWidth, krBoxSizeY);
        CVec2 pivot(0.0f, 0.0f);
        CVec2 pos(0.0f, krBoxY);
        ((CFeSprite *)m_borders[4])->SetImage(&pos, &pivot, &size, &tint, g_backdropTexture, &kBackdropMiddleRect.uv0, &kBackdropMiddleRect.uv1, 0);
    }
    const CVec4 &white = g_frontEndShared.m_white;
    FadeImage((CFeSprite *)m_borders[0], 0.0f, (const int *)&kTitleRect, white);
    FadeImage((CFeSprite *)m_borders[3], krContentOuterHeight, (const int *)&kHelpRowArea, white);
    float h = FadeIconSized((CFeSprite *)m_borders[1], krBodyPosY, 1.0f, target, (const int *)&kFadeUpperShadeRegion, white);
    FadeIconSized(h, (CFeSprite *)m_borders[2], krContentHeight, target, 1.0f, (const int *)&kBottomFadeArea, white);
}


// FUNCTION: 0x000ba100 ?LayPattern@CB3BackgroundComponent@@QAEXXZ
// Lays the fine pattern (g_gridTexture) over the whole screen.
void CB3BackgroundComponent::LayPattern()
{
    int parent = g_frontEndShared.m_spritePool.m_rootNode;
    CFeSprite *spr = (CFeSprite *)g_frontEndShared.m_spritePool.Alloc(parent, m_layer + 2);
    m_pattern[0] = (CFeSpriteDef *)spr;
    float base = krOneOverTilePixels;
    CVec2 uv0(base, base);
    CVec2 uv1(krBackdropColumns - base, krTileMapCellsY - base);
    CVec2 size(krScrollPixelsX, krTileGridSizeY);
    CVec2 pivot(0.0f, 0.0f);
    CVec2 pos(0.0f, 0.0f);
    spr->SetImage(&pos, &pivot, &size, &g_frontEndShared.m_colourF0, g_gridTexture, &uv0, &uv1, 0);
}

// CFeSprite::SetImage with references, so that the vectors need no names.
static __forceinline void SetImageRef(CFeSprite *s, const CVec2 &pos, const CVec2 &pivot, const CVec2 &size,
                                      const CVec4 &colour, CGtTexture *tex, const CVec2 &uv0, const CVec2 &uv1)
{
    s->SetImage(&pos, &pivot, &size, &colour, tex, &uv0, &uv1, 0);
}
// The pattern on one of the two bars. The vectors must be built in the call.
static __forceinline void LoaderImage(CFeSprite *s, const CVec2 &pos, const CVec2 &pivot, const CVec2 &size,
                                      const CVec4 &colour, CGtTexture *tex, const CVec2 &uv0, const CVec2 &uv1)
{
    CVec2 *uv = (CVec2 *)((int *)s + 8);    // +0x20 .. +0x34 must all go through one pointer
    ((int *)uv)[4] = (int)tex;              // +0x30
    ((int *)uv)[5] = 0;                     // +0x34
    uv[0] = uv0;
    uv[1] = uv1;
    s->Place(pos, pivot, size, colour, (PFN_FeSpriteFn)Draw2DImage);
}
// The pattern on the soft edge of a bar, fading from alpha f0 to f1. DrawFeGridQuad (0xF96A0, chosen at 0xBA5D0), not
// DrawFeBackgroundQuad as in FadeIcon.
static __forceinline void LoaderQuad(CFeSprite *s, const CVec2 &pos, const CVec2 &pivot, const CVec2 &size,
                                     const CVec4 &colour, float f0, float f1, const CVec2 &uv0, const CVec2 &uv1)
{
    int *raw = (int *)s;
    ((float *)s)[0xC] = f0;
    ((float *)s)[0xD] = f1;
    *(CVec2 *)&raw[8] = uv0;
    *(CVec2 *)&raw[0xA] = uv1;
    s->Place(pos, pivot, size, colour, (PFN_FeSpriteFn)DrawFeGridQuad);
}

// FUNCTION: 0x000ba1c0 ?FadePatternTo@CB3BackgroundComponent@@QAEXM@Z
// The same for the fine pattern as FadeTo for the picture: on the bars, on their soft edges and, with alpha >= 0,
// between them. All callers pass -1, among them OpenCarShow (0x717B0).
void CB3BackgroundComponent::FadePatternTo(float alpha)
{
    int layer = m_layer + 2;
    int texId = g_frontEndShared.m_spritePool.m_rootNode;
    if (!m_pattern[0]) {
        for (int i = 0; i < 4; i++)
            m_pattern[i] = g_frontEndShared.m_spritePool.Alloc(texId, layer);
    }
    // ONLY-MATCHING: `base` is a local, but one use below must read the constant itself
    float base = krOneOverTilePixels;
    float right = krBackdropColumns;
    float width = krScrollPixelsX;
    float edgeAlpha;                    // of the soft edges, where they touch the middle
    if (alpha < 0.0f) {
        edgeAlpha = 0.0f;
    } else {
        CVec4 colour = g_frontEndShared.m_colourF0;
        colour.w = alpha;
        if (!m_pattern[4])
            m_pattern[4] = g_frontEndShared.m_spritePool.Alloc(texId, layer);
        SetImageRef((CFeSprite *)m_pattern[4], CVec2(0.0f, krBoxY), CVec2(0.0f, 0.0f), CVec2(width, krBoxSizeY),
                    colour, g_gridTexture, CVec2(base, base),
                    CVec2(right - krOneOverTilePixels, (krBoxSizeY + 16.0f) * 0.0625f - base));
        edgeAlpha = alpha;
    }
    float uvRight = right - base;
    LoaderImage((CFeSprite *)m_pattern[0], CVec2(0.0f, 0.0f), CVec2(0.0f, 0.0f), CVec2(width, krTitleBarHeight + 1.0f), g_frontEndShared.m_colourF0,
                g_gridTexture, CVec2(base, base), CVec2(uvRight, krTitleBarHeight * 0.0625f - base));
    LoaderImage((CFeSprite *)m_pattern[3], CVec2(0.0f, krContentOuterHeight), CVec2(0.0f, 0.0f), CVec2(width, krTitleBarHeight), g_frontEndShared.m_colourF0,
                g_gridTexture, CVec2(base, base), CVec2(uvRight, krTitleBarHeight * 0.0625f - base));
    LoaderQuad((CFeSprite *)m_pattern[1], CVec2(0.0f, krBodyPosY + 1.0f), CVec2(0.0f, 0.0f), CVec2(width, krHelpBarRowHeight),
               g_frontEndShared.m_colourF0, 1.0f, edgeAlpha, CVec2(base, base), CVec2(uvRight, krHelpBarRowHeight * 0.0625f - base));
    LoaderQuad((CFeSprite *)m_pattern[2], CVec2(0.0f, krContentHeight), CVec2(0.0f, 0.0f), CVec2(width, krHelpBarRowHeight), g_frontEndShared.m_colourF0,
               edgeAlpha, 1.0f, CVec2(base, base), CVec2(uvRight, krHelpBarRowHeight * 0.0625f - base));
}

// True once the movie has started. Must stay a wrapper: a direct call to OpenMovieFile (0x151D0) from UpdateFrame changes the
// registers of CMovieFrame::Create (0x1C9200).
static __forceinline bool IconStreamReady()
{
    return g_frontEnd.OpenMovieFile();
}

// The strip in which the movie is seen: 352 high, from y = 64.
static __forceinline void SetupMovieBox(CFeSpriteDef *spr, const CVec4 *colour)
{
    CVec2 pivot(0.0f, 0.0f);
    CVec2 size(krMenuTotalWidth, krBoxHeight);
    CVec2 anchor(0.0f, 64.0f);
    SetupMovieSprite(spr, &anchor, colour, &pivot, &size, &g_frontEnd.m_movie);
}

// The time of the movie in seconds, 0.44 s ahead; STYLE_FADING_MOVIE darkens by it.
static __forceinline float MovieFadeClock()
{
    return (float)g_frontEnd.m_movie.m_frameClock * 0.001f + 0.44f;
}

// FUNCTION: 0x000ba6a0 ?UpdateFrame@CB3BackgroundComponent@@
// Slot 0: starts the movie of the menus when it is not running yet, shows it once it is, and then fades the picture over
// it from full to `limit` (0.8, or 0 for STYLE_MOVIE) within 0.4 s. STYLE_FADING_MOVIE darkens from m_fadeTime on. `arg`
// holds the frame time as a float.
void CB3BackgroundComponent::UpdateFrame(int arg)
{
    float dt = *(float *)&arg;
    float limit = 0.8f;
    // how dark it gets, and the styles that follow the loading
    switch (m_style) {
    case STYLE_FADING_MOVIE:
        if (m_fadeTime > 0.0f) {
            float now = MovieFadeClock();
            if (now > m_fadeTime) {
                limit = 1.0f;
                // the clock must be read again, not taken from `now`
                float dark = (MovieFadeClock() - m_fadeTime) * krInvFadeWindow;
                FadeTo(MinF(dark, limit));
                return;
            }
        }
        // fall through
    case STYLE_MOVIE:
        limit = 0.0f;
        if (m_fade < 0.0f && m_borders[4]) {
            g_frontEndShared.m_spritePool.Free(m_layer + 1, m_borders[4]);
            m_borders[4] = 0;
        }
        break;
    case STYLE_DARK_MOVIE:
        break;
    case STYLE_LOADING:
        if (g_frontEndShared.m_loading != m_loadingShown) {
            if (g_frontEndShared.m_loading) {
                Start(0);
                LayPattern();
            } else {
                Close();
            }
            m_loadingShown = g_frontEndShared.m_loading;
        }
        return;
    case STYLE_DARK_MIDDLE: {
        bool loading = g_frontEndShared.m_loading;
        if (loading != m_loadingShown) {
            m_loadingShown = loading;
            if (loading)
                FadeTo(1.0f);
            else
                FadeTo(0.8f);
        }
        return;
    }
    default:
        return;
    }

    // the movie is read, then started; the picture over it goes when it runs
    if (!m_movieLoaded) {
        m_movieLoaded = g_frontEnd.OpenMovieSound();
        m_fade = 0.0f;
    } else if (!m_movieStarted) {
        m_movieStarted = IconStreamReady();
        m_fade = 0.0f;
    }
    if (m_fade >= 0.0f) {
        float &timer = m_fade;          // must be a reference
        float done;
        if (krFadeTime > timer) {
            done = timer * krInvFadeWindow;
        } else {
            done = 1.0f;
            timer = -1.0f;
        }
        timer += dt;
        FadeTo((limit - 1.0f) * done + 1.0f);
    }
    if (m_movieBoxPending && m_movieStarted && m_movieLoaded && g_movieState == MOVIESTATE_DONE) {
        SetupMovieBox(m_picture, &m_movieColour);
        m_movieBoxPending = false;
    }
}

// FUNCTION: 0x000ba980
void CB3BackgroundComponent::Release()
{
    m_active = false;
    Close();
}

// FUNCTION: 0x000ba990
// Takes the background off the screen: frees the movie or picture, four single sprites, and the five sprites each
// of FadeTo and of FadePatternTo.
void CB3BackgroundComponent::Close()
{
    int layer = m_layer;
    int layerPlus1 = layer + 1;
    int layerPlus2 = layer + 2;
    int layerPlus5 = layer + 5;
    int layerPlus4 = layer + 4;
    int layerPlus3 = layer + 3;
    m_movieBoxPending = false;
    m_movieStarted = true;
    m_movieLoaded = true;
    if (m_picture) { g_frontEndShared.m_spritePool.Free(layer, m_picture); m_picture = 0; }
    if (m_extraSprites[0]) { g_frontEndShared.m_spritePool.Free(layerPlus3, m_extraSprites[0]); m_extraSprites[0] = 0; }
    if (m_extraSprites[3]) { g_frontEndShared.m_spritePool.Free(layerPlus4, m_extraSprites[3]); m_extraSprites[3] = 0; }
    if (m_extraSprites[1]) { g_frontEndShared.m_spritePool.Free(layerPlus5, m_extraSprites[1]); m_extraSprites[1] = 0; }
    if (m_extraSprites[2]) { g_frontEndShared.m_spritePool.Free(layerPlus4, m_extraSprites[2]); m_extraSprites[2] = 0; }
    CFeSpriteDef **slotBuf = m_pattern;
    int remaining = 5;
    do {
        // slotBuf[-5] is the same entry of m_borders
        if (slotBuf[-5]) { g_frontEndShared.m_spritePool.FreeInline(slotBuf[-5], layerPlus1); slotBuf[-5] = 0; }
        if (slotBuf[0]) { g_frontEndShared.m_spritePool.FreeInline(slotBuf[0], layerPlus2); slotBuf[0] = 0; }
        slotBuf++;
    } while (--remaining);
}
