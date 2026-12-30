// Harness driver for src/frontend/widgets/carview.cpp.
// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"
#define FE_FEFREE
#define FE_ALLOC
#include "frontend/widgetmgr.h"
#include "frontend/feicons.h"
#include "core/maths.h"
#include "common/conv.h"
#include "core/valuedb.h"
#include "audio/sfxplayer.h"
#include "core/matrix.h"
#include "camera/pathcamera.h"
#include "cg1/viewcamera.h"
#include "frontend/widgets/widget_standins.h"
#include "app/feloader.h"
#include "camera/cartables.h"
#include "track/texdict.h"

// g_valueDB: carview.vdbptr.nogl.cpp (i4x, i3a rule 1)
// 0x1AEF80 CValueRegistry::Find: this in EDI (arrives directly), var on the stack, ret 4.
CValueEntry *CValueRegistry::Find(void *var)
{
    CONV_STACK(var);
    int seen = 0;
    for (int i = 0; seen < m_count && i < m_capacity; i++) {
        CValueEntry *e = &m_entries[i];
        if (e->type) {
            if (e->var == var)
                return &m_entries[i];
            seen++;
        }
    }
    return 0;
}

void *volatile g_escape4E8[] = { g_feShowCars, &g_frontEndShared.m_spritePool.m_layers, &g_frontEndShared.m_nextLayer, &g_frontEndShared.m_widgets };
void *volatile g_escapeSfx = &g_sfx;
#include "render/graphicsmgr.h"
CGraphicsManager g_graphicsManager;     // 0x004D6170 (b7x: holds g_viewCamera and g_invViewWidth)
void *volatile g_escapeView[] = { &g_graphicsManager, &g_timeStep };
// 0x1C8A60 CViewCamera::Update (this=EDI, kept), calls out.
void CViewCamera::Update()
{
    for (int i = 0; i < g_feSink[4]; i++) {
        g_feClob();
        g_feSink[5 + i] = (int)m_target;
    }
    m_viewWindow.x = m_invWindow.x;
}
void *volatile g_escapeCam = &g_frontEndShared.m_white;
// 0x142160 CSfxPlayer::StopStaticNoise (this=EDI): the real body (src/audio/pointsounds.cpp).
void CSfxPlayer::StopStaticNoise()
{
    CSfxVoice *voice = m_noiseVoice;
    if (voice) {
        RwSoundPlay(voice->sound, 0);
        RwSoundSetWave(voice->sound, 0);
        voice->active = false;
        voice->startDelay = 0.0f;
        voice->flags &= 1;
        m_noiseVoice = 0;
    }
}
extern "C" void RwSoundPlay(RwSound *sound, int flags) { g_feSink[0] = flags; g_feClob(); }
extern "C" void RwSoundSetWave(RwSound *sound, void *cb) { g_feSink[1] = (int)cb; g_feClob(); g_feSink[2] = 2; }
PIN_FUNC(RwSoundPlay);
PIN_FUNC(RwSoundSetWave);

extern "C" int __cdecl _purecall() { return 0; }
// Callees of UpdateLoadState (0xC0230, now real source): SetCar 0x18E670 (this=ESI, id on the stack, ret 8),
// PlayStaticNoise 0x142020 (this on the stack, ret 4), CB3CarouselComponent::SlotColour 0xBEB10 (this=ECX, slot=EAX).
#include "vehicle/vehiclemodel.h"
#include "audio/carscrape.h"
#include "frontend/carpictures.h"
void *volatile g_escapeLobby = &g_carousel;
int FindCarIndex(CgsID id);
extern const int g_vehicleCategory[8];
void CB3PlayerCar::SetCar(CgsID id)       // the real body (src/vehicle/vehiclemodel.cpp)
{
    m_carIdLo = (int)id;
    m_carIdHi = (int)(id >> 32);
    int index = FindCarIndex(id);
    if (index == -1)
        m_carCategory = 0;
    else
        m_carCategory = g_vehicleCategory[index];
}
void CSfxPlayer::PlayStaticNoise() { CONV_STACK_THIS(); g_feSink[13] = (int)this; g_feClob(); }
// Game: a leaf (MMX select + idiv), this=ECX, slot=EAX, caller-pop; `this` as a shift count keeps ECX.
int CB3CarouselComponent::SlotColour(int slot)
{
    g_feSink[14] = slot;
    g_feSink[16] = g_feSink[16] << (int)this;
    return g_feSink[15] % g_feSink[17];
}
// Data of UpdateUnlockCamera (0xC0960, now real source).
const CVec4 g_vecX = CVec4(_mm_set_ps(0, 0, 0, 1));         // 0x003F8110
const CVec4 g_vecY = CVec4(_mm_set_ps(0, 0, 1, 0));         // 0x003F8120
const CVec4 g_vecZ = CVec4(_mm_set_ps(0, 1, 0, 0));         // 0x003F8130
CVec4 g_vecOrigin;                      // 0x004A1F70
extern float g_unlockCameraAngles[];          // 0x003EB140
// The real 0x340E0 is the out-of-line COMDAT copy of the Lerp asm (vec4.h's LerpCall since esc383; asm
// naming its parameters; stack args, result slot in EAX). esc172: it must be a COMDAT (`inline
// __declspec(noinline)`), so UpdateUnlockCamera assumes the full XMM clobber set (ltcg-conventions R8); a plain
// definition lets LTCG see that only XMM0/XMM1 are written and case 3 keeps its zero in XMM2 (58 vs 28).
CVec4 g_lerpOut;
static __declspec(noinline) void EmitLerp() { g_lerpOut = LerpCall(g_vecX, g_vecY, 0.5f); }
void *volatile g_escapeC0960[] = { &g_unlockCameraAngles, &g_vecOrigin };
void CGtCamera::Construct() {}
void CGtCamera::Destruct() {}
bool CGtCamera::Prepare() { return true; }
void CGtCamera::Release() {}
void CGtCamera::Update(float dt) {}
void CGtCamera::SetBehaviours(CGtCameraBehaviourDef *, int) {}

static CB3CarViewComponent g_w4E8;
static volatile float g_sinkF;
CVec4 g_vecs[4];
CMatrix g_lookM, g_lookOut;
#pragma inline_depth(0)

// 0x126520 and others: LookBasis(dir=EAX, up=ECX, slot=EBX), called from a frame with no vector locals.
#pragma inline_depth()
static __declspec(noinline) void CallLookBasis() { g_lookOut = LookBasisCall(g_vecs[0], g_vecs[1]); }
#pragma inline_depth(0)

static __declspec(noinline) void CallOpen(char flag) { g_w4E8.Prepare(flag != 0, flag); }   // 0x71324: al, cl, this=EBX

static __declspec(noinline) void VecWork(float t)
{
    CVec4 va = g_vecs[0], vb = g_vecs[1];
    g_vecs[2] = va -= vb;                   // 0x106E5A
    g_sinkF = AtanDeg(t);
    CallLookBasis();
    g_lookOut = CamLookAt(&g_lookM, &g_vecs[2], &g_vecs[3]);   // 0xC08AD
}

// 0xC0080 RegisterVehicleValues keeps the standard __stdcall (widget, slot on the stack, ret 8) in the game:
// pinned so LTCG doesn't give it a register convention (esc254 from ddc).
PIN_FUNC(RegisterVehicleValues);
extern "C" __declspec(dllexport) void HarnessEntry(float t, int a, char flag, float len)
{
    g_w4E8.Init();                          // 0x60612: this=ESI
    g_w4E8.SetSelection(((CgsID)a << 32) | flag, a != 0);    // 0x71EDE: eax=this, three pushed
    g_w4E8.SetCarColour(flag);                  // 0x71E91
    g_w4E8.StartFlash(len);                // 0xC0A57: push 0.5; mov eax,esi
    g_w4E8.UpdateFlash(*(float *)&a);          // 0xC1508: push edi; mov eax,esi
    RegisterVehicleValues(&g_w4E8, a);      // 0xC046D: push slot; push this
    g_w4E8.UnregisterValues(a);             // 0xC028B: this pushed, slot in ESI
    g_w4E8.UnregisterValues(a + 1);
    VecWork(t);
    EmitLerp();
    CFeWidget *w = &g_w4E8;
    w->UpdateFrame(a);                            // vtable slot 0
    CallOpen(flag);
    w->Release();                           // 0x71F15: this=ECX                   // 0xC0597
}

// ---- 0xBFCB0 (Prepare) callees ----
static volatile int g_bfSink[8];
extern const int g_vehicleCategory[8]; const int g_vehicleCategory[8] = { 0, 1, 2, 3, 4, 5, 6, 7 };
void *volatile g_escapeBF[] = { &g_feTextures, &g_frontEnd, &g_frontEndShared.m_spritePool.m_rootNode };
// 0x2DDF0 CTexDict::Find: this=ESI, name on the stack (ret 4).
CGtTexture *CTexDict::Find(const char *name)
{
    CONV_STACK(name);
    g_bfSink[0] = (int)name;
    g_feClob();
    g_bfSink[1] = count;
    return entries[g_bfSink[1]].tex;
}
// 0x158A60 FindCarIndex: id on the stack (two dwords), caller-pop.
// esc189: the game's search is a leaf that writes nothing: LEAF_CLOBBER, no opaque call.
#include "common/leafclob.h"
int FindCarIndex(CgsID id)
{
    int r = (int)id ^ (int)(id >> 32);
    LEAF_CLOBBER();
    return r;
}
// 0x154A0: this=EDI (kept), calls out.
void CB3FrontEnd::CloseMovie()
{
    char *p = (char *)g_bfSink[3];
    g_feClob();
    p[0x60] = ((char *)this)[0x234];
    g_feClob();
    p[0x61] = ((char *)this)[0x235];
}
// 0x152E0: this on the stack, ret 4.
void CB3FrontEnd::StopMovieSound() { CONV_STACK_THIS(); g_feClob(); g_bfSink[4] = 1; }
#include "common/pin.h"
void Draw2DSprite(CFeSprite *spr, void *ctx) { ASM_OPAQUE(); g_bfSink[5] = (int)spr; }
#pragma inline_depth()   // the SetImage stand-in needs its CVec2 operators inline (game body, size=ECX/uv1=EDX)
#define FE_SETIMAGE_COLOUR_FREE         // i4x: the pin made Prepare's shared colour escape (4 -> MATCH)
#include "frontend/widgets/fe_setimage.h"
