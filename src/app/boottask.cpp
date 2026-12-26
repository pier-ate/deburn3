// The boot / front-end loader task (vtable 0x3A9154; config/tu_split.csv tu 4, 0x114E0-0x13B20).
// Out-of-line header inlines head the TU (0x114E0-0x11FB0, tracked in src/core/vec4.cpp); own code
// starts at 0x11FB0. include/app/boottask.h describes the class.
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
#include "core/defs.h"
#include "core/maths.h"
#include "game/input.h"
#include "core/rdataconst.h"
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
#include "physics/partfx.h"
#include "traffic/carview.h"
#include "gamemodes/statustable_aae48.h"

// The file's own constants, in the game's order (row 2 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krBootStartHeight = 5.0f;
const float krBootStartSpin   = 40.0f;
const float krBootStartTurn   = 0.0f;
const float krBootTurnRate    = 2.5f;
const float krBootZoomRate    = 0.05f;
const float krBootMinHeight   = 0.5f;
const float krBootMaxHeight   = 200.0f;
const float krBootDeadZone    = 0.3f;
const float krBootSpinRate    = 10.0f;
const float krBootWheelRate   = 6.0f;
const float krBootAxisLimit   = 0.5f;
const float krBootValue30     = 0.3f;
const float krBootLengthScale = 1.6f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants2(float r) { return r * krBootValue30; }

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
    if (Abs(v) < krBootDeadZone) {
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
    if (Abs(v) < krBootDeadZone) {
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
    if (Abs(v) < krBootDeadZone) {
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
    if (Abs(v) < krBootDeadZone) {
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
    if (Abs(v) < krBootDeadZone)
        return false;
    return true;
}

// FUNCTION: 0x00012280
bool OnlinePadAxis21Active()
{
    CPad *pad = ActiveOnlinePad();
    float v = pad->Value(21);
    if (Abs(v) < krBootDeadZone)
        return false;
    return true;
}

// FUNCTION: 0x00012300
bool OnlinePadAxis20Active()
{
    CPad *pad = ActiveOnlinePad();
    float v = pad->Value(20);
    if (Abs(v) < krBootDeadZone)
        return false;
    return true;
}

// FUNCTION: 0x00012380
bool OnlinePadAxis19Active()
{
    CPad *pad = ActiveOnlinePad();
    float v = pad->Value(19);
    if (Abs(v) < krBootDeadZone)
        return false;
    return true;
}

// FUNCTION: 0x00012400
bool OnlinePadAxis16Active()
{
    CPad *pad = ActiveOnlinePad();
    float v = pad->Value(16);
    if (Abs(v) < krBootDeadZone)
        return false;
    return true;
}

// FUNCTION: 0x00012480
bool OnlinePadAxis18Active()
{
    CPad *pad = ActiveOnlinePad();
    float v = pad->Value(18);
    if (Abs(v) < krBootDeadZone)
        return false;
    return true;
}

// FUNCTION: 0x00012500
bool OnlinePadAxis17Active()
{
    CPad *pad = ActiveOnlinePad();
    float v = pad->Value(17);
    if (Abs(v) < krBootDeadZone)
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
    if (Abs(v) < krBootDeadZone)
        return 0.0f;
    return ClampF(v, -1.0f, 1.0f);
}

// FUNCTION: 0x000126A0
float OnlinePadClamped25()
{
    CPad *pad = ActiveOnlinePad();
    float v = pad->Value(25);
    if (Abs(v) < krBootDeadZone)
        return 0.0f;
    return ClampF(v, -1.0f, 1.0f);
}

// FUNCTION: 0x00012760
void CBootTask::Reset()
{
    mode = 0;
    owner = 0;
    reset = true;
    m_sub.Init();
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
        if (g_statusTable.m_modeHold <= 0) {
        if (g_statusTable.mode != 1)
            g_statusTable.mode = 1;
        d->m_step = 2;
        g_raceViewReset = false;
        g_raceViewFlag = false;
        if (g_bootKeepView == 0) {
            d->m_220 = g_k3A7950;
            d->m_224 = -135.0f;
        }
        d->m_228 = krBootStartTurn;
        d->m_22c = krBootStartHeight;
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
        ((CTaskLink *)this)->CTaskLink::Start();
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

#include "core/vec4init.h"
extern SVec4Init g_bootAxisYData;  // 0x003F7F80
#define g_bootAxisY ((CVec4 &)g_bootAxisYData)
extern SVec4Init g_bootAxisXData;  // 0x003F7F70
#define g_bootAxisX ((CVec4 &)g_bootAxisXData)

// 0x12FA40 (physics_002.cpp; damage=EAX, c=ECX, the rest on the stack, ret 0x2C): spawns one debris piece.
void __stdcall SpawnDebrisPiece(CCarDamageView *damage, int c, void *block, CCarView *car, CCarDef *def,
                                CgsID owner, int two, int one, const CVec4 *pos, const CVec4 *dir,
                                float dist, bool one2);

// What Update reaches through the task's two link objects (+0x1B8 / +0x1BC): slot 2 / slot 4 of their vtables.
struct SBootModeView
{
    virtual void V0() = 0; virtual void V1() = 0;
    virtual void Update() = 0;
};
struct SBootOwnerView
{
    virtual void V0() = 0; virtual void V1() = 0; virtual void V2() = 0; virtual void V3() = 0;
    virtual void Stop() = 0;
};

// The input bits Update copies into the first racer (racer+0x68).
struct SBootPadBits
{
    char          pad00[0x68];
    unsigned char m_0 : 1, m_1 : 1, m_axis19 : 1, m_axis16 : 1, m_axis18 : 1, m_axis21 : 1, m_axis20 : 1, m_axis17 : 1;
};

// FUNCTION: 0x00012ac0 ?Update@CBootTask@@UAEXXZ (i8v 52 -> MATCH: the fade table read from `body` (+0xf60, the game's lea
// ebx,[edi+0xf60]) instead of `matrix` (+0xfe0, the same address), one `pos` for both spawn blocks at function scope, the part
// list read through `matrix` (which is therefore set first), the six flag bytes cleared in a loop. Older notes:
// h18c 53 -> 52: pos / dir assigned, not initialised, in both spawn blocks; matrix before body, both from a `racer` local, or the quaternion result initialised / by reference:
// 109-238. h13c 103 -> 53:the orientation is copied from the
// product into a second matrix (`orient = both`, assigned, not initialised: 396). Left: CVec4 slots (game pos 0x20, dir and
// keep 0x30, the quaternion results and axis 0x50; ours shares the results' slot with pos) and the two homes below; 30,000
// climbed forms. h12c 196 -> 103: the wheel spins and the fade table are indexed
// from body / matrix in the loops (no walked pointers), which gives the game's loop registers. Left: body computed in place
// (`add edi,0x90`) with matrix by lea in the game, ours the other way round; the slots of pos / dir / the quaternion axes.
// 1,700 climbed forms. h9c 328 -> 196:matrix in EBX and body in EDI as in the
// game: body declared before matrix, and fadeOut derived from matrix (one body use fewer: 321 -> 198); the 6 flag bytes
// cleared by memset (the game's `add eax,0x101c`). Left: which of the two is computed in place (game `lea ebx,[edi+0x10];
// add edi,0x90`), the game walks `out` and `ang` in the slot [esp+0x10] (`*out++`, `*ang++` flip the homes back: 240).
// Older notes: w51j 328 unchanged, no source change: the game pre-spills both homes right after computing them (`lea ebx,[edi+0x10]; add edi,0x90; mov [esp+0x1c],ebx; mov [esp+0x18],edi`; matrix slot 0x1c, body slot 0x18) and EBX holds matrix only until the first loop (the loops reuse EBX for `lea ebx,[edi-0x30]` / the fadeOut walker and reload matrix from [esp+0x1c]); ours pre-spills the other way (matrix EDX -> [esp+0x18], body EBX -> [esp+0x1c]) and keeps body in EBX throughout: a web-priority swap (matrix must outrank body for EBX), not a statement-order effect; UpdateFade/Func_12F820/SpawnDebrisPiece conventions are SAME (conv lines); w48i 328 unchanged: the register-home difference located: the game keeps matrix in EBX and body+0x300 in EDI (body itself lives in [esp+0x18] and is reloaded: `mov edi,[esp+0x18]` after the m_23c block, `mov edi,[esp+0x44]` for the damage argument of SpawnDebrisPiece) with `sub` (&m_sub) taking EDI only inside the m_23c block; ours keeps body in EBX throughout (racer web, `add ebx,0x90` in place), matrix in EDX / [esp+0x18] reloaded into EDI per use; tried: body = racer + 0x90 with matrix = body - 0x80: 334, matrix first with body = matrix + 0x80: 362 (both reverted; the allocator ranks body above matrix however they are derived); w45a 469 -> 328, 588 insns vs 594, frame 0x154 = the game's; w45a: (1) rotX/rotY/both in their own block (frame 0x194 -> 0x154: the matrix temps share slots after the block ends, g17), `CMatrix both; both = rotX * rotY;` (declare then assign: the game copies the product out); (2) the view-camera store goes through the member `CBootSub::m_camera` (+0x40, include/app/boottask.h) of a local `CBootSub *sub = &m_sub` (the game's `mov [edi+0x40], &g_viewCamera` reuses EDI = &m_sub; `[esi+0x210]` when written through m_sub directly), the virtual call stays `m_sub.Slot2()`; (3) both bone loops index CMatrix arrays (`wheel[i]`, `part[j].row[3]`) and `d->m_320[j]` / `out[i]` by the counter: the pointer-pair `*ang++ = *fadeOut++` merged into one induction (ang - fadeOut), the indexed forms give the game's two induction registers + the stack-held third; (4) the model is re-read through `matrix + 0x40` at the m_238 part-list test (the game keeps `model` only for the m_23c block and the loop-2 index); (5) racer is not a local: matrix/body/list each add to g_raceState.racers[0] (328 vs 342 with `racer`); left: the game keeps matrix in EBX and body in EDI (`lea ebx,[edi+0x10]; add edi,0x90` in place), ours body in EBX and matrix in EDX/stack (75 regalloc rows, 33 slot rows: regwebs: game matrix web w=8, body w=5+3+3, ours body w=7 only); the tail clear `add eax,0x101c; [eax]=0; [eax+4]=0` (flags pointer local does not move it; likely an inlined helper taking the flags pointer); out[i] (384) vs `*out++` (406 but 593 insns: the game computes `lea ecx,[edi+0x4e8]` after the loop guard); earlier: first draft, QuatRight/QuatUp .v reads (810 -> 756), no named sub local, Func_12F820 stand-in shape, inline_depth(0) rejected, body-before-matrix order neutral (also 339 here))
// Per-frame step: steps the two link objects, drives the first racer's camera/part model from the online
// pad (sticks 23/24/25/27 orbit and zoom, buttons 1/14/15 spawn debris pieces and toggle the draw flag, 26
// selects the part list entry, 12 cycles a model byte), and copies the six pad axes into the racer's flags.
// The header inlines (Min, Max, QuatRight, QuatUp, Rotation, operators) are called out of line in the game.
#define BtFloatAt(base, off) (*(float *)((char *)(base) + (off)))
#define BtVecAt(base, off) (*(CVec4 *)((char *)(base) + (off)))
#define BtMatAt(base, off) (*(CMatrix *)((char *)(base) + (off)))
void CBootTask::Update()
{
    CVec4 pos;                          // the spawn point of both blocks (one variable, `dir` is one per block)
    SBootState *d = (SBootState *)this;
    if (mode)
        ((SBootModeView *)mode)->Update();
    if (owner)
        ((SBootOwnerView *)owner)->Stop();
    char *matrix = (char *)g_raceState.racers[0] + 0x10;
    char *list = *(char **)(*(char **)(matrix + 0x40) + 0x16c0);
    char *body = (char *)g_raceState.racers[0] + 0x90;
    if (list)
        *(char **)(body + 0x1024) = list + d->m_238 * 12;
    char *model = *(char **)(matrix + 0x40);
    if (d->m_23c) {
        d->m_22c = (BtFloatAt(model, 0xe88) - BtFloatAt(model, 0xe98)) * krBootLengthScale;
        CChildGroup *sub = &m_sub;
        if (m_sub.Activate()) {
            BtFloatAt(this, 0x1e0) = krBootStartSpin;
            BtFloatAt(this, 0x1e4) = 0.0f;
            g_viewCamera.m_target = (CViewTarget *)sub;
            sub->m_40 = (int)&g_viewCamera;
        }
        d->m_23c = 0;
    }
    ((CPartDyn *)(body + 0x300))->Func_12F820();
    d->m_224 += OnlinePadClamped24() * krBootTurnRate;
    d->m_220 += OnlinePadClamped25() * krBootTurnRate;
    float v = ActiveOnlinePad()->Value(27);
    d->m_22c -= v * krBootZoomRate;
    d->m_22c = ClampF(d->m_22c, krBootMinHeight, krBootMaxHeight);
    d->m_228 = ActiveOnlinePad()->Value(23) * krBootSpinRate;
    if (OnlinePadAxis14Latch((char *)this))
        d->m_24d = !d->m_24d;
    if (OnlinePadAxis1Latch((char *)this)) {
        CVec4 right;
        right.v = QuatRight(BtVecAt(this, 0x1f0)).v;
        CVec4 dir;
        pos = right * 3.0f;
        dir = right * -1.5f;
        dir.y = -0.5f;
        dir.Normalise();
        SpawnDebrisPiece((CCarDamageView *)body, 12, body + 0x300, *(CCarView **)((char *)&g_raceState.racerPool[0] + 0x2440),
                         (CCarDef *)matrix, *(CgsID *)&g_raceState.racerPool[0].progress.snapA, 2, 3, &pos, &dir,
                         d->m_240 * 30000.0f, 0);
        d->m_230 = true;
        if (d->m_240 == 1.0f)
            d->m_240 = 0.333f;
    }
    if (OnlinePadAxis15Latch((char *)this)) {
        CVec4 up;
        up.v = QuatUp(BtVecAt(this, 0x1f0)).v;
        CVec4 dir;
        pos = up * 2.0f;
        dir = up * -1.0f;
        SpawnDebrisPiece((CCarDamageView *)body, 12, body + 0x300, *(CCarView **)((char *)&g_raceState.racerPool[0] + 0x2440),
                         (CCarDef *)matrix, *(CgsID *)&g_raceState.racerPool[0].progress.snapA, 2, 3, &pos, &dir,
                         d->m_240 * 10000.0f, 0);
        d->m_231 = true;
        if (d->m_240 == 1.0f)
            d->m_240 = 0.333f;
    }
    if (*(char **)(*(char **)(matrix + 0x40) + 0x16c0)) {
        float sel = ActiveOnlinePad()->Value(26);
        if (sel > krBootAxisLimit) {
            if (!d->m_233) {
                d->m_238 = Min(d->m_238 + 1, *(signed char *)(*(char **)(matrix + 0x40) + 0x16c8) - 1);
                d->m_233 = true;
            }
        } else if (-0.5f > OnlinePadValue26()) {
            if (!d->m_233) {
                d->m_238 = Max(d->m_238 - 1, 0);
                d->m_233 = true;
            }
        } else {
            d->m_233 = false;
        }
    }
    UpdateFade((SBootFadeA *)matrix, (SBootFadeB *)body);
    if (OnlinePadAxis19Active())
        ((SBootPadBits *)g_raceState.racers[0])->m_axis19 = 1;
    else
        ((SBootPadBits *)g_raceState.racers[0])->m_axis19 = 0;
    if (OnlinePadAxis16Active())
        ((SBootPadBits *)g_raceState.racers[0])->m_axis16 = 1;
    else
        ((SBootPadBits *)g_raceState.racers[0])->m_axis16 = 0;
    if (OnlinePadAxis18Active())
        ((SBootPadBits *)g_raceState.racers[0])->m_axis18 = 1;
    else
        ((SBootPadBits *)g_raceState.racers[0])->m_axis18 = 0;
    if (OnlinePadAxis21Active())
        ((SBootPadBits *)g_raceState.racers[0])->m_axis21 = 1;
    else
        ((SBootPadBits *)g_raceState.racers[0])->m_axis21 = 0;
    if (OnlinePadAxis20Active())
        ((SBootPadBits *)g_raceState.racers[0])->m_axis20 = 1;
    else
        ((SBootPadBits *)g_raceState.racers[0])->m_axis20 = 0;
    if (OnlinePadAxis17Active())
        ((SBootPadBits *)g_raceState.racers[0])->m_axis17 = 1;
    else
        ((SBootPadBits *)g_raceState.racers[0])->m_axis17 = 0;
    {
        CMatrix *wheel = (CMatrix *)body;
        for (int i = 0; i < *(signed char *)(*(char **)(matrix + 0x40) + 0xd); i++) {
            float ang = (i & 1) ? d->m_228 : -d->m_228;
            CMatrix rot;
            rot = CMatrix::Rotation(wheel[i].row[0], ang);
            CVec4 keep;
            keep.v = wheel[i].row[3].v;
            CMatrix turned = wheel[i] * rot;
            wheel[i] = turned;
            wheel[i].row[3] = keep;
            *(float *)(body + 0x4e8 + i * 4) = d->m_228 * krBootWheelRate;
        }
    }
    {
        CMatrix rot;
        rot = CMatrix::Rotation(g_bootAxisX, d->m_220);
        CMatrix rotY;
        rotY = CMatrix::Rotation(g_bootAxisY, d->m_224);
        CMatrix both = rot * rotY;
        CMatrix orient;
        orient = both;
        orient.GetQuat(BtVecAt(this, 0x1f0));
        BtVecAt(this, 0x200) = both.row[2] * -d->m_22c;
    }
    m_sub.Notify(g_frameTime);
    {
        CMatrix *part = (CMatrix *)(body + 0x180);
        for (int j = 0; j < *(signed char *)(*(char **)(matrix + 0x40) + 0xc); j++) {
            int idx = *(unsigned char *)(model + 0xadc + j);
            CVec4 axis;
            axis.v = BtVecAt(this, (idx + 0x26) * 16).v;
            CVec4 keep;
            keep.v = part[j].row[3].v;
            CMatrix rot;
            rot = CMatrix::Rotation(axis, d->m_320[j] - ((float *)(body + 0xf60))[j]);
            part[j] *= rot;
            part[j].row[3] = keep;
            d->m_320[j] = ((float *)(body + 0xf60))[j];
        }
    }
    if (OnlinePadAxis12Latch((char *)this)) {
        char *mdl = *(char **)(matrix + 0x40);
        if (*(char **)(mdl + 0x60)) {
            matrix[0x59]++;
            matrix[0x59] = (signed char)matrix[0x59] % *(unsigned char *)(*(char **)(mdl + 0x60) + 0x69);
        }
    }
    float stick = ActiveOnlinePad()->Value(13);
    if (!(Abs(stick) < 0.3f)) {
        if (d->m_248 != 2) {
            char *r = (char *)g_raceState.racers[0] + 0x90;
            r[0x101b] = 0;
            for (int k = 0; k < 6; k++)     // the part flags (SCarDamage::partFlags)
                r[0x101c + k] = 0;
        }
        if (g_game.mode == 5) {
            g_game.thing = &g_frontEnd;
            g_game.state = 6;
        }
    }
}
#undef BtFloatAt
#undef BtVecAt
#undef BtMatAt

// The line-list vertex has an empty constructor in the game (0x1A9C40, folded): the local array of 120 vertices
// (20 arrows of 6) is built through the vector constructor iterator (0x11000; size 0x20, count 0x78, 0x1352A).
struct SBtVertex
{
    float x, y, z;                      // +0x00
    float nx, ny, nz;                   // +0x0C
    CRGBA colour;                       // +0x18
    float pad1C;                        // +0x1C
    SBtVertex() {}
};

// esc66 (esc44 wrapper): Render's aligned body would take EBX from CLightVolume::Setup 0x3A740 (BeginFrame ->
// EntityMgr_Prepare -> RenderStreamDecals -> Setup) in the final link.
static __forceinline void BtBeginFrame()
{
    g_world.BeginFrame();
}

// FUNCTION: 0x000134d0 ?Render@CBootTask@@UAEXXZ
// (k2v 56 -> MATCH: both loops index `arrows` with one running counter; the compiler makes the two pointers of loop 2 itself.
// Earlier notes: h13c 79 -> 56: loop 1 reads the two rows in place,
// loop 2 takes `side` after the first barb. Left: EAX/ECX/EDX rotation in loop 2 and the order of the pointer set-ups in
// front of both loops; about 700 more climbed forms. h12c 153 -> 79: the head sizes are plain `* 0.2f * 0.3f` factors
// (the compiler splats them once in front of each loop, in the game's registers); one tail for both loops, and loop 1's
// references taken after it. 700 climbed forms. Left: two splat slots, register rotations. h8p 242 -> 153:the instruction structure now agrees. head and
// both barbs declared once above the two loops, the head-size splats declared and then assigned, Vec4Sub instead of open
// subtractions, and in loop 2 an outer `pair` pointer copied to an inner cursor (`cursor = pair; pair += 2;`, the game's
// [esp+0x28] += 0x180) plus a tail copy and row references. Left: the four splats' stack slots and XMM homes (game
// xmm3-xmm6, ours xmm4-xmm7) and the order of a few stores before the loops; 700 climbed forms of the loop bodies.
// Older notes: w58b 263 -> 241: each arrow loop writes through a walked element cursor (`CDebugArrow *cursor1 = arrows; ... cursor1->Set(..); cursor1++;` in loop 1, `cursor = &arrows[8]` in loop 2: 263 -> 251 -> 241; `CDebugArrow *e = cursor++; e->Set(..)` was 283); tried, worse: walked `axis`/`wheel`/`length` pointers for the 0xC00 / 0x180 matrices and the 0xA90 floats (294, 274 for `wheel` alone, 269 for `length` alone); left: 325 vs 331 insns, the game's loops are `jmp`-to-test while loops (`mov [esp+0x10],6; jmp L` / `mov [esp+0x20],2; jmp L`) where ours rotate, xmm splat homes xmm3-6 vs ours xmm4-7, scalar slots 0x10/0x14 vs 0x14/0x18; w49m 281 -> 263, frame 0x1054 = the game's now: the arrow tail of loop 1 is a by-value copy `CVec4 p; p.v = ...` (one movaps; the CVec4 struct copy came out as dword moves, 325), the head arrow of each loop uses the FIRST declared splat pair (k02a/k03a) and the tail head the second (the game stores the four splats in use order; the other way round 264); left: the game keeps the loop-2 arrow pointer as its own walked variable (outer `[esp+0x28] += 0x180`, inner edi) where ours runs one pointer (`&arrows[8+i*2]` per outer iteration and `arrows[8+i*2+k]` fold back to one induction variable, 265/263), a `CVec4 tail` copy of m.row[3] in loop 2 (the game stores m.row[3] AND a tail copy) gives 328 insns but scores 271, scalar slots 4 higher than the game's (an unused 0x10 hole in ours), xmm splat homes xmm4-7 vs xmm3-6; NONMATCHING 300 diff lines; first draft from the disassembly, structure and callees in order; the game keeps matrix=EDI/body=ESI (ours swapped), frame 0x1054 (ours 0x1044, 16 bytes of locals missing), RwCameraBeginUpdate call set-up differs; the arrow loops are the inlined body of CPhysicsBody::DrawOverlay's loops 1 and 2 with colours scaled to 255, written after src/physics/physics_003.cpp; tried: SBtArrow with out-of-line ctor for the vector constructor iterator, DrawOverlay/Update/BeginFrame stand-ins in the original conventions; esc525 405 -> 281: g_graphicsManager.m_currentView/2 stored before RwCameraBeginUpdate(g_graphicsManager.m_currentView->m_camera) (0x1355D), distinct Begin/End stand-ins (ICF had folded them), the driver's -inlT56 budget keeps the `vector constructor iterator` call (0x135FA) over a 120-vertex array with an empty ctor, SetDebugUntextured __forceinline, each arrow loop splats its own 0.2/0.3 constants (0x137D3). Left: frame 0x1044 vs 0x1054, sign-mask/arrow-pointer schedule, slot numbering)
// Clears the screen, starts the first racer's camera and, when the task's draw flag (+0x24D) is set, draws the
// racer's debug overlay: through CPhysicsBody::DrawOverlay in mode 2, else 20 arrows (8 suspension axes + 12
// wheel axes) drawn as one line list.
void CBootTask::Render()
{
    D3DDevice_Clear(0, NULL, 0xF3, 0, 1.0f, 0);
    g_graphicsManager.m_feClearedFlag = true;
    g_viewCamera.Update();
    g_invViewWidth = 1.0f / g_viewCamera.m_viewWindow.x;
    BtBeginFrame();
    char *racer = (char *)g_raceState.racers[0];
    CMatrix *matrix = (CMatrix *)(racer + 0x10);
    void *owner = racer + 0x90;
    void *model = *(void **)((char *)matrix + 0x40);
    if (*((char *)this + 0x24d)) {
        g_graphicsManager.m_currentView = &g_viewCamera;
        g_graphicsManager.m_currentView2 = &g_boostEffectView;
        RwCameraBeginUpdate(g_graphicsManager.m_currentView->m_camera);
        char *gm = (char *)&g_graphicsManager;
        *(float *)(gm + 0x9a0) = *(float *)((char *)g_graphicsManager.m_currentView->m_camera + 0x68);
        *(float *)(gm + 0x9a4) = *(float *)((char *)g_graphicsManager.m_currentView->m_camera + 0x6c);
        *(int *)(gm + 0x990) = 0;
        *(int *)(gm + 0x994) = 0;
        *(int *)(gm + 0x998) = *(int *)((char *)g_graphicsManager.m_currentView + 0x78);
        *(int *)(gm + 0x99c) = *(int *)((char *)g_graphicsManager.m_currentView + 0x7c);
        UpdateViewBlock(&g_graphicsManager, gm + 0x500);
        if (*(int *)((char *)this + 0x248) == 2) {
            ((CPhysicsBody *)owner)->DrawOverlay((CPhysicsDebug *)((char *)owner + 0x300), matrix);
        } else {
            SBtVertex verts[120];
            CDebugArrow *arrows = (CDebugArrow *)verts;
            CVec4 yellow, red;
            red.x = 255.0f;    red.y = 0.0f;      red.z = 0.0f; red.w = 255.0f;
            yellow.x = 255.0f; yellow.y = 255.0f; yellow.z = 0.0f; yellow.w = 255.0f;
            CVec4 head, barb1, barb2, tail;
            int n = 0;                              // k2v: one arrow index counts through both loops (56 -> 0)
            {
                for (int i = 0; i < 8; i++) {
                    tail.v = BtVecAt(owner, 0x730 + i * 0x40).v;
                    float length = BtFloatAt(model, 0xa70 + i * 4);
                    // side row (+0x700) and axis row (+0x720) are read in place at each use
                    head.v = _mm_add_ps(tail.v, _mm_mul_ps(BtVecAt(owner, 0x720 + i * 0x40).v, _mm_load1_ps(&length)));
                    barb1 = Vec4Add(head, Vec4Sub(BtVecAt(owner, 0x700 + i * 0x40), BtVecAt(owner, 0x720 + i * 0x40)) * 0.2f * 0.3f);
                    barb2 = Vec4Add(head, Vec4Sub(-BtVecAt(owner, 0x700 + i * 0x40), BtVecAt(owner, 0x720 + i * 0x40)) * 0.2f * 0.3f);
                    arrows[n].Set(red, tail, head, barb1, barb2);
                    n++;
                }
            }
            {
                for (int i = 0; i < 6; i++) {
                    for (int k = 0; k < 2; k++) {
                        int j = i * 2 + k;
                        CMatrix product = BtMatAt(owner, 0xc00 + j * 0x40) * BtMatAt(owner, 0x180 + i * 0x40);
                        CMatrix wheel;
                        wheel = product;
                        tail = wheel.row[3];
                        float length = BtFloatAt(model, 0xa90 + j * 4);
                        const CVec4 &axis = wheel.row[2];
                        CVec4 reach;
                        reach.v = _mm_mul_ps(axis.v, BtSplat(length).v);
                        head.v = _mm_add_ps(tail.v, reach.v);
                        barb1 = Vec4Add(head, Vec4Sub(wheel.row[0], axis) * 0.2f * 0.3f);
                        const CVec4 &side = wheel.row[0];       // after the first barb: its address is hoisted behind that barb's constants
                        barb2 = Vec4Add(head, Vec4Sub(-side, axis) * 0.2f * 0.3f);
                        arrows[n].Set(yellow, tail, head, barb1, barb2);
                        n++;
                    }
                }
            }
            BeginDebugDraw();
            SetDebugUntextured();
            D3DDevice_SetVertexShaderConstant4(0x70, g_graphicsManager.m_shadowConst);
            RwXbDrawWithState(2, 0x78, (int)arrows, 0x20);
            ResetAlphaBlend();
        }
        RwCameraEndUpdate(g_graphicsManager.m_currentView->m_camera);
        g_graphicsManager.m_currentView = 0;
        g_graphicsManager.m_currentView2 = 0;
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
    m_sub.Stop();
    int *delay = &g_statusTable.m_modeHold;
    *delay = 2;
    m_step = 0x18;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/vec4init.h"
SVec4Init g_bootAxisXData(1.0f, 0.0f, 0.0f, 0.0f);       // 0x003F7F70
SVec4Init g_bootAxisYData(0.0f, 1.0f, 0.0f, 0.0f);       // 0x003F7F80
int g_bootKeepView = 0;                                  // 0x004A1C70 (q33x: `= 0` has a block of its own in .bss)
// ==== end of data ====

// (q27x) This file is the first to use CVec4::Normalise, so its 1.0 is everybody's; the same for the function of the files with a body of their own.
// A discardable COMDAT, removed by /OPT:REF.
#include "core/normaliseone.h"
__declspec(selectany) __m128 (*g_firstUserNormaliseOne)() = NormaliseOne;
