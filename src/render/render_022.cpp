// Radial-blur parameter TU (config/tu_split.csv tu 85, 0x458C0-0x45EE0, .CRT$XCU segment 79).
// 0x459C0 (the blur set-up, called from 0x1AE620) calls nine helpers with LTCG conventions (0x13E50, 0x40AE0,
// 0x13CA0, 0x13C10, 0x11570, 0x116A0, 0x115C0, 0x36220, 0x328B0).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/oldnames.h"
#include "render/radialblur.h"
#include "core/matrix.h"
#include "core/vec2.h"
#include "app/racetask.h"
#include "audio/soundmgr.h"
#include "debug/entitymgr.h"
#include "race/playerflow.h"
#include "game/racers.h"
#include "hud/racestate.h"
#include "render/water.h"

// The file's own constants, in the game's order (row 92 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
#include "core/vec4init.h"
const float krBoostBlurTime   = 0.3f;
const float krSwingWidth      = 2.5f;
const float krSwingHeight     = 2.5f;
const float krBlurMinSpeed    = 1.0f;
const float krBlurMaxSpeed    = 50.0f;
const float krBlurAimDistance = 10.0f;                                  // in front of the camera
const float krBlurFarDistance = 5000.0f;
const float krBlurZoom        = 0.012f;

const float krSwingARate = krTwoPi * 4.1f;                              // 0x0054F254 25.7611 the blur centre's four waves
const float krSwingBRate = krTwoPi * 9.9f;                              // 0x0054F278 62.2035
const float krSwingCRate = krTwoPi * 5.3f;                              // 0x0054F25C 33.3009
const float krSwingDRate = krTwoPi * 7.8f;                              // 0x0054F244 49.0088
const CVec4F kCentreWaves(krSwingARate, krSwingBRate, krSwingCRate, krSwingDRate); // 0x0054F230 25.7611 62.2035 33.3009 49.0088
const CVec4F kBoostBlurAmplitude(2.5f, 2.5f, 2.5f, 2.5f);               // 0x003FC750

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants92(float r) { return r * krSwingWidth + r * krSwingHeight + r * krBlurMaxSpeed + r * krBlurFarDistance; }

// FUNCTION: 0x000458c0 ??_0CVec4@@QAE?AU0@M@Z
// Divides in place and returns a copy (the caller goes on with the vector itself: 0x45CD4, then 0x13C10).
CVec4 CVec4::operator/=(float s)
{
    float t = s;
    v = _mm_div_ps(v, _mm_load1_ps(&t));
    return *this;
}

// FUNCTION: 0x00045910
CVec4 CosV(const CVec4 &a)
{
    CVec4 r;
    r.x = CosF(a.x);
    r.y = CosF(a.y);
    r.z = CosF(a.z);
    r.w = CosF(a.w);
    return r;
}

// ---- 0x459C0: the radial-blur set-up (called from EntityMgr_Prepare 0x1AE620 per player) ----
// The block it fills lives at g_graphicsManager.m_currentView2 + 0x60 (0x24+ bytes, placeholder names).
struct SBlurParams
{
    CVec4 pos;                          // +0x00 view position + 10 * forward
    CVec2 centre;                       // +0x10 blur centre (0.5 +- offset)
    float f18, f1c;                     // +0x18 blur scale
    float f20;                          // +0x20 blur strength
    float f24;                          // +0x24 time stamp (g_audioTime)
};

// Field view of the racer for the blur: the boost car (+0x2440), and three values read for the
// player (offsets checked against g_raceState.racerPool; the blur uses 0x73B388/8C/BE).
struct CBlurRacerView
{
    char       pad0000[0x11B8];
    float      f11B8, f11BC;
    char       pad11C0[0x11EE - 0x11C0];
    bool       f11EE;
    char       pad11EF[0x2440 - 0x11EF];
    CPlayerCar *car;                    // +0x2440 g_playerCar for racerPool[0]
    char       pad2444[0x27E0 - 0x2444];
};
typedef char CheckSize_CBlurRacerView[sizeof(CBlurRacerView) == 0x27E0 ? 1 : -1];

#include "core/vec4init.h"

static __forceinline float Radius(const CVec2 &v) { return Sqrt(v.x * v.x + v.y * v.y); }
static __forceinline __m128 ScaleRow(__m128 v, float s) { return _mm_mul_ps(v, _mm_load1_ps(&s)); }
static __forceinline float BoostBlend(float x, float y)
{
    float b = y - 1.0f;     // g1: b first: VC then loads x (f11B8) first, as the game (0x45C05)
    float a = x - 1.0f;
    return (1.0f - a * a) * (1.0f - b * b) * 0.65f;
}
// The four rows of a matrix held in registers (taken straight from a call's result).
struct SMatrixRows
{
    __m128 r0, r1, r2, r3;
    __forceinline SMatrixRows(const CMatrix &m) { r0 = m.row[0].v; r1 = m.row[1].v; r2 = m.row[2].v; r3 = m.row[3].v; }
};

// FUNCTION: 0x000459c0 (MATCH, m3b 106 -> 0: 0x458C0 is a member, operator/= (the return slot is set up before `this`; 2 rows in every form); the early branch sums len into a new local in front of `centre += CVec2(0.5f, 0.5f)`; two equal-arm ternaries, both needed (58 and 35-48 without). Older notes: m2b 114 -> 106: k and q are one vector (game slot 0x10 holds both). 27 is reachable with forms kept out of the source: `w = p ? amount * half : amount * half; w += half;` for the late scale and `u = p ? t * 3.3333333f : t * 3.3333333f` for the early one (both 31, every slot right), then centre.x stored and centre.y read and stored through volatile with len and u between (27). Left there: the early branch loads centre.x before 0.5f and 0.5f takes XMM0 in the game, 1.0f is loaded behind the centre.y store, and DivideInPlace's result address is set up before its argument; ~70 forms, scripts build/agent_m2b/r1.py .. r9.py. l3b: 114 holds, 11 forms: a ternary with equal arms on len, u, s or f18 112, `len` re-read as volatile 126. l1b: 114 holds; a shared scale helper 114-127, `v = 1.0f; v -= ..` and a 1 - x*x helper 114, the blend inlined from another file 114-124. i6b 196 -> 122 (47 with stack slots masked, 295/296 instructions): the chase age is `g_worldTime - racer.car->lastBoostTime`, the field read again instead of the named `last` (196 -> 146: this frees the register that kept 0.0f, so the matrix rows, the frame and the 0.0f compares are the game's); the camera pointer named before the ToMatrix call (142 -> 122); f24 stored before f20; the two offsets as an assignment and an if. Left: (1) VC factors `amount * half + half` into `(amount + 1) * half`, the game keeps the two operations; `w = amount * half; w += half;` gives them, but then 1.0f stays in XMM5 for the grip block (125), and an opaque 1.0f there gives the right registers in this block and the wrong load order in the grip block (120); (2) the early branch loads 1.0f before the centre sum, the game after it, with `len + 0.5f` done first; (3) the frame order of q (0x10) and the divide result (0x20). ~5,000 climber builds, spec build/agent_i6b/s45.py. Older: h18b: 196 holds, 20 forms: one use of 0.0f fewer at the top gives the game's row loads and frame (188 with `last > 0.0`, a double test the game does not have: it is comiss there); the early branch's u, len and f20 written in seven ways 196-200. h11b 334 -> 196: the four rows are taken from the ToMatrix result by an inline constructor and stored into a matrix again only for NormaliseLook (the game's `[eax]` loads, frame 0xC8); `if (!racer.car) return false;`; one vector k for the cosine and its scale; the centre is a CVec2 (Set, += through a helper, `centre - CVec2(ox, oy)`); `half` named once and used twice stops VC factoring 0.5 out. Left: the 0.0f register (the game keeps it for `f20 = 0` and `last > 0` only and compares the blend against memory; a second symbol for the same constant gives the game's row load order and frame, a duplicate-constant form that is not allowed), f24 stored before f20 in the game, 1.0f loaded late in the early branch, slot order. ~900 climber builds. w60c 349 -> 334: the game's `movss [esp+0xc],xmm0; lea edx,[esp+0xc]; movss xmm0,[edx]; shufps` is `float ten = 10.0f; _mm_load1_ps(&ten)` (a stack float read through a pointer, as the `tt` of the chase branch), declared before the ToMatrix call; tried, no gain: a __forceinline LoadViewMatrix() helper returning the matrix (349; with a local copy 374; `CMatrix view; view = LoadViewMatrix()` 347), `CMatrix cam = f(); CMatrix view = cam;` with pos read from cam or view (356), `CMatrix view; view = f()` with the load1 ten (356), swapped operands of the two blur-centre sums (no change: VC canonicalises the sum order); left: the single ToMatrix slot (ours NRVO frame 0x88, the game 0xC8 with the rows pulled into XMM and stored back before NormaliseLook), and in the early branch the game stores f10 then reloads it for the radius where ours keeps both sums in registers; older: w49i 349 unchanged: the game's ToMatrix result slot is ONE slot (frame 0xC8, matrix at 0x50, row 1 spilled at 0xA0): rows loaded from [eax] right after the call in the order 1,2,3,0 (xmm0 spilled, xmm3, xmm4, xmm6), rows 2/3 used from registers for `pos`, all four stored back to the same slot just before NormaliseLook; tried: `CMatrix view; view = f();` 360 (a second slot, frame 0xD8, loads and stores interleaved L0 S0 L1 S1..), `const CMatrix &cam = f(); .. CMatrix view = cam;` before NormaliseLook 388 (reads through the slot, frame 0xE8); the same unsolved class as 0x156D50's esc664 (no form gives the hoisted loads with late stores); the game's two `xor al,al` returns share one epilogue only in ours; older: w23c 419 -> 349: `a`/`b` (racer +0x11B8/BC - 1) are read only inside `if (!strong)` after the f11EE test, as the game (was hoisted above the flag test: 385), `!(0.00784f > amount)` gives the game's `comiss xmm2(K), xmm0; ja` (376), `CVec2 d = CVec2(p->f10, p->f14) - CVec2(ox, oy)` for the blur-radius vector (the game builds dx/dy in two stack floats and copies them through EAX/ECX: 355), `grip = (1-a2^2)(1-b2^2)*0.65f` in its own local then `grip * amount` (the game multiplies by 0.65 before amount; one expression is reassociated to x*amount*0.65: 349); left: the ToMatrix result (view) is NRVO'd into one slot in ours, the game loads its four rows from the return pointer into xmm6/xmm0/xmm3/xmm4, uses row2/row3 from registers and stores all four back into the same slot just before NormaliseLook (frame 0xc8 vs 0x98), the game stores p->f10 after dx is computed (ours right after the add), zero for the `> 0` tests is a memory operand in the game and a kept xmm3 in ours; older: convention EAX=player/EDI=p matches; the ToMatrix result is kept in registers in the game (rows to xmm6/xmm3/xmm4, row1 spilled) and the matrix local is rebuilt only for NormaliseLook, ours copies all rows into a local, frame 0xa8 vs 0xc8; racer fields reached as [ebx+0x73c610] in the game; tried: pragma inline_depth(0) (calls CMatrix::operator= out of line), HARNESS-LINK inlT56, m = f() vs CMatrix m = f(), racer view macro vs pointer local, old pos as .v copy, CosV result read via .v copy (444 -> 439, kept), inline _mm_mul_ps instead of *= (476, worse), set1 constant for ten (438), oldTime before oldPos (449, worse), set1 for divide scale (437, kept), set1 for blur-direction scale (446, worse); suspect: ToMatrix result kept in registers in the game, so the matrix local/frame differs; best score 437; esc460 437 -> 419: BEHAVIOUR FIX, the game calls DivideInPlace(q, dt) at 0x45CD4 and keeps using the divided q (the draft divided a copy w), found from the conv verdict pairing 0x458C0 against our Length; the game's matrix slot is reused: rows are loaded from the ToMatrix return slot into xmm6/xmm0(spilled)/xmm3/xmm4 and stored back into the SAME slot before NormaliseLook; tried: `CMatrix look = view; NormaliseLook(&look)` (461), plus `CMatrix view; view = ..` (462))
bool BlurSetup(int player, SBlurParams *p)
{
#define racer (((CBlurRacerView *)g_raceState.racerPool)[player])
    CVec4 oldPos;
    oldPos.v = p->pos.v;
    float oldTime = p->f24;
    float now = g_audioTime;
    char *cam = (char *)*(void **)((char *)g_graphicsManager.m_currentView + 0x68);
    SMatrixRows view(((CQuatPos *)(cam + 0x20))->ToMatrix());
    p->pos.v = _mm_add_ps(view.r3, ScaleRow(view.r2, krBlurAimDistance));
    p->f24 = now;
    p->f20 = 0.0f;
    if (!racer.car)
        return false;
    {
        CVec4 q;                                // the early branch's cosine, then the old position in view space (one slot, m2b)
        float last = racer.car->lastBoostTime;
        if (last > 0.0f && !(g_playerFlows[player].m_flags & 0x2000))
        {
            float t = g_worldTime - racer.car->lastBoostTime;   // read again, not `last` (i6b)
            if (t < krBoostBlurTime)
            {
                float tt = t;
                q.v = _mm_mul_ps(kCentreWaves.v, _mm_load1_ps(&tt));
                q.v = CosV(q).v;
                q *= kBoostBlurAmplitude;
                p->centre.Set(q.x + q.y, q.z + q.w);
                float len = Sqrt(p->centre.x * p->centre.x + p->centre.y * p->centre.y);
                float reach = len + 0.5f;
                p->centre += CVec2(0.5f, 0.5f);
                // Equal arms on purpose (matching only): the product stays in its own register (58 rows without).
                float u = p ? t * 3.3333333f : t * 3.3333333f;
                float s = 1.0f - u * u;
                p->f20 = s;
                p->f1c = p->f18 = 1.0f - ((p->f20 * 0.9f + 0.1f) / reach) * krBlurZoom;
                return true;
            }
        }
        bool strong = (g_playerFlows[player].m_flags & 0x400) != 0;
        if (!strong)
        {
            if (!racer.f11EE || !(BoostBlend(racer.f11B8, racer.f11BC) > 0.0f))
                return false;
        }
        float dt = now - oldTime;
        CMatrix look;
        look.row[0].v = view.r0;
        look.row[1].v = view.r1;
        look.row[2].v = view.r2;
        look.row[3].v = view.r3;
        NormaliseLook(&look);
        q.v = TransformPoint(look, oldPos).v;
        if (!(0.0f >= dt))
        {
            q.z -= krBlurAimDistance;
            q /= dt;                        // 0x45CD4: q itself is divided (the returned copy is dropped)
            float amount = (q.Length() - krBlurMinSpeed) * 0.020408163f;
            if (!(0.007843138f > amount))
            {
                if (amount > 1.0f)
                    amount = 1.0f;
                if (q.z < 0.0f)
                    q = -q;
                float mn = MaxF(q.z, 0.01f);
                q *= 0.998f / mn;
                float ox = 0.0f;
                if (!(q.x > 0.0f))
                    ox = 1.0f;
                float oy = 0.0f;
                if (!(q.y > 0.0f))
                    oy = 1.0f;
                p->centre.x = q.x + 0.5f;
                p->centre.y = q.y + 0.5f;
                CVec2 d = p->centre - CVec2(ox, oy);
                float len = Radius(d);
                float half = 0.5f;
                // Equal arms on purpose (matching only): stops VC folding this into (amount + 1) * half.
                float w = p ? amount * half : amount * half;
                w += half;
                float v = 1.0f - w / len * krBlurZoom;
                p->f18 = v;
                p->f1c = v;
                p->f20 = amount;
                if (racer.f11EE && (g_playerFlows[player].TestFlag(2) || g_playerFlows[player].TestFlag(5)))
                {
                    float b2 = racer.f11BC - 1.0f;      // g1: before a2, see BoostBlend (0x45E8B)
                    float a2 = racer.f11B8 - 1.0f;
                    float grip = (1.0f - a2 * a2) * (1.0f - b2 * b2) * 0.65f;
                    p->f20 = grip * amount;
                }
            }
        }
        return true;
    }
    return false;
}
#undef racer

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/vec4init.h"
// ==== end of data ====
