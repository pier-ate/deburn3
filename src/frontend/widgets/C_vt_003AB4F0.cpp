// Widget CB3BackgroundComponent (g_widgetMgr+0x0000), the screen fader/overlay (config/tu_split.csv
// tu 285, 0xB9620-0xBAB00, .CRT$XCU segment 270: headers H1 H2 H3 H5 H4 H6). Only Release is
// decompiled so far.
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
// q25x: this file's krLayoutSizeY (0x0056FDE8) is external under a name of its own, because C_vt_003AC014.cpp, C_vt_003AC06C.cpp and
// backgroundopen.h read it (code of this file that the game expands there) and have a krLayoutSizeY themselves. The name keeps the .bss order.
extern const float krBackgroundMenuExtentY;
#define krLayoutSizeY krBackgroundMenuExtentY
#include "core/consts/layout.h"
#include "core/inobject.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"
#include "frontend/C_vt_003AB5D8.h"
#include "frontend/feicons.h"
#include "core/conv.h"                  // CONV_STACK (Open, p563)

#include "core/vec4init.h"

#include "app/feloader.h"
#include "frontend/fesprite.h"
#include "frontend/femisc.h"

// ---- the boot loop: the intro movie screen opens the fader in mode 2 (Open was an MVP draft until p563) ----
#include "app/feloader.h"
#include "frontend/femisc.h"

// The file's own constants, in the game's order (row 284 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
#include "core/vec4init.h"
const float krBoxTop        = 64.0f;
const float krBoxHeight     = 352.0f;
const float krBoxLeft       = 0.0f;
const float krPictureHeight = 480.0f;
const float krFlashTime     = 0.4f;
const float krFadeStep      = 0.04f;
const float krBoxFade       = 0.8f;
const float krFadeLimit     = 0.8f;

#include "core/startvalue.h"
#include "render/texrect.h"
const float krFadeRow = StartValue(6.0f);                               // 0x0056FD88 6
const float krBoxLines = krLayoutRows - krFadeRow * 2.0f;               // 0x0056FD50 18
extern const CTexRect kTitleRect(0.0f, 0.0f, krLayoutColumns / 64.0f, 4.0f / 32.0f); // 0x0056FD98 ? ? ? ?
extern const CTexRect kHelpRowArea(0.0f, krBodyRows / 32.0f, krLayoutColumns / 64.0f, (krBodyRows + 4.0f) / 32.0f); // 0x0056FDB0 ? ? ? ?
extern const CTexRect kFadeUpperShadeRegion(0.0f, krBodyTopRow / 32.0f, krLayoutColumns / 64.0f, (krBodyTopRow + 2.0f) / 32.0f); // 0x0056FD30 ? ? ? ?
extern const CTexRect kBottomFadeArea(0.0f, krContentTextRows / 32.0f, krLayoutColumns / 64.0f, (krContentTextRows + 2.0f) / 32.0f); // 0x0056FE08 ? ? ? ?
const CTexRect kBackdropMiddleRect(0.0f, krFadeRow / 32.0f, krLayoutColumns / 64.0f, (krBoxLines + krFadeRow) / 32.0f); // 0x0056FD68 ? ? ? ?
const float krBoxY = krTitleBarHeight + krHelpBarRowHeight;             // 0x0056FD0C 96 (q28x: the second term is loaded first, 0x2A2960)
const float krBoxSizeY = krLayoutSizeY - krBoxY * 2.0f;                 // 0x0056FD54 288
const float krBoxFullHeightOnScreen = krLayoutSizeY - krTitleBarHeight * 2.0f; // 0x0056FE04 352
const float krInvFadeWindow = 1.0f / krFlashTime;                       // 0x0056FDCC 2.5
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

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants284(float r) { return r * krBoxTop + r * krBoxHeight + r * krBoxLeft + r * krPictureHeight + r * krFadeStep + r * krFadeLimit; }
#define g_fe_4D4248 IN_OBJECT(g_game, 0x2d0a8, int *)  // 0x004D4248 (g_frontEnd+0x240)
#define g_feTexture464718 IN_OBJECT(g_carSlots, 0x700, CTexture **)  // 0x00464718

// The game calls CVec4's operator= (0x116A0) out of line in Open.
#pragma inline_depth(0)
static __forceinline void CopyTint(CVec4 &dst, const CVec4 &src)
{
    dst = src;
}
#pragma inline_depth()

// FUNCTION: 0x000b9620 ?Open@CB3BackgroundComponent@@ (h15w MATCH 64 -> 0: rewritten at normal inline depth, only the colour copy
// in a depth-0 helper; every case builds its own CVec2 size / pivot / anchor in a block (no function-scope vectors, no volatile
// parameter), and case 0 stores the movie id inside its test. History: 64, h6w: 11 more forms, none better (without the inline_depth(0) 150-179: the game calls CVec4's operator= 0x116A0 out of line). 95.9%: every instruction and register is the
// game's except the stack slots of the case-local vectors and spills (ours 8 lower; cases 3/6 and 2 reversed);
// esc263: the Setup calls' `mov esi,g_feCamera` order fixed by FeCameraSetup (camera last), 126 -> 106;
// this on the stack, mode on the stack, ret 8; esc377 (score 98): the game never uses [esp+0x10..0x17] (lowest
// local slot 0x18: l2 spill 0x20, texId spill 0x18; case 3/6 size 0x20, pivot 0x18, anchor 0x30) while ours packs
// from 0x10 (anchor 0x10), as if the game had an 8-byte slot live across the whole function that no instruction
// touches. Tried: case 2's aligned colour declared at function scope (61: spills right, but frame 0x54 vs 0x44,
// not kept), per-case pos/size/pivot in cases 2 and 5 (76: frame 0x44, but spills 0x18/0x14 and case 3/6 at
// 0x28/0x20/0x18; not kept), a dead
// `V2 pad; pad.x = 0` (removed entirely, 98); esc378 98 -> 64: the "unused bottom 8 bytes" were OUR extra
// local, not a game slot: case 2's marker sprite reuses pos (the game stores (0,0) into pos's slot again), so a
// separate mpos was 8 bytes too many and shifted every case-local vector down. Left: case 3/6's V2 slots (game
// pivot 0x18, size 0x20, anchor 0x30; ours anchor 0x18, pivot 0x20, size 0x30), case 2's colour (game 0x20,
// below the function-scope trio at 0x30/0x38/0x40; ours on top) and a moved [esp+0x24] store in cases 0/1.
// Tried (esc378): case 3/6 declaration orders (no slot change), colour at function scope before/after the trio
// (68: frame 0x54), unaligned colour (no change), a block with its own V2s per case-2 call (61 but frame 0x54),
// with FeCameraSetup's pos/pivot args renamed (no change), every V2 case-local (104: all 8 lower again);
// esc383, case 3/6 only: anchor = function-scope pos (64, pos lands in the 0x28 gap), all three function-scope
// (92), anchor = function-scope size with case-local size/pivot (72: size 0x20 / pivot 0x18 now the game's,
// anchor 0x28 vs 0x30), anchor = function-scope pivot (69))
// Opens the fader/overlay in `mode`: 0/1 a 64..352 box (over the movie when the loader mode is 0x17), fading
// to 0.8 / out; 2 the full-screen movie picture plus a 10x10 marker sprite; 3/6 a plain full-screen rectangle;
// 5 the letterbox texture; 9 fade to 1.0/0.8; 10 the movie box fading in; 11 no sprite; others restart.
bool CB3BackgroundComponent::Open(int mode)
{
    CONV_STACK_THIS();
    CONV_STACK(mode);
    int layer = m_layer;
    int l1 = m_layer + 1;
    int l2 = m_layer + 2;
    m_active = true;
    m_0B = false;
    int texId = g_feFade.m_texDict.m_textureId;
    m_style = (char)mode;
    m_64 = g_feFade.m_19fd;
    m_fade = -1.0f;
    m_fadeTime = -1.0f;
    m_68 = false;
    g_feFade.m_texDict.m_layers[l2].mode = 16;
    g_feFade.m_texDict.m_layers[l1].mode = 8;
    switch (mode) {
    case 3:
    case 6: {
        // q23x: stored at once, as in the other cases. The detour over a local (i9t), needed while the size came from two exported globals, let the
        // link load the file's own constants in front of the call (28)
        m_handle = (int)g_feFade.m_texDict.Alloc(texId, layer);
        CVec2 size(krMenuTotalWidth, krLayoutSizeY);
        CVec2 pivot(0.0f, 0.0f);
        CVec2 anchor(0.0f, 0.0f);
        ((CFeSpriteDef *)m_handle)->SetupRect(&anchor, &pivot, &size, &g_feFade.m_black);
        return true;
    }
    case 1: {
        m_handle = (int)g_feFade.m_texDict.Alloc(texId, layer);
        g_fe_4D4248 = 0x1A;
        CopyTint(*(CVec4 *)((char *)this + 0x10), g_feFade.m_white);
        if (g_fe_4D4244 == 0x17) {
            CVec2 size(krMenuTotalWidth, krBoxHeight);
            CVec2 pivot(0.0f, 0.0f);
            CVec2 anchor(0.0f, 64.0f);
            FeCameraSetup((CFeSpriteDef *)m_handle, &anchor, (CVec4 *)((char *)this + 0x10), &pivot, &size, &g_feCamera);
        } else {
            m_67 = false;
            m_66 = false;
            m_65 = true;
            CVec2 size(krMenuTotalWidth, krBoxHeight);
            CVec2 pivot(0.0f, 0.0f);
            CVec2 anchor(0.0f, 64.0f);
            ((CFeSpriteDef *)m_handle)->SetupRect(&anchor, &pivot, &size, &g_feFade.m_black);
        }
        FadeTo(-1.0f);
        Update();
        return true;
    }
    case 0: {
        m_handle = (int)g_feFade.m_texDict.Alloc(texId, layer);
        if (g_fe_4D4248 != 0x1A) {
            g_frontEnd.Func_154A0();
            g_fe_4D4248 = 0x1A;         // inside the test: the game's `je` lands behind the store (0xB9849)
        }
        CopyTint(*(CVec4 *)((char *)this + 0x10), g_feFade.m_white);
        if (g_fe_4D4244 == 0x17) {
            CVec2 size(krMenuTotalWidth, krBoxHeight);
            CVec2 pivot(0.0f, 0.0f);
            CVec2 anchor(0.0f, 64.0f);
            FeCameraSetup((CFeSpriteDef *)m_handle, &anchor, (CVec4 *)((char *)this + 0x10), &pivot, &size, &g_feCamera);
        } else {
            m_67 = false;
            m_66 = false;
            m_65 = true;
            CVec2 size(krMenuTotalWidth, krBoxHeight);
            CVec2 pivot(0.0f, 0.0f);
            CVec2 anchor(0.0f, 64.0f);
            ((CFeSpriteDef *)m_handle)->SetupRect(&anchor, &pivot, &size, &g_feFade.m_black);
        }
        FadeTo(krBoxFade);
        Update();
        return true;
    }
    case 10: {
        m_67 = true;
        m_66 = true;
        m_fade = 0.0f;
        m_handle = (int)g_feFade.m_texDict.Alloc(texId, layer);
        CVec2 size(krMenuTotalWidth, krBoxHeight);
        CVec2 pivot(0.0f, 0.0f);
        CVec2 anchor(0.0f, 64.0f);
        FeCameraSetup((CFeSpriteDef *)m_handle, &anchor, &g_feFade.m_white, &pivot, &size, &g_feCamera);
        FadeTo(-1.0f);
        Update();
        return true;
    }
    case 2: {
        m_handle = (int)g_feFade.m_texDict.Alloc(texId, layer);
        {
            CVec2 size(krMenuTotalWidth, 480.0f);
            CVec2 pivot(0.0f, 0.0f);
            CVec2 anchor(0.0f, 0.0f);
            FeCameraSetup((CFeSpriteDef *)m_handle, &anchor, &g_feFade.m_white, &pivot, &size, &g_feCamera);
        }
        CFeSprite *mark = (CFeSprite *)g_feFade.m_texDict.Alloc(texId, l2);
        *(CFeSprite **)((char *)this + 0x38) = mark;
        {
            // the block shares the slots of the one above (without it: 89)
            CVec4 colour;
            colour.x = 0.0f;
            colour.y = 0.0f;
            colour.z = 0.0f;
            colour.w = 0.0f;
            CVec2 size(10.0f, 10.0f);
            CVec2 pivot(0.0f, 0.0f);
            CVec2 anchor(0.0f, 0.0f);
            mark->SetImage(&anchor, &pivot, &size, &colour, g_feTexture464658, &g_iconRects[0].uv0, &g_iconRects[0].uv1, 0);   // q3x: 0x5576B0 had a second name here, defined nowhere
        }
        return true;
    }
    case 5: {
        CFeSprite *spr = (CFeSprite *)g_feFade.m_texDict.Alloc(texId, layer);
        m_handle = (int)spr;
        CVec2 size(krMenuTotalWidth, 384.0f);
        CVec2 pivot(0.0f, 0.0f);
        CVec2 anchor(0.0f, 64.0f);
        spr->SetImage(&anchor, &pivot, &size, &g_feFade.m_white, g_feTexture464718, &g_iconRects[0].uv0,
                      &g_iconRects[0].uv1, 0);
        break;
    }
    case 8:
        if (!m_64)
            return true;
        // fall through
    case 4:
    default:
        Start(0);
        Update();
        return true;
    case 7:
        return true;
    case 9:
        if (m_64) {
            FadeTo(1.0f);
            Update();
            return true;
        }
        FadeTo(0.8f);
        Update();
        return true;
    case 11:
        m_handle = 0;
        CopyTint(*(CVec4 *)((char *)this + 0x10), g_feFade.m_white);
        break;
    }
    FadeTo(-1.0f);
    Func_BA1C0(-1.0f);
    return true;
}

// FUNCTION: 0x000b9c30
// Builds the fader's arrow sprite (+0x24), tinted by the camera target (this=ESI).
void CB3BackgroundComponent::Start(int mode)
{
    CVec4 colour;
    int tmp1 = g_feFade.m_texDict.m_textureId;
    CVec4 base;
    CVec4 tmp3;
    CFeSprite *spr = (CFeSprite *)g_feFade.m_texDict.Alloc(tmp1, m_layer + 1);
    CFeSprite *tmp5 = spr;
    {
        tmp5 = tmp5;
        {
            Raw < CFeSprite * > (0x24) = spr;
            if ((char) mode)
                base = kHalfWhite;
            else
                base = kFullWhite;
            colour = base * g_feFade.m_white;
        }
    }
    CVec2 uv1(krTiledWidthU, krGridHeightV);
    CVec2 uv0(0.0f, 0.0f);
    CVec2 size(krMenuTotalWidth, krLayoutSizeY);
    CVec2 pivot(0.0f, 0.0f);
    CVec2 pos(0.0f, 0.0f);
    spr->SetImage(&pos, &pivot, &size, &colour, g_feTexture464658, &uv0, &uv1, 0);
}


// The textured sprites of the fader: texture, flags, two uv pairs, then placement at (0, y) with
// a zero pivot (CFeSprite::SetImage's body, inlined).
static __forceinline void FadeImage(CFeSprite *s, float anchorY, const int *uv, const CVec4 &colour)
{
    int *raw = (int *)s;
    raw[0xC] = (int)g_feTexture464658;
    raw[0xD] = 0;
    raw[8] = uv[0];
    raw[9] = uv[1];
    raw[0xA] = uv[2];
    raw[0xB] = uv[3];
    s->Place(CVec2(0.0f, anchorY), CVec2(0.0f, 0.0f), CVec2(krMenuTotalWidth, krTitleBarHeight), colour,
             (PFN_FeSpriteFn)Draw2DImage);
}

// The two icon quads: two floats in place of the texture, four uv dwords.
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
    s->Place(CVec2(0.0f, anchorY), CVec2(0.0f, 0.0f), sz, colour, (PFN_FeSpriteFn)DrawFeQuadIcon90);
}
// The first icon quad also reads the icon height (between its two uv pairs), which the second reuses.
static __forceinline float FadeIconSized(CFeSprite *s, float anchorY, float f0, float f1, const int *uv,
                                         const CVec4 &colour)
{
    ((float *)s)[0xC] = f0;
    ((float *)s)[0xD] = f1;
    CVec2 *uvs = (CVec2 *)((char *)s + 0x20);
    uvs[0] = ((const CVec2 *)uv)[0];
    float h = krHelpBarRowHeight;
    uvs[1] = ((const CVec2 *)uv)[1];
    s->Place(CVec2(0.0f, anchorY), CVec2(0.0f, 0.0f), CVec2(krMenuTotalWidth, h), colour, (PFN_FeSpriteFn)DrawFeQuadIcon90);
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
    s->Place(CVec2(0.0f, anchorY), CVec2(0.0f, 0.0f), CVec2(krMenuTotalWidth, h), colour, (PFN_FeSpriteFn)DrawFeQuadIcon90);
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
             (PFN_FeSpriteFn)DrawFeQuadIcon90);
}

// FUNCTION: 0x000b9d10 ?FadeTo@CB3BackgroundComponent@@QAEXM@Z
// Sets the fader to `target` (0..1): allocates its five sprites on first use, rebuilds the
// camera-tinted image (+0x34) with alpha = target and refreshes the four overlay quads.
void CB3BackgroundComponent::FadeTo(float target)
{
    int layer = m_layer + 1;
    int texId = g_feFade.m_texDict.m_textureId;
    if (!Raw<CFeSprite *>(0x24)) {
        for (int i = 0; i < 4; i++)
            Raw<CFeSprite *>(0x24 + i * 4) = (CFeSprite *)g_feFade.m_texDict.Alloc(texId, layer);
    }
    if (target < 0.0f) {
        target = 0.0f;
    } else {
        CVec4 tint = g_feFade.m_white;
        tint.w = target;
        if (!Raw<CFeSprite *>(0x34))
            Raw<CFeSprite *>(0x34) = (CFeSprite *)g_feFade.m_texDict.Alloc(texId, layer);
        CVec2 size(krMenuTotalWidth, krBoxSizeY);
        CVec2 pivot(0.0f, 0.0f);
        CVec2 pos(0.0f, krBoxY);
        Raw<CFeSprite *>(0x34)->SetImage(&pos, &pivot, &size, &tint, g_feTexture464658, &kBackdropMiddleRect.uv0, &kBackdropMiddleRect.uv1, 0);
    }
    const CVec4 &cam = g_feFade.m_white;
    FadeImage(Raw<CFeSprite *>(0x24), 0.0f, (const int *)&kTitleRect, cam);
    FadeImage(Raw<CFeSprite *>(0x30), krContentOuterHeight, (const int *)&kHelpRowArea, cam);
    float h = FadeIconSized(Raw<CFeSprite *>(0x28), krBodyPosY, 1.0f, target, (const int *)&kFadeUpperShadeRegion, cam);
    FadeIconSized(h, Raw<CFeSprite *>(0x2C), krContentHeight, target, 1.0f, (const int *)&kBottomFadeArea, cam);
}


// FUNCTION: 0x000ba100 ?Update@CB3BackgroundComponent@@QAEXXZ
// MATCH since esc305 un-escaped the driver's never-address-taken globals. Older notes: (4 moved:the m_38 store and the g_fe464660 load come before the push 0/uv1 lea, where the game sinks them after; the named `parent` copy local fixed the ECX-before-movsx order, 27->16; tried: store after Alloc/base/uv0/uv1/size/at end, reread m_38 for the call, tex local, uv built from globals, Start-style tmp copy+block; suspect: g_fe464660 is a member of an address-taken object, so its load is ordered after the m_38 store; best score 16)
// Builds the fader's image sprite (+0x38) from the texture the front end loaded.
void CB3BackgroundComponent::Update()
{
    int parent = g_feFade.m_texDict.m_textureId;
    CFeSprite *spr = (CFeSprite *)g_feFade.m_texDict.Alloc(parent, m_layer + 2);
    Raw<CFeSprite *>(0x38) = spr;
    float base = krOneOverTilePixels;
    CVec2 uv0(base, base);
    CVec2 uv1(krBackdropColumns - base, krTileMapCellsY - base);
    CVec2 size(krScrollPixelsX, krTileGridSizeY);
    CVec2 pivot(0.0f, 0.0f);
    CVec2 pos(0.0f, 0.0f);
    spr->SetImage(&pos, &pivot, &size, &g_feFade.m_colourF0, g_fe464660, &uv0, &uv1, 0);
}
// ---- 0xBA1C0 (promoted from the mvploop84 MVP draft; this=ESI, t on the stack, ret 4) ----
// The sibling of FadeTo for the loader picture: allocates its four sprites at +0x38/+0x3C/+0x40/+0x44 (layer + 2)
// on first use and lays them out over g_fe464660: +0x38 the picture at (0, 0) with its original size
// (width g_fe_56FD78, height g_fe_56FD20 + 1) and +0x44 a bottom strip at y = g_fe_56FDC4, both Draw2DImage; +0x3C
// and +0x40 two icon quads (DrawFeQuadIcon92, texture 0x92: the game's `mov ecx,0xF96A0` at 0xBA5D0, esc406 fix;
// was DrawFeQuadIcon90) at y = g_fe_56FE18 + 1 and g_fe_56FDA8 whose +0x30/+0x34 floats are
// (1.0, flag) and (flag, 1.0). flag is 0 for t < 0 (every caller passes -1: OpenCarShow 0x717B0 and the other
// car-show/lobby screens) and t otherwise (the t >= 0 case also rebuilds a fifth sprite at +0x48 through SetImage
// with the tint g_feFade.m_colourF0.w = t; not drafted here). While this was a trap (round 83) the picture sprite kept
// the loader movie's layout on the car-select screen, drawing the stale movie texture as noise over the scene.
// CFeSprite::SetImage with by-reference vector arguments: the call's CVec2 values are expression temporaries.
static __forceinline void SetImageRef(CFeSprite *s, const CVec2 &pos, const CVec2 &pivot, const CVec2 &size,
                                      const CVec4 &colour, CTexture *tex, const CVec2 &uv0, const CVec2 &uv1)
{
    s->SetImage(&pos, &pivot, &size, &colour, tex, &uv0, &uv1, 0);
}
// One of the loader picture's two image sprites (the picture, the bottom strip). l1x: SetImage's body, inlined, with every
// vector a temporary of the caller's argument list (105 -> 16): VC then builds uv1, uv0 and size before the first store.
static __forceinline void LoaderImage(CFeSprite *s, const CVec2 &pos, const CVec2 &pivot, const CVec2 &size,
                                      const CVec4 &colour, CTexture *tex, const CVec2 &uv0, const CVec2 &uv1)
{
    CVec2 *uv = (CVec2 *)((int *)s + 8);    // m1x: +0x20 .. +0x34 all through one pointer (16 -> 0; each on its own: 16-28)
    ((int *)uv)[4] = (int)tex;              // +0x30
    ((int *)uv)[5] = 0;                     // +0x34
    uv[0] = uv0;
    uv[1] = uv1;
    s->Place(pos, pivot, size, colour, (PFN_FeSpriteFn)Draw2DImage);
}
// One of its two icon quads, fading between the alphas f0 and f1.
static __forceinline void LoaderQuad(CFeSprite *s, const CVec2 &pos, const CVec2 &pivot, const CVec2 &size,
                                     const CVec4 &colour, float f0, float f1, const CVec2 &uv0, const CVec2 &uv1)
{
    int *raw = (int *)s;
    ((float *)s)[0xC] = f0;
    ((float *)s)[0xD] = f1;
    *(CVec2 *)&raw[8] = uv0;
    *(CVec2 *)&raw[0xA] = uv1;
    s->Place(pos, pivot, size, colour, (PFN_FeSpriteFn)DrawFeQuadIcon92);
}

// FUNCTION: 0x000ba1c0 ?Func_BA1C0@CB3BackgroundComponent@@QAEXM@Z (MATCH, m1x 16 -> 0: LoaderImage's four field writes through one pointer; l1x 105 -> 16: every vector of the four sprites is a
// temporary in the helpers' argument lists; left: the first image's `xor edx,edx; mov [eax+0x34],edx` 14 rows late (35 forms:
// 16 or worse); i8x 108 -> 105: the UV base named and loaded first, one use left on the global; a separate helper with its own store order per quad gives 101, not kept; i4x 137 -> 108: the UV base read from g_fe_56FD1C at each use, so all the XMM registers are the game's; left: the quads' store order and temporaries (~500 forms of the helpers: none below 108); i1x 147 -> 137: the quads' UV pairs as assigned temporaries; ~300 orders of the helpers' stores, of base / right / width and of Place's arguments leave the zero / base swap; h11w 345 -> 147: two helpers (image, quad) instead of one with a flag, `right - base` named once after the t arm, the two heights read from their globals at every use; the frame is the game's now; left: zero in XMM1 / base in XMM2 (ours swapped) and the quads' store order; older: w50b 377 -> 345: the SetImage call's five CVec2s are expression temporaries (SetImageRef: const-reference parameters, then the address) and uv0/uv1 are declared before pos/pivot/size, so the arm's slots and push order are the game's (pivot 0x8, size 0x10, uv1 0x18, pos 0x20, uv0 0x28 in the game, all +0x10 in ours); left: the game's loop counter / flag / texId share the pivot slot at the bottom of the frame and ours keeps counter+flag (one slot) and texId below the temps, 0x48 vs 0x38; tried w50b: the uv window as a CFeImageCtx-style overlay (`view->uv0 = CVec2(base, base)`, 366), uv temps through a const-ref copy helper (354), flag as `t < 0 ? 0 : t` after an `if (t >= 0)` arm (381); older: register numbering and frame: same instruction stream, but the game keeps zero/t/base/right/width in XMM1/3/2/7/6 (ours 2/4/1/3/6) and its frame is 0x38 (ours 0x48, the colour CVec4 and uv/pos temps are not packed like the game's); tried: 4 builds: Place helper with float stores, CVec2 uv0/uv1 int-copy helper, hoisted base/right/width locals, flag assigned per arm; w27d (377, no change): the game's frame is exactly colour 16 + the BA1C0Sprite temps 16 (its uv0/uv1 int-copy slots share the frame bytes of the dead texId spill [esp+0x10] and the loop counter), ours gives the four BA1C0Sprite temps their own 16 bytes (0x48); the game also computes `right - base` and the `(h + 16) * 0.0625 - base` product into XMM0/XMM4 with the zero in XMM1 and base in XMM2, i.e. 2/3 of the diff rows are the XMM number shift of that one frame/register choice)
void CB3BackgroundComponent::Func_BA1C0(float t)
{
    int layer = m_layer + 2;
    int texId = g_feFade.m_texDict.m_textureId;
    if (!Raw<CFeSprite *>(0x38)) {
        for (int i = 0; i < 4; i++)
            Raw<CFeSprite *>(0x38 + i * 4) = (CFeSprite *)g_feFade.m_texDict.Alloc(texId, layer);
    }
    // matching (i8x): the UV base is named once; one use below still reads the global, else zero and base swap XMM homes
    float base = krOneOverTilePixels;
    float right = krBackdropColumns;
    float width = krScrollPixelsX;
    float flag;
    if (t < 0.0f) {
        flag = 0.0f;
    } else {
        CVec4 colour = g_feFade.m_colourF0;
        colour.w = t;
        if (!Raw<CFeSprite *>(0x48))
            Raw<CFeSprite *>(0x48) = (CFeSprite *)g_feFade.m_texDict.Alloc(texId, layer);
        SetImageRef(Raw<CFeSprite *>(0x48), CVec2(0.0f, krBoxY), CVec2(0.0f, 0.0f), CVec2(width, krBoxSizeY),
                    colour, g_fe464660, CVec2(base, base),
                    CVec2(right - krOneOverTilePixels, (krBoxSizeY + 16.0f) * 0.0625f - base));
        flag = t;
    }
    float uvRight = right - base;
    LoaderImage(Raw<CFeSprite *>(0x38), CVec2(0.0f, 0.0f), CVec2(0.0f, 0.0f), CVec2(width, krTitleBarHeight + 1.0f), g_feFade.m_colourF0,
                g_fe464660, CVec2(base, base), CVec2(uvRight, krTitleBarHeight * 0.0625f - base));
    LoaderImage(Raw<CFeSprite *>(0x44), CVec2(0.0f, krContentOuterHeight), CVec2(0.0f, 0.0f), CVec2(width, krTitleBarHeight), g_feFade.m_colourF0,
                g_fe464660, CVec2(base, base), CVec2(uvRight, krTitleBarHeight * 0.0625f - base));
    LoaderQuad(Raw<CFeSprite *>(0x3C), CVec2(0.0f, krBodyPosY + 1.0f), CVec2(0.0f, 0.0f), CVec2(width, krHelpBarRowHeight),
               g_feFade.m_colourF0, 1.0f, flag, CVec2(base, base), CVec2(uvRight, krHelpBarRowHeight * 0.0625f - base));
    LoaderQuad(Raw<CFeSprite *>(0x40), CVec2(0.0f, krContentHeight), CVec2(0.0f, 0.0f), CVec2(width, krHelpBarRowHeight), g_feFade.m_colourF0,
               flag, 1.0f, CVec2(base, base), CVec2(uvRight, krHelpBarRowHeight * 0.0625f - base));
}

// esc66 (esc44 wrapper): called straight from Slot0's aligned body, CB3FrontEnd::StreamReady 0x151D0's callee
// CMovieFrame::Create 0x1C9200 lost EBX in the final link (tools/ebxhunt.py).
static __forceinline bool IconStreamReady()
{
    return g_frontEnd.StreamReady();
}

// The 64..352 box the movie shows in, drawn through the front-end camera.
static __forceinline void SetupMovieBox(CFeSpriteDef *spr, const CVec4 *colour)
{
    CVec2 pivot(0.0f, 0.0f);
    CVec2 size(krMenuTotalWidth, krBoxHeight);
    CVec2 anchor(0.0f, 64.0f);
    FeCameraSetup(spr, &anchor, colour, &pivot, &size, &g_feCamera);
}

// The movie's time in seconds, 0.44 s ahead (the fade of style 10 is measured against it).
static __forceinline float MovieFadeClock()
{
    return (float)*(unsigned *)((char *)&g_frontEnd + 0x22C) * 0.001f + 0.44f;
}

// FUNCTION: 0x000ba6a0 ?Slot0@CB3BackgroundComponent@@ (harness match since h18w 6 -> 0: MovieFadeClock used twice, in the test and in the product; older: esc573 tried: the two zero stores joined under
// `if (!m_66 || !m_67)` (50), nested else-if, a goto join, a `float *fade` local (all 6); permuter 600 s mix: 6. The
// game keeps every 0.0f compare in XMM1 (one CSE zero) and gives the post-call store its own xorps XMM0; ours
// stores the CSE zero and copies it. Earlier: esc275 8 -> 6: `float &f = m_fade` declared
// inside the `m_fade >= 0` block (test still on m_fade) loads m_fade first for f*g_fe_56FDCC and f+dt like the
// game; left: the post-LoadMovie join copies the stored zero into the compare register (`movaps xmm1,xmm0`)
// where the game re-materialises it (`xorps xmm1,xmm1`); tried esc275: operands swapped (g*m_fade, dt+m_fade)
// and *(float*)&arg in the add (canonicalised, 8), fade value local (25), `this` copy (8), reference over the
// test (6) / over the zero stores (12) / mul-only (8) / separate refs for mul and add (12), `!(m_fade < 0)`
// (30), `0 <= m_fade` and a const zero (6); esc263: the Setup call's `mov esi,g_feCamera` order fixed by
// FeCameraSetup's camera-last declaration, 15 -> 8)
// f3b (still 6, ~90 variants): grid of 63 over which of the six m_fade accesses (zero stores, >= 0 test, 0.4
// compare, mul, -1 store, add) go through the reference: 6 needs mul AND add through it; the add through it is what
// turns the game's second xorps into the movaps (add plain: xorps right, both operand orders wrong, 8); never both.
// Also 6: m_fade = 0 / 0.0 / a static const / an inline setter, `f = f + dt`, const reference, a sub-struct pointer
// (this+0x58)->time for the block or for everything, the level in a local or a lerp helper; worse: a real float
// parameter (pinned thiscall helper, plain adds: 14, the movaps appears there too, so the int/float argument is not
// the cause), `limit = 0` after case 1's if (33), speed initialised to 1 (30), a non-const static zero (16+).
// f38k (still 6, 7 forms): the stored zero as `(float)zero` of an int local, `dt - dt`, `0.0f * 1.0f`, the call
// result in a bool local stored after the zero, case 1's test as `m_fade < limit`: all 6 (VC folds each to the same
// CSE zero); the zero store in front of the call 31. Both arms end in one shared tail in the game too (jmp 0xBA7CA).
// Per-frame update (slot 0; the argument is the frame time as a float): fades by m_style, loads
// the movie and sets the camera sprite up once it streams.
void CB3BackgroundComponent::Slot0(int arg)
{
    float dt = *(float *)&arg;
    float limit = 0.8f;
    switch (m_style) {
    case 10:
        if (m_fadeTime > 0.0f) {
            float now = MovieFadeClock();
            if (now > m_fadeTime) {
                limit = 1.0f;
                // h18w: the clock taken again, not `now`: the zero after LoadMovie is then made afresh as in the game
                float v = (MovieFadeClock() - m_fadeTime) * krInvFadeWindow;
                FadeTo(MinF(v, limit));
                return;
            }
        }
        // fall through
    case 1:
        limit = 0.0f;
        if (m_fade < 0.0f && Raw<void *>(0x34)) {
            g_feFade.m_texDict.Free(m_layer + 1, Raw<void *>(0x34));
            Raw<void *>(0x34) = 0;
        }
        break;
    case 0:
        break;
    case 8:
        if (g_feFade.m_19fd != m_64) {
            if (g_feFade.m_19fd) {
                Start(0);
                Update();
            } else {
                Close();
            }
            m_64 = g_feFade.m_19fd;
        }
        return;
    case 9: {
        bool flag = g_feFade.m_19fd;
        if (flag != m_64) {
            m_64 = flag;
            if (flag)
                FadeTo(1.0f);
            else
                FadeTo(0.8f);
        }
        return;
    }
    default:
        return;
    }

    if (!m_66) {
        m_66 = g_frontEnd.LoadMovie();
        m_fade = 0.0f;
    } else if (!m_67) {
        m_67 = IconStreamReady();
        m_fade = 0.0f;
    }
    if (m_fade >= 0.0f) {
        float &f = m_fade;
        float speed;
        if (krFlashTime > f) {
            speed = f * krInvFadeWindow;
        } else {
            speed = 1.0f;
            f = -1.0f;
        }
        f += dt;
        FadeTo((limit - 1.0f) * speed + 1.0f);
    }
    if (m_65 && m_67 && m_66 && g_fe_4D4244 == 0x17) {
        SetupMovieBox((CFeSpriteDef *)m_handle, (const CVec4 *)((char *)this + 0x10));
        m_65 = false;
    }
}

// FUNCTION: 0x000ba980
void CB3BackgroundComponent::Release()
{
    m_active = false;
    Close();
}

// FUNCTION: 0x000ba990
// (ddc: matches in this harness; earlier attempts (score 8) left the `xor ebx,ebx` after the m_67/m_66 stores.)
// Closes the fader: frees its sprites (+0x20 layer, +0x4C/+0x58 layers 3/4, +0x50 layer 1, +0x54 layer 4, the
// five +0x24 sprites in layer 1 and the five +0x38 sprites in layer 2).
// Marks the background closed and frees all its allocations (main handle, four extra buffers
// and the two rows of five per-slot buffers) back to the pool.
void CB3BackgroundComponent::Close()
{
    int layer = m_layer;
    int layerPlus1 = layer + 1;
    int layerPlus2 = layer + 2;
    int layerPlus5 = layer + 5;
    int layerPlus4 = layer + 4;
    int layerPlus3 = layer + 3;
    m_65 = false;
    m_67 = true;
    m_66 = true;
    char *self = (char *)this;
    if (m_handle) { g_feFade.m_texDict.Free(layer, (void *)m_handle); m_handle = 0; }
    void *&buf4c = *(void **)(self + 0x4C);
    if (buf4c) { g_feFade.m_texDict.Free(layerPlus3, buf4c); buf4c = 0; }
    void *&buf58 = *(void **)(self + 0x58);
    if (buf58) { g_feFade.m_texDict.Free(layerPlus4, buf58); buf58 = 0; }
    void *&buf50 = *(void **)(self + 0x50);
    if (buf50) { g_feFade.m_texDict.Free(layerPlus5, buf50); buf50 = 0; }
    void *&buf54 = *(void **)(self + 0x54);
    if (buf54) { g_feFade.m_texDict.Free(layerPlus4, buf54); buf54 = 0; }
    void **slotBuf = (void **)(self + 0x38);
    int remaining = 5;
    do {
        if (slotBuf[-5]) { g_feFade.m_texDict.FreeInline(slotBuf[-5], layerPlus1); slotBuf[-5] = 0; }
        if (slotBuf[0]) { g_feFade.m_texDict.FreeInline(slotBuf[0], layerPlus2); slotBuf[0] = 0; }
        slotBuf++;
    } while (--remaining);
}
