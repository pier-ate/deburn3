// Widget CB3BackgroundComponent (g_widgetMgr+0x0000), the screen fader/overlay (config/tu_split.csv
// tu 285, 0xB9620-0xBAB00, .CRT$XCU segment 270: headers H1 H2 H3 H5 H4 H6). Only Release is
// decompiled so far.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"
#include "frontend/C_vt_003AB5D8.h"
#include "frontend/feicons.h"
#include "core/conv.h"                  // CONV_STACK (Open, p563)

// FUNCTION: 0x000ba980
void CB3BackgroundComponent::Release()
{
    m_active = false;
    Close();
}

extern float g_fe_56FD1C;               // 0x0056FD1C
extern float g_fe_56FD78;               // 0x0056FD78
extern float g_fe_56FDD8;               // 0x0056FDD8
extern float g_fe_56FDEC;               // 0x0056FDEC
extern float g_fe_56FDFC;               // 0x0056FDFC
extern CTexture *g_feTexture464660;     // 0x00464660
extern CVec4 g_fe_557970;               // 0x00557970

// FUNCTION: 0x000ba100 ?Update@CB3BackgroundComponent@@QAEXXZ (NONMATCHING 4 moved: the m_38 store and the g_feTexture464660 load come before the push 0/uv1 lea, where the game sinks them after; the named `parent` copy local fixed the ECX-before-movsx order, 27->16; tried: store after Alloc/base/uv0/uv1/size/at end, reread m_38 for the call, tex local, uv built from globals, Start-style tmp copy+block; suspect: g_feTexture464660 is a member of an address-taken object, so its load is ordered after the m_38 store; best score 16)
// Builds the fader's image sprite (+0x38) from the texture the front end loaded.
void CB3BackgroundComponent::Update()
{
    int parent = g_feTexDict.m_textureId;
    CFeSprite *spr = (CFeSprite *)g_feTexDict.Alloc(parent, m_layer + 2);
    float base = g_fe_56FD1C;
    CVec2 uv0(base, base);
    Raw<CFeSprite *>(0x38) = spr;
    CVec2 uv1(g_fe_56FDD8 - base, g_fe_56FDFC - base);
    CVec2 size(g_fe_56FD78, g_fe_56FDEC);
    CVec2 pivot(0.0f, 0.0f);
    CVec2 pos(0.0f, 0.0f);
    spr->SetImage(&pos, &pivot, &size, &g_fe_557970, g_feTexture464660, &uv0, &uv1, 0);
}

extern CVec4 g_fe_406670;               // 0x00406670 (.data constant, 1 1 1 0.5)
extern CVec4 g_fe_406680;               // 0x00406680 (.data constant, 1 1 1 1)
extern float g_fe_56FD48;               // 0x0056FD48
extern float g_fe_56FDE4;               // 0x0056FDE4
extern float g_fe_56FDE8;               // 0x0056FDE8
extern CTexture *g_feTexture464658;     // 0x00464658

// FUNCTION: 0x000b9c30
// Builds the fader's arrow sprite (+0x24), tinted by the camera target (this=ESI).
void CB3BackgroundComponent::Start(int mode)
{
    CVec4 colour;
    int tmp1 = g_feTexDict.m_textureId;
    CVec4 base;
    CVec4 tmp3;
    CFeSprite *spr = (CFeSprite *)g_feTexDict.Alloc(tmp1, m_layer + 1);
    CFeSprite *tmp5 = spr;
    {
        tmp5 = tmp5;
        {
            Raw < CFeSprite * > (0x24) = spr;
            if ((char) mode)
                base = g_fe_406670;
            else
                base = g_fe_406680;
            colour = base * *(const CVec4 *)g_feCameraTarget;
        }
    }
    CVec2 uv1(g_fe_56FDE4, g_fe_56FD48);
    CVec2 uv0(0.0f, 0.0f);
    CVec2 size(g_fe_56FD58, g_fe_56FDE8);
    CVec2 pivot(0.0f, 0.0f);
    CVec2 pos(0.0f, 0.0f);
    spr->SetImage(&pos, &pivot, &size, &colour, g_feTexture464658, &uv0, &uv1, 0);
}

#include "app/feloader.h"
#include "frontend/fesprite.h"
#include "frontend/femisc.h"

extern float g_fe_56FD0C, g_fe_56FD20, g_fe_56FD54, g_fe_56FD64;      // 0x0056FD0C .. 0x0056FD64
extern float g_fe_56FDA8, g_fe_56FDC4, g_fe_56FE18, g_fe_56FDCC;
extern CVec2 g_fe_56FD68, g_fe_56FD70;                                  // uv0 / uv1 of the fader image
extern int   g_fe_56FD98[4], g_fe_56FDB0[4], g_fe_56FD30[4], g_fe_56FE08[4];   // uv pairs / icon uvs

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
    s->Place(CVec2(0.0f, anchorY), CVec2(0.0f, 0.0f), CVec2(g_fe_56FD58, g_fe_56FD20), colour,
             (PFN_FeSpriteFn)Draw2DImage);
}

// The two icon quads: two floats in place of the texture, four uv dwords.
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
    s->Place(CVec2(0.0f, anchorY), CVec2(0.0f, 0.0f), CVec2(g_fe_56FD58, g_fe_56FD64), colour,
             (PFN_FeSpriteFn)DrawFeQuadIcon90);
}

// FUNCTION: 0x000b9d10 ?FadeTo@CB3BackgroundComponent@@QAEXM@Z (NONMATCHING prologue/frame, the 4-sprite alloc loop and the stores of each sprite match structurally; scheduling differs: the game loads g_fe_56FD58 into XMM2 right after the target compare (hoisted, shared by the SetImage pos and all Place sizes) and keeps target in XMM5 where ours has XMM4, with pos/size locals stored in another order; tried: one build (FadeImage/FadeIcon forceinline helpers over CFeSprite::Place))
// Sets the fader to `target` (0..1): allocates its five sprites on first use, rebuilds the
// camera-tinted image (+0x34) with alpha = target and refreshes the four overlay quads.
void CB3BackgroundComponent::FadeTo(float target)
{
    int layer = m_layer + 1;
    int texId = g_feTexDict.m_textureId;
    if (!Raw<CFeSprite *>(0x24)) {
        for (int i = 0; i < 4; i++)
            Raw<CFeSprite *>(0x24 + i * 4) = (CFeSprite *)g_feTexDict.Alloc(texId, layer);
    }
    if (target < 0.0f) {
        target = 0.0f;
    } else {
        CVec4 tint = *(const CVec4 *)g_feCameraTarget;
        tint.w = target;
        if (!Raw<CFeSprite *>(0x34))
            Raw<CFeSprite *>(0x34) = (CFeSprite *)g_feTexDict.Alloc(texId, layer);
        CVec2 pos(g_fe_56FD58, g_fe_56FD54);
        CVec2 pivot(0.0f, 0.0f);
        CVec2 size(0.0f, g_fe_56FD0C);
        Raw<CFeSprite *>(0x34)->SetImage(&pos, &pivot, &size, &tint, g_feTexture464658, &g_fe_56FD68, &g_fe_56FD70, 0);
    }
    const CVec4 &cam = *(const CVec4 *)g_feCameraTarget;
    FadeImage(Raw<CFeSprite *>(0x24), 0.0f, g_fe_56FD98, cam);
    FadeImage(Raw<CFeSprite *>(0x30), g_fe_56FDC4, g_fe_56FDB0, cam);
    FadeIcon(Raw<CFeSprite *>(0x28), g_fe_56FE18, 1.0f, target, g_fe_56FD30, cam);
    FadeIcon(Raw<CFeSprite *>(0x2C), g_fe_56FDA8, target, 1.0f, g_fe_56FE08, cam);
}

// esc66 (esc44 wrapper): called straight from Slot0's aligned body, CB3FrontEnd::StreamReady 0x151D0's callee
// CMovieFrame::Create 0x1C9200 lost EBX in the final link (tools/ebxhunt.py).
static __forceinline bool IconStreamReady()
{
    return g_frontEnd.StreamReady();
}

// FUNCTION: 0x000ba6a0 ?Slot0@CB3BackgroundComponent@@ (NONMATCHING the game has an `and esp,-8` frame (EBX=this, EDI/ESI saved, limit at [esp+0x10]); ours has a plain EBP frame with ESI=this because the harness does not put Slot0 in alignment mode (stand-ins for Start/Update/FadeTo/Setup need ALIGN_NEED + an aligned provider, R7b) and uses the limit variable as the minss operand through the arg slot; control flow, x87 time conversion and jump-table cases are written to the decoded game flow; tried: one build)
// esc209: CFeCamera::Setup re-declared (out, anchor, colour, pivot, size) and its stand-in given the real body
// (this=ESI, size=ECX, pivot=EDI): 254 -> 140.
// Per-frame update (slot 0; the argument is the frame time as a float): fades by m_style, loads
// the movie and sets the camera sprite up once it streams.
void CB3BackgroundComponent::Slot0(int arg)
{
    float dt = *(float *)&arg;
    float limit = 0.8f;
    switch (m_style) {
    case 10:
        if (m_fadeTime > 0.0f) {
            float now = (float)*(unsigned *)((char *)&g_frontEnd + 0x22C) * 0.001f + 0.44f;
            if (now > m_fadeTime) {
                limit = 1.0f;
                float v = (now - m_fadeTime) * g_fe_56FDCC;
                FadeTo(MinF(v, limit));
                return;
            }
        }
        // fall through
    case 1:
        limit = 0.0f;
        if (m_fade < 0.0f && Raw<void *>(0x34)) {
            g_feTexDict.Free(m_layer + 1, Raw<void *>(0x34));
            Raw<void *>(0x34) = 0;
        }
        break;
    case 0:
        break;
    case 8:
        if (g_feFlag_55927D != m_64) {
            if (g_feFlag_55927D) {
                Start(0);
                Update();
                m_64 = g_feFlag_55927D;
                return;
            }
            Close();
            m_64 = g_feFlag_55927D;
        }
        return;
    case 9:
        if (g_feFlag_55927D != m_64) {
            m_64 = g_feFlag_55927D;
            if (g_feFlag_55927D)
                FadeTo(1.0f);
            else
                FadeTo(0.8f);
        }
        return;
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
        float speed;
        if (0.4f > m_fade) {
            speed = m_fade * g_fe_56FDCC;
        } else {
            speed = 1.0f;
            m_fade = -1.0f;
        }
        m_fade = m_fade + dt;
        FadeTo((limit - 1.0f) * speed + 1.0f);
    }
    if (m_65 && m_67 && m_66 && g_fe_4D4244 == 0x17) {
        CVec2 pivot(0.0f, 0.0f);
        CVec2 size(g_fe_56FD58, 352.0f);
        CVec2 anchor(0.0f, 64.0f);
        g_feCamera.Setup((CFeSpriteDef *)m_handle, &anchor, (const CVec4 *)((char *)this + 0x10), &pivot, &size);
        m_65 = false;
    }
}

// ---- the boot loop: the intro movie screen opens the fader in mode 2 (Open was an MVP draft until p563) ----
#include "app/feloader.h"
#include "frontend/femisc.h"
extern int     g_fe_4D4248;             // 0x004D4248 (g_frontEnd+0x240)
extern CVec4   g_feListColour;          // 0x00557980 (placeholder name)
extern CVec2   g_feUnitUV5576B0[2];     // 0x005576B0 (uv0, uv1 of the unit rectangle)
extern CTexture *g_feTexture464718;     // 0x00464718

// FUNCTION: 0x000b9620 ?Open@CB3BackgroundComponent@@ (NONMATCHING draft from the disassembly, harness-visible since p563; this on the stack, mode on the stack, ret 8)
// Opens the fader/overlay in `mode`: 0/1 a 64..352 box (over the movie when the loader mode is 0x17), fading
// to 0.8 / out; 2 the full-screen movie picture plus a 10x10 marker sprite; 3/6 a plain full-screen rectangle;
// 5 the letterbox texture; 9 fade to 1.0/0.8; 10 the movie box fading in; 11 no sprite; others restart.
bool CB3BackgroundComponent::Open(int mode)
{
    CONV_STACK_THIS();                  // this and mode on the stack, ret 8 (as the old stand-ins; keeps the callers' matches)
    CONV_STACK(mode);
    int layer = m_layer;
    int texId = g_feTexDict.m_textureId;
    m_active = true;
    m_0B = false;
    m_style = (char)mode;
    m_64 = g_feFlag_55927D;
    m_fade = -1.0f;
    m_fadeTime = -1.0f;
    m_68 = false;
    g_feTexDict.m_layers[layer + 2].mode = 16;
    g_feTexDict.m_layers[layer + 1].mode = 8;
    CVec4 &tint = *(CVec4 *)((char *)this + 0x10);
    switch (mode) {
    case 0:
    case 1: {
        m_handle = (int)g_feTexDict.Alloc(texId, layer);
        if (mode == 0) {
            if (g_fe_4D4248 != 0x1A) {
                g_frontEnd.Func_154A0();
                g_fe_4D4248 = 0x1A;
            }
        } else {
            g_fe_4D4248 = 0x1A;
        }
        tint = *(const CVec4 *)g_feCameraTarget;
        CVec2 size(g_fe_56FD58, 352.0f);
        CVec2 anchor(0.0f, 64.0f);
        CVec2 pivot(0.0f, 0.0f);
        if (g_fe_4D4244 == 0x17) {
            g_feCamera.Setup((CFeSpriteDef *)m_handle, &anchor, &tint, &pivot, &size);
        } else {
            m_67 = false;
            m_66 = false;
            m_65 = true;
            ((CFeSpriteDef *)m_handle)->SetupRect(&anchor, &pivot, &size, &g_feListColour);
        }
        FadeTo(mode == 0 ? 0.8f : -1.0f);
        Update();
        return true;
    }
    case 2: {
        CFeSpriteDef *spr = g_feTexDict.Alloc(texId, layer);
        m_handle = (int)spr;
        CVec2 size(g_fe_56FD58, 480.0f);
        CVec2 anchor(0.0f, 0.0f);
        CVec2 pivot(0.0f, 0.0f);
        g_feCamera.Setup(spr, &anchor, (const CVec4 *)g_feCameraTarget, &pivot, &size);
        CFeSprite *mark = (CFeSprite *)g_feTexDict.Alloc(texId, layer + 2);
        *(CFeSprite **)((char *)this + 0x38) = mark;
        CVec2 pos(0.0f, 0.0f);
        CVec2 mpivot(0.0f, 0.0f);
        CVec2 msize(10.0f, 10.0f);
        CVec4 colour(_mm_setzero_ps());
        mark->SetImage(&pos, &mpivot, &msize, &colour, g_feTexture464658, &g_feUnitUV5576B0[0], &g_feUnitUV5576B0[1], 0);
        return true;
    }
    case 3:
    case 6: {
        CFeSpriteDef *spr = g_feTexDict.Alloc(texId, layer);
        m_handle = (int)spr;
        CVec2 size(g_fe_56FD58, g_fe_56FDE8);
        CVec2 pivot(0.0f, 0.0f);
        CVec2 anchor(0.0f, 0.0f);
        spr->SetupRect(&anchor, &pivot, &size, &g_feListColour);
        return true;
    }
    case 5: {
        CFeSprite *spr = (CFeSprite *)g_feTexDict.Alloc(texId, layer);
        m_handle = (int)spr;
        CVec2 pos(0.0f, 64.0f);
        CVec2 pivot(0.0f, 0.0f);
        CVec2 size(g_fe_56FD58, 384.0f);
        spr->SetImage(&pos, &pivot, &size, (const CVec4 *)g_feCameraTarget, g_feTexture464718, &g_feUnitUV5576B0[0],
                      &g_feUnitUV5576B0[1], 0);
        break;
    }
    case 7:
        return true;
    case 8:
        if (!m_64)
            return true;
        // fall through
    default:
        Start(0);
        Update();
        return true;
    case 9:
        FadeTo(m_64 ? 1.0f : 0.8f);
        Update();
        return true;
    case 10: {
        m_67 = true;
        m_66 = true;
        m_fade = 0.0f;
        CFeSpriteDef *spr = g_feTexDict.Alloc(texId, layer);
        m_handle = (int)spr;
        CVec2 size(g_fe_56FD58, 352.0f);
        CVec2 anchor(0.0f, 64.0f);
        CVec2 pivot(0.0f, 0.0f);
        g_feCamera.Setup(spr, &anchor, (const CVec4 *)g_feCameraTarget, &pivot, &size);
        FadeTo(-1.0f);
        Update();
        return true;
    }
    case 11:
        m_handle = 0;
        tint = *(const CVec4 *)g_feCameraTarget;
        break;
    }
    FadeTo(-1.0f);
    Func_BA1C0(-1.0f);
    return true;
}

// ---- 0xBA1C0 (promoted from the mvploop84 MVP draft; this=ESI, t on the stack, ret 4) ----
// The sibling of FadeTo for the loader picture: allocates its four sprites at +0x38/+0x3C/+0x40/+0x44 (layer + 2)
// on first use and lays them out over g_feTexture464660: +0x38 the picture at (0, 0) with its original size
// (width g_fe_56FD78, height g_fe_56FD20 + 1) and +0x44 a bottom strip at y = g_fe_56FDC4, both Draw2DImage; +0x3C
// and +0x40 two icon quads (DrawFeQuadIcon90) at y = g_fe_56FE18 + 1 and g_fe_56FDA8 whose +0x30/+0x34 floats are
// (1.0, flag) and (flag, 1.0). flag is 0 for t < 0 (every caller passes -1: OpenCarShow 0x717B0 and the other
// car-show/lobby screens) and t otherwise (the t >= 0 case also rebuilds a fifth sprite at +0x48 through SetImage
// with the tint g_fe_557970.w = t; not drafted here). While this was a trap (round 83) the picture sprite kept
// the loader movie's layout on the car-select screen, drawing the stale movie texture as noise over the scene.
static __forceinline void BA1C0Sprite(CFeSprite *s, float posY, float height, float uvBottom, float f0, float f1,
                                      bool image, float base, float right, float width)
{
    int *raw = (int *)s;
    if (image) {
        raw[0xC] = (int)g_feTexture464660;
        raw[0xD] = 0;
    } else {
        ((float *)s)[0xC] = f0;
        ((float *)s)[0xD] = f1;
    }
    CVec2 uv0(base, base);
    CVec2 uv1(right - base, uvBottom);
    raw[8] = ((const int *)&uv0)[0];
    raw[9] = ((const int *)&uv0)[1];
    raw[0xA] = ((const int *)&uv1)[0];
    raw[0xB] = ((const int *)&uv1)[1];
    s->Place(CVec2(0.0f, posY), CVec2(0.0f, 0.0f), CVec2(width, height), g_fe_557970,
             image ? (PFN_FeSpriteFn)Draw2DImage : (PFN_FeSpriteFn)DrawFeQuadIcon90);
}

// FUNCTION: 0x000ba1c0 ?Func_BA1C0@CB3BackgroundComponent@@QAEXM@Z (NONMATCHING register numbering and frame: same instruction stream, but the game keeps zero/t/base/right/width in XMM1/3/2/7/6 (ours 2/4/1/3/6) and its frame is 0x38 (ours 0x48, the colour CVec4 and uv/pos temps are not packed like the game's); tried: 4 builds: Place helper with float stores, CVec2 uv0/uv1 int-copy helper, hoisted base/right/width locals, flag assigned per arm)
void CB3BackgroundComponent::Func_BA1C0(float t)
{
    int layer = m_layer + 2;
    int texId = g_feTexDict.m_textureId;
    if (!Raw<CFeSprite *>(0x38)) {
        for (int i = 0; i < 4; i++)
            Raw<CFeSprite *>(0x38 + i * 4) = (CFeSprite *)g_feTexDict.Alloc(texId, layer);
    }
    float base = g_fe_56FD1C;
    float right = g_fe_56FDD8;
    float width = g_fe_56FD78;
    float flag;
    if (t < 0.0f) {
        flag = 0.0f;
    } else {
        CVec4 colour = g_fe_557970;
        colour.w = t;
        if (!Raw<CFeSprite *>(0x48))
            Raw<CFeSprite *>(0x48) = (CFeSprite *)g_feTexDict.Alloc(texId, layer);
        CVec2 pos(0.0f, g_fe_56FD0C);
        CVec2 pivot(0.0f, 0.0f);
        CVec2 size(width, g_fe_56FD54);
        CVec2 uv0(base, base);
        CVec2 uv1(right - base, (g_fe_56FD54 + 16.0f) * 0.0625f - base);
        Raw<CFeSprite *>(0x48)->SetImage(&pos, &pivot, &size, &colour, g_feTexture464660, &uv0, &uv1, 0);
        flag = t;
    }
    float k = g_fe_56FD20;
    float p = g_fe_56FD64;
    BA1C0Sprite(Raw<CFeSprite *>(0x38), 0.0f, k + 1.0f, k * 0.0625f - base, 0.0f, 0.0f, true, base, right, width);
    BA1C0Sprite(Raw<CFeSprite *>(0x44), g_fe_56FDC4, k, k * 0.0625f - base, 0.0f, 0.0f, true, base, right, width);
    BA1C0Sprite(Raw<CFeSprite *>(0x3C), g_fe_56FE18 + 1.0f, p, p * 0.0625f - base, 1.0f, flag, false, base, right,
                width);
    BA1C0Sprite(Raw<CFeSprite *>(0x40), g_fe_56FDA8, p, p * 0.0625f - base, flag, 1.0f, false, base, right, width);
}

// FUNCTION: 0x000ba990 (NONMATCHING only the `xor ebx,ebx` zero is scheduled after the m_67/m_66 stores and the +0x20 load (game: before them); this=EAX, the precomputed layer+k locals, the rolled do-while over +0x24/+0x38 and the m_65 store slot match; tried: layer locals in game lea order, m_65 after a copy of the +0x20 sprite (bool copy materialises setne), flag stores after the locals; sv46_03: ~20 orderings of the layer locals/m_67/m_66/m_65 stores, chained `m_67 = m_66 = true`, flags first, m_handle member vs copy local, indexed for loop - none moves the xor; suspect: scheduler tie on the constant-zero web, not source order; best score 8. M2 fixed a draft bug: +0x50 is freed in layer+5, not +1)
// Closes the fader: frees its sprites (+0x20 layer, +0x4C/+0x58 layers 3/4, +0x50 layer 1, +0x54 layer 4, the
// five +0x24 sprites in layer 1 and the five +0x38 sprites in layer 2).
void CB3BackgroundComponent::Close()
{
    int layer = m_layer;
    int layer1 = layer + 1;
    int layer2 = layer + 2;
    int layer5 = layer + 5;
    int layer4 = layer + 4;
    m_67 = true;
    m_66 = true;
    int layer3 = layer + 3;
    char *p = (char *)this;
    m_65 = false;
    if (m_handle) { g_feTexDict.Free(layer, (void *)m_handle); m_handle = 0; }
    void *&s4c = *(void **)(p + 0x4C);
    if (s4c) { g_feTexDict.Free(layer3, s4c); s4c = 0; }
    void *&s58 = *(void **)(p + 0x58);
    if (s58) { g_feTexDict.Free(layer4, s58); s58 = 0; }
    void *&s50 = *(void **)(p + 0x50);
    if (s50) { g_feTexDict.Free(layer5, s50); s50 = 0; }
    void *&s54 = *(void **)(p + 0x54);
    if (s54) { g_feTexDict.Free(layer4, s54); s54 = 0; }
    void **b = (void **)(p + 0x38);
    int n = 5;
    do {
        if (b[-5]) { g_feTexDict.FreeInline(b[-5], layer1); b[-5] = 0; }
        if (b[0]) { g_feTexDict.FreeInline(b[0], layer2); b[0] = 0; }
        b++;
    } while (--n);
}
