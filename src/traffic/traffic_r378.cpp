// traffic_r378. Part of C_vt_003B1188.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"

const float krWreckGravity  = -20.0f;                                   // no reader found
const float krWreckDragLow  = 0.25f;                                    // no reader found
const float krWreckDragHigh = 0.75f;                                    // no reader found
const float krWreckSink     = -3.0f;                                    // no reader found

#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"

const float krPartBroken = 1000.0f;

#include "core/consts/fadelevel.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/inobject.h"
#include <string.h>
#include <math.h>

// The file's own constants, in the game's order (row 378 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krPartEpsilon   = 0.001f;                                   // no reader found
const float krPartWear      = 0.05f;                                    // no reader found
const float krPartSpin      = 0.3f;                                     // no reader found
const float krHalfTurnShare = 0.5f;
const float krPartReach     = 0.12f;                                    // no reader found
const float krPartFlip      = -1.0f;                                    // no reader found
const float krPartLift      = 0.25f;                                    // no reader found
const float krPartSpeed     = 30.0f;                                    // no reader found
const float krHalfEdge      = 0.5f;
const float krHalfPoint     = 0.5f;

#include "core/vec4init.h"
extern const CVec4F kPartAxisX(1.0f, 0.0f, 0.0f, 0.0f);                 // 0x0040ADE0
extern const CVec4F kPartAxisY(0.0f, 1.0f, 0.0f, 0.0f);                 // 0x0040ADF0
extern const CVec4F kPartAxisZ(0.0f, 0.0f, 1.0f, 0.0f);                 // 0x0040AE00

extern const float krPartRipOffLimit   = krPartBroken - 1.0f;             // 0x005A80C8 999 (start-up 0x2BA780; read by 0x123000)
extern const float krSettleSpinSpeed = krHalfPoint * krHalfPoint;       // 0x005A80B8 0.25, squared (start-up 0x2BA7A0; read by 0x123000)

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants378(float r) { return r * krWreckGravity + r * krWreckDragLow + r * krWreckDragHigh + r * krWreckSink + r * krPartEpsilon + r * krPartWear + r * krPartSpin + r * krPartReach + r * krPartFlip + r * krPartLift + r * krPartSpeed + r * krTwoPi + r * krOneOverTwoPi; }
#define CPlayerCar CPlayerCarRaceView     // hud/racestate.h declares its own CPlayerCar (clashes with vehicle/playercar.h)
#include "hud/racestate.h"
#undef CPlayerCar
#include "core/conv.h"
#include "traffic/carview.h"
#include "gamemodes/carparts.h"
#include "audio/trackaudio.h"
#include "audio/sound3d.h"
#include "traffic/c_vt_003b1188.h"
#include "race/flowrecord.h"
#include "fx/fxtypes.h"
#include "ai/airoad.h"
#include "world/worldenv.h"
#include "core/matrix.h"                    // TransformPointsInline: the game inlines the SSE asm transform
#include "core/basis.h"                     // LookBasisCall / MakeBasisCall
CMatrix MakeMatrix(const CVec4 &fwd, const CVec4 &pos, const CVec4 &up);

// The cross products are open-coded: inline_depth(0) keeps the out-of-line CVec4::Normalise (0x11640)
// call but would also stop the header inlines.
#define CROSS(r, a, b)     { __m128 a1 = _mm_shuffle_ps((a), (a), 0xC9);       __m128 b1 = _mm_shuffle_ps((b), (b), 0xD2);       __m128 a2 = _mm_shuffle_ps(a1, a1, 0xC9);       __m128 b2 = _mm_shuffle_ps(b1, b1, 0xD2);       (r) = _mm_sub_ps(_mm_mul_ps(a1, b1), _mm_mul_ps(a2, b2)); }
CTrailState *__stdcall CopyTrailState(CTrailState *dst, const CTrailState *src);
void __stdcall PartIntegrate(char *rec, float dt);

// Six collision planes (three vertices and a unit normal each) that 0x125490 and 0x125790 write into a car.
struct SEnvPlane { CVec4 a, b, c, n; };         // 0x40
struct SEnvPlanes
{
    char      pad[0x11D0];
    SEnvPlane pl[6];                            // +0x11D0
    bool      m_1350;
    bool      m_1351;
};

extern const float g_k3B1A20[];         // 0x003B1A20  0.707f (LTCG pool, read opaque: the game loads it into a register once)

// One collision plane of 0x125790: n = unit((p - q) x (p - r)).
#define ENV_TRI(dst, P, Q, R)     {         __m128 pp = (P).v;         __m128 tb = _mm_sub_ps(pp, (R).v);         __m128 ta = _mm_sub_ps(pp, (Q).v);         __m128 cr;         CROSS(cr, ta, tb);         CVec4 tn;         tn.v = cr;         tn.Normalise();         (dst).a.v = pp;         (dst).b.v = (Q).v;         (dst).c.v = (R).v;         (dst).n.v = tn.v;     }

#define ENV_NORM(n, P, Q, R)     {         __m128 pp = (P).v;         __m128 tb = _mm_sub_ps(pp, (R).v);         __m128 ta = _mm_sub_ps(pp, (Q).v);         __m128 cr;         CROSS(cr, ta, tb);         (n).v = cr;         (n).Normalise();     }

// esc665 (esc500/esc568 wrapper): DetachPart sits in the aligned context of 0x123000's callers (that is what keeps its
// `car` on the stack, as in the game), and its direct CarMgrFind call passed that context on to BindMgrObj 0x1069C0,
// which lost `part` = ECX in the whole-program link. Cut here and at 0x123000's own CarMgrFind call
// (playercarrumble.cpp CrashFindWheel), not at 0x123000's callers (esc661/esc663: that also freed DetachPart).
static __forceinline CCarView *DetachFindPart(CCarView *car, int part)
{
    return CarMgrFind(&g_carMgr, car, part, 1);
}

// esc687: the same cut for the crash-kind sound. Called straight from DetachPart, CTrackAudio::Func_14FC30 handed the
// aligned context on to Func_14FE60 0x14FE60, which lost `pos` = EBX in the whole-program link (hubscan:
// playercarrumble.obj at depth 3, path 0x11BE50 -> 0x123000 -> 0x125A50 -> 0x14FC30 -> 0x14FE60).
static __forceinline void DetachSound(int part, CCarView *other)
{
    g_trackAudio.Func_14FC30(part, &other->m_matrix->row[3], 100.0f);
}

static inline int &FlowCounter(CFlowRecord &r) { return *(int *)((char *)&r + 0x1038); }
#include "physics/cardamage.h"
#include "vehicle/vehiclesim.h"
template <class T> static inline T &CarField(void *p, int off) { return *(T *)((char *)p + off); }
#include "vehicle/carentity.h"
#define g_worldTime IN_OBJECT(g_world, 0x20, float *)  // 0x0060EA20 world clock
#include "core/maths.h"
#include "vehicle/playercar.h"
extern float g_crashWheelLever;                         // 0x003EBF84 (.data, 0.1)

// The wheels as this function sees them (t7x): two member arrays of the car. Written as m_wheels[i] / m_wheelMatrix[i] at every use, the stores to a
// wheel are free of the matrix pointers and both loop pointers are set up in the game's order (26 -> 12); a wheel reference or raw offsets do neither.
struct SCrashWheel                      // 0xC0 bytes
{
    float         m_radius;             // +0x00
    char          pad04[8];
    float         m_spin;               // +0x0C (at most 999)
    char          pad10[0x24 - 0x10];
    float         m_contactY;           // +0x24
    char          pad28[0x63 - 0x28];
    unsigned char m_onGround;           // +0x63
    char          pad64[0xC0 - 0x64];
};
struct SCrashWheels
{
    char         pad000[0x870];
    SCrashWheel  m_wheels[4];           // +0x870
    char         padB70[0xCC8 - 0xB70];
    CMatrix     *m_wheelMatrix[4];      // +0xCC8
};
// A dot product stored straight into the caller's variable.
static __forceinline void DotTo(float &out, const CVec4 &a, const CVec4 &b)
{
    __m128 p = _mm_mul_ps(a.v, b.v);
    __m128 y = _mm_shuffle_ps(p, p, 0x39);
    __m128 z = _mm_shuffle_ps(y, y, 0x39);
    _mm_store_ss(&out, _mm_add_ss(_mm_add_ss(p, y), z));
}
#include "cg1/math_001.h"
#include "vehicle/crashprops.h"
#include "render/water.h"
#include "vehicle/playercar.h"
float AngleBetween(const CVec4 *a, const CVec4 *b);    // 0x000FF160 (src/net/C_vt_003AC6E8.cpp)
#include <math.h>
#include "vehicle/collisionhull.h"     // Vec4Min / Vec4Max (minps/maxps asm)
#include "cg1/math_001.h"
#include "vehicle/crashprops.h"
#include "render/water.h"
#include "vehicle/playercar.h"
#include <math.h>
float AngleBetween(const CVec4 *a, const CVec4 *b);    // 0x000FF160 (src/net/C_vt_003AC6E8.cpp)
// The crash-part tunables: a block of .data floats beside g_crashWheelLever (0x3EBF84), each read from memory
// by Func_126D40 / Func_126520 (f39d: they were `static const float` stand-ins that fold into pool literals).
extern float g_crashPartBounce;         // 0x003EBF6C (.data, 0.7)
extern float g_crashPartDrag;           // 0x003EBF70 (.data, 3.0)
extern float g_crashPartVelDamp;        // 0x003EBF74 (.data, 40.0)
extern float g_crashPartSpinKeep;       // 0x003EBF78 (.data, 0.98)

// p566: harness-visible (Func_126520 below uses these)
// 0x000FF270 CMatrix::Orthonormalise (core/matrix.h; matrix=ESI; src/net/C_vt_003AC6E8.cpp)
extern CVec4F g_gravity4;               // 0x0040A8A0 (0, -20, 0, 0) .data; defined in src/vehicle/C_vt_003B1108.cpp (esc487/esc489)

// esc687 (esc568 wrapper): Func_126520 is an aligned frame; called straight from it, CTrackAudio::Func_14FC80
// 0x14FC80 lost its EBX `pos` to the stack in the whole-program link (hubscan: this object, depth 1).
static __forceinline void PartBangSound(const CVec4 *pos, float volume)
{
    g_trackAudio.Func_14FC80(pos, volume);
}
#include "core/vec4init.h"
extern float g_crashPartBounce;
extern float g_crashPartDrag;
extern float g_crashPartVelDamp;
extern float g_crashPartSpinKeep;
extern float g_crashWheelLever;

// FUNCTION: 0x00125100 ?Func_125100@CSlotCar@@
// Matches since i4a: Func_151490 takes (pos, t, flag), so the scale is pushed after the flag's compare is evaluated
// (i4v's finding). The notes below are from before, when the flag came second (13; best score then).
// (f4c: a __forceinline wrapper (+0x20E store, then the Func_151490 call) with the compare as its argument gives the same code (13); 12 lines in the last 15 instructions, scheduling only: the game compares the state byte in memory (`cmp byte ptr [esi+0x215],1; sete cl`) after the world-time store and loads the scale for its push after that store; ours loads the byte into a register and the scale earlier. Body, frame (and esp,-16; 0x50), branch layout, kick slot and XMM use otherwise equal; tried: state1 inline/early/ternary/char, 900 s permuter, p591: bool field / bool-only / !(!=1) / int cast / volatile ptr / scale copy / byte ptr local / 0x20E store order (all 12-13 lines); sv50_10: CONV_STACK(scale) / CONV_STACK_ASM(scale) no change; suspect: instruction selection of the byte compare, cmp-mem form when the load is not coalesced with the sete register; best score 13; this=ESI, ret 0xC)
// f38d (13, unchanged; 30 more forms): `cmp byte ptr [m],imm` + setcc with instructions between them occurs once
// in the game's code (here; build/agent_f38d/findpat.py lists the 10 cmp-byte-memory + setcc sites). Ours always
// splits the byte load off and hoists it; the game keeps the compare whole right after the +0xFFC store and does
// not hoist the `scale` reload above that store either. Same code (13): the +0x20E store before the call statement
// with the compare inline / a bool local / a char local / a ternary, char / bool / bit-field / uchar-local views of
// +0x215, a `vol` copy of scale, `*(&scale)`, a `float &` for the scale update. 12 (the game's cmp, mov, push, sete
// order, but the byte load first and the +0xFFC store sunk behind the push): the compare before the +0xFFC store
// statement. Worse: +0x20E before the time store / the kick stores 21, the compare before the kick stores 35, an
// if-set bool 23, a masked dword test 14, scale's address into _mm_load1_ps 118. The x1.2 update through an inline
// `float &` helper or a `float *` (scale made address-taken, to keep its reload behind the +0xFFC store): 13.
// f42a (13, diagnostics only, build/agent_f42a/gen_125100.py): the byte load stays split from its compare with
// the +0x20E store removed (17), the +0xFFC store removed (23), a literal scale (26) and an int-wide +0x20E store
// (16), so neither store nor the scale push is what separates them. ptrescape's ESCAPES-OURS rows for ApplyForce /
// Func_151490 are not the cause either (the rows are in the last 6 instructions, after both pointers are dead).
// 0x120F30 has the same field pair as `m_20E = (m_216 == -1)` (cmp byte [esi+0x216],0xff; sete dl; store).
// The crash kick of a car: an impulse dir * 10 * mass (+0x1F0) * scale at a body point picked by the flags
// (8/4: the side box extents +0x1D0/+0x1E0 along -right; 0x21/0x42: front/back +0x1D8/+0x1E8 along fwd, scale
// x1.2; upside down: +0x1D4 * 0.8 along up). Flags 0x90 add the impulse to the force +0x110, otherwise only its
// torque is applied (ApplyForce, then +0x110 restored). Sets the damage block's kick state (+0xCC4 -> +0xFF0,
// +0xFFC time, +0x1015 |= 6 for flags without 0xE0) and plays the crash sound.
void CSlotCar::Func_125100(int flags, float scale, void *dirp)
{
    // .data, not .rdata: tunables (q34x: statics of this function); loaded before the scale they multiply.
    static float g_crashKickScale = 10.0f;      // 0x0041A504
    static float g_crashKickLong = 1.2f;        // 0x0041A500
    char *c = (char *)this;
    const CVec4 *m = CarField<CVec4 *>(c, 0x204);
    const CVec4 &dir = *(const CVec4 *)dirp;
    CVec4 pt;
    CVec4 kick;                         // the damage block's kick state (x, y, z = 0)
    pt.v = m[3].v;
    if (flags & 8)
        pt = Vec4Add(pt, m[0] * (0.0f - CarField<float>(c, 0x1D0)));
    else if (flags & 4)
        pt = Vec4Add(pt, m[0] * (0.0f - CarField<float>(c, 0x1E0)));
    if (!(flags & 0x21)) {
        if (flags & 0x42) {
            pt = Vec4Add(pt, m[2] * CarField<float>(c, 0x1E8));
            scale = g_crashKickLong * scale;
        }
    } else {
        pt = Vec4Add(pt, m[2] * CarField<float>(c, 0x1D8));
        scale = g_crashKickLong * scale;
    }
    if (0.0f > m[1].y)
        pt = Vec4Add(pt, m[1] * CarField<float>(c, 0x1D4) * 0.8f);
    CVec4 iv = dir * g_crashKickScale * CarField<float>(c, 0x1F0) * scale;
    CVec4 imp;                          // ApplyForce's copy; the force add uses the value (kept in XMM0)
    imp.v = iv.v;
    if (!(flags & 0xE0)) {
        kick.x = 0.0f;
        kick.y = 1.0f;
        CarField<char *>(c, 0xCC4)[0x1015] |= 6;
    } else {
        kick.x = 1.0f;
        kick.y = 0.0f;
    }
    kick.z = 0.0f;
    if (!(flags & 0x90)) {
        CVec4 saved;
        saved.v = CarField<CVec4>(c, 0x110).v;
        ((CCarEntity *)c)->ApplyForce(imp, pt);
        CarField<CVec4>(c, 0x110).v = saved.v;
    } else {
        CCarEntity *e = (CCarEntity *)c;
        e->m_force = Vec4Add(e->m_force, iv);
    }
    float *out = (float *)(CarField<char *>(c, 0xCC4) + 0xFF0);
    out[0] = kick.x;
    out[1] = kick.y;
    out[2] = kick.z;
    CarField<float>(CarField<char *>(c, 0xCC4), 0xFFC) = g_worldTime;
    bool state1 = CarField<unsigned char>(c, 0x215) == 1;
    CarField<char>(c, 0x20E) = 0;
    g_trackAudio.Func_151490((const CVec3f *)&pt, scale, state1);
}

// FUNCTION: 0x00125380
void CCarView::Func_125380(int flags, float b, int unused)
{
    CONV_STACK(unused);
    char *p = (char *)m_matrix;
    if ((flags & 0x60) == 0) {
        if (flags & 0x80)
            p += 0x20;
        else
            p += 0x10;
    }
    ((CSlotCar *)this)->Func_125100(flags, b, p);
}

// FUNCTION: 0x001253c0
void CCarView::Func_1253C0(bool arg)
{
    for (int id = 0; id < 7; id++) {
        CPartLayout *layout = m_def->m_layout;
        int idx = -1;
        for (int i = 0; i < layout->m_numParts; i++) {
            if (id == layout->m_partType[i]) {
                idx = i;
                break;
            }
        }
        if (idx >= 0) {
            if (arg) {
                unsigned char *st = &m_damage->m_4AC[idx + 6];
                if (*st == 0 || *st == 1)
                    *st = 2;
            } else {
                m_damage->m_F78[idx + 6] = krPartBroken;
            }
        }
    }
    for (int i = 0; i < m_numWheels; i++) {
        unsigned char *st = &m_damage->m_4AC[i];
        if (*st == 0 || *st == 1)
            *st = 2;
        if (!arg)
            m_damage->m_F78[i] = 2.0f;
    }
}

// h1d 229 -> MATCH: each corner in its own block with its scale factors copied to block-scoped floats first, then
// `_mm_mul_ps(v, _mm_load1_ps(&f))` on them (CVec4::operator*(float) copies each factor at its product into one shared
// slot; the game stores them all first, each to its own: 229 -> 48); the six corners are one array, whose dead element
// stores keep the game's frame (44 -> 0). 0.707f is read as g_k3B1A20[0] at each use (a named k: 62 to 90).
// FUNCTION: 0x00125490
void CCarView::Func_125490(const CVec4 *q, CVec4 *p, const CVec4 *n)
{
    CONV_STACK(p); CONV_STACK(n);
    SEnvPlanes *box = (SEnvPlanes *)this;
    CVec4 s = Vec4Cross(g_vecUp, *n);
    CVec4 corner[6];
    {
        float y = q->y;
        CVec4 side = Vec4Cross(*n, s);
        corner[0].v = _mm_add_ps(p->v, _mm_mul_ps(side.v, _mm_load1_ps(&y)));
    }
    {
        float x = q->x;
        corner[1].v = _mm_sub_ps(p->v, _mm_mul_ps(s.v, _mm_load1_ps(&x)));
    }
    {
        float z = q->z, x = q->x;
        float kx = g_k3B1A20[0], kz = g_k3B1A20[0];
        corner[2].v = _mm_add_ps(_mm_sub_ps(p->v, _mm_mul_ps(_mm_mul_ps(s.v, _mm_load1_ps(&x)), _mm_load1_ps(&kx))),
                                 _mm_mul_ps(_mm_mul_ps(n->v, _mm_load1_ps(&z)), _mm_load1_ps(&kz)));
    }
    {
        float z = q->z;
        corner[3].v = _mm_add_ps(p->v, _mm_mul_ps(n->v, _mm_load1_ps(&z)));
    }
    {
        float z = q->z, x = q->x;
        float kz = g_k3B1A20[0], kx = g_k3B1A20[0];
        corner[4].v = _mm_add_ps(_mm_add_ps(p->v, _mm_mul_ps(_mm_mul_ps(s.v, _mm_load1_ps(&x)), _mm_load1_ps(&kx))),
                                 _mm_mul_ps(_mm_mul_ps(n->v, _mm_load1_ps(&z)), _mm_load1_ps(&kz)));
    }
    {
        float x = q->x;
        corner[5].v = _mm_add_ps(p->v, _mm_mul_ps(s.v, _mm_load1_ps(&x)));
    }
    box->pl[0].a = corner[0]; box->pl[0].b = corner[1]; box->pl[0].c = corner[2];
    box->pl[1].a = corner[0]; box->pl[1].b = corner[2]; box->pl[1].c = corner[3];
    box->pl[2].a = corner[0]; box->pl[2].b = corner[3]; box->pl[2].c = corner[4];
    box->pl[3].a = corner[0]; box->pl[3].b = corner[4]; box->pl[3].c = corner[5];
    for (int i = 0; i < 4; i++) {
        SEnvPlane &pl = box->pl[i];
        pl.n = Vec4Cross(Vec4Sub(pl.c, box->pl[0].b), Vec4Sub(pl.a, box->pl[0].b));
        pl.n.Normalise();
    }
    box->m_1350 = true;
}

#pragma inline_depth(0)
// FUNCTION: 0x00125790
void __stdcall EnvChannelApply(bool flag, CEnvChannel *ch, CSlotCar *car, void *target)
{
    CVec4 *v = (CVec4 *)ch;
    CVec4 *t = (CVec4 *)target;
    SEnvPlanes *box = (SEnvPlanes *)car;
    CVec4 n2, p2;
    if (flag) {
        ENV_TRI(box->pl[0], v[5], v[2], v[4]);
        ENV_NORM(n2, v[5], v[3], v[2]);
        p2.v = v[5].v;
    } else {
        ENV_TRI(box->pl[0], v[4], v[5], v[3]);
        ENV_NORM(n2, v[4], v[3], v[2]);
        p2.v = v[4].v;
    }
    box->pl[1].a.v = p2.v;
    box->pl[1].b.v = v[3].v;
    box->pl[1].c.v = v[2].v;
    box->pl[1].n.v = n2.v;
    box->pl[2].a.v = v[4].v;
    box->pl[2].b.v = v[2].v;
    box->pl[2].c.v = v[0].v;
    float neg = -1.0f;
    {
        CVec4 nv;
        nv.v = _mm_mul_ps(t[0].v, _mm_load1_ps(&neg));
        box->pl[2].n.v = nv.v;          // (the scoped temp, not a named destination pointer, gives the game's lea order)
    }
    box->pl[2].n.Normalise();
    box->pl[3].a.v = v[5].v;
    box->pl[3].b.v = v[3].v;
    box->pl[3].c.v = v[1].v;
    box->pl[3].n.v = t[0].v;
    box->pl[3].n.Normalise();
    box->pl[4].a.v = v[5].v;
    box->pl[4].b.v = v[1].v;
    box->pl[4].c.v = v[0].v;
    box->pl[4].n.v = t[2].v;
    box->pl[4].n.Normalise();
    box->pl[5].a.v = v[5].v;
    box->pl[5].b.v = v[0].v;
    box->pl[5].c.v = v[4].v;
    box->pl[5].n.v = t[2].v;
    box->pl[5].n.Normalise();
    box->m_1351 = true;
}
#pragma inline_depth()

// FUNCTION: 0x00125a50
void __stdcall DetachPart(CCarEntity *car, int part)
{
    char *state = &CarDamage(car)->m_partState[part];
    if (*state == PART_DETACHED) {
        *state = PART_GONE3;
        CCarView *other = DetachFindPart((CCarView *)car, part);
        if (!other) {
            CarDamage(car)->m_partState[part] = PART_DETACHED;
            return;
        }
        other->Func_106F20();
        DetachSound(part, other);
    }
}

// FUNCTION: 0x00125ac0
void CCarView::Func_125AC0()
{
    if (!m_damage->m_1023 && m_damage->m_1024) {
        m_damage->m_1023 = 1;
        for (int i = 0; i < *m_damage->m_1024; i++) {
            CCarView *c = CarMgrFind(&g_carMgr, this, i, 2);
            if (!c)
                break;
            c->Func_106F20();
        }
    }
}

// FUNCTION: 0x00125b30
void C_vt_003B1188::Arm(char value, int)
{
    if (!m_armed) {
        m_armValue = value;
        m_armed = true;
        m_20E = false;
        if (g_flowRecords[0].m_1049 && value == g_flowRecords[0].m_slot) {
            FlowCounter(g_flowRecords[0])++;
            if (m_control != 1 && m_control != 2 && m_control != 3)
                g_flowRecords[0].Func_164080((CFlowCar *)this);
        }
        if (g_flowRecords[1].m_1049 && m_armValue == g_flowRecords[1].m_slot) {
            FlowCounter(g_flowRecords[1])++;
            if (m_control != 1 && m_control != 2 && m_control != 3)
                g_flowRecords[1].Func_164080((CFlowCar *)this);
        }
        m_116B = 0;
        m_116C = m_matrix->row[3].y;
    }
}

// FUNCTION: 0x00125bf0
// esc141: the wheel loop indexes from `this` inside the body with an if/else store (the pointer IV is set
// up after the guard), and the part loop walks a `char *b` from `this` with the absolute offsets
// (base +0xD50 and the game's add-before-inc order).
void C_vt_003B1188::Reset()
{
    CVtCar::Reset();
    for (int i = 0; i < m_numWheels; i++) {
        void **p = (void **)((char *)this + 0x894 + i * 0xC0);
        if (i < 2)
            *p = m_CA0;
        else
            *p = m_CB0;
    }
    CPartEffects *fx = (CPartEffects *)((char *)m_damage + 0x300);
    fx->Func_12FEE0(m_def, m_damage);
    CTrailState *t = Trail();
    CopyTrailState(t, (CTrailState *)((char *)m_def->m_layout + 0x1060));
    char *b = (char *)this;
    for (int i = 0; i < m_def->m_layout->m_numParts; b += 0xC0, i++) {
        ((CVec4 *)(b + 0xD40))->v = _mm_setzero_ps();
        ((CVec4 *)(b + 0xD50))->v = _mm_setzero_ps();
        ((CVec4 *)(b + 0xD60))->v = _mm_setzero_ps();
        ((CVec4 *)(b + 0xD70))->v = _mm_setzero_ps();
        ((CVec4 *)(b + 0xD80))->v = _mm_setzero_ps();
    }
    t->m_hdr.arr[1] = t->m_b;
    t->m_hdr.arr[0] = t->m_a;
    t->m_hdr.arr[2] = t->m_c;
    t->m_hdr.arr[3] = t->m_d;
    t->m_hdr.arr[4] = t->m_e;
    m_116C = 9999.0f;
}

// FUNCTION: 0x00125cf0
bool CCarView::Func_125CF0(bool flag)
{
    char tmp2;
    {
        int i;
        {
            if (m_212) {
                tmp2 = m_190;
                int v = 0xFF & (unsigned) tmp2;
                if (v >= 0) {
                    if (v <= 0x20)
                        return true;
                }
            }
            if (flag) {
                i = m_numWheels;
                if (i) {
                    int w;
                    do {
                        i--;
                        if (m_wheels[i].m_63) {
                            if (m_damage->m_4AC[i] != 3) {
                                char tmp9 = m_wheels[i].m_60;
                                unsigned long tmp8 = tmp9;
                                w = tmp8 & 0xFF;
                                if (w >= 0) {
                                    if (w >= 0 && w <= 0x20)
                                        return true;
                                }
                            }
                        }
                    } while (i != 0);
                }
            }
        }
    }
    return false;
}

// FUNCTION: 0x00125d70
bool __stdcall Func_125D70(CCarView *car, bool flag, float limit)
{
    if (car->m_212 && car->m_198) {
        if (AngleBetween(&car->m_170, &g_vecUp) < limit)
            return true;
    }
    if (!flag)
        return false;
    int i = car->m_numWheels;
    if (i != 0) {
        do {
            i--;
            if (car->m_wheels[i].m_63 && car->m_damage->m_4AC[i] != 3) {
                // the vector at wheel + 0x840 sits just before the wheel record's +0x30 block
                if (AngleBetween((const CVec4 *)((char *)car + 0x840 + i * 0xC0), &g_vecUp) < limit)
                    return true;
            }
        } while (i != 0);
    }
    return false;
}

// FUNCTION: 0x00125e20 (t7x 141 -> MATCH, 40 builds, on m10s's scratch form of 23)
// The equal arms and the volatile read are needed for the match (without: vR 136, t1 6, mag 167). COMPUTED: slotorder.py: t1's slot stands behind k5's only if
// `* k5` is evaluated in front of `* t1`, so `mag` is written first and the arms of `mag += edge` keep both statements in place; `edge = 0.0f` numbers
// edge in front of mag (operand order of the sum); regorder.py: with `stiff` as a web the frame time is coloured before c2.
// History: i1v 498 climb builds and h3d 476 toggle combinations 141.
// h2d 280 -> 141: `at = Vec4Add(up, P)` (operand order, the largest step), `G = (-1.0f / len) * mag`, the two impulse scales
// written inside the product, `up` before `pivot`, fwd assigned before right, vF a const reference to the Dot result.
// About 700 combinations of term parentheses, orders and named products tried. Left: the home of `right` (see w51i) and the scalar slots.
// w51i (280, unchanged): the register diff starts at `right`: the game holds it in XMM3 and the Dot temp / 999.0 / vR^2 sum in XMM4 (so len
// stays in XMM4 to the end: `mulss xmm0,xmm4`, `divss xmm0,xmm4`), ours holds right in XMM4 and the short webs in XMM3 (len reloaded
// from its slot). Declaring `CVec4 fwd, right` first: same code; `const CMatrix &frame = i < 2 ? A : *bm` for both rows: 396 (worse);
// escadd.py over g_frameTime/g_crashWheelLever/g_worldTime/g_trackAudio: no change. Lead: `right` needs a higher allocation priority than
// the short temporaries (one more use?).
// w49o 336 -> 280 (instruction count 358 = the game's): the two ApplyImpulse calls share their argument locals as the game does
// (slots 0x148/0x158 are `imp` and `at` for both calls, `up` is reused: `CVec4 imp = right * side; .. imp = fwd * lon;`
// `at = Vec4Add(pivot, up)`); the vector slot table (slotrefs.py) now agrees with the game from 0x138 up. Left: the scalar
// slots (ours len at the lowest slot, the game's coneNeg/ratio/k5; the game reloads len from a register, ours from
// the slot) and scheduling. Tried: 999.0f as an opaque g_k3B1A24[0] (336 -> 347: the game's two loads are separate
// instances, keep the literal), `roll = radius * spin` (same code).
// esc193: 596 -> 334. The driver now links with the game's inliner thresholds, so TransformPoint 0x13CA0 is called
// out of line (the blockscan cluster `movaps add lea push lea mov movaps call`); the wheel radius is read from the
// wheel at each use (a local gave `1/r` reciprocal-multiply CSE and a slot), and the wheel pointers are indexed per
// iteration (their set-up then follows the count guard as in the game). Left: register homes of right/fwd in the
// Dot block, the slip-curve and impulse blocks' scheduling; best score 334.
// Older note (first attempt, written from the disassembly): the game takes car in ESI and a stack frame of 0x1e8 with
// the loop's wheel pointer at [esp+0x24]; ours takes car in EBX (0x1f8), the stand-in Rotation 0x11900 is called
// with the axis in ECX (the game: EAX, slot pushed) and the first spin store/clamp is folded into one store.
// Not tried yet: separate store of speed/radius before MinF, a stand-in Rotation with the game's convention
// (see harness/ai/C_vt_003B1204.vec4.cpp HarnessRotUser), CONV on the car pointer.
// One crash step for the wheels of a wrecked car (car=ESI; from CVehicle::CrashStep 0x123000): every wheel that
// is still on and not blown off (damage +0x4AC) spins down to the speed of the ground under it, and a friction
// force from a slip curve (an integral of sin over the slip angle, scaled by the frame rate) is applied twice:
// sideways along the wheel's right row at the wheel's contact point, and along the wheel's forward row at the
// body origin (both a little above the ground, +0.1 along the body's up row). The front wheels (w < 2) use the
// body matrix turned by the steering (+0x1164) and the stiff constants; the rear wheels the plain body matrix
// and constants scaled by the speed.
void Func_125E20(CVehicle *car)
{
    char *c = (char *)car;
    SCrashWheels *cw = (SCrashWheels *)car;
    CVec4 axis;
    axis.x = 0.0f; axis.y = 1.0f; axis.z = 0.0f;
    float cone = 0.4f;
    float coneNeg = -0.4f;
    float speed = CarField<float>(c, 0xBC);
    CMatrix A;
    A = *CarField<CMatrix *>(c, 0x204);
    CMatrix B;
    B = CMatrix::Rotation(axis, CarField<float>(c, 0x1164));
    A = B * A;
    for (int i = 0; i < CarField<signed char>(c, 0x1169); i++) {
        if (!cw->m_wheels[i].m_onGround)
            continue;
        if (CarField<unsigned char>(CarField<char *>(c, 0xCC4), 0x4AC + i))
            continue;
        cw->m_wheels[i].m_spin = speed / cw->m_wheels[i].m_radius;
        cw->m_wheels[i].m_spin = MinF(cw->m_wheels[i].m_spin, 999.0f);
        float k5 = CarField<float>(c, 0x1F0) * 5.0f;
        CVec4 P;
        P = cw->m_wheelMatrix[i]->row[3];
        P.y = cw->m_wheels[i].m_contactY;
        P = TransformPoint(*CarField<CMatrix *>(c, 0x204), P);
        CVec4 V;
        V.v = ((CPlayerCar *)c)->VelocityAt(&P).v;
        CVec4 right, fwd;
        if (i < 2) {
            fwd = A.row[2];
            right = A.row[0];
        } else {
            CMatrix *bm = CarField<CMatrix *>(c, 0x204);
            fwd = bm->row[2];
            right = bm->row[0];
        }
        float vR;
        DotTo(vR, right, V);
        const float &vF = fwd.Dot(V);
        float roll = cw->m_wheels[i].m_spin * cw->m_wheels[i].m_radius;
        cw->m_wheels[i].m_spin = vF / cw->m_wheels[i].m_radius;
        cw->m_wheels[i].m_spin = MinF(cw->m_wheels[i].m_spin, 999.0f);
        float slip = vF - roll;
        float vr = *(MATCH_VOLATILE float *)&vR;            // one read of the home, as in the game; a plain read 136 (t7x)
        float len = Sqrt(vr * vr + slip * slip);
        if (roll == 0.0f)
            roll = 1e-6f;
        if (len == 0.0f)
            len = 1e-7f;
        float steep, c2, c3;
        if (i < 2) {
            steep = 60.0f;
            c2 = 2.3f;
            c3 = 150000.0f;
        } else {
            steep = 12.0f;
            float x = speed * 0.025f;
            if (krHalfTurnShare > x)
                x = krHalfTurnShare;
            else if (x > 1.0f)
                x = 1.0f;
            c3 = x * 500000.0f;
            c2 = x * 6.0f;
        }
        float inv = 1.0f / (g_frameTime * 60.0f);
        float stiff = inv * c3;
        float t1 = car ? stiff : stiff;                     // equal arms: `stiff` is a web, so its product takes the copy of `inv` (t7x)
        float t2 = inv * c2;
        float ratio = fabsf(t1 * len / (steep * roll * k5));
        float frac = 1.0f;
        if (!(ratio > 1.0f))
            frac = ratio;
        float ang = 0.4f - frac * 0.8f;
        float sinCone = Sin(cone);
        float sinAng = Sin(ang);
        float cosNeg = Cos(coneNeg);
        float sinCone2 = Sin(cone);
        float sinNeg = Sin(coneNeg);
        float cosNeg2 = Cos(coneNeg);
        float curve = (ang - cone) * cosNeg + (sinCone - sinAng);
        float denom = (sinCone2 - sinNeg) - cosNeg2 * 0.8f;
        float mc = curve / denom;
        float edge = 0.0f;                                  // numbered in front of `mag` (t7x)
        float mag = (car ? mc * t2 : mc * t2) * k5;         // equal arms: see the note above (t7x)
        edge = ((ang - -0.4f) / roll) * t1 * len * krHalfEdge;
        if (car)                                            // equal arms (t7x)
            mag += edge;
        else
            mag += edge;
        float G = (-1.0f / len) * mag;
        CVec4 imp = right * (G * vR);
        CCarEntity *e = (CCarEntity *)c;
        CVec4 up = CarField<CMatrix *>(c, 0x204)->row[1] * g_crashWheelLever;
        CVec4 at = Vec4Add(up, P);
        e->ApplyImpulse(imp, at);
        imp = fwd * (G * slip);
        CMatrix *bm = CarField<CMatrix *>(c, 0x204);
        up = bm->row[1] * g_crashWheelLever;
        CVec4 pivot = bm->row[3];
        at = Vec4Add(pivot, up);
        e->ApplyImpulse(imp, at);
    }
}

// h9v 491 -> 54 (stack slots only, code the same): the part's fields through `body` at each use (no tq / carInv / pm
// locals: 285), one variable for each vector the game turns in place (gravity, velocity) and for the previous velocity /
// force (123), the y arm's destination pointer read again (54), the axis row a variable in a later block, whose slot
// Length()'s temporary then shares (m1w, 0).
// FUNCTION: 0x00126520 ?Func_126520@@
// History: i5v, not kept: the LookBasis arm's copy through a
// `CMatrix *&` gives 38 but no longer spills the pointer before the call as the game does (0x126C6B); `v` per
// arm 60, names and declaration orders of nine locals no effect; older: f39d 517 -> 497: the four part tunables 0x3EBF6C..0x3EBF78 are .data globals (g_crashPartBounce / Drag / VelDamp / SpinKeep) read from memory, not `static const float`; w52a: 517 unchanged;the game's PartIntegrate (0x122270) dt arrives in XMM2, ours XMM4 until that body's scalar-copy order matches (conv line DIFF xmm); `carInv` declared first (before `body`): 524, reverted; the game pushes ebx, then esi/edi late (shrink-wrapped) with car=EBX, carInv (&car+0x70)=EDI, slot pointer ESI, ours car=EDI, carInv=EBX; esc465 1050 -> 518: driver PIN_FUNC (ours took car in EAX; the game is all-stack, ret 0xC); the hinge-limit half rewritten from the disassembly: each kind measures and clamps in its own arm (three SignedAngleAbout sites with the .data axes kPartAxisX/F0/AE00 by address, Rotation 0x11900 + operator* 0x116E0 per limit), LengthSq inline, `.v` copies (axisRow, keep, old/pv, P/wp/vel out of the return slots), mom *= k as operator*=, the mass re-read for the velocity damping; harness: SignedAngleAbout, LookBasis (was MISSING: opaque call) and Func_14FC80 stand-ins, the driver's second PartIntegrate call site removed, PartIntegrate __stdcall (ret 4 as the game). Left: car EDI vs the game's EBX (carInv EBX vs EDI), kind kept in EDI (game reloads it from [esp+0x20]), PartIntegrate dt XMM3 vs XMM2 (its own body), Func_14FC80 pos ECX vs EBX (reading pos after the stand-in's call sent it to the stack), 73 stack-slot rows. Older: esc452: basis arms copy-construct then assign (game rep movsd + 4 movaps, tail-merged into one copy; a shared by-value helper gives one copy but scores 1065-1079) 1070 -> 1050. MVP draft from the disassembly, harness-visible (p566); car, part, dt on the stack, ret 0xC; esc193: game inliner thresholds in the driver (TransformPoint out of line) 1542 -> 1316, the torque head (mid, gravity, three tq += cross) as CVec4 operators 1316 -> 1057; the hinge-limit half (from +0x394) is still structurally off; tried: gl and lv read through .v (retslot: after TransformDirection 0x31330 the game reads [eax]), P through .v (neutral), lv-only/both variants (worse); suspect: entry homes (game car=EBX, ours ESI) and the hinge-limit half; best score 1070)
// One step of a broken (state 2) part hanging on its hinge: torques at the hinge mid point (model +0xEA0/+0xEB0
// part boxes) from gravity (0,-20,0) * mass, from the change of the point's velocity (* -40 mass) and a quadratic
// drag (-3 |v| v), all in car space; the torque off the hinge axis (kind model +0xADC: 0 = x, 1 = y, else z) is
// dropped; momentum kept at 98%; PartIntegrate; then the hinge angle is limited to [min(0, +0xB0), max(0, +0xB0)]
// (a turn back past the limit, momentum * -0.7 and a bang sound for the player's car), the hinge position kept
// and the basis rebuilt about the axis row from before the step.
void __stdcall Func_126520(CVehicle *car, int part, float dt)
{
    static const float kPartBangVolume = 100.0f;    // 0x003A2928, g_k3A2928's (q37x: a name of the function leaves no constant in the file)
    char *c = (char *)car;
    char *body = c + 0xCE0 + part * 0xC0;
    char *model = CarField<char *>(CarField<char *>(c, 0xCC0), 0x40);
    int kind = (unsigned char)model[0xADC + part];
    const CVec4 &ha = *(const CVec4 *)(model + (part + 0x75) * 0x20);
    const CVec4 &hb = *(const CVec4 *)(model + 0xEB0 + part * 0x20);
    // esc193: CVec4 operators as in the game (packed addps/mulps/cross), not per-lane scalars.
    CVec4 mid = Vec4Add(ha, hb) * krHalfPoint;
    CVec4 P;
    P.v = TransformPoint(*CarField<CMatrix *>(body, 0xB8), mid).v;
    // The force, the velocity and the hinge vector are each one variable that is turned or reused in place (the
    // game's stack slots), and the part's fields are read through `body` every time.
    CVec4 g = g_gravity4 * CarField<float>(body, 0xB4);
    g.v = TransformDirection(CarField<CMatrix>(c, 0x70), g).v;
    CarField<CVec4>(body, 0x70) = Vec4Add(CarField<CVec4>(body, 0x70), Vec4Cross(Vec4Sub(P, CarField<CMatrix *>(body, 0xB8)->row[3]), g));
    CVec4 hinge;                    // the hinge point in the world
    hinge.v = TransformPoint(*CarField<CMatrix *>(c, 0x204), P).v;
    CVec4 vel;
    vel.v = ((CPlayerCar *)car)->VelocityAt(&hinge).v;
    vel.v = TransformDirection(CarField<CMatrix>(c, 0x70), vel).v;
    CVec4 &pv = CarField<CVec4>(body, 0x60);
    CVec4 f;                        // the previous velocity, then the force
    f.v = pv.v;
    pv.v = vel.v;
    f = Vec4Sub(vel, f);
    f = f * -(g_crashPartVelDamp * CarField<float>(body, 0xB4));
    CarField<CVec4>(body, 0x70) = Vec4Add(CarField<CVec4>(body, 0x70), Vec4Cross(Vec4Sub(P, CarField<CMatrix *>(body, 0xB8)->row[3]), f));
    float len = 0.0f - vel.Length();
    f = vel * len * g_crashPartDrag;
    CarField<CVec4>(body, 0x70) = Vec4Add(CarField<CVec4>(body, 0x70), Vec4Cross(Vec4Sub(P, CarField<CMatrix *>(body, 0xB8)->row[3]), f));
    {   // m1w: the axis row is a variable of its own in a block of its own, so it shares a stack slot with Length()'s
        // temporary above, as in the game (one variable with the hinge point 54, `axis` in the function's own scope 127)
    // esc465: the game re-reads the matrix pointer for each row and copies it with movaps (.v).
    CVec4 axis;                     // the hinge's axis row, from before the step
    if (kind == 0) {
        CarField<CVec4>(body, 0x70).y = 0.0f;
        CarField<CVec4>(body, 0x70).z = 0.0f;
        axis.v = CarField<CMatrix *>(body, 0xB8)->row[0].v;
    } else if (kind == 1) {
        CarField<CVec4>(body, 0x70).x = 0.0f;
        CarField<CVec4>(body, 0x70).z = 0.0f;
        axis.v = CarField<CMatrix *>(body, 0xB8)->row[1].v;
    } else {
        CarField<CVec4>(body, 0x70).x = 0.0f;
        CarField<CVec4>(body, 0x70).y = 0.0f;
        axis.v = CarField<CMatrix *>(body, 0xB8)->row[2].v;
    }
    CVec4 &mom = CarField<CVec4>(body, 0x90);
    mom *= g_crashPartSpinKeep;
    PartIntegrate(body, dt);
    float lo = 0.0f;
    float hi = CarField<float>(body, 0xB0);
    if (lo > hi) {
        float x = lo;
        lo = hi;
        hi = x;
    }
    CVec4 keep;
    keep.v = CarField<CMatrix *>(body, 0xB8)->row[3].v;
    bool clamped = false;
    // esc465: each kind measures and clamps on its own (the game has three SignedAngleAbout sites with the
    // .data axes passed by address, and a Rotation 0x11900 + operator* 0x116E0 per limit and kind).
    CVec4 v;
    CMatrix R;
    if (kind == 0) {
        v.v = CarField<CMatrix *>(body, 0xB8)->row[2].v;
        v.x = 0.0f;
        if (!(LengthSq(v) < kVec4ZeroLenSq)) {
            float a = SignedAngleAbout(&v, &kPartAxisZ, &kPartAxisX);
            if (a > 180.0f)
                a -= 360.0f;
            if (a > hi) {
                R = CMatrix::Rotation(kPartAxisX, a - hi);
                *CarField<CMatrix *>(body, 0xB8) = *CarField<CMatrix *>(body, 0xB8) * R;
                clamped = true;
            } else if (lo > a) {
                R = CMatrix::Rotation(kPartAxisX, a - lo);
                *CarField<CMatrix *>(body, 0xB8) = *CarField<CMatrix *>(body, 0xB8) * R;
                clamped = true;
            }
        }
    } else if (kind == 1) {
        v.v = CarField<CMatrix *>(body, 0xB8)->row[2].v;
        v.y = 0.0f;
        if (!IsNearZero(v)) {
            float a = SignedAngleAbout(&v, &kPartAxisZ, &kPartAxisY);
            if (a > 180.0f)
                a -= 360.0f;
            if (a > hi) {
                R = CMatrix::Rotation(kPartAxisY, a - hi);
                *CarField<CMatrix *>(body, 0xB8) = *CarField<CMatrix *>(body, 0xB8) * R;
                clamped = true;
            } else if (lo > a) {
                R = CMatrix::Rotation(kPartAxisY, a - lo);
                *CarField<CMatrix *>(body, 0xB8) = *CarField<CMatrix *>(body, 0xB8) * R;
                clamped = true;
            }
        }
    } else {
        v.v = CarField<CMatrix *>(body, 0xB8)->row[0].v;
        v.y = 0.0f;
        if (!IsNearZero(v)) {
            float a = SignedAngleAbout(&CarField<CMatrix *>(body, 0xB8)->row[0], &v, &CarField<CMatrix *>(body, 0xB8)->row[2]);
            if (a > 180.0f)
                a -= 360.0f;
            if (a > hi) {
                R = CMatrix::Rotation(CarField<CMatrix *>(body, 0xB8)->row[2], a - hi);
                *CarField<CMatrix *>(body, 0xB8) = *CarField<CMatrix *>(body, 0xB8) * R;
                clamped = true;
            } else if (lo > a) {
                R = CMatrix::Rotation(CarField<CMatrix *>(body, 0xB8)->row[2], a - lo);
                *CarField<CMatrix *>(body, 0xB8) = *CarField<CMatrix *>(body, 0xB8) * R;
                clamped = true;
            }
        }
    }
    CarField<CMatrix *>(body, 0xB8)->row[3] = keep;
    if (kind == 0) {
        CMatrix m = MakeBasisCall(axis, CarField<CMatrix *>(body, 0xB8)->row[1]);
        m.row[3] = CarField<CMatrix *>(body, 0xB8)->row[3];
        CMatrix mc = m;            // game: rep movsd copy-construct, then 4 movaps (esc452; the game tail-merges
        *CarField<CMatrix *>(body, 0xB8) = mc;    // this copy with the LookBasis arm's)
    } else if (kind == 1) {
        CMatrix *pm = CarField<CMatrix *>(body, 0xB8);
        CMatrix *dst = CarField<CMatrix *>(body, 0xB8);    // read on its own: one pointer keeps &row[2] / &row[3]
        *dst = MakeMatrix(axis, pm->row[3], pm->row[2]);   // over the call
    } else {
        CMatrix m = LookBasisCall(axis, CarField<CMatrix *>(body, 0xB8)->row[1]);
        m.row[3] = CarField<CMatrix *>(body, 0xB8)->row[3];
        CMatrix mc = m;
        *CarField<CMatrix *>(body, 0xB8) = mc;
    }
    if (clamped) {
        mom *= 0.0f - g_crashPartBounce;
        if (CarField<char>(c, 0x215) == 1)
            PartBangSound(&CarField<CMatrix *>(body, 0xB8)->row[3], kPartBangVolume);
    }
    }
}
