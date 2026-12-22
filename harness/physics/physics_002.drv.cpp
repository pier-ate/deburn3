// Harness driver for src/physics/physics_002.cpp: call sites shaped like the originals.
extern const float g_k384208 = 1.5258789e-05f; // 0x00384208 (rdataconst.h)
extern const float g_k3A7950 = 20.0f;      // 0x003A7950 (rdataconst.h)
extern const float g_k3A69BC = 0.05f;       // 0x003A69BC (rdataconst.h)
extern const float g_k3925A4 = 1.4f;        // 0x003925A4 (rdataconst.h)
#include "physics/partfx.h"
#include "audio/trackaudio.h"
#include "audio/ambientaudio.h"
#include "common/conv.h"
#include "common/pin.h"
#include "traffic/carview.h"
#include "common/align.h"
#include "gamemodes/carparts.h"
#include "physics/physicsdebug.h"

static void (*volatile g_fp2)();
CTrackAudio g_trackAudio;                   // 0x0040F270
void *g_ambientBank;                        // 0x0040FAF0
int g_partSlotTable[8];                     // 0x003EBFAC
int g_partPairTable[8];                     // 0x003EBF8C
void __stdcall Func_12EBA0(SCarPartFx *fx);     // 0x12EBA0 (fx on the stack, ret 4)
PIN_FUNC(Func_12EBA0);
void __stdcall Func_12B390(void *record);       // 0x12B390 (record = fx on the stack, ret 4)
PIN_FUNC(Func_12B390);
float g_breakerRandScale;                   // 0x0054F46C
float g_partWearHi, g_partWearLo;           // 0x005A8284, 0x005A82A4
const CVec4 g_vecX = CVec4(_mm_set_ps(0, 0, 0, 1));         // 0x003F8110
const CVec4 g_vecY = CVec4(_mm_set_ps(0, 0, 1, 0));         // 0x003F8120
const CVec4 g_vecZ = CVec4(_mm_set_ps(0, 1, 0, 0));         // 0x003F8130
void *volatile harness_escape[] = {&g_trackAudio};   // esc35: g_vecX/Y/Z (0x3F8110..) are never written in the game: not escaped
volatile int g_sinkI;
CVec4 g_sinkV;
volatile int g_sinkP;

// PartPos's caller has an aligned frame (0x128d40: and esp,-16); keep that frame out of
// HarnessEntry, or the alignment mode reaches the 0x14ECB0 call chain and EBX is lost (see report esc1).
static __declspec(noinline) void CallPartPos(CPartFx *fx, int part, CVec4 *out)
{
    *out = fx->PartPos(part);               // 0x128d5a: push edi(this); mov edx,esi; lea eax,[..]
}

static __declspec(noinline) void CallAnchor(CPartFxEnd *fx, bool wide, CVec4 *out)
{
    *out = fx->PartAnchor(wide, false);
}
CVec4 g_dA, g_dB, g_dC, g_dOut;
float g_dF1, g_dF2;
// esc83: EdgeDots from a helper with no CVec4 temporaries (CallDyn writes ClampToBounds' CVec4, R11).
static __declspec(noinline) void CallEdgeDp(CVec4 *pa, CVec4 *pb, CVec4 *pc)
{
    EdgeDots(pa, pb, pc, &g_dF1, &g_dF2);
}
static __declspec(noinline) void CallSnd(CPartDyn *p)
{
    p->Func_12BEB0(p->m_17c, p->m_180);     // 0x12eb04: push [edi+0x180]; push [edi+0x17c]; mov eax,edi
    p->Func_12C860();                       // 0x12eb83: mov eax,edi
}
static __declspec(noinline) void CallDyn(CPartDyn *p, float t, CVec4 *bounds, CVec4 *pa, CVec4 *pb, CVec4 *pc, int sel)
{
    p->Func_12C670(t);                      // 0x124709: push [esi+0x17c]; mov eax,esi
    p->Func_12C530(t);                      // 0x12e50c: push [edi+0x17c]; mov eax,edi
    if (p->Func_12F8E0((signed char)sel))   // 0x1247f3: movsx eax,byte; mov ecx,esi
        g_sinkI++;
    if (p->Func_12E450())                   // 0x12e52e: mov esi,edi; call; test al,al
        g_sinkI++;
    p->Func_12C5F0();                       // 0x12eb7c: mov esi,edi; call
    g_dOut = ClampToBounds(&g_dA, bounds);  // 0x129340 / 0x12dba6
    AddHit(p->m_150, p, &p->m_140, t);      // 0x12feba: edi = dir, esi = this
}

// ModelPartMatrix 0x128680 is reached only through its real caller Func_1318F0 (CallBind): a direct call here with
// CVec4 copies of the result re-homed its EBX `out` on the stack (callee-pop ret 4).
CMatrix g_p72m;
static __declspec(noinline) void CallP72(CPartFx *fx, int part, CVec4 *dir, float t, CVec4 *bounds, CMatrix *ma, CMatrix *mb)
{
    fx->MovePartClamped(part, dir, t, bounds);      // 0x12b07b: esi = part, edi = fx
    g_p72m = RotateAbout(ma, dir, mb);              // 0x12db24
}

CVec4 g_hullOut;
static __declspec(noinline) void CallHull(CPartHull *h, int a, int b, int c, int d)
{
    if (h->Func_1280C0(c, d, b, a))             // 0x128331: mov ecx,4; mov edx,8; push 6; push ebx
        g_sinkI++;
}
float g_nearT;
char g_nearA, g_nearB;
// 0x1247e5 (in 0x123fd0, an aligned frame): edi = this, pos = this+0x140
static __declspec(noinline) void CallNearest(CPartFx *fx, CVec4 *pos)
{
    fx->NearestParts(pos, &g_nearA, &g_nearB, &g_nearT);
}
static __declspec(noinline) void CallPairs(CPartFx *fx, CPartDyn *dyn, int part)
{
    fx->Func_12E3A0(part);                  // 0x12ea96: mov ebx,edi (this); esi = part
    dyn->Func_12F820();                     // 0x12ba7: this=EDI
}

CVec4 g_axA, g_axB, g_axOut;
float g_axAngle;
// 0x12d948 (in 0x12d640, an aligned frame): axis = AxisAngleBetween(&a, &b, &angle)
static __declspec(noinline) void CallAxisAngle()
{
    CVec4 loc;
    loc = *AxisAngleBetween(&g_axOut, &g_axA, &g_axAngle, &g_axB);
    g_sinkV = loc;
}

SPartMesh g_meshA;
CVec4 g_meshVerts[8], g_meshOut, g_meshP;
void *volatile harness_escape2[] = {&g_meshA, g_meshVerts};
// 0x130b40's callers (0x130c80...) hold aligned frames
static __declspec(noinline) void CallProbe(CPartProbe *pr, int type)
{
    CVec4 loc;
    loc = g_meshP;
    pr->Func_130B40(&loc, &g_meshA, g_meshVerts, type, &g_meshOut);
    g_sinkV = loc;
}

CVec4 g_partProbeAxis[4];                   // 0x0040AFA0
CVec4 g_partProbeT[7];                      // 0x0040B050
CVec4 g_partProbeTZero;                     // 0x004A38F0
void *volatile harness_escape3[] = {g_partProbeT, &g_partProbeTZero, g_partProbeAxis};
float g_probeOut[4];
CVec4 g_bp[16];
void *volatile harness_escape4[] = {g_bp};
static __declspec(noinline) void CallBoxProbe(CPartBoxProbe *pr)
{
    pr->Func_130C80(&g_bp[0], &g_bp[1], &g_bp[2], &g_bp[3], &g_bp[4], &g_bp[5], &g_bp[6], &g_bp[7],
                    &g_bp[8], &g_bp[9], &g_bp[10], &g_bp[11], &g_bp[12], &g_bp[13], &g_bp[14], &g_bp[15],
                    &g_meshA, g_meshVerts);     // 0x13172e: this=EDX
}
static __declspec(noinline) void CallExtents(CPartProbe *pr)
{
    PartProbeExtents(&g_meshA, pr, g_probeOut);  // 0x131954: edi = probe, ebx = &out, esi = mesh
}

// 0x12d88a / 0x12d8a3 (in 0x12d640, an aligned frame): edge=EAX (movsx byte), esi = this, result slot on the stack.
static __declspec(noinline) void CallEdgeAnchor(CPartFxEnd *fx, int edge, CVec4 *out)
{
    *out = fx->EdgeAnchor(edge);
}

// 0x12e6cb (in 0x12e4d0, an aligned frame): fx=EBX (a custom convention: not pinned).
void Func_12D640(SCarPartFx *fx);
static __declspec(noinline) void CallHinge(SCarPartFx *fx)
{
    Func_12D640(fx);
}

// 0x12eabd (in 0x12e4d0, an aligned frame): this=EAX, wide pushed.
static __declspec(noinline) void CallLinks(CPartFxEnd *fx, bool wide)
{
    fx->Func_12CEF0(wide);
}

// 0x128d40 GetBox: scale vectors in .data
CVec4 g_boxScaleDefault = CVec4(_mm_set_ps(0, 0.5f, 2.0f, 0.2f));
CVec4 g_boxScale6 = CVec4(_mm_set_ps(0, 0, 0.5f, 0));
CVec4 g_boxScale45 = CVec4(_mm_set_ps(0, 0.6f, 2.0f, 0.75f));
CVec4 g_boxScale23 = CVec4(_mm_set_ps(0, 1.0f, 1.0f, 0.75f));
CVec4 g_boxScaleB = CVec4(_mm_set_ps(0, 0.9f, 0.9f, 0.9f));
CVec4 g_boxScaleB6 = CVec4(_mm_set_ps(0, 0, 0.7f, 0));
CVec4 g_boxScaleOne = CVec4(_mm_set_ps(1, 1, 1, 1));
CVec4 g_partAngleAxis = CVec4(_mm_set_ps(0, 0, 1, 0));    // 0x0040AF70
CVec4 g_partAngleAxis2 = CVec4(_mm_set_ps(0, 1, 0, 0));   // 0x0040AF80
float g_zOut, g_angOut;
CDebugBox g_boxOut;
static __declspec(noinline) void CallGetBox(CPhysicsDebug *d, int part)
{
    d->GetBox(part, &g_boxOut);
}

SPartVertRefEx g_partVerts;                 // 0x00478A48 (first dword: the vertex array)
SPartBoxPts g_partBoxOut;
extern float g_frameTime;                   // h2e: written every frame by the game loop, so escaped (0x12A8B0 136 -> 81)
void *volatile harness_escape_box[] = {&g_partVerts, &g_frameTime};
static __declspec(noinline) void CallBox()
{
    SPartBoxPts *r = PartBoxFromVerts(&g_partVerts, &g_partBoxOut);     // 0x131764: eax = out, edx = 0x478a48
    BuildHull128180((CPartHull *)&g_partVerts, (const CVec4 *)r);       // 0x131770: edx = the box, eax = 0x478a48
    g_sinkP = (int)r;
}

CVec4 g_vecOrigin;                          // 0x004A1F70
// 0x125c4a (0x125bf0, plain frame): this = damage + 0x300, push car+0xCC0 (def), push car+0xCC4 (damage)
static __declspec(noinline) void CallReset(SCarPartFx *fx, SCarDefinition *def, SCarDamage *dmg)
{
    ((CPartEffects *)fx)->Func_12FEE0((CCarDef *)def, (CCarDamage *)dmg);
}
// 0x122923 (0x122830, aligned frame)
// A plain helper: an aligned object here would re-home the EBX params of the callees below 0x1318F0 (esc43).
static __declspec(noinline) void CallBind(SCarPartFx *fx, SCarDefinition *def, SCarDamage *dmg)
{
    g_sinkI += fx->Func_1318F0(def, dmg);
}
static __declspec(noinline) void CallPlay(CPartEffects *e, CCarEntity *car, int a, int b, float t)
{
    e->PlayEffect(car, a, b, 1.0f, t);      // 0x23db4: this=EBX, car=EAX, push 0.5f; push 1.0f
}
static __declspec(noinline) void CallIK(CPartFx *fx, float a, float t, int sel)
{
    fx->Func_12A210(a, t, sel);             // 0x12b33a: push 1; push edi; push ebx; mov eax,esi
}
void __stdcall SpawnDebrisPiece(CCarDamageView *damage, int c, void *block, CCarView *car, CCarDef *def,
                                CgsID owner, int two, int one, const CVec4 *pos, const CVec4 *dir,
                                float dist, bool one2);
CVec4 g_debrisScaleA = CVec4(_mm_set_ps(1, 1, 1, 1));       // 0x0040AF40
CVec4 g_debrisScaleB = CVec4(_mm_set_ps(1, 1, 1, 1));       // 0x0040AF50
// 0x12de9 (in 0x12ac0): ecx = 0xc (type), eax = damage, then the stack tail
static __declspec(noinline) void CallSpawn(CPartFx *fx, CVec4 *pa, CVec4 *pb, float t, int n)
{
    SpawnDebrisPiece((CCarDamageView *)fx, 12, fx, (CCarView *)pa, (CCarDef *)pb, g_sinkP, n, 1, pa, pb, t, 1);
}
// 0x12eb75 (in 0x12e4d0): esi = hull, push 0x5a8120 (source vertices), push edi (probe)
static __declspec(noinline) void CallRefit(SPartRefitHull *hull, CPartBoxProbe *pr)
{
    PartMeshRefit(hull, pr, g_meshVerts);
}
extern "C" __declspec(dllexport) void HarnessEntry(CPartFx *fx, int id, int part, float a, float t, CVec4 *out, int sel, int n, CPartDyn *dyn, CVec4 *bounds, CVec4 *pa, CVec4 *pb, CVec4 *pc)
{
    CallPlay((CPartEffects *)fx, (CCarEntity *)dyn, id, part, t);
    CallReset((SCarPartFx *)fx, (SCarDefinition *)pa, (SCarDamage *)pb);
    CallBind((SCarPartFx *)fx, (SCarDefinition *)pa, (SCarDamage *)pb);
    CallIK(fx, a, t, sel);
    CallAxisAngle();
    CallBox();
    CallSpawn(fx, pa, pb, t, n);
    CallRefit((SPartRefitHull *)pc, (CPartBoxProbe *)fx);
    fx->Func_1298B0(t * 1.5f);                // 0x12addd: push ebx; xmm3 = t * k
    CallGetBox((CPhysicsDebug *)fx, part);
    g_sinkV.x = fx->Func_129FF0(a, (unsigned char)sel, &g_zOut, &g_angOut);   // 0x12a41a
    CallProbe((CPartProbe *)fx, id);
    CallExtents((CPartProbe *)fx);
    CallBoxProbe((CPartBoxProbe *)fx);
    CallHull((CPartHull *)fx, id, part, n, sel);
    CallPairs(fx, dyn, part);
    CallNearest(fx, (CVec4 *)pa);
    CallDyn(dyn, t, bounds, pa, pb, pc, sel);
    CallEdgeDp(pa, pb, pc);                 // 0x12e665 (not from CallDyn: its ClampToBounds CVec4 is an R11 object)
    CallSnd(dyn);
    CallP72(fx, part, pa, t, bounds, (CMatrix *)pb, (CMatrix *)pc);
    fx->MarkPart(id);                       // 0x129f97: esi = this, edi = id, both reused after
    g_fp2();
    g_sinkI += id;
    g_sinkP = (int)fx;
    CallPartPos(fx, part, out);
    CallAnchor((CPartFxEnd *)fx, n != 0, out);
    CallEdgeAnchor((CPartFxEnd *)fx, sel, out);
    CallLinks((CPartFxEnd *)fx, n != 0);
    CallHinge((SCarPartFx *)fx);
    PosePart(fx, part);                    // 0x12926d: mov esi,3; call (edi = this)
    PosePart(fx, 0);
    g_sinkI += part;
    g_sinkP = (int)fx;
    ((CPartEffects *)fx)->FlashPart((CCarEntity *)out, part, a, t);   // 0x23d89: this=ESI, car=EAX
    for (int k = 0; k < n; k++) {           // 0x12b280: push edi; push ebx; mov ecx,4; mov eax,esi; call
        switch (sel) {
        case 0: fx->Func_12AD10(0, a, t); break;
        case 1: fx->Func_12ACC0(4, a, t); break;
        case 2: fx->Func_12AC00(4, a, t); break;
        case 3: fx->Func_12AC70(4, a, t); break;
        }
    }
}
// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"
