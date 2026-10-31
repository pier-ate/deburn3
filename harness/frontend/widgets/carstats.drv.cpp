// Harness driver for src/frontend/widgets/carstats.cpp.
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
#include "camera/C_vt_003A93BC.h"
#include "cg1/viewcamera.h"
#include "frontend/widgets/widget_standins.h"
#include "app/feloader.h"
#include "camera/cartables.h"
#include "track/texdict.h"

CValueDB *g_valueDB;
int           g_feNextLayer;
CFeWidget    *g_feWidgets;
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

CVec4 g_feWhite;
CFeShowCar g_feShowCars[5];
void *volatile g_escape4E8[] = { g_feShowCars, &g_feTexDict.m_layers, &g_feNextLayer, &g_feWidgets };
CSfxPlayer g_sfx;
void *volatile g_escapeSfx = &g_sfx;
char g_feCameraTarget[16];
CVec4 g_fe_406B70;
CViewCamera g_viewCamera;
float g_invViewWidth;
float g_audio4AE1FC;
void *volatile g_escapeView[] = { &g_fe_406B70, &g_viewCamera, &g_invViewWidth, &g_audio4AE1FC };
// 0x1C8A60 CViewCamera::Update (this=EDI, kept), calls out.
void CViewCamera::Update()
{
    for (int i = 0; i < g_feSink[4]; i++) {
        g_feClob();
        g_feSink[5 + i] = (int)m_target;
    }
    m_viewWindow.x = m_invWindow.x;
}
void *volatile g_escapeCam = g_feCameraTarget;
// 0x142160 CSfxPlayer::StopVoice (this=EDI): the real body (src/audio/audio_010.cpp).
void CSfxPlayer::StopVoice()
{
    CSfxVoice *voice = m_voice;
    if (voice) {
        RwSoundStop(voice->sound, 0);
        RwSoundSetCallback(voice->sound, 0);
        voice->active = false;
        voice->level = 0.0f;
        voice->flags &= 1;
        m_voice = 0;
    }
}
extern "C" void RwSoundStop(RwSound *sound, int flags) { g_feSink[0] = flags; g_feClob(); }
extern "C" void RwSoundSetCallback(RwSound *sound, void *cb) { g_feSink[1] = (int)cb; g_feClob(); g_feSink[2] = 2; }
PIN_FUNC(RwSoundStop);
PIN_FUNC(RwSoundSetCallback);

extern "C" int __cdecl _purecall() { return 0; }
// Callees of Func_C0230 (0xC0230, now real source): SetCar 0x18E670 (this=ESI, id on the stack, ret 8),
// PlayStart 0x142020 (this on the stack, ret 4), CFeLobby::SlotIndex 0xBEB10 (this=ECX, slot=EAX).
#include "vehicle/vehiclemodel.h"
#include "audio/ambientaudio.h"
#include "frontend/felobby.h"
CFeLobby g_feLobby;
void *volatile g_escapeLobby = &g_feLobby;
int FindCarIndex(CgsID id);
extern const int g_vehicleCategory[8];
void CB3PlayerCar::SetCar(CgsID id)       // the real body (src/vehicle/vehiclemodel.cpp)
{
    m_1970 = (int)id;
    m_1974 = (int)(id >> 32);
    int index = FindCarIndex(id);
    if (index == -1)
        m_1980 = 0;
    else
        m_1980 = g_vehicleCategory[index];
}
void CSfxVoiceOwner::PlayStart() { CONV_STACK_THIS(); g_feSink[13] = (int)this; g_feClob(); }
// Game: a leaf (MMX select + idiv), this=ECX, slot=EAX, caller-pop; `this` as a shift count keeps ECX.
int CFeLobby::SlotIndex(int slot)
{
    g_feSink[14] = slot;
    g_feSink[16] = g_feSink[16] << (int)this;
    return g_feSink[15] % g_feSink[17];
}
// Data of Func_C0960 (0xC0960, now real source).
const CVec4 g_vecX = CVec4(_mm_set_ps(0, 0, 0, 1));         // 0x003F8110
const CVec4 g_vecY = CVec4(_mm_set_ps(0, 0, 1, 0));         // 0x003F8120
const CVec4 g_vecZ = CVec4(_mm_set_ps(0, 1, 0, 0));         // 0x003F8130
CVec4 g_vecOrigin;                      // 0x004A1F70
float g_fe_3EB140[3] = { 145.0f, 185.0f, 145.0f };          // 0x003EB140
extern const CVec4 g_fe_406BA0 = CVec4(_mm_set_ps(0, 0, 0, 12.0f));   // 0x00406BA0
extern const CVec4 g_fe_406BB0 = CVec4(_mm_set_ps(0, 0, 0, 8.0f));    // 0x00406BB0
// The real 0x340E0 is the out-of-line COMDAT copy of vec4.h's Lerp (asm naming its parameters; stack
// args, result slot in EAX). esc172: it must be a COMDAT here too (`inline __declspec(noinline)`,
// emitted by EmitLerp), so Func_C0960 assumes the full XMM clobber set (ltcg-conventions R8); a plain
// definition lets LTCG see that only XMM0/XMM1 are written and case 3 keeps its zero in XMM2 (58 vs 28).
inline __declspec(noinline) CVec4 Vec4LerpPlain(const CVec4 &a, const CVec4 &b, float t)
{
    CVec4 r;
    __asm
    {
        mov     esi, a
        mov     edi, b
        movaps  xmm0, [edi]
        subps   xmm0, [esi]
        movss   xmm1, t
        shufps  xmm1, xmm1, 0
        mulps   xmm0, xmm1
        addps   xmm0, [esi]
        movaps  r, xmm0
    }
    return r;
}
CVec4 g_lerpOut;
static __declspec(noinline) void EmitLerp() { g_lerpOut = Vec4LerpPlain(g_vecX, g_vecY, 0.5f); }
void *volatile g_escapeC0960[] = { &g_fe_3EB140, &g_vecOrigin };
void C_vt_003A9AEC::Reset() {}
void C_vt_003A9AEC::ClearFlag() {}
void C_vt_003A9AEC::Slot2() {}
void C_vt_003A9AEC::Slot3() {}
void C_vt_003A9AEC::Slot4(float dt) {}
void C_vt_003A9AEC::SetItems(void *, int) {}

static CB3CarViewComponent g_w4E8;
static volatile float g_sinkF;
CVec4 g_vecs[4];
CMatrix g_lookM, g_lookOut;
#pragma inline_depth(0)

// 0x126520 and others: LookBasis(dir=EAX, up=ECX, slot=EBX), called from a frame with no vector locals.
#pragma inline_depth()
static __declspec(noinline) void CallLookBasis() { g_lookOut = LookBasisCall(g_vecs[0], g_vecs[1]); }
#pragma inline_depth(0)

static __declspec(noinline) void CallOpen(char flag) { g_w4E8.Func_BFCB0(flag != 0, flag); }   // 0x71324: al, cl, this=EBX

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
    g_w4E8.SetSlotFlag(flag);                  // 0x71E91
    g_w4E8.StartFlash(len);                // 0xC0A57: push 0.5; mov eax,esi
    g_w4E8.UpdateFlash(*(float *)&a);          // 0xC1508: push edi; mov eax,esi
    RegisterVehicleValues(&g_w4E8, a);      // 0xC046D: push slot; push this
    g_w4E8.UnregisterValues(a);             // 0xC028B: this pushed, slot in ESI
    g_w4E8.UnregisterValues(a + 1);
    VecWork(t);
    EmitLerp();
    CFeWidget *w = &g_w4E8;
    w->Slot0(a);                            // vtable slot 0
    CallOpen(flag);
    w->Release();                           // 0x71F15: this=ECX                   // 0xC0597
}

// ---- 0xBFCB0 (Func_BFCB0) callees ----
static volatile int g_bfSink[8];
CVec2 g_fe_406B50, g_fe_406B58, g_fe_406B90, g_fe_4A3250, g_fe_4A3258;
extern const int g_vehicleCategory[8]; const int g_vehicleCategory[8] = { 0, 1, 2, 3, 4, 5, 6, 7 };
CTexDict *g_feTextures;
CB3FrontEnd g_frontEnd;
void *volatile g_escapeBF[] = { &g_fe_406B50, &g_fe_406B58, &g_fe_406B90, &g_fe_4A3250, &g_fe_4A3258,
                                &g_feTextures, &g_frontEnd, &g_feTexDict.m_textureId };
// 0x2DDF0 CTexDict::Find: this=ESI, name on the stack (ret 4).
CTexture *CTexDict::Find(const char *name)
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
void CB3FrontEnd::Func_154A0()
{
    char *p = (char *)g_bfSink[3];
    g_feClob();
    p[0x60] = pad[0x230];
    g_feClob();
    p[0x61] = pad[0x231];
}
// 0x152E0: this on the stack, ret 4.
void CB3FrontEnd::StopMovie() { CONV_STACK_THIS(); g_feClob(); g_bfSink[4] = 1; }
#include "common/pin.h"
void Draw2DSprite(CFeSprite *spr, void *ctx) { ASM_OPAQUE(); g_bfSink[5] = (int)spr; }
#pragma inline_depth()   // the SetImage stand-in needs its CVec2 operators inline (game body, size=ECX/uv1=EDX)
#include "frontend/widgets/fe_setimage.h"
