// The boot / front-end loader task (vtable 0x3A9154; config/tu_split.csv tu 4, 0x114E0-0x13B20).
// Out-of-line header inlines head the TU (0x114E0-0x11FB0, tracked in src/core/vec4.cpp); own code
// starts at 0x11FB0. include/app/boottask.h describes the class.
#include "core/defs.h"
#include "core/maths.h"
#include "game/input.h"
#include "app/boottask.h"
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "debug/entitymgr.h"
#include "app/racetask.h"
#include "app/feloadtask.h"
#include "game/racers.h"
#include "render/graphicsmgr.h"
#include "render/water.h"
#include "physics/physicsdebug.h"
#include "cg1/viewcamera.h"
#include "rw/rwcore.h"

// The active online player's pad.
static __forceinline CPad *ActiveOnlinePad()
{
    return (CPad *)&g_onlinePlayers[g_onlineActivePlayer];
}

// FUNCTION: 0x00011FB0
bool OnlinePadAxis14Latch(char *obj)
{
    CPad *pad = ActiveOnlinePad();
    char *latch = obj + 0x24C;
    float v = pad->Value(14);
    if (Abs(v) < 0.3f) {
        if (latch)
            *latch = 0;
        return false;
    }
    if (latch) {
        if (*latch)
            return false;
        *latch = 1;
    }
    return true;
}

// FUNCTION: 0x00012040
bool OnlinePadAxis1Latch(char *obj)
{
    CPad *pad = ActiveOnlinePad();
    char *latch = obj + 0x230;
    float v = pad->Value(1);
    if (Abs(v) < 0.3f) {
        if (latch)
            *latch = 0;
        return false;
    }
    if (latch) {
        if (*latch)
            return false;
        *latch = 1;
    }
    return true;
}

// FUNCTION: 0x000120D0
bool OnlinePadAxis15Latch(char *obj)
{
    CPad *pad = ActiveOnlinePad();
    char *latch = obj + 0x231;
    float v = pad->Value(15);
    if (Abs(v) < 0.3f) {
        if (latch)
            *latch = 0;
        return false;
    }
    if (latch) {
        if (*latch)
            return false;
        *latch = 1;
    }
    return true;
}

// FUNCTION: 0x00012170
bool OnlinePadAxis12Latch(char *obj)
{
    CPad *pad = ActiveOnlinePad();
    char *latch = obj + 0x232;
    float v = pad->Value(12);
    if (Abs(v) < 0.3f) {
        if (latch)
            *latch = 0;
        return false;
    }
    if (latch) {
        if (*latch)
            return false;
        *latch = 1;
    }
    return true;
}

// FUNCTION: 0x00012200
bool OnlinePadAxis0Active()
{
    CPad *pad = ActiveOnlinePad();
    float v = pad->Value(0);
    if (Abs(v) < 0.3f)
        return false;
    return true;
}

// FUNCTION: 0x00012280
bool OnlinePadAxis21Active()
{
    CPad *pad = ActiveOnlinePad();
    float v = pad->Value(21);
    if (Abs(v) < 0.3f)
        return false;
    return true;
}

// FUNCTION: 0x00012300
bool OnlinePadAxis20Active()
{
    CPad *pad = ActiveOnlinePad();
    float v = pad->Value(20);
    if (Abs(v) < 0.3f)
        return false;
    return true;
}

// FUNCTION: 0x00012380
bool OnlinePadAxis19Active()
{
    CPad *pad = ActiveOnlinePad();
    float v = pad->Value(19);
    if (Abs(v) < 0.3f)
        return false;
    return true;
}

// FUNCTION: 0x00012400
bool OnlinePadAxis16Active()
{
    CPad *pad = ActiveOnlinePad();
    float v = pad->Value(16);
    if (Abs(v) < 0.3f)
        return false;
    return true;
}

// FUNCTION: 0x00012480
bool OnlinePadAxis18Active()
{
    CPad *pad = ActiveOnlinePad();
    float v = pad->Value(18);
    if (Abs(v) < 0.3f)
        return false;
    return true;
}

// FUNCTION: 0x00012500
bool OnlinePadAxis17Active()
{
    CPad *pad = ActiveOnlinePad();
    float v = pad->Value(17);
    if (Abs(v) < 0.3f)
        return false;
    return true;
}

// FUNCTION: 0x00012580
float OnlinePadValue26()
{
    CPad *pad = ActiveOnlinePad();
    return pad->Value(26);
}

// FUNCTION: 0x000125E0
float OnlinePadClamped24()
{
    CPad *pad = ActiveOnlinePad();
    float v = pad->Value(24);
    if (Abs(v) < 0.3f)
        return 0.0f;
    return ClampF(v, -1.0f, 1.0f);
}

// FUNCTION: 0x000126A0
float OnlinePadClamped25()
{
    CPad *pad = ActiveOnlinePad();
    float v = pad->Value(25);
    if (Abs(v) < 0.3f)
        return 0.0f;
    return ClampF(v, -1.0f, 1.0f);
}

// FUNCTION: 0x00012760
void CBootTask::Reset()
{
    mode = 0;
    owner = 0;
    reset = true;
    m_sub.Slot0();
    m_step = 1;
}

// The boot task's own fields (this TU's view; placeholder names; they lie inside the 0x1D0..0x244
// range include/app/boottask.h calls the nested member).
struct SBootState
{
    char  m_pad000[0x220];
    float m_220, m_224, m_228, m_22c;
    bool  m_230, m_231, m_232, m_233, m_234;
    char  m_pad235[3];
    int   m_238, m_23c;
    float m_240;
    int   m_step;                       // +0x244
    int   m_248;
    bool  m_24c, m_24d;
    char  m_pad24e[2];
    float m_fade;                       // +0x250 fade level 0..1
    int   m_fadeState;                  // +0x254 0 off, 1 fading in, 2 on, 3 fading out
    char  m_pad258[8];
    float m_260, m_264, m_268;
    char  m_pad26c[4];
    float m_270, m_274, m_278;
    char  m_pad27c[4];
    float m_280, m_284, m_288;
    char  m_pad28c[4];
    float m_290;
    int   m_294;
    char  m_pad298[0x320 - 0x298];
    float m_320[6];
};

// FUNCTION: 0x00012790
// The `return false` arm is the else of a wrapping if: VC7.1 lays the else after the fall-through into case 2
// (at the function end); `if (delay > 0) return false;` puts it right after the test (esc33).
bool CBootTask::Start()
{
    SBootState *d = (SBootState *)this;
    switch (d->m_step) {
    case 1:
    case 0x18:
        if (g_raceStartDelay <= 0) {
        if (g_localOwnerId != 1)
            g_localOwnerId = 1;
        d->m_step = 2;
        g_raceViewReset = false;
        g_raceViewFlag = false;
        if (g_bootKeepView == 0) {
            d->m_220 = 20.0f;
            d->m_224 = -135.0f;
        }
        d->m_228 = 0.0f;
        d->m_22c = 5.0f;
        d->m_238 = 0;
        d->m_23c = 1;
        d->m_240 = 1.0f;
        d->m_248 = 2;
        d->m_260 = 1.0f;
        d->m_264 = 0.0f;
        d->m_268 = 0.0f;
        d->m_270 = 0.0f;
        d->m_274 = 1.0f;
        d->m_278 = 0.0f;
        d->m_280 = 0.0f;
        d->m_284 = 0.0f;
        d->m_288 = 1.0f;
        d->m_fadeState = 0;
        d->m_fade = 0.0f;
        d->m_294 = 0;
        d->m_290 = 0.0f;
        d->m_24d = false;
        d->m_24c = false;
        d->m_234 = false;
        } else return false;
    case 2:
        StartRace();
        d->m_230 = false;
        d->m_231 = false;
        d->m_232 = false;
        d->m_233 = false;
        d->m_234 = false;
        for (int i = 0; i < 6; i++)
            d->m_320[i] = 0.0f;
        return true;
    default:
        return true;
    }
    return false;
}

// The racer's view of the screen fade (0x12930: this=ESI, racer part A=EAX, part B on the stack).
struct SBootFadeSrc
{
    char        m_pad000[0xC];
    signed char m_count;                // +0x0C
    char        m_pad00d[0xAFC - 0xD];
    float       m_levels[1];            // +0xAFC
};
struct SBootFadeA
{
    char          m_pad000[0x40];
    SBootFadeSrc *m_src;                // +0x40
};
struct SBootFadeB
{
    char  m_pad000[0xF60];
    float m_out[1];                     // +0xF60
};

// FUNCTION: 0x00012930
void CBootTask::UpdateFade(SBootFadeA *a, SBootFadeB *b)
{
    SBootState *d = (SBootState *)this;
    SBootFadeSrc *src = a->m_src;
    if (OnlinePadAxis0Active()) {
        switch (d->m_fadeState) {
        case 0:
            d->m_fadeState = 1;
            break;
        case 2:
            d->m_fadeState = 3;
            break;
        }
    }
    switch (d->m_fadeState) {
    case 1:
        if (1.0f > d->m_fade) {
            d->m_fade += g_frameTime * 2.0f;
            d->m_fade = ClampF(d->m_fade, 0.0f, 1.0f);
        } else {
            d->m_fadeState = 2;
        }
        break;
    case 3:
        if (d->m_fade > 0.0f) {
            d->m_fade -= g_frameTime * 2.0f;
            d->m_fade = ClampF(d->m_fade, 0.0f, 1.0f);
        } else {
            d->m_fadeState = 0;
        }
        break;
    }
    for (int i = 0; i < src->m_count; i++)
        b->m_out[i] = src->m_levels[i] * d->m_fade;
}

extern "C" void RwXbDrawWithState(int mode, int b, int a, int size);   // 0x001D7D50 (cdecl)
extern float g_shadowConst[4];          // 0x004D6730 (vertex shader constant 0x70)

static inline CVec4 &BtVecAt(void *base, int off) { return *(CVec4 *)((char *)base + off); }
static inline float &BtFloatAt(void *base, int off) { return *(float *)((char *)base + off); }
static inline CMatrix &BtMatAt(void *base, int off) { return *(CMatrix *)((char *)base + off); }
static inline CVec4 BtSplat(float f)
{
    float t = f;
    CVec4 r;
    r.v = _mm_load1_ps(&t);
    return r;
}

// The arrow's element type has an empty out-of-line constructor in the game (0x1A9C40): the local array is
// built through the vector constructor iterator (0x11000) with that constructor.
struct SBtArrow : CDebugArrow
{
    SBtArrow();
};
__declspec(noinline) SBtArrow::SBtArrow() {}

// FUNCTION: 0x000134d0 ?Render@CBootTask@@UAEXXZ (NONMATCHING 300 diff lines; first draft from the disassembly, structure and callees in order; the game keeps matrix=EDI/body=ESI (ours swapped), frame 0x1054 (ours 0x1044, 16 bytes of locals missing), RwCameraBeginUpdate call set-up differs; the arrow loops are the inlined body of CPhysicsBody::DrawOverlay's loops 1 and 2 with colours scaled to 255, written after src/physics/physics_003.cpp; tried: SBtArrow with out-of-line ctor for the vector constructor iterator, DrawOverlay/Update/BeginFrame stand-ins in the original conventions)
// Clears the screen, starts the first racer's camera and, when the task's draw flag (+0x24D) is set, draws the
// racer's debug overlay: through CPhysicsBody::DrawOverlay in mode 2, else 20 arrows (8 suspension axes + 12
// wheel axes) drawn as one line list.
void CBootTask::Render()
{
    D3DDevice_Clear(0, NULL, 0xF3, 0, 1.0f, 0);
    g_feClearedFlag = true;
    g_viewCamera.Update();
    g_invViewWidth = 1.0f / g_viewCamera.m_viewWindow.x;
    g_entityMgr.BeginFrame();
    char *racer = (char *)g_raceState.racers[0];
    CMatrix *matrix = (CMatrix *)(racer + 0x10);
    void *owner = racer + 0x90;
    void *model = *(void **)((char *)matrix + 0x40);
    if (*((char *)this + 0x24d)) {
        RwCameraBeginUpdate(g_viewCamera.m_camera);
        g_currentView = &g_viewCamera;
        g_currentView2 = &g_boostEffectView;
        char *gm = (char *)&g_graphicsManager;
        *(float *)(gm + 0x9a0) = *(float *)((char *)g_currentView->m_camera + 0x68);
        *(float *)(gm + 0x9a4) = *(float *)((char *)g_currentView->m_camera + 0x6c);
        *(int *)(gm + 0x990) = 0;
        *(int *)(gm + 0x994) = 0;
        *(int *)(gm + 0x998) = *(int *)((char *)g_currentView + 0x78);
        *(int *)(gm + 0x99c) = *(int *)((char *)g_currentView + 0x7c);
        UpdateViewBlock(0, gm + 0x500, &g_graphicsManager);
        if (*(int *)((char *)this + 0x248) == 2) {
            ((CPhysicsBody *)owner)->DrawOverlay((CPhysicsDebug *)((char *)owner + 0x300), matrix);
        } else {
            SBtArrow arrows[20];
            CVec4 red, yellow;
            red.x = 255.0f;    red.y = 0.0f;      red.z = 0.0f; red.w = 255.0f;
            yellow.x = 255.0f; yellow.y = 255.0f; yellow.z = 0.0f; yellow.w = 255.0f;
            CVec4 k02a = BtSplat(0.2f);
            CVec4 k03a = BtSplat(0.3f);
            CVec4 k02b = BtSplat(0.2f);
            CVec4 k03b = BtSplat(0.3f);
            for (int i = 0; i < 8; i++) {
                float s = BtFloatAt(model, 0xa70 + i * 4);
                CVec4 &p = BtVecAt(owner, 0x730 + i * 0x40);
                CVec4 &q = BtVecAt(owner, 0x720 + i * 0x40);
                CVec4 &r = BtVecAt(owner, 0x700 + i * 0x40);
                CVec4 d = Vec4Add(p, q * s);
                CVec4 h1;
                h1.v = _mm_add_ps(d.v, _mm_mul_ps(_mm_mul_ps(_mm_sub_ps(r.v, q.v), k02b.v), k03b.v));
                CVec4 nr = -r;
                CVec4 h2;
                h2.v = _mm_add_ps(d.v, _mm_mul_ps(_mm_mul_ps(_mm_sub_ps(nr.v, q.v), k02a.v), k03a.v));
                arrows[i].Set(red, p, d, h1, h2);
            }
            for (int i = 0; i < 6; i++) {
                for (int k = 0; k < 2; k++) {
                    int j = i * 2 + k;
                    CMatrix r = BtMatAt(owner, 0xc00 + j * 0x40) * BtMatAt(owner, 0x180 + i * 0x40);
                    CMatrix m;
                    m = r;
                    float s = BtFloatAt(model, 0xa90 + j * 4);
                    CVec4 d = Vec4Add(r.row[3], r.row[2] * s);
                    CVec4 h1;
                    h1.v = _mm_add_ps(d.v, _mm_mul_ps(_mm_mul_ps(_mm_sub_ps(r.row[0].v, r.row[2].v), k02b.v), k03b.v));
                    CVec4 nr = -m.row[0];
                    CVec4 h2;
                    h2.v = _mm_add_ps(d.v, _mm_mul_ps(_mm_mul_ps(_mm_sub_ps(nr.v, m.row[2].v), k02a.v), k03a.v));
                    arrows[8 + j].Set(yellow, m.row[3], d, h1, h2);
                }
            }
            BeginDebugDraw();
            SetDebugUntextured();
            D3DDevice_SetVertexShaderConstant4(0x70, g_shadowConst);
            RwXbDrawWithState(2, 0x78, (int)arrows, 0x20);
            ResetAlphaBlend();
        }
        RwCameraEndUpdate(g_currentView->m_camera);
        g_currentView = 0;
        g_currentView2 = 0;
    }
}

// FUNCTION: 0x00013ad0
void CBootTask::Stop()
{
    reset = true;
    if (owner)
        owner->Slot2();
    if (mode)
        mode->Stop();
    m_sub.Slot3();
    int *delay = &g_raceStartDelay;
    *delay = 2;
    m_step = 0x18;
}
