// Stand-ins for playercarrumble callees that live in other TUs.
#include "common/pin.h"
#include "core/conv.h"
#include "common/leafclob.h"
#include "vehicle/vehiclesim.h"
#include "vehicle/vtcar.h"
#include "debug/entitymgr.h"
#include <string.h>
#include "common/xmmparam.h"
#include "game/raceobj.h"
#include "audio/sfxplayer.h"
#include "cg1/cgsid.h"
#include "common/align.h"
#include "vehicle/entitytable.h"
#include "traffic/c_vt_003b1188.h"
#include "traffic/carview.h"
#include "vehicle/playercar.h"
#include "cg1/math_001.h"

static int g_s;
static int Sink(int x) { return g_s += x; }
static int (*volatile g_clob)(int) = Sink;

// 0x118E60 is real now (src/vehicle/playercarrumble.cpp: CCarSimState::operator=, esc654).

// 0x11FC60: this=ECX, two stack arguments, ret 8 (declared convention, pinned).
// (the body is real now: src/vehicle/playercarrumble.cpp)
typedef void (CVehicle::*PFN_11FC60)(int, int);
PIN_METHOD(CVehicle, Func_11FC60, PFN_11FC60);

// 0x11FE90 is real now (src/vehicle/playercarrumble.cpp); virtual slot 3, so pinned.
typedef void (CVehicle::*PFN_11FE90)();
PIN_METHOD(CVehicle, Func_11FE90, PFN_11FE90);

// 0x1AD4A0 (stream, pos on the stack, ret 8; returns AL). Read-only like the game's (esc103: it only reads the
// stream and calls a point-in-box leaf; an opaque g_clob() body would tell the callers it writes memory).
int __stdcall WorldSectionAt(CWorldStream *stream, const CVec4 *pos)
{
    CONV_STACK(stream);
    CONV_STACK(pos);
    const int *s = (const int *)stream;
    for (int i = s[3]; i < s[19]; i++)
        if (pos->x < ((const float *)s)[i + 0x5F])
            return (char)i;
    return -1;
}

// 0x1239C0: real now (src/vehicle/playercarrumble.cpp, p563; this on the stack, ret 4 via CONV_STACK_THIS).

// 0x123FD0 is real now (src/vehicle/playercarrumble.cpp, mvploop88). Its callee 0x106720 (car=EAX, n=ECX, the rest on
// the stack, ret 0x10; src/vehicle/C_vt_003B1108.cpp) stays out of this TU:
// esc218: the matched leaf body copied from there (R6h; the opaque stand-in took n in ESI, the game's is ECX).
struct CImpulseBody
{
    char     pad00[0x40];
    CMat3    m_invInertia;              // +0x40
    char     pad70[0x1F0 - 0x70];
    float    m_mass;                    // +0x1F0
    char     pad1F4[0x204 - 0x1F4];
    CMatrix *m_matrix;                  // +0x204
};
extern inline __declspec(noinline) float __stdcall Func_106720(CImpulseBody *car, const CVec4 *n, const CVec4 *point, const CVec4 *vel, float e, CVec4 *out)
{
    __m128 nv = n->v;
    float vn = n->Dot(*vel);
    CVec4 r = Vec4Sub(*point, car->m_matrix->row[3]);
    CVec4 rxn = Vec4Cross(r, *n);
    float x = rxn.x, y = rxn.y, z = rxn.z;
    __m128 pz = _mm_mul_ps(car->m_invInertia.row[2].v, _mm_load1_ps(&z));
    __m128 py = _mm_mul_ps(car->m_invInertia.row[1].v, _mm_load1_ps(&y));
    __m128 px = _mm_mul_ps(car->m_invInertia.row[0].v, _mm_load1_ps(&x));
    CVec4 w;
    w.v = _mm_add_ps(_mm_add_ps(px, py), pz);
    float denom = 1.0f / car->m_mass + Vec4Cross(w, r).Dot(*n);
    float num = (e + 1.0f) * vn;
    float j = (0.0f - num) / denom;
    float aj = fabsf(j);
    out->v = _mm_mul_ps(nv, _mm_load1_ps(&aj));
    return j;
}

// 0xFFC80 (v=EAX, this=ESI): writes the speed and direction, calls sqrt.
void CVehicle::SetVelocity(const CVec4 &v)
{
    float x = v.x;
    g_clob(1);
    m_speed = x;
    g_clob(2);
    m_220 = (int)this;
}

// 0x122500 (car=ESI, no stack arguments): used twice after an opaque call.
void Func_122500(CVehicle *car)
{
    g_clob(1);
    g_s += (int)car;
    g_clob(2);
    g_s += (int)car;
}

// 0x10A8E0 (item=ECX, car=ESI): returns AL.
bool AddContactTri(CMeshItem *item, CVtCar *car)
{
    g_s <<= (int)item;                  // shift count: item arrives in ECX
    g_clob(1);
    g_s += (int)car;
    g_clob(2);
    g_s += (int)car;
    return g_s != 0;
}

#include "unregister_standin.inc"

// 0x132D10 (record=EAX, car=EBX): the locals take ESI/EDI (more uses), car lands in EBX.
static int g_rtArr[8], g_rtN;
static void *volatile g_rtCar0, *volatile g_rtCar1;
void RegisterTuning(CVehicleTuning *record, CVehicle *car)
{
    g_s = (int)record;
    g_clob(1);
    int *p = g_rtArr;
    for (int n = g_rtN; n; n--, p++) { g_clob(2); *p = n; }
    g_rtCar0 = car;
    g_rtCar1 = car;
}

// 0x134710 (car=EAX, record=ECX): leaf, keeps EAX.
void CopyTuning(CVehicleTuning *record, CVehicle *car)
{
    ASM_OPAQUE();   // the game body expands Cos (fcos asm)
    char *r = (char *)car->m_racer;
    *(int *)(r + 0x1F0) = *(int *)((char *)record + 0xB8);
    *(int *)(r + 0xCAC) = *(int *)((char *)record + 0xC8);
}

// 0x1AB5F0 (buf=EDX): copy of the matched src/debug/entitymgr.cpp body.
bool EntityMgr_ClearBuffers(void *buf)
{
    char *b = (char *)buf;
    *(int *)(b + 0x24C0) = 0;
    *(int *)(b + 0x24C4) = 0;
    *(int *)(b + 0x24C8) = 0;
    b[0x24D9] = 0;
    b[0x24D8] = 0;
    *(int *)(b + 0x24D4) = -1;
    memset(buf, 0, 0x2A0 * 4);
    memset(b + 0xA80, 0, 0x2A0 * 4);
    *(int *)(b + 0x24CC) = 0;
    *(short *)(b + 0x24D0) = 0;
    return true;
}

// 0x1049A0 (this=ECX, one stack argument, ret 4): declared convention, pinned.
bool CVehicle::Func_1049A0(void *racer)
{
    CONV_STACK(racer);
    g_clob((int)this + (int)racer);
    return true;
}
typedef bool (CVehicle::*PFN_1049A0)(void *);
PIN_METHOD(CVehicle, Func_1049A0, PFN_1049A0);

// 0x17310 CB3Game::IsShowingReplay (this=EAX, ret AL).
bool CB3Game::IsShowingReplay()
{
    g_s += (int)this;
    g_clob(0);
    return g_s != 0;
}

// 0x141010 CSfxPlayer::Play: channel=EAX, `this` unused, six stack dwords, ret 0x18.
void CSfxPlayer::Play(int channel, CgsID id, float volume, float pitch, bool loop, float fade)
{
    CONV_STACK(id);
    CONV_STACK(volume);
    CONV_STACK(pitch);
    CONV_STACK(loop);
    CONV_STACK(fade);
    g_s = channel;
    g_clob(0);
    g_s += (int)id + (int)volume + (int)pitch + loop + (int)fade;
}

// 0x1AED30 CgsIDToTrimmedString: buf=EAX, id on the stack, caller-pop.
void CgsIDToTrimmedString(CgsID id, char *buf)
{
    CONV_STACK(id);
    buf[0] = (char)id;
    buf[1] = (char)(id >> 8);
    buf[12] = 0;
    g_clob(0);
}

// 0x109190: this=EAX, a=XMM0, b=XMM1, c on the stack, ret 4.
static volatile float g_f109190a, g_f109190b, g_f109190c;
void CVehicle::Func_109190(float a, float b, float c)
{
    CONV_STACK(c);
    g_s = (int)this;
    g_f109190a = a + b;
    g_f109190b = a * b;
    g_f109190c = c;
    g_clob(0);
}

// 0x109270: this on the stack, ret 4 (__stdcall free function; C_vt_003B1108.cpp, not decompiled).
struct CRumbleSlot;
static void (*volatile g_fp109270)();
bool __stdcall Func_109270(CRumbleSlot *s)
{
    CONV_STACK(s);
    g_fp109270();
    return true;
}

// 0x115FC0 CEntityTable::ResetRacerSlot: index=EAX, table on the stack, ret 4.
void CEntityTable::ResetRacerSlot(int index)
{
    g_s = index;
    g_clob(0);
    g_s += (int)this;
}

// 0x125BF0 C_vt_003B1188::Reset: this=ECX, caller-pop (virtual slot 3).
static int g_s1188;
void C_vt_003B1188::Reset()
{
    g_s1188 = (int)this;
    g_clob(0);                          // the game's Reset calls out (0x109E40, 0x12FEE0): not a leaf (esc189)
}
typedef void (C_vt_003B1188::*PFN_Reset1188)();
PIN_METHOD(C_vt_003B1188, Reset, PFN_Reset1188);

#if 0   // 0x11F890 is decompiled in src/vehicle/playercarrumble.cpp
// 0x11F890: a, b on the stack, this=EDI, ret 8, aligned frame.
bool CVehicle::Func_11F890(bool a, int b)
{ ASM_OPAQUE();   /* esc35: original is opaque (asm, tools/standinaudit.py) */
    CONV_STACK(a);
    CONV_STACK(b);
    ALIGN_NEED();
    int t = g_s;
    g_clob(0);
    ((int *)this)[0] = t;
    ((int *)this)[1] = t + 1;
    g_s = a + b + t;
    g_s = t;
    return t != 0;
}

#endif

// 0x121B50 CGearbox::Select (traffic_001.cpp; NONMATCHING there): this=ECX, x=XMM2, y on the stack, ret 4, returns EAX.
static volatile float g_selA, g_selB;
int CGearbox::Select(float a, float b, float x, volatile float y)   // esc230: was SelectGear
{
    g_selA = x;
    XmmBusy2();
    g_selB = x;
    g_s += (int)this + (int)y;
    g_clob(0);
    return g_s;
}

// ---- p168_veh: 0x109560: the int view merged into Func_109560(float) below (esc53) ----

// 0x1AFF70 WalkMesh (mesh, pos, fn, ctx on the stack, ret 0x10): the real math_001.cpp body, from
// playercarrumble.math001.cpp (esc678; the stand-in handed `pos` to an opaque call).

// ---- p227_veh: callees of 0x11A490 / 0x11A8F0 / 0x11C490 ----
// 0x109D20: this=EDI, aligned frame (C_vt_003B1108.cpp; NONMATCHING there).
void CVtCar::CollectSurfaces()
{
    ALIGN_NEED();
    int v = g_s;                        // takes ESI so `this` lands in EDI (as the game)
    g_clob(1);
    g_s += (int)this + v;
    g_clob(2);
    g_s += (int)this + v;
}
// 0x109EA0: real now (src/vehicle/playercarrumble.cpp, p563).
// 0x109560 (float view): this=ECX, dt on the stack, ret 4, aligned frame.
static volatile float g_s9560f;
void CVehicleBaseView::Func_109560(float dt)    // the base's own virtual slot 0 (esc681)
{
    CONV_STACK(dt);
    ALIGN_NEED();
    g_s <<= (int)this;
    g_s9560f = dt;
    g_clob(9);
}
// 0x11D460: now defined in src/vehicle/playercarrumble.cpp (p544).
// 0x11AEF0: real now (src/vehicle/playercarrumble.cpp, p563).
// 0x126D40: this=ESI, part on the stack, ret 4, aligned frame.
void CVehicle::Func_126D40(int part)
{
    CONV_STACK(part);
    ALIGN_NEED();
    g_clob(1);
    g_s += (int)this + part;
    g_clob(2);
    g_s += (int)this;
}
// 0x126520: car, part, dt on the stack, ret 0xC, aligned frame.
void __stdcall Func_126520(CVehicle *car, int part, float dt)
{
    CONV_STACK(car);
    CONV_STACK(part);
    CONV_STACK(dt);
    ALIGN_NEED();
    g_clob((int)car + part + (int)dt);
}
PIN_FUNC(Func_126520);
// 0x18DA00: racer=ESI, aligned frame.
void Func_18DA00(void *racer)
{ ASM_OPAQUE();   /* esc35: original is opaque (asm, tools/standinaudit.py) */
    ALIGN_NEED();
    g_clob(1);
    g_s += (int)racer;
    g_clob(2);
    g_s += (int)racer;
}
// 0x11FFA0 is real now (src/vehicle/playercarrumble.cpp, p236_veh).
// 0x122830: this=ESI, two stack arguments, ret 8, aligned frame.
bool CVehicle::Func_122830(const void *a, const void *b)
{
    CONV_STACK(a);
    CONV_STACK(b);
    ALIGN_NEED();
    g_clob(1);
    g_s += (int)this + (int)a;
    g_clob(2);
    g_s += (int)this + (int)b;
    return true;
}
// 0x1214A0 CGearbox::Init (traffic_001.cpp): this=EAX, owner on the stack, ret 4.
bool CGearbox::Init(CCarView *owner)
{
    CONV_STACK(owner);
    g_s = (int)this;
    g_clob(0);
    g_s += (int)owner;
    return true;
}

// 0x1066A0 CPlayerCar::VelocityAt: this=ECX, slot=EAX, p on the stack, ret 4 (as the surfaces stand-in).
// esc519: a COMDAT in the game (esc516: callers spill XMM across it), `extern inline` like src.
static CVec4 g_velAtSrc;
extern inline __declspec(noinline) CVec4 CPlayerCar::VelocityAt(const CVec4 *p) const
{
    CONV_STACK(p);
    CVec4 out;
    out.v = _mm_add_ps(_mm_mul_ps(p->v, g_velAtSrc.v), *(const __m128 *)((const char *)this + 0xB0));
    CLOB_XMM3(); CLOB_XMM4();   // esc346: the game's body writes XMM0-4; esc519: still needed with the COMDAT (0x11AEF0 392 -> 400 without)
    return out;
}

// 0x1B0C00 ClipTriangleAabb: tri=EAX, out=EDI, box=ESI (callee-saved, used after opaque calls), aligned frame.
// Declared (out, tri, box) as the game's call site evaluates tri before out (esc256, R9).
int ClipTriangleAabb(CVec4 *out, const CVec4 *tri, const CAabb *box)
{
    // tri read before the first call (scratch EAX); out and box used after the calls (EDI, ESI)
    ALIGN_NEED();
    int t = *(const int *)tri;
    g_clob(1);
    *(int *)out = t;
    g_s += (int)box;
    g_clob(2);
    ((int *)out)[1] = g_s;
    g_s += (int)box;
    return g_s & 7;
}

// 0x19D360 CWorldStream::QueryB (this=ECX, slot=ESI, a and b on the stack, ret 8); writes the hit.
static int g_qbS;
bool CWorldStream::QueryB(int slot, const void *a, void *b)
{
    CONV_STACK(a);
    CONV_STACK(b);
    g_qbS <<= (int)this;                // esc218: shift count pins this to ECX (was EAX)
    g_clob(1);
    ((int *)b)[0] = slot;
    g_clob(2);
    ((int *)b)[1] = slot + (int)a;
    return slot != 0;
}

// 0xFF270 Orthonormalise (matrix=ESI; both uses after opaque calls). esc416: net/orthonormalise_real.h here
// changed no score (0x11F890 417): kept opaque. esc564: a CMatrix member.
void CMatrix::Orthonormalise()
{
    CMatrix *m = this;
    g_clob(1);
    m->row[0].x = 1.0f;
    g_clob(2);
    m->row[1].y = 1.0f;
}

// 0x122D00 (CarGatherContacts, car=ECX): real body in src/vehicle/playercarrumble.cpp (p553).
void __fastcall CarGatherContacts(CVehicle *car);
void *volatile harness_keep_gather = (void *)&CarGatherContacts;   // pin (ECX); not PIN_FUNC: its name made the symbol ambiguous

// 0x10ED30 (table=ECX, car=EDX; declared in vehicle/crashprops.h).
// esc218: forwarded to a __fastcall sink so table/car arrive in ECX/EDX (the plain body took EAX/ECX); the game's calls.
struct CRecordTable;
static void __fastcall Sink10ED30(int a, int b) { g_s += a ^ b; }
static void (__fastcall *volatile g_sink10ED30)(int, int) = Sink10ED30;
void Func_10ED30(CRecordTable *table, CVehicle *car)
{
    g_sink10ED30((int)table, (int)car);
}

// 0x1B2230: seg=EAX, v0=ECX, five stack arguments, caller-pop (as harness/world/world_009.drv.cpp).
// esc691: PCR_SEGTRI_REAL = the real body from src/cg1/math/math_001.cpp (playercarrumble.segtri.cpp).
#define PCR_SEGTRI_REAL
#ifndef PCR_SEGTRI_REAL
bool IntersectSegmentTriangle(const CVec4 *seg, const CVec4 *v0, const CVec4 *v1, const CVec4 *v2,
                              float *t, float *u, float *v)
{
    CONV_STACK(v1); CONV_STACK(v2); CONV_STACK(t); CONV_STACK(u); CONV_STACK(v);
    g_s = (int)seg;
    g_clob((int)v0);
    *t = 0.5f;
    *u = 0.25f;
    *v = 0.25f;
    g_s = (int)v1 + (int)v2;
    return g_s != 0;
}
#endif
