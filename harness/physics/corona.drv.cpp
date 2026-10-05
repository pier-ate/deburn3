// Harness driver for src/physics/corona.cpp: call sites shaped like the originals.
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

static void (*volatile g_fp)();
CViewCamera *g_currentView;                 // 0x004D6520
CCoronaFx g_fx;                             // 0x005A9A00
CGraphicsManager g_graphicsManager;         // 0x004D6170
bool g_hudHidden;                           // 0x0073BACA
void *volatile harness_escape[] = {&g_fx, &g_currentView, &g_graphicsManager, &g_hudHidden};
volatile int g_s1, g_s2, g_s3;
CTrackAudio g_trackAudio;                   // 0x0040F270
// g_fxTable60DFD0: defined in src/physics/corona.cpp (tools/datadefs.py)
void *volatile harness_escape2[] = {&g_trackAudio};
// 0x14E510: pos=EAX, idx=ECX, this and two more dwords on the stack, ret 0xC.
void CTrackAudio::Func_14E510(int idx, const CVec4 *pos, bool one, float f)
{
    CONV_STACK_THIS(); CONV_STACK(one); CONV_STACK(f);
    g_s2 = (int)pos->x << idx;
    g_s1 = m_randA;
    g_fp();
    g_s2 += one + (int)f;
}
// 0x187E40: this=EAX, two stack dwords, ret 8; realigns the stack.
void SFxHitCar::Func_187E40(int arg, const void *tbl)
{
    CONV_STACK(arg); CONV_STACK(tbl);
    CVec4 v;
    v.x = m_194;
    g_s3 = (int)&v + arg + (int)tbl;
    g_fp();
    g_s3 += (int)v.x;
}

typedef void (CCoronaFx::*PFN_1871E0)(SFxCar *);
PFN_1871E0 volatile harness_pin_1871E0 = &CCoronaFx::Func_1871E0;

// 0x187C70: this=EDI, p=ESI, b=EBX.
void FxSub187C70(CCoronaFx *fx, void *p, unsigned char b)
{
    g_fp();
    ((volatile unsigned char *)p)[0] = b;
    ((volatile unsigned char *)p)[1] = b;
    fx->m_poolArg = 1;
    g_fp();
    ((volatile unsigned char *)p)[2] = b;
    fx->m_poolArg = 2;
}
// 0x1871E0: this=ECX, car on the stack, ret 4.
void CCoronaFx::Func_1871E0(SFxCar *car)
{
    CONV_STACK(car);
    g_s2 = m_poolArg;
    g_fp();
    g_s2 = (int)car;
}
// 0x3C2A0, 0x3C790: no arguments.
void BeginShapeParticleDraw() { g_s3 = 1; g_fp(); }
void EndShapeParticleDraw() { g_s3 = 2; g_fp(); }
// 0x3C390: pool in EDI, arg on the stack, caller-pop.
void DrawShapePool(CShapeParticlePool *pool, int arg)
{
    CONV_STACK(arg);
    int a = g_s1;
    g_fp();
    g_s3 = (int)pool->vb + arg + a;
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
float g_frameTime;                          // 0x0060EA1C
// 0x44E70: this=EBX.
void CScrapeMgr::Render()
{
    int a = g_s1, b = g_s2;
    g_fp();
    g_s3 = m_8B14 + a + b;
    g_fp();
    g_s3 += m_8B14 + a + b;
}

// ---- p72_phys ----
CVec4 g_p72v;
static void __fastcall Sink2(int a, int b) { g_s1 = a; g_s2 = b; }
void (__fastcall *volatile g_sink2)(int, int) = Sink2;
// 0x42B00 CGlowPool::Add: this=ECX, pos=EDX, four stack dwords, ret 0x10.
void CGlowPool::Add(const RwV3d &pos, const CVec4 &dir, float range, float size, float m14)
{
    CONV_STACK(dir); CONV_STACK(range); CONV_STACK(size); CONV_STACK(m14);
    g_sink2((int)this, (int)&pos);
    g_fp();
    g_p72v = dir;
    g_s2 += (int)(range + size + m14);
}
// 0x1066A0 CPlayerCar::VelocityAt: this=ECX, slot=EAX, p on the stack, ret 4; realigns the stack.
CVec4 CPlayerCar::VelocityAt(const CVec4 *p) const
{
    CONV_STACK(p);
    CVec4 out;
    out.v = _mm_add_ps(_mm_mul_ps(p->v, g_p72v.v), *(const __m128 *)((const char *)this + 0xB0));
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
void *volatile harness_escape_pts[] = {&g_fxPtsOffA, &g_fxPtsScaleB, &g_fxPtsScaleC, &g_fxPtsScaleD, &g_fxPtsOffB, &g_fxPtsScaleA};
// 0x180EE0: racer=EAX, two stack dwords, ret 8; realigns the stack.
void __stdcall FxSub180EE0(SFxCrashRacer *racer, CCoronaFx *fx, SFxPoints *pts)
{
    CONV_STACK(fx); CONV_STACK(pts);
    ALIGN_NEED();
    g_s1 = (int)racer->m_16c4 + (int)fx;
    g_fp();
    g_s2 = (int)pts;
}
// 0x17FB10 / 0x17FFF0: two stack dwords, ret 8; realign the stack.
void __stdcall FxSub17FB10(CCoronaFx *fx, SFxCrashCarEx *car)
{
    CONV_STACK(fx); CONV_STACK(car);
    ALIGN_NEED();
    g_s1 = (int)fx + (int)car;
    g_fp();
}
void __stdcall FxSub17FFF0(CCoronaFx *fx, SFxCrashCarEx *car)
{
    CONV_STACK(fx); CONV_STACK(car);
    ALIGN_NEED();
    g_s2 = (int)fx - (int)car;
    g_fp();
    g_s3 = 1;
}
// 0x1820D0: kind=EAX, ten stack dwords, ret 0x28; realigns the stack.
CVec4 g_vecZero4A3830;                      // 0x004A3830
float g_fx7547D8;                           // 0x007547D8
void *volatile harness_escape_steam[] = {&g_vecZero4A3830, &g_fx7547D8};
void __stdcall FxSpawnSteam(int kind, CCoronaFx *fx, const CVec4 *pos, const CVec4 *zeroA, const CVec4 *zeroB, float k,
                            const SFxPoints *lighting, float intensity, const float *tbl, int zero, int one)
{
    CONV_STACK(fx); CONV_STACK(pos); CONV_STACK(zeroA); CONV_STACK(zeroB); CONV_STACK(k); CONV_STACK(lighting);
    CONV_STACK(intensity); CONV_STACK(tbl); CONV_STACK(zero); CONV_STACK(one);
    ALIGN_NEED();
    g_s3 = kind;
    g_s1 = (int)fx + (int)pos + (int)zeroA + (int)zeroB + (int)lighting + (int)tbl + zero + one;
    g_fp();
    g_s2 = (int)(k + intensity);
}
typedef void (SFxCrashCarEx::*PFN_181780)(CCoronaFx *, float);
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
// 0x1807C0: seven stack dwords, ret 0x1C.
void __stdcall FxWheelEffect(CCoronaFx *fx, SFxCrashCar *car, int wheel, const CMatrix *zero, SFxPoints *pts, bool one, signed char minusOne)
{
    CONV_STACK(fx); CONV_STACK(car); CONV_STACK(wheel); CONV_STACK(zero); CONV_STACK(pts); CONV_STACK(one); CONV_STACK(minusOne);
    g_s1 = (int)fx + (int)car + wheel + (int)zero + (int)pts + one + minusOne;
    g_fp();
    g_s2 = pts->a;
}
// 0x184BE0: this=ECX, fx and the two point floats on the stack, ret 0xC; realigns the stack.
void SFxCrashCarEx::DoVehicleSub184BE0(CCoronaFx *fx, SFxPoints pts)
{
    CONV_STACK(fx); CONV_STACK(pts);
    ALIGN_NEED();
    g_s1 = (int)fx + (int)this;
    g_fp();
    g_s2 = (int)(pts.a + pts.b);
}
// 0x18A170: this=ECX, three stack dwords, ret 0xC; realigns the stack.
void SFxCarRows::Func18A170(SFxFireSys *sys, const SFxCarVec30 *vecs, CVec4 *v)
{
    CONV_STACK(sys); CONV_STACK(vecs); CONV_STACK(v);
    ALIGN_NEED();
    g_s1 = (int)sys + (int)vecs + (int)v;
    g_fp();
    g_s2 = (int)(a.x + b.x);
}
// 0x181130: fx, car, pts on the stack, ret 0xC; realigns the stack.
void __stdcall FxDoVehicleGlass(CCoronaFx *fx, SFxCrashCarEx *car, const SFxPoints *pts)
{
    CONV_STACK(fx); CONV_STACK(car); CONV_STACK(pts);
    ALIGN_NEED();
    g_s3 = (int)fx + (int)car;
    g_fp();
    g_s1 = (int)pts;
}
// 0x14D580: this=ECX, car=ESI.
void CTrackAudio::Func_14D580(CCarEntity *car)
{
    g_s2 = m_randA;
    g_fp();
    g_s3 = (int)car;
    g_fp();
    g_s1 = (int)car + m_randB;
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
void *volatile harness_escape10[] = {&g_vecUp};
CRandom g_rngA;
PIN_FUNC(FxGlowStreaks);
PIN_FUNC(FxGlowStreaksSided);
// 0x187d23: push ecx(size); lea edx(a); push edx; push 0x4161b0(vel); push esi(car); xor edx,edx; push edi(owner)
static __declspec(noinline) void CallStreaks(SFxGlowOwner *o, SFxMatCar *car, const CVec4 *vel, const CVec4 *a, float size)
{
    FxGlowStreaks(0, 0, o, car, vel, a, size);
    FxGlowStreaks(0, 1, o, car, vel, a, size);
    FxGlowStreaksSided(0, 5, o, car, vel, a, a, size);     // 0x187dad: edx = 5
}
// 0x182920: flag=AL, seven stack dwords, ret 0x1C.
void __stdcall FxSpawnImpact(bool flag, void *fx, const CVec4 *p, const CVec4 *vel1, const CVec4 *vel2,
                             const CVec4 *up, float scale, float h)
{
    CONV_STACK(fx); CONV_STACK(p); CONV_STACK(vel1); CONV_STACK(vel2); CONV_STACK(up); CONV_STACK(scale); CONV_STACK(h);
    g_s1 = flag;
    g_fp();
    g_s2 = (int)fx + (int)p + (int)vel1 + (int)vel2 + (int)up;
    g_s3 = (int)(scale + h);
}
static __declspec(noinline) void CallImpact(SFxImpCar *car, int kind, void *arg, const CPlayerCar *car2, const CVec4 *pos)
{
    FxImpact(kind, car, arg, car2, pos);        // 0x183cea
}
int g_fxSparkKinds[3] = { 0x14, 0x15, 0x16 };     // 0x0041A514
char g_fxSparkFlags[3];                           // 0x007547CC
// 0x181A80: kind=EAX, eleven stack dwords, ret 0x2C; realigns the stack.
void __stdcall SpawnSparksAlongLine(int kind, CCoronaFx *fx, const CVec4 *newPos, const CVec4 *oldPos,
                                    const CVec4 *vel, float length, float fade, const CVec2 *uv,
                                    float width, char *flag, int a, int b)
{
    CONV_STACK(fx); CONV_STACK(newPos); CONV_STACK(oldPos); CONV_STACK(vel); CONV_STACK(length);
    CONV_STACK(fade); CONV_STACK(uv); CONV_STACK(width); CONV_STACK(flag); CONV_STACK(a); CONV_STACK(b);
    CVec4 l;
    l.x = length;
    g_s1 = kind + (int)&l;
    g_fp();
    g_s2 = (int)fx + (int)newPos + (int)oldPos + (int)vel + (int)uv + (int)flag + a + b;
    g_s3 = (int)(length + fade + width + l.x);
}
static __declspec(noinline) void CallCrashSparks(SFxFlashCar *car, CCoronaFx *fx, const CVec2 *uv)
{
    FxCrashSparks(car, fx, uv);                 // 0x181a37: push edi; push ebx; mov eax,esi
}
static __declspec(noinline) void CallTrail(SFxTrailCar *car, CCoronaFx *fx)
{
    FxTrailSparks(car, fx);                     // 0x183b5e: eax = car, edi = fx
}
static __declspec(noinline) void CallRand4(CRandom *rng, const SFxRandRange *rr, CVec4 *out)
{
    *out = rng->Vec4InRange(rr);
}
static __declspec(noinline) void CallRand(CRandom *rng, const SFxRandRange *rr, CVec4 *out)
{
    *out = rng->PointInRange(rr);          // 0x181ee6: lea eax,[slot]; push range; mov ecx,rng
}
// 0x184158: pos = ESI, car = EDI, return slot pushed.
static __declspec(noinline) void CallPlacePos(SFxPlaceCar *car, const CVec4 *pos)
{
    CVec4 r;
    r = FxPlacePos(car, pos);
    g_placeOut = r;
}

extern "C" __declspec(dllexport) void HarnessEntry(SFxTimer *t, SFxCar *car, int view, SFxHitCar *hc, unsigned char *tbl, int arg, const CVec4 *a, const CVec4 *b, SFxGlowOwner *o, const RwV3d *pos, const CVec4 *vel, float size, SFxHitEnt *e, CVec4 *out)
{
    CallPlacePos((SFxPlaceCar *)hc, a);
    CallP72(a, b, o, pos, vel, size, e, out);
    CallStreaks(o, (SFxMatCar *)hc, a, b, size);
    CallRand(&g_rngA, (const SFxRandRange *)b, out);
    CallImpact((SFxImpCar *)hc, arg, (void *)b, (const CPlayerCar *)a, vel);
    CallCrashSparks((SFxFlashCar *)hc, &g_fx, (const CVec2 *)b);
    CallTrail((SFxTrailCar *)hc, &g_fx);
    CallRand4(&g_rngA, (const SFxRandRange *)b, out);
    ((SFxCrashCarEx *)e)->UpdateEffects(&g_fx);
    ((SFxCrashCarEx *)e)->DoVehicleSteam(&g_fx, size, (const SFxPoints *)a);   // 0x181971: ecx = car
    ((SFxCrashCarEx *)e)->DoVehicleFire(&g_fx, 1.0f);   // 0x18199a: push 1.0f; push fx; ecx = car
    FxCrashUpdate(&g_fx, (SFxCrashCar *)e);     // 0x1aa8b7: eax = g_fx, esi = car (no CVec4 in this frame)
    FxFadeByte(tbl, size, vel->x);              // 0x180970: p=ESI, target=XMM1
    hc->HitSound(tbl[0], arg);  // 0x183ada: esi = byte table lookup, edi = car
    ArmTimer(t);                // 0x16847e: mov eax,0x5a9a00 (a record inside g_fx)
    g_fx.ClearLists();          // 0x1ae4a4
    g_fx.ResetAnchor();         // 0x1ae474
    g_fx.Func_17F730(car);      // 0x18df94: push esi; mov eax,0x5a9a00
    g_fx.EndUpdate();           // 0x1aa864: mov esi,0x5a9a00
    g_fx.Render(view);          // 0x1ae4c4: push ebx; mov esi,0x5a9a00
}
