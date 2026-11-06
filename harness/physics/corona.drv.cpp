// HARNESS-LINK: /d2:"-inlT60 -inlfcsw20" /FORCE:UNRESOLVED
// esc417: T60, not the game's T56: at T56 this module out-lines TransformPoint in 0x180EE0/0x181780, whose
// game copies expand it (189 -> 81, 191 -> 76); T57 = T56, T60/66/72 identical, no other function changes.
// Harness driver for src/physics/corona.cpp: call sites shaped like the originals.
#include "render/sparkpool.h"
#include "world/environment.h"
#include "render/trails.h"
#include "track/texdict.h"
#include "physics/corona.h"
#include "cg1/viewcamera.h"
#include "app/racetask.h"
#include "render/graphicsmgr.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/align.h"
#include "common/xmmparam.h"
#include "audio/trackaudio.h"
#include "vehicle/playercar.h"
#include "audio/soundmgr.h"
#include "audio/sound3d.h"

static void (*volatile g_fp)();
CViewCamera *g_currentView;                 // 0x004D6520
CB3EffectsManager g_effectsManager;                             // 0x005A9A00
CGraphicsManager g_graphicsManager;         // 0x004D6170
bool g_hudHidden;                           // 0x0073BACA
void *volatile harness_escape[] = {&g_effectsManager, &g_currentView, &g_graphicsManager, &g_hudHidden};
volatile int g_s1, g_s2, g_s3, g_s4;
CTrackAudio g_trackAudio;                   // 0x0040F270
// g_fxTable60DFD0: defined in src/physics/corona.cpp (tools/datadefs.py)
void *volatile harness_escape2[] = {&g_trackAudio};
SFxSurfaceKind g_fxSurfaceKinds[27];          // 0x003A3BF8 (.rdata table)
void *volatile harness_escape379[] = {g_fxSurfaceKinds};
// 0x14E510: pos=EAX, idx=ECX, this and two more dwords on the stack, ret 0xC.
void CTrackAudio::Func_14E510(int idx, const CVec4 *pos, bool one, float f)
{
    CONV_STACK_THIS(); CONV_STACK(one); CONV_STACK(f);
    g_s2 = (int)pos->x << idx;
    g_s1 = m_randA;
    g_fp();
    g_s2 += one + (int)f;
}
// 0x187E40 (this=EAX, two stack dwords, ret 8): the real body is built from src/physics/corona.cpp (esc496).

typedef void (CB3EffectsManager::*PFN_1871E0)(SFxCar *);
PFN_1871E0 volatile harness_pin_1871E0 = &CB3EffectsManager::Func_1871E0;

// 0x1871E0 (this=ECX, car on the stack, ret 4): the stand-in is gone, src/physics/corona.cpp has the real draft (p566).
void __stdcall FxUpdate_1839E0(CB3EffectsManager *fx);                  // 0x1839E0 (fx=EBX and on the stack, ret 4)
// 0x185360: the real draft is in src/physics/corona.cpp since p570 (the p551 stand-in is gone).
struct SFxHitSlot { signed char type; char dead; char pad02[0x0A]; CCueCar *car; char pad10[0x20]; };
struct SFxCueSlot { char pad00[0x24]; SFxHitSlot *a; SFxHitSlot *b; bool live; char pad2D[3]; };
SFxCueSlot g_fxCueSlots[256];               // 0x00731FA0
int g_fxCueSlotCount;                       // 0x00734FA0
SFxHitSlot g_fxHitSlots[256];               // 0x0064B380
int g_fxHitSlotCount;                       // 0x00667E80
SFxBurstReq g_fxBurstReqs[20];              // 0x00734FC0
// 0x3C2A0, 0x3C790: no arguments.
void BeginShapeParticleDraw() { g_s3 = 1; g_fp(); }
void EndShapeParticleDraw() { g_s3 = 2; g_fp(); }
// 0x3C390: pool in EDI, time on the stack (float), caller-pop.
float g_shapeTime;
void DrawShapePool(CShapeParticlePool *pool, float time)
{
    CONV_STACK(time);
    int a = g_s1;
    g_fp();
    g_shapeTime = time;
    g_s3 = (int)pool->vb + a;
    g_fp();
    g_s3 += pool->maxParticles + a;
}
// 0x3B2B0: this on the stack, ret 4.
void CSkidMgr::Render() { CONV_STACK_THIS(); g_s3 = buffer; g_fp(); g_s3 = m_21638; }
// 0x3B180 CSkidMgr::Update: this=EDI.
void CSkidMgr::Update()
{
    int a = g_s1;
    g_fp();
    g_s3 = buffer + a;
    g_fp();
    g_s3 += m_21638 + a;
}
// 0x44D70 CScrapeMgr::Update: this=EBX.
void CScrapeMgr::Update()
{
    int a = g_s1, b = g_s2;
    g_fp();
    g_s3 = m_8B14 + a + b;
    g_fp();
    g_s3 += m_8B14 + a + b;
}
// 0x18AF90 UpdateSparks: two stack dwords, ret 8; realigns the stack.
struct SSparkParticle;
void __stdcall UpdateSparks(SSparkParticle *sparks, float dt)
{
    CONV_STACK(sparks); CONV_STACK(dt);
    ALIGN_NEED();
    g_s1 = (int)sparks;
    g_fp();
    g_s2 = (int)dt;
}
float g_frameTime;                          // 0x0060EA1C
float g_worldTime;                          // 0x0060EA20
// 0x44E70: this=EBX.
void CScrapeMgr::Render()
{
    int a = g_s1, b = g_s2;
    g_fp();
    g_s3 = m_8B14 + a + b;
    g_fp();
    g_s3 += m_8B14 + a + b;
}

// 0x13C10 out-of-line CVec4::Length (this=EAX): the plain twin FxTrailSparks calls (esc369, R6e).
__declspec(noinline) float Vec4LengthPlain(const CVec4 &v) { return v.Length(); }

// ---- p72_phys ----
CVec4 g_p72v;
static void __fastcall Sink2(int a, int b) { g_s1 = a; g_s2 = b; }
void (__fastcall *volatile g_sink2)(int, int) = Sink2;
// 0x42B00 CGlowPool::Add: this=ECX, pos=EDX, four stack dwords, ret 0x10.
// The real body (copy of src/render/render_016.cpp): a leaf that touches XMM0-2 only, as in the final link.
__declspec(noinline) void CGlowPool::Add(const RwV3d &pos, const CVec4 &dir, float range, float size, float m14)
{
    if (count != max) {
        CGlowSprite *s = &sprites[count];
        CVec4 d = dir * 64.0f;
        s->pos.x = pos.x;
        s->pos.y = pos.y;
        s->pos.z = pos.z;
        s->range = range;
        s->halfSize = size * 0.5f;
        s->m_14 = m14;
        s->dir.x = d.x;
        s->dir.y = d.y;
        s->dir.z = d.z;
        s->m_2C = 0;
        count++;
    }
}
// 0x1066A0 CPlayerCar::VelocityAt: this=ECX, slot=EAX, p on the stack, ret 4; realigns the stack.
extern inline __declspec(noinline) CVec4 CPlayerCar::VelocityAt(const CVec4 *p) const
{
    // esc248: the game's body (m_B0 + m_D0 x (p - position), as decompdecomp's import has it).
    CVec4 pos = m_matrix->row[3];
    CVec4 out;
    CVec4 tmp0;
    tmp0 = Vec4Cross(m_D0, Vec4Sub(*p, pos));
    out.v = _mm_add_ps(tmp0.v, *(const __m128 *)&m_B0);
    return out;
}
extern "C" __declspec(naked) void _ftol2()
{
    __asm
    {
        fistp   qword ptr [esp - 8]
        mov     eax, [esp - 8]
        mov     edx, [esp - 4]
        xor     ecx, ecx
        // esc248 (from decompdecomp): the CRT's _ftol2 is library code LTCG can't see into, so its
        // callers keep no XMM value across it
        xorps   xmm0, xmm0
        xorps   xmm1, xmm1
        xorps   xmm2, xmm2
        xorps   xmm3, xmm3
        xorps   xmm4, xmm4
        xorps   xmm5, xmm5
        xorps   xmm6, xmm6
        xorps   xmm7, xmm7
        ret
    }
}
// g_soundMgr has virtuals: raw storage (0x40B310).
extern "C" char g_soundMgrStorage[0x6B68];
char g_soundMgrStorage[0x6B68];
#pragma comment(linker, "/alternatename:?g_soundMgr@@3VCSoundMgr@@A=_g_soundMgrStorage")
void *volatile harness_escape3[] = {&g_soundMgrStorage};
int g_p72arr[8]; int g_p72n;
volatile float g_sf;
static __declspec(noinline) void XmmBusy8()
{
    __asm xorps xmm0, xmm0 __asm xorps xmm1, xmm1 __asm xorps xmm2, xmm2 __asm xorps xmm3, xmm3
    __asm xorps xmm4, xmm4 __asm xorps xmm5, xmm5 __asm xorps xmm6, xmm6 __asm xorps xmm7, xmm7
    __asm xor ecx, ecx
}
// 0x180650: src=EAX, out=ECX.
float g_fxPtsOffA = 0.0f, g_fxPtsScaleB = 1.0f, g_fxPtsScaleC = 1.0f, g_fxPtsScaleD = 1.0f, g_fxPtsOffB = 0.1f, g_fxPtsScaleA = 1.0f;
// esc35: 0x41A548-0x41A558 are only ever read in the game (initialised .data, tools/standinaudit.py): not escaped.
void *volatile harness_escape_pts[] = {&g_fxPtsOffA};
// FxSub17FB10 (0x17FB10) and FxSub17FFF0 (0x17FFF0) are the real bodies in src/physics/corona.cpp; their callees are in corona.fx17ff.cpp / here.
// FxSub17FFF0 (0x17FFF0) is the real body in src/physics/corona.cpp (p333_phys); its callees are in corona.fx17ff.cpp.
// 0x1820D0: kind=EAX, ten stack dwords, ret 0x28; realigns the stack.
CVec4 g_vecZero4A3830;                      // 0x004A3830
float g_fx7547D8;                           // 0x007547D8
void *volatile harness_escape_steam[] = {&g_vecZero4A3830, &g_fx7547D8};
// FxSpawnSteam (0x1820D0) / FxSpawnGlass (0x1824C0) are the real bodies in src/physics/corona.cpp; callees in corona.streak.cpp.
SFxSteamKind g_fxSteamKinds[16];                // 0x003A3648
void *volatile harness_escape_kinds[] = {g_fxSteamKinds};
typedef void (SFxCrashCarEx::*PFN_181780)(CB3EffectsManager *, float);
PIN_METHOD(SFxCrashCarEx, DoVehicleFire, PFN_181780);   // 0x181780: this=ECX
// 0x189D50: this=EAX (g_fxFireSys), three stack dwords, ret 0xC; realigns the stack.
SFxFireSys g_fxFireSys;                     // 0x0060E200
void *volatile harness_escape_fire[] = {&g_fxFireSys};
void SFxFireSys::Spawn(CVec4 *pos, float intensity, float dt)
{
    CONV_STACK(pos); CONV_STACK(intensity); CONV_STACK(dt);
    ALIGN_NEED();
    g_s1 = (int)pos + (int)this;
    g_fp();
    g_s2 = (int)(intensity + dt);
}
// 0x184BE0 is the real body in src/physics/corona.cpp (p379_phys).
typedef void (SFxCrashCarEx::*PFN_184BE0)(CB3EffectsManager *, SFxPoints);
PIN_METHOD(SFxCrashCarEx, DoVehicleSub184BE0, PFN_184BE0);   // 0x184BE0: this=ECX
float g_fxEmitFracA;                        // 0x007547D0
float g_fxEmitFracB;                        // 0x007547D4
void *volatile harness_escape_emit[] = {&g_fxEmitFracA, &g_fxEmitFracB};
// SFxFireSys::Func18AB50 (0x18AB50) is the real body in src/physics/corona.cpp (mvploop92); its .data inputs:
SFxFlameTune g_fxFlameTune = { 0x16, 0x10, 0.5f, 2.5f, 0.1f, 0.2f, 0.0f, 0.0f, 0.0f, 0.4f, -1.5f, 0.0f, 0.0f, 0.4f,
                               0.06f, 0.0f, 1.0f, true, {0, 0, 0}, 1 };   // 0x0041A570
float g_fxEpoch = 0.0f;                     // 0x0060DF78
// 0x18A170: this=ECX, three stack dwords, ret 0xC; realigns the stack.
void SFxCarRows::Func18A170(SFxFireSys *sys, const SFxCarVec30 *vecs, CVec4 *v)
{
    CONV_STACK(sys); CONV_STACK(vecs); CONV_STACK(v);
    ALIGN_NEED();
    // esc219: this read only before the call, first as a shift count, so it arrives in ECX as in the
    // game (it was ESI: 0x181900 130 -> 25, 0x1803C0 35 -> 27).
    g_s4 = g_s4 << (int)this;
    g_s2 = (int)(a.x + b.x);
    g_s1 = (int)sys + (int)vecs + (int)v;
    g_fp();
}
// FxGlassSpray183140 (0x183140) is the real body in src/physics/corona.cpp (p407_phys).
// 0x14D2C0: this=ECX, car=EAX (used before the call, so it stays in the caller-saved register).
void CTrackAudio::Func_14D2C0(CCarEntity *car)
{
    // esc219: this as a shift count = ECX (was on the stack); car as a dividend = EAX (was EDX; ddc).
    g_s2 = (int)car / g_s1 + (g_s4 << (int)this);
    g_s3 = m_randA;
    g_fp();
    g_s1 = 0;                                   // the game's returns with ret, not a tail jump
}
// 0x14D580: this=ECX, car=ESI.
void CTrackAudio::Func_14D580(CCarEntity *car)
{
    // esc219: this only before the first call, as a shift count (ECX); car twice after calls (ESI).
    // It was this=ESI/car=EDI: 0x181900 25 -> MATCH, 0x180520 50 -> 13, 0x1803C0 27 -> 15.
    g_s2 = (g_s4 << (int)this) + m_randA + m_randB;
    g_fp();
    g_s3 = (int)car;
    g_fp();
    g_s1 = (int)car;
}
// 0x1462B0: snd=EBX, car=EDI.
int *g_p72end;
void FxSoundSub(char *snd, SFxCrashCar *car)
{
    for (int *p = g_p72arr; p != g_p72end; p++) { g_fp(); *p = 1; }
    ((int *)snd)[0] = 1;
    ((int *)snd)[1] = 2;
    ((int *)car)[0] = 3;
    ((int *)car)[1] = 4;
}
static __declspec(noinline) void CallP72(const CVec4 *a, const CVec4 *b, SFxGlowOwner *o, const RwV3d *pos, const CVec4 *vel, float size, SFxHitEnt *e, CVec4 *out)
{
    CVec4 loc;
    loc = *a;
    g_p72v = loc;
    FxGlowStreak(a, b, o, pos, vel, size);      // 0x187a99
    *out = FxHitVelocity(e, b);                 // 0x1845ca: esi = result slot
}

// g_playerFlows holds polymorphic objects: raw storage under the symbol.
extern "C" char g_playerFlowsStorage[0xC50 * 2];
char g_playerFlowsStorage[0xC50 * 2];
#pragma comment(linker, "/alternatename:?g_playerFlows@@3PAUCPlayerFlow@@A=_g_playerFlowsStorage")
void *volatile harness_escape9[] = {g_playerFlowsStorage};
CVec4 g_placeOut;
CVec4 g_vecUp;                          // 0x0040A8C0 (owned by the ai TU)
int g_fxJoltMode0;                              // 0x004A1CB0
float g_fxJoltFade0;                            // 0x004A1CB4
float g_fxJoltScale0 = 1.0f;                    // 0x003C846C
float g_fxJoltTime0 = 0.05f;                    // 0x003C8470
CVec4 g_fxHitShift;                             // 0x00416190
// esc567 (tools/escprune.py): &g_fxJoltFade0 no longer escaped: 0x183EF0 129 -> 99, no MATCH lost.
void *volatile g_p363_escape[] = { &g_fxJoltMode0, &g_fxJoltScale0, &g_fxJoltTime0 };
static __declspec(noinline) void CallHit183EF0(const SFxHitSrcB *src, SFxRumbleCar *a, SFxRumbleCar *b)
{
    FxHit183EF0(src, a, &g_effectsManager, b);              // 0x183cae: eax = src, ebx = a, push b; push fx
}
void *volatile harness_escape10[] = {&g_vecUp};
CRandom g_rngA;
// PIN_FUNC(FxGlowStreaks);  // p287: 0x187C70 calls the real body
// PIN_FUNC(FxGlowStreaksSided);
// 0x187d23: push ecx(size); lea edx(a); push edx; push 0x4161b0(vel); push esi(car); xor edx,edx; push edi(owner)
static __declspec(noinline) void CallStreaks(SFxGlowOwner *o, SFxMatCar *car, const CVec4 *vel, const CVec4 *a, float size)
{
    FxGlowStreaks(0, 0, o, car, vel, a, size);
    FxGlowStreaks(0, 1, o, car, vel, a, size);
    FxGlowStreaksSided(0, 5, o, car, vel, a, a, size);     // 0x187dad: edx = 5
}
// FxSpawnImpact (0x182920) is the real body in src/physics/corona.cpp (p407_phys).
static __declspec(noinline) void CallImpact(SFxImpCar *car, int kind, void *arg, const CPlayerCar *car2, const CVec4 *pos)
{
    FxImpact(car, arg, car2, pos, kind);        // 0x183cea
}
int g_fxSparkKinds[3] = { 0x14, 0x15, 0x16 };     // 0x0041A514
char g_fxSparkFlags[3];                           // 0x007547CC
// 0x181A80 SpawnSparksAlongLine: the real body is in src/physics/corona.cpp (p363_phys).
float g_fxSparkRange[4] = { 0.5f, 0.75f, 0.1f, 0.9f };   // 0x0041A538
static __declspec(noinline) void CallCrashSparks(SFxFlashCar *car, CB3EffectsManager *fx, const CVec2 *uv)
{
    FxCrashSparks(car, fx, uv);                 // 0x181a37: push edi; push ebx; mov eax,esi
}
static __declspec(noinline) void CallTrail(SFxTrailCar *car, CB3EffectsManager *fx)
{
    FxTrailSparks(car, fx);                     // 0x183b5e: eax = car, edi = fx
}
static __declspec(noinline) void CallRand4(CRandom *rng, const SFxRandRange *rr, CVec4 *out)
{
    *out = RandVec4InRange(rng, rr);
}
static __declspec(noinline) void CallRand(CRandom *rng, const SFxRandRange *rr, CVec4 *out)
{
    *out = RandPointInRange(rng, rr);      // 0x181ee6: push range; mov ecx,rng; lea eax,[slot]
}
// 0x184158: pos = ESI, car = EDI, return slot pushed.
static __declspec(noinline) void CallPlacePos(SFxPlaceCar *car, const CVec4 *pos)
{
    CVec4 r;
    r = FxPlacePos(car, pos);
    g_placeOut = r;
}

// FxSpawnGlass (0x1824C0): its only callers are FxDoVehicleGlass's two (0x1813c3: eax = 0, ecx = 0xc); esc248:
// no driver call (ddc).

static void CallInit17EE00();
static __declspec(noinline) void CallBurst1834E0(const CVec4 *end, const CVec4 *pos, const CVec4 *start, float count, const SFxPoints *pts, bool flag)
{
    FxBurst1834E0(&g_effectsManager, pos, start, &g_vecUp, count, count, pts, flag, end);   // 0x1840f6: push g_vecUp ... eax = end
}
static void CallBurst(const CVec4 *d, const CVec4 *p, const CVec4 *v, float rate, float h, bool big);
static void CallConstruct();
// 0x183b4c: push ebx; mov ebx,[esp+0x1c]; call (fx=EBX, car on the stack).  0x183a16: push cue; push fx.
static __declspec(noinline) void CallHitSparks(SCarBody *car) { FxHitSparks1868A0(&g_effectsManager, car); }
static __declspec(noinline) void CallHitContact(CTrackCue *cue) { FxHitContact(&g_effectsManager, cue); }
// 0x183ab5-ish: the type-4 hit slot case: push car; fx=EBX.
static __declspec(noinline) void CallCar186030(CCueCar *car) { FxCar186030(&g_effectsManager, car); }
// 0x183b8e: lea ecx,[esi-9] (req); push fx.
CRacerSlotRec g_slotCars[8];                // 0x0064B380
SFxBurstReq g_burstReq;
static __declspec(noinline) void CallBurst186E70(SFxBurstRec *rec, int slot)
{
    g_burstReq.rec = rec;
    g_burstReq.slot = (signed char)slot;
    g_burstReq.Burst(&g_effectsManager);
}
extern "C" __declspec(dllexport) void HarnessEntry(SFxTimer *t, SFxCar *car, int view, SFxHitCar *hc, unsigned char *tbl, int arg, const CVec4 *a, const CVec4 *b, SFxGlowOwner *o, const RwV3d *pos, const CVec4 *vel, float size, SFxHitEnt *e, CVec4 *out)
{
    CallConstruct();
    CallBurst186E70((SFxBurstRec *)a, arg);
    CallHitSparks((SCarBody *)hc);
    CallHitContact((CTrackCue *)a);
    FxUpdate_1839E0(&g_effectsManager);                 // 0x1aa8cf: push 0x5a9a00 (fx on the stack and in EBX)
    CallCar186030((CCueCar *)hc);
    CallHit183EF0((const SFxHitSrcB *)a, (SFxRumbleCar *)hc, (SFxRumbleCar *)e);
    // FxHitEffects: its one call site is FxHitContact's (0x183cc1: eax = src, ecx = car, push e; push fx).
    // esc248: no driver call (a second call site changed LTCG's choice of registers; ddc).
    CallInit17EE00();
    CallBurst(a, b, vel, size, size, arg != 0);
    CallPlacePos((SFxPlaceCar *)hc, a);
    CallP72(a, b, o, pos, vel, size, e, out);
    CallStreaks(o, (SFxMatCar *)hc, a, b, size);
    CallRand(&g_rngA, (const SFxRandRange *)b, out);
    CallImpact((SFxImpCar *)hc, arg, (void *)b, (const CPlayerCar *)a, vel);
    CallCrashSparks((SFxFlashCar *)hc, &g_effectsManager, (const CVec2 *)b);
    CallTrail((SFxTrailCar *)hc, &g_effectsManager);
    CallRand4(&g_rngA, (const SFxRandRange *)b, out);
    CallBurst1834E0(a, b, vel, size, (const SFxPoints *)o, arg != 0);   // 0x1840f6
    // FxDoVehicleGlass: its one call site is FxUpdatePoints' (0x181a5c: push pts; push car; push fx), reached
    // through UpdateEffects below (esc248: a driver call is a second site; ddc).
    ((SFxCrashCarEx *)e)->UpdateEffects(&g_effectsManager);
    ((SFxCrashCarEx *)e)->DoVehicleSteam(&g_effectsManager, size, (const SFxPoints *)a);   // 0x181971: ecx = car
    ((SFxCrashCarEx *)e)->DoVehicleFire(&g_effectsManager, 1.0f);   // 0x18199a: push 1.0f; push fx; ecx = car
    FxCrashUpdate(&g_effectsManager, (SFxCrashCar *)e);     // 0x1aa8b7: eax = g_effectsManager, esi = car (no CVec4 in this frame)
    FxFadeByte(tbl, size, vel->x);              // 0x180970: p=ESI, target=XMM1
    hc->HitSound(tbl[0], arg);  // 0x183ada: esi = byte table lookup, edi = car
    ArmTimer(t);                // 0x16847e: mov eax,0x5a9a00 (a record inside g_effectsManager)
    g_effectsManager.ClearLists();          // 0x1ae4a4
    g_effectsManager.ResetAnchor();         // 0x1ae474
    g_effectsManager.Func_17F730(car);      // 0x18df94: push esi; mov eax,0x5a9a00
    g_effectsManager.Func_17F360();         // 0x1aa8d9: mov esi,0x5a9a00
    g_effectsManager.EndUpdate();           // 0x1aa864: mov esi,0x5a9a00
    g_effectsManager.Render(view);          // 0x1ae4c4: push ebx; mov esi,0x5a9a00
}

// ---- p345_phys: 0x17EE00 ----
int g_fxMemOff[10];                         // 0x003F731C
float g_fxStamps[2][18][20];                // 0x005492F0
CRandom g_fxRng;                            // 0x0060E2F0
CEnvironment g_environment;                 // 0x0060E040
CTexDict *g_hudTextures;                    // 0x004D1FE0
// 0x2DDF0 CTexDict::Find: this=ESI, name on the stack, ret 4.
CTexture *volatile g_findRet;
CTexture *CTexDict::Find(const char *name)
{
    CONV_STACK(name);
    g_s1 = (int)name;
    g_fp();
    g_s2 = count + (int)entries;
    return g_findRet;
}
// 0x363C0 CTrailPool::Clear: this on the stack, ret 4 (leaf).
void CTrailPool::Clear()
{
    CONV_STACK_THIS();
    for (int r = 0; r < 4; r++) {
        for (int g = 0; g < ring[r].count / 4; g++) {
            ring[r].groups[g].time[0] = -9999.0f;
            ring[r].groups[g].time[1] = -9999.0f;
            ring[r].groups[g].time[2] = -9999.0f;
            ring[r].groups[g].time[3] = -9999.0f;
        }
        ring[r].next = 0;
    }
    current = 0;
}
// 0x3B0E0 CSkidMgr::Init (this=EDX) / 0x44CF0 CScrapeMgr::Init (this=EDX): leaves.
bool CSkidMgr::Init()
{
    free.count = 0;
    for (int i = 0; i < SKID_MAX_SKIDS; i++) skids[i].typeIndex = -1;
    buffer = 0;
    if (m_21638 == -1) m_21638 = 0;
    return true;
}
bool CScrapeMgr::Init()
{
    free.count = 0;
    for (int i = 0; i < SCRAPE_MAX_TRAILS; i++) trails[i].typeIndex = -1;
    if (m_8B14 == -1) m_8B14 = 0;
    return true;
}
static __declspec(noinline) void CallConstruct() { g_effectsManager.Construct(); }   // 0x1a9f7a: mov ebx,0x5a9a00
static __declspec(noinline) void CallInit17EE00() { FxInit17EE00(&g_effectsManager); }   // 0x1aa5cb: push 0x5a9a00

// ---- p345_phys: 0x182CB0 ----
float g_fxSparkAcc;                         // 0x0041A530
float g_fxImpactAcc;                        // 0x0041A534
float g_fxScrapeSparkScale = 0.15f;         // 0x0041A520
float g_fxGlassAcc;                         // 0x0041A52C
SFxGlassKind g_fxGlassKinds[4];             // 0x0060DFE0
volatile float g_sparkF;
// 0x43FC0 CSparkPool::Add: pos=EAX, vel=EDI, height=XMM5, this and time on the stack, ret 8.
void CSparkPool::Add(const RwV3d &pos, const RwV3d &vel, float height, float time)
{
    CONV_STACK_THIS(); CONV_STACK(time);
    g_s1 = (int)&pos;
    g_sparkF = height;
    XmmBusy5();
    g_sparkF = height;
    int k = g_s4;                       // p407: a later local takes ESI so vel lands in EDI
    g_fp();
    g_s2 = (int)&vel + (int)vel.x + k;
    g_s3 = (int)vel.y + (int)&vel + k;
    g_s4 = k + (int)vel.x + k + k;
}
static __declspec(noinline) void CallBurst(const CVec4 *d, const CVec4 *p, const CVec4 *v, float rate, float h, bool big)
{
    FxBurst182CB0(d, &g_effectsManager, p, v, rate, h, big);   // 0x1885cb: eax = dir, six stack dwords
}

// ---- p353_phys: 0x1834E0 ----
// 0x3C0D0 CShapeParticlePool::AddParticle: this=ECX, pos=EAX, vel=EDX, spin=EDI, height=XMM5, colour/size/time on the stack, ret 0xC.
// esc442 tried: pos/this/vel passed straight to a noinline 3-pointer sink (to force EAX/ECX/EDX): the sink itself
// gets only two scratch registers (third on the stack: R11, FxBurst holds CVec4 locals), 375 -> 379; the game's
// 0x3C0D0 is in R11's exception cluster (esc19), so vel=EDX is not reachable from the stand-in.
// esc499: now that FxBurst1834E0 calls it through an esc44 wrapper (FxAddShapeParticle), the stand-in is a
// copy of the real body (src/render/render_013.cpp), which gives the game's convention by construction.
static const CVec4 kShapeColourScale = CVec4(_mm_setr_ps(0.5f, 0.5f, 0.5f, 0.0f));   // 0x3FBEE0
void CShapeParticlePool::AddParticle(const CVec4 &colour, float size, float time, float height, const RwV3d &spin, const RwV3d &vel, const RwV3d &pos)
{
    CShapeParticle *p = &particles[next];
    float vy = vel.y;
    if (vy < 0.0f && height <= 0.0f)
        vy = 0.0f - vy;
    float disc = vy * vy - height * -19.6f;
    { float x = pos.x, y = pos.y, z = pos.z; p->pos.x = x; p->pos.y = y; p->pos.z = z; }
    p->landY = 0.0f;
    { float x = vel.x, y = vel.y, z = vel.z; p->vel.x = x; p->vel.y = y; p->vel.z = z; }
    p->landVelY = 0.0f;
    if (disc <= 0.0f || (vy - 39.2f) * (vy - 39.2f) <= disc) {
        p->landY = pos.y;
        p->landVelY = vel.y;
    } else {
        float t = (Sqrt(disc) + vy) * (1.0f / 9.8f);
        float gt = t * kParticleGravity;
        float bounceVy = (gt + vy) * -0.6f - gt;
        p->landY = pos.y - height - bounceVy * t - t * t * -4.9f;
        p->landVelY = bounceVy;
    }
    p->spin.x = spin.x;
    p->spin.y = spin.y;
    p->spin.z = spin.z;
    p->size = size;
    p->startTime = time;
    p->endTime = time + 4.0f;
    CVec4 c = colour * kShapeColourScale;
    CVec4 rgba;
    rgba.x = c.x;
    rgba.y = c.y;
    rgba.z = c.z;
    rgba.w = 1.0f;
    p->colour = rgba;
    p->alpha = 1.0f;
    if (++next == maxParticles)
        next = 0;
}
