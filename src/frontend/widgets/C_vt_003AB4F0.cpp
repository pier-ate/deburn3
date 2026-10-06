// Widget C_vt_003AB4F0 (g_widgetMgr+0x0000), the screen fader/overlay (config/tu_split.csv
// tu 285, 0xB9620-0xBAB00, .CRT$XCU segment 270: headers H1 H2 H3 H5 H4 H6). Only Release is
// decompiled so far.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"
#include "frontend/C_vt_003AB5D8.h"

// FUNCTION: 0x000ba980
void C_vt_003AB4F0::Release()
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

// FUNCTION: 0x000ba100 ?Update@C_vt_003AB4F0@@QAEXXZ (NONMATCHING only scheduling: game loads g_feTextureId into ECX before the movsx of m_layer, and sinks the m_38 store and the g_feTexture464660 load to just before the SetImage argument pushes; frame/locals/stores match; tried: local layer/texId, tex local, store at the end/after uv0/directly after Alloc)
// Builds the fader's image sprite (+0x38) from the texture the front end loaded.
void C_vt_003AB4F0::Update()
{
    CFeSprite *spr = (CFeSprite *)g_feTexDict.Alloc(m_layer + 2, g_feTextureId);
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

// FUNCTION: 0x000b9c30 (NONMATCHING scheduling only: orig loads g_feTexture464658/g_feCameraTarget before push 0 and stores colour then the float stores in a different order; frame/convention match; tried: ternary vs if/else base colour, local decl orders)
// Builds the fader's arrow sprite (+0x24), tinted by the camera target (this=ESI).
void C_vt_003AB4F0::Start(int mode)
{
    CFeSprite *spr = (CFeSprite *)g_feTexDict.Alloc(m_layer + 1, g_feTextureId);
    Raw<CFeSprite *>(0x24) = spr;
    CVec4 base;
    if ((char)mode)
        base = g_fe_406670;
    else
        base = g_fe_406680;
    CVec4 colour;
    colour = base * *(const CVec4 *)g_feCameraTarget;
    CVec2 uv1(g_fe_56FDE4, g_fe_56FD48);
    CVec2 size(g_fe_56FD58, g_fe_56FDE8);
    CVec2 uv0(0.0f, 0.0f);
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

// FUNCTION: 0x000b9d10 ?FadeTo@C_vt_003AB4F0@@QAEXM@Z (NONMATCHING prologue/frame, the 4-sprite alloc loop and the stores of each sprite match structurally; scheduling differs: the game loads g_fe_56FD58 into XMM2 right after the target compare (hoisted, shared by the SetImage pos and all Place sizes) and keeps target in XMM5 where ours has XMM4, with pos/size locals stored in another order; tried: one build (FadeImage/FadeIcon forceinline helpers over CFeSprite::Place))
// Sets the fader to `target` (0..1): allocates its five sprites on first use, rebuilds the
// camera-tinted image (+0x34) with alpha = target and refreshes the four overlay quads.
void C_vt_003AB4F0::FadeTo(float target)
{
    int layer = m_layer + 1;
    int texId = g_feTextureId;
    if (!Raw<CFeSprite *>(0x24)) {
        for (int i = 0; i < 4; i++)
            Raw<CFeSprite *>(0x24 + i * 4) = (CFeSprite *)g_feTexDict.Alloc(layer, texId);
    }
    if (target < 0.0f) {
        target = 0.0f;
    } else {
        CVec4 tint = *(const CVec4 *)g_feCameraTarget;
        tint.w = target;
        if (!Raw<CFeSprite *>(0x34))
            Raw<CFeSprite *>(0x34) = (CFeSprite *)g_feTexDict.Alloc(layer, texId);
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

// FUNCTION: 0x000ba6a0 ?Slot0@C_vt_003AB4F0@@ (NONMATCHING the game has an `and esp,-8` frame (EBX=this, EDI/ESI saved, limit at [esp+0x10]); ours has a plain EBP frame with ESI=this because the harness does not put Slot0 in alignment mode (stand-ins for Start/Update/FadeTo/Setup need ALIGN_NEED + an aligned provider, R7b) and uses the limit variable as the minss operand through the arg slot; control flow, x87 time conversion and jump-table cases are written to the decoded game flow; tried: one build)
// Per-frame update (slot 0; the argument is the frame time as a float): fades by m_style, loads
// the movie and sets the camera sprite up once it streams.
void C_vt_003AB4F0::Slot0(int arg)
{
    float dt = *(float *)&arg;
    float limit = 0.8f;
    switch (m_style) {
    case 10:
        if (m_fadeTime > 0.0f) {
            float now = (float)*(unsigned *)((char *)&g_feLoader + 0x22C) * 0.001f + 0.44f;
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
            g_feTexDict.Free(Raw<void *>(0x34), m_layer + 1);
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
        m_66 = g_feLoader.LoadMovie();
        m_fade = 0.0f;
    } else if (!m_67) {
        m_67 = g_feLoader.StreamReady();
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
        g_feCamera.Setup((CFeSpriteDef *)m_handle, &size, &anchor, (const CVec4 *)((char *)this + 0x10), &pivot);
        m_65 = false;
    }
}
