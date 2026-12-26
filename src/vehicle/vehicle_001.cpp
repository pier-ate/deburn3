// Vehicle TU 368 (config/tu_split.csv, 0x104770-0x1064B0). The first two functions are not vehicle
// code (see the split-correction notes in the n1_veh report): a net voice setter and a text-block
// helper.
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
#include "core/consts/movetime.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"

const float krFullLevel = 1.0f;

#include "core/consts/fadelevel.h"
#include "core/consts/fardistance.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/inobject.h"
#include <string.h>
#include "core/rdataconst.h"            // g_k3A69C4 (0.1f)
#include <float.h>
#include "net/netvoice.h"
#include "vehicle/vehiclesim.h"
#include "vehicle/playercar.h"
#include "vehicle/vtcar.h"
#include "debug/entitymgr.h"
#include "vehicle/slottables.h"
#include "game/raceobj.h"
#include "game/racers.h"
#include "ai/aidriver.h"
#include "audio/sound3d.h"
#include "ai/aituning.h"
#include "score/boostbar.h"
#include "audio/trackaudio.h"
#include "vehicle/vehiclemodel.h"
#include "core/random.h"
#include "core/conv.h"
#include "fx/fxtypes.h"

// The file's own constants, in the game's order (row 363 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krFullTimer        = 1.0f;
const float krEaseSlope        = 2.0f;
const float krLowThrottle      = 0.5f;
const float krFullThrottle     = 1.0f;
const float krBrakeRampTime    = 2.0f;
const float krNearRangeLongSq  = 19600.0f;
const float krNearRangeShortSq = 15625.0f;
const float krNearRangeInnerSq = 1600.0f;

const float krSlideSpeed = 30.0f * krMphToMps;                          // 0x005A39EC 13.4112 30 mph
const float krBrakeSlowing = 5.0f * krMphToMps;                         // 0x005A3A20 2.2352 5 mph
const float krBigMinSpeed = 30.0f * krMphToMps;                         // 0x005A3A10 13.4112 30 mph
const float krBehindLongSq = krNearRangeLongSq;                         // 0x005A39E0 19600
const float krFollowCloseSq = krNearRangeShortSq;                       // 0x005A39FC 15625
const float krRearInnerSq = krNearRangeInnerSq;                         // 0x005A3A04 1600

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants363(float r) { return r * krFullLevel + r * krFullTimer; }

// What 0x104CA0 reads of the car beyond CCarFields: a timestamp at +0x1570 (-1 = unset).
struct CCarTimer
{
    char  pad00[0x1570];
    float m_1570;
};

// ---- p168_veh: 0x105AA0 and 0x106370 ----
#include "core/maths.h"
#include "traffic/carview.h"
#include "vehicle/raceresults.h"

// ---- p170_veh: 0x106150 (car reset) ----
#include "vehicle/entitytable.h"
#include "vehicle/cartables.h"          // CAICarSlots, g_vtAICar
#include "vehicle/netsnapshot.h"

// FUNCTION: 0x00104770
void CNetComms::SetVoicePort(int port)
{
    if (m_voip != 0)
        VoipControl(m_voip, VOIP_CTRL_PORT, port);
}

// FUNCTION: 0x00104790
void CNetComms::ForEachTalker(TalkerCb cb, void *user)
{
    if (m_voip == 0)
        return;
    for (int i = 0; i < m_numVoicePeers; i++) {
        if (m_voicePeers[i].playerId >= 0) {
            unsigned char r = (unsigned char)VoipRemote(m_voip, m_voicePeers[i].connId);
            char talking = (r >> 1) & 1;
            if (!cb(m_voicePeers[i].playerId, talking, user))
                return;
        }
    }
}

// Skips the "%}" header marker of a text block and cuts the block at the next "%{".
// FUNCTION: 0x00104800
char *SkipBlockHeader(char *text)
{
    char *start = strstr(text, "%}") + 2;
    if (*start == '\n')
        start++;
    char *end = strstr(start, "%{");
    if (end)
        *end = '\0';
    return start;
}

// FUNCTION: 0x00104840
// A header inline (include/vehicle/playercar.h), out of line in every caller: a COMDAT, so the callers
// assume it clobbers EAX/ECX/EDX (esc227).
HEADER_INLINE(void __fastcall Func_104840(int, CPlayerCar *car))

// One 0x1C-byte slot record at 0x478950 as 0x104890 sees it: a value eased towards/away from a
// target over a duration (the CSlotRecord of slottables.h, named by use).
struct CSlotEase
{
    float m_out;                        // +0x00 eased output
    float m_cur;                        // +0x04 time left in the current ease
    float m_a;                          // +0x08 target
    float m_dur;                        // +0x0C ease-in duration
    float m_b;                          // +0x10 reset value / ease-out duration
    float m_timer;                      // +0x14 hold timer
    char  m_on;                         // +0x18
};

// FUNCTION: 0x00104890
// Steps one slot ease: counts the hold timer down, then eases m_out in towards m_a with a smoothstep
// over m_dur while m_on is set (switching to the ease-out when the time runs out), or linearly back
// towards 0 over m_b otherwise.
__declspec(noinline) void Func_104890(CSlotEase *s)
{
    if (s->m_timer > 0.0f)
        s->m_timer -= g_frameTime;
    if (s->m_on) {
        if (s->m_cur > 0.0f) {
            float t = 1.0f - s->m_cur / s->m_dur;
            float k;
            if (0.0f > t)
                k = 0.0f;
            else if (t >= 1.0f)
                k = 1.0f;
            else
                // matching: the first t is recomputed from the fields (t * (3 - 2t) * t: 45)
                k = (1.0f - s->m_cur / s->m_dur) * (3.0f - t * krEaseSlope) * t;
            s->m_out = k * s->m_a;
            s->m_cur -= g_frameTime;
        } else {
            s->m_on = 0;
            s->m_cur = s->m_b;
            s->m_out = s->m_a;
        }
    } else if (s->m_cur > 0.0f) {
        float b = s->m_a;
        s->m_out = (1.0f - s->m_cur / s->m_b) * (0.0f - b) + b;
        s->m_cur -= g_frameTime;
    }
}

// The car's racer-slot state at +0x1550 (flags, timers and the racer it follows).
struct CCarSlotState
{
    char   pad0000[0x1550];
    bool   m_1550;                      // +0x1550
    bool   m_1551;                      // +0x1551
    bool   m_1552;                      // +0x1552
    bool   m_1553;                      // +0x1553
    bool   m_1554;                      // +0x1554
    char   pad1555[3];
    int    m_1558;                      // +0x1558
    float  m_155C;                      // +0x155C
    float  m_1560;                      // +0x1560
    float  m_1564;                      // +0x1564
    void  *m_racer;                     // +0x1568
    float  m_156C;                      // +0x156C
    float  m_1570;                      // +0x1570
    float  m_1574;                      // +0x1574
    float  m_1578;                      // +0x1578
    float  m_157C;                      // +0x157C
};

// FUNCTION: 0x001049a0
// The base virtual slot 6 (InitRacerSlot's base): returns true, kept in AL from the m_1550/m_1551 stores
// (that live EAX is what moved the zero to EDX and the slot index to ECX). XMM: m_155C zero store first (esc51_xmm).
bool CVehicle::Func_1049A0(void *racer)
{
    CCarSlotState *s = (CCarSlotState *)this;
    ((CCarSlot9Base *)this)->CCarSlot9Base::Func_11A8F0((CPlayerInput *)racer);   // 0x11A8F0: the base's slot 6 (esc681)
    s->m_155C = 0.0f;
    s->m_1560 = FLT_MAX;
    s->m_1564 = FLT_MAX;
    s->m_racer = racer;
    s->m_156C = 0.0f;
    s->m_1570 = -1.0f;
    s->m_1574 = -1.0f;
    s->m_157C = -1.0f;
    s->m_1578 = -1.0f;
    s->m_1552 = false;
    s->m_1553 = false;
    s->m_1558 = 0;
    s->m_1554 = false;
    s->m_1550 = true;
    s->m_1551 = true;
    g_slotRand.b = 0xDEADF00D;
    g_slotRand.a = 0x21520FF2;
    signed char *slot = (signed char *)racer + 0x19BC;
    CSlotRecord *r = &g_slotRec[*slot];
    r->m_04 = 0.0f;
    r->m_18 = 0;
    g_slotFlagB[*slot] = 0;
    g_slotFlagA[*slot] = 0;
    g_slotValue[*slot] = 0.0f;
    return true;
}

// The racer record as 0x104D30 and 0x106290 read it (beyond CPlayerRacer).
struct CRacerRoute { char pad00[4]; struct CRouteTable *table; };
struct CRouteTable { char pad00[8]; unsigned char *entries; };
struct CRacerLink
{
    char          pad0000[0x134C];
    int           m_134C;               // +0x134C
    char          pad1350[0x16D8 - 0x1350];
    int           m_16D8;               // +0x16D8 (2 = replay-capable mode)
    char          pad16DC[0x179C - 0x16DC];
    int           m_179C;               // +0x179C
    char          pad17A0[0x18C4 - 0x17A0];
    CRacerRoute  *m_route;              // +0x18C4
    unsigned short m_routeIndex;        // +0x18C8
    char          pad18CA[0x19A8 - 0x18CA];
    bool          m_19A8;               // +0x19A8
};
// The driver object at +0x1568 of the car (beyond CB3AICar's declared members).
struct CDriverView
{
    char  pad0000[0x1BF8];
    int   m_1BF8;                       // +0x1BF8
    int   m_1BFC;                       // +0x1BFC
    char  pad1C00[0x23D0 - 0x1C00];
    float m_23D0;                       // +0x23D0
};
struct CCarExtra { char pad[0x1438]; float m_1438; };   // +0x1438

// What 0x104A90 reads of the car and of the driver object at +0x1568.
struct CCarBlendView
{
    char  pad0000[0x210];
    char  m_210;                        // +0x210
    char  pad211[0x148C - 0x211];
    float m_148C;                       // +0x148C
    float m_1490;                       // +0x1490
    char  pad1494[0x149C - 0x1494];
    float m_149C;                       // +0x149C
};
struct CDriverBlendView
{
    char  pad0000[0x2188];
    char  m_2188;                       // +0x2188
    char  pad2189[0x2190 - 0x2189];
    int   m_2190;                       // +0x2190 (5 = re-aim along the car)
    char  pad2194[0x23DC - 0x2194];
    float m_23DC;                       // +0x23DC
};
struct CRacerSlotView { char pad0000[0x19BC]; signed char m_19BC; };   // +0x19BC local slot

#pragma inline_depth(0)                 // the game calls IsNearZero (0x19FB0, 0x3B060) and the CVec4 operators (0x115C0, 0x116A0, 0x11640) out of line here
// FUNCTION: 0x00104a90 (g_worldTime escapes in the driver (esc274): the game loads it right after the 0x1204C0 call)
// Virtual slot 0 of the shared car interface (this=ECX, one stack argument): per-frame update of the slot-bound car:
// follow-racer state, the reset flags, then either the idle blend or the velocity nudge along the car.
void CAICarSlots::Update(int arg)
{
    CPlayerCar *car = (CPlayerCar *)this;
    CCarSlotState *s = (CCarSlotState *)this;
    CCarBlendView *b = (CCarBlendView *)this;
    car->Func_105BD0();
    car->Func_106370();
    if (!s->m_1550) {
        car->m_flags1353 |= 0x1b;
        int unused;
        Func_104840(unused, car);
    }
    if (((CRacerLink *)car->m_racer)->m_134C == 0) {
        // esc679: the CVehicle members directly here and at SetVelocityRatios below: under inline_depth(0)
        // playercar.h's forwarders are not expanded, and the whole-program link called out-of-line copies.
        ((CVehicle *)g_slotCars[((CRacerSlotView *)car->m_racer)->m_19BC].car)->Func_1204C0(kr50MilesPerHour);
        float pulse = g_worldTime * 0.16666667f + 0.75f;
        float blend = (b->m_148C * 1.25f + b->m_1490) * 0.35f;
        b->m_149C = blend * pulse;
        car->m_1400 = 1.0f;
        car->m_1414 = 1.0f;
    } else if (s->m_1550) {
        if (!b->m_210) {
            CDriverBlendView *d = (CDriverBlendView *)s->m_racer;
            if (d->m_2190 == 5) {
                car->Func_105AA0();
            } else if (d->m_2188 && !IsNearZero(d->m_23DC)) {
                CVec4 v;
                v.v = ((CVec4 *)&car->m_B0)->v;
                CVec4 dir;
                dir.v = v.v;
                if (IsNearZero(dir))
                    dir = car->m_matrix->row[2];
                else
                    dir.Normalise();
                dir *= ((CDriverBlendView *)s->m_racer)->m_23DC * g_frameTime;
                v.v = _mm_add_ps(v.v, dir.v);
                ((CVehicle *)this)->SetVelocityRatios(v);
            }
        }
    }
    if (s->m_1550)
        ((CCarSlot9Base *)this)->CCarSlot9Base::Func_11BE50(arg);    // 0x11BE50: the base's slot 0 (esc680)
    s->m_1551 = s->m_1550;
}
#pragma inline_depth()

// FUNCTION: 0x00104c70
void CVehicle::ReleaseTuning()
{
    g_tuningBank.Release(m_tuning);
    m_tuning = 0;
}

// FUNCTION: 0x00104ca0
void CPlayerCar::Func_104CA0(float v)
{
    CCarTimer *t = (CCarTimer *)this;
    if (t->m_1570 != -1.0f && t->m_1570 <= g_worldTime)
        t->m_1570 = -1.0f;
    if (m_gear == -1) {
        m_1404 = 0.0f;
        m_1400 = v;
        m_1414 = 0.0f;
    } else if (m_gear != 0) {
        m_1404 = v;
        m_1400 = 0.0f;
        m_1414 = 0.0f;
    }
}

// FUNCTION: 0x00104d30
void CAICarSlots::Controls()
{
    CPlayerCar *car = (CPlayerCar *)this;
    CCarSlotState *s = (CCarSlotState *)this;
    s->m_1552 = false;
    bool replay = ((CRacerLink *)car->m_racer)->m_16D8 == 2 && g_game.IsShowingReplay();
    if (((CRacerLink *)car->m_racer)->m_19A8 && !replay) {
        if (((CRacerLink *)car->m_racer)->m_134C == 0)
            car->Func_105150();
        else if (((CRacerLink *)car->m_racer)->m_179C == 1)
            car->Func_105340();
        else
            CPlayerCar::Func_104E20(car);
        if (g_k3A69C4 > car->m_BC)
            car->m_1408 = 0.0f;
        ((CCarExtra *)this)->m_1438 = 0.0f;
    } else {
        car->m_1414 = 0.0f;
        car->m_1400 = 0.0f;
        car->m_1408 = 0.0f;
    }
    if (((CRacerLink *)car->m_racer)->m_134C != 0) {
        car->m_1400 = car->m_1414 * car->m_13BC;
        if (car->m_1400 > krFullThrottle)
            car->m_1400 = krFullThrottle;
    }
    ((CCarSlot9Base *)this)->CCarSlot9Base::Slot9();     // 0x11ECF0: the base's slot 9, a tail jmp in the game
}

// q30x: the AI car's virtual functions, written out (vehicle/cartables.h).
extern const SRaceCarTable g_vtAICar = {                                            // 0x003B1240
    CAR_SLOT(CAICarSlots::Update), CAR_SLOT(CVehicle::ReleaseTuning), CAR_SLOT(CVehicle::Func_11FC60), CAR_SLOT(CVehicle::Func_11FE90),
    CAR_FREE(PlayerCar_GatherCrashContacts), CAR_SLOT(SVehicleFlags::Func_1A98D0), CAR_SLOT(CVehicle::Func_1049A0),
    CAR_SLOT(SCarNoSlot::None), CAR_SLOT(CCarView::Func_120800), CAR_SLOT(CAICarSlots::Controls) };

// The racer's timing/slot fields 0x104E20 reads.
struct CRacerCheckView
{
    char  pad0000[0x1350];
    float m_1350;                       // +0x1350 end time of the current window (negative = unset)
    char  pad1354[0x19BC - 0x1354];
    signed char m_19BC;                 // +0x19BC local slot
    char  pad19BD[0x2412 - 0x19BD];
    char  m_2412;                       // +0x2412
};

static __forceinline bool SlotIsIdle(const CSlotEase *ease)
{
    return 0.0f >= ease->m_cur && !ease->m_on;
}

// Starts a slot ease: in to `target` over `in` seconds, held, then back out over `out`.
// The hold timer goes through a named pointer: without it the m_on store moves behind the float stores (0x104E20: 23).
static __forceinline void StartSlotEase(CSlotEase *ease, float target, float in, float out, float hold)
{
    ease->m_a = target;
    ease->m_dur = in;
    ease->m_b = out;
    float *timer = &ease->m_timer;
    ease->m_on = 1;
    *timer = hold;
    ease->m_cur = in;
}
// The same, with the "on" flag raised before the durations are stored (the fourth case of 0x104E20 only).
static __forceinline void StartSlotEaseOnFirst(CSlotEase *ease, float target, float in, float out, float hold)
{
    ease->m_a = target;
    ease->m_b = out;
    float *timer = &ease->m_timer;
    ease->m_on = 1;
    ease->m_dur = in;
    *timer = hold;
    ease->m_cur = in;
}

static __forceinline void SetSlotLevel(CPlayerCar *car, float level)
{
    car->m_1404 = 0.0f;
    car->m_1400 = level;
    car->m_1414 = level;
}

// l1v 6 -> MATCH: case 3 has its own store order (m_on before m_dur); the other four keep StartSlotEase's.
// FUNCTION: 0x00104e20
// (matched; earlier notes: 6; h3e no change, 14 forms of StartSlotEase: m_dur through a pointer puts case 3 in the
// game's order but moves the reload in the other four (38), m_on before m_dur 44-48, m_cur from m_dur 58-81; h2e 167 -> 6: SetSlotLevel for both store triples (value read before the first store, 163), SlotIsIdle on &rec[slot] (156), the five cases through StartSlotEase instead of ca / cc locals and a shared tail (61: car lands in ESI, the slot in EBX, the early return keeps its own stores), m_dur before m_b in it (36), `1.5f *` in front (23), m_timer through a named pointer (6). Left: case 3 stores m_dur before m_on. The notes below are superseded: f42k:stmtsweep scores 150 with the tail's `car->m_1404 = 0.0f` after the m_1400 store, NOT kept: the game's tail stores are in this source order (0x1404, 0x1400, 0x1414, the value through XMM0; ours copies it through EDX / EAX) and the moved form emits them in another, so the gain is a side effect elsewhere; a float local for cur->m_out (first, or between the stores), a chained assignment, cur->m_out read twice: 154-167. w57b 242 -> 167: ROOT CAUSE of the key reloads was the single CSlotTables struct: a store to value[slot] (variable index) may alias keyLo/keyHi of the same object, so every CRandom step stored b and reloaded; the game has SEPARATE globals (value[7] 0x478934, rec[6] 0x478950, flagA 0x4789F8, the generator 0x478A10, flagB 0x478A18), now g_slotValue/g_slotRec/g_slotFlagA/g_slotRand/g_slotFlagB: b stays in ESI across the three steps. Left: car is EBX in ours / ESI in the game and the slot EDX in ours / EBX in the game (the game puts the slot in a callee-saved register because eax/ecx/edx are busy with the key chain, rec pointer and a temp; ours puts the hi-word temp in a callee-saved one), so the m_2412 early return still merges its stores into the tail (ours pushes EBX at entry); tried w57b: rec tested through g_slotRec[slot].m_04/.m_18 (198), CONV_STACK removed + the function address in the driver's escape array (same code). Earlier: structure and constants match, schedule does not: the game keeps `this` in ESI, the slot in EBX, the key halves live in registers across the three steps (lo stored each step and re-read for the high half, hi stored only after the last: the key is not aliased by the float tables, ours stores hi every step and reloads), and the rec pointer is formed after the m_04/m_18 tests; a separate key object (g_slotRand) removed some reloads but not the rest; tried: five full case bodies, shared tail via ca/cc locals, CRandom through the table, separate CRandom object; esc432 287 -> 280: `int slot` (game movsx ebx + `test bl,1`), `0.0f >= rec->m_cur` (comiss 0,[m_cur]; jb), m_1404 stored after the cur reload. Left, the main cause: the game returns from the m_2412 block BEFORE `push ebx` (shrink-wrapped; its 1404/1400/1414 stores are an identical copy of the tail's, not merged), ours pushes EBX at entry, keeps the byte constant 1 in BL (`mov bl,1` for the 1446/1528 stores and `test bl,dl` for slot & 1) and tail-merges the early stores into the end; reading m_cur into a local first 306; esc635 280 -> 242: behaviour fix, the flagB switch's default skips the ease-record stores (goto past them), as the game's ja 0x105071 does)
void __stdcall CPlayerCar::Func_104E20(CPlayerCar *car)
{
    CCarSlotState *s = (CCarSlotState *)car;
    CRacerCheckView *r = (CRacerCheckView *)s->m_racer;
    car->m_1408 = 0.0f;
    float t = r->m_1350;
    if (t >= 0.0f) {
        t -= g_worldTime;
        if (t >= 0.0f && r->m_1350 * 0.25f > t) {
            if (r->m_2412) {
                car->m_1446 = true;
                car->m_1528 = 1;
                SetSlotLevel(car, 1.0f);
            }
            return;
        }
    }
    int slot = r->m_19BC;
    if (!(slot & 1))
        return;
    // the table is cast at each use: one CSlotEase * local for it scores 165
    if (SlotIsIdle(&((CSlotEase *)g_slotRec)[slot])) {
        CSlotEase *rec = &((CSlotEase *)g_slotRec)[slot];
        if (g_slotValue[slot] > 0.0f)
            g_slotValue[slot] -= g_frameTime;
        CRandom *rnd = &g_slotRand;
        g_slotValue[slot] = 1.5f * ((float)rnd->Int() * g_breakerRandScale);
        float hold = 1.5f * ((float)rnd->Int() * g_breakerRandScale);
        // esc635: the game's out-of-range flagB (ja 0x105071) starts no ease and goes straight to the flagA update
        switch (g_slotFlagB[slot]) {
        case 0:
            StartSlotEase(rec, 0.4f, 0.2f, 0.01f, hold);
            break;
        case 1:
            StartSlotEase(rec, 0.4f, 0.24f, 0.025f, hold);
            break;
        case 2:
            StartSlotEase(rec, 0.2f, 0.4f, 0.255f, hold);
            break;
        case 3:
            StartSlotEaseOnFirst(rec, 0.2f, 0.25f, 0.185f, hold);
            break;
        case 4:
            StartSlotEase(rec, 0.4f, 0.75f, 0.175f, hold);
            break;
        }
        if (g_slotFlagA[slot] == 0) {
            g_slotFlagA[slot] = rnd->Int() % 3;
            g_slotFlagB[slot] = rnd->Int() % 5;
        } else {
            g_slotFlagA[slot]--;
        }
    }
    Func_104890(&((CSlotEase *)g_slotRec)[((CRacerSlotView *)s->m_racer)->m_19BC]);
    SetSlotLevel(car, ((CSlotEase *)g_slotRec)[((CRacerSlotView *)s->m_racer)->m_19BC].m_out);
}

// What 0x105150 reads of the driver object at +0x1568: the steering angle and the speed difference to the target.
struct CDriverSteerView
{
    char  pad0000[0x23C0];
    float m_23C0;                       // +0x23C0 steering angle (degrees)
    float m_23C4;                       // +0x23C4 target speed minus own speed (m/s)
};

// FUNCTION: 0x00105150
// Steering and throttle/brake for a car that follows its racer's target speed (this=ECX): the steering is the
// driver's angle scaled by the AI's max lock, the pedals follow the speed difference with a ramp timer at +0x1574.
void CPlayerCar::Func_105150()
{
    CCarSlotState *s = (CCarSlotState *)this;
    CDriverSteerView *d = (CDriverSteerView *)s->m_racer;
    float steer = ClampF(d->m_23C0 * g_aiTuning.m_maxLock180XDegrees * -0.0055555557f, -1.0f, 1.0f);
    int st = m_1524;
    m_1408 = steer;
    if (st != 2 && st != 1)
        m_1524 = 4;
    float diff = ((CDriverSteerView *)s->m_racer)->m_23C4 - m_BC;
    if (diff > 1.0f) {
        m_1414 = 1.0f;
        m_1400 = 1.0f;
        m_1404 = 0.0f;
    } else if (0.0f - krBrakeSlowing > diff) {
        Func_104CA0(1.0f);
        if (8.9408f > ((CDriverSteerView *)s->m_racer)->m_23C4)
            s->m_1552 = true;
        return;
    } else {
        if (((CRacerLink *)m_racer)->m_134C != 0) {
            m_1400 = 0.0f;
            m_1414 = 0.0f;
        }
        m_1404 = 0.0f;
    }
    float ramp;
    if (s->m_1574 > g_worldTime)
        ramp = 1.0f - (s->m_1574 - g_worldTime) * 0.5f;
    else
        ramp = 1.0f;
    if (m_1400 != s->m_156C) {
        if (m_1400 == 1.0f && 13.4112f > m_BC)
            s->m_1574 = -1.0f;
        else
            s->m_1574 = ramp * krBrakeRampTime + g_worldTime;
        ramp = 1.0f - ramp;
    }
    s->m_156C = m_1400;
    if (m_1400 == 1.0f) {
        m_1400 = ramp;
        m_1414 = ramp;
    } else {
        float v = 1.0f - ramp;
        m_1400 = v;
        m_1414 = v;
    }
}

// The racer record (CRacer) as 0x105340 reads it: the car's own racer (+0x1568), the racer it follows
// (+0x13F4) and that racer's leader (+0x1198).
struct CAiRacer
{
    char      pad0000[0x10DC];
    float     m_10DC;                   // +0x10DC race time (CRaceProgress::time)
    char      pad10E0[0x1198 - 0x10E0];
    CAiRacer *m_1198;                   // +0x1198
    char      pad119C[0x11EE - 0x119C];
    bool      m_11EE;                   // +0x11EE (boost bar flame active)
    bool      m_11EF;                   // +0x11EF
    char      pad11F0;
    bool      m_11F1;                   // +0x11F1
    char      pad11F2[0x134C - 0x11F2];
    int       m_134C;                   // +0x134C (CRaceProgress::state)
    char      pad1350[0x1598 - 0x1350];
    float     m_1598;                   // +0x1598
    char      pad159C[0x16BC - 0x159C];
    CAiRacer *m_16BC;                   // +0x16BC
    float     m_16C0;                   // +0x16C0
    char      pad16C4[0x190C - 0x16C4];
    float     m_190C;                   // +0x190C
    char      pad1910[0x1920 - 0x1910];
    int       m_1920;                   // +0x1920 (CRaceProgress::kind)
    char      pad1924[0x2188 - 0x1924];
    bool      m_2188;                   // +0x2188
    bool      m_2189;                   // +0x2189
    char      pad218A[0x2190 - 0x218A];
    int       m_2190;                   // +0x2190
    char      pad2194[0x23C0 - 0x2194];
    float     m_23C0;                   // +0x23C0 steering angle (degrees)
    float     m_23C4;                   // +0x23C4 target speed minus own speed (m/s)
    char      pad23C8[0x23F8 - 0x23C8];
    int       m_23F8;                   // +0x23F8 (0, 1, 2)
    char      pad23FC[0x2413 - 0x23FC];
    bool      m_2413;                   // +0x2413
    bool      m_2414;                   // +0x2414
    bool      m_2415;                   // +0x2415
    char      pad2416[0x2419 - 0x2416];
    bool      m_2419;                   // +0x2419
};
// The racer's CRaceProgress (racer+0x10D0) as 0x105340 reads it in the non-mode-2 arm.
struct CAiProgress
{
    char      pad00[0x0C];
    float     m_time;                   // +0x0C
    char      pad10[0xC8 - 0x10];
    CAiRacer *m_C8;                     // +0xC8 the racer it belongs to
    char      padCC[0x5EC - 0xCC];
    CAiRacer *m_5EC;                    // +0x5EC the racer last met
    float     m_5F0;                    // +0x5F0 time of that meeting (-1 = none)
};
// CRaceProgress::TimeSinceMarkA's body (0x198190), expanded in line by 0x105340: the mark at +0x1598 of the
// progress's racer is less than `window` seconds old (negative = unset).
static __forceinline bool MarkedWithin(const CAiProgress *p, float window)
{
    if (0.0f > p->m_C8->m_1598)
        return false;
    if (p->m_C8->m_10DC > window + p->m_C8->m_1598)
        return false;
    return true;
}
// The racer last met, if the meeting is less than `window` seconds old.
static __forceinline CAiRacer *MetWithin(const CAiProgress *p, float window)
{
    if (p->m_5F0 == -1.0f)
        return 0;
    if (p->m_time > window + p->m_5F0)
        return 0;
    return p->m_5EC;
}
// The car as 0x105340 reads it (beyond CCarFields).
struct CAiCar
{
    char      pad0000[0xBC];
    float     m_BC;                     // +0xBC
    char      padC0[0x13E4 - 0xC0];
    float     m_13E4;                   // +0x13E4
    char      pad13E8[0x13F4 - 0x13E8];
    CAiRacer *m_13F4;                   // +0x13F4
    char      pad13F8[0x13FC - 0x13F8];
    unsigned char m_13FC;               // +0x13FC
    char      pad13FD[3];
    float     m_1400;                   // +0x1400
    float     m_1404;                   // +0x1404
    float     m_1408;                   // +0x1408
    char      pad140C[0x1414 - 0x140C];
    float     m_1414;                   // +0x1414
    char      pad1418[0x1470 - 0x1418];
    float     m_1470;                   // +0x1470
    char      pad1474[0x149C - 0x1474];
    float     m_149C;                   // +0x149C
    float     m_14A0;                   // +0x14A0
    int       m_14A4;                   // +0x14A4
    char      pad14A8[0x14C8 - 0x14A8];
    int       m_14C8;                   // +0x14C8 gear
    char      pad14CC[0x1524 - 0x14CC];
    int       m_1524;                   // +0x1524
    char      pad1528[0x1534 - 0x1528];
    float     m_1534;                   // +0x1534
    char      pad1538[0x1552 - 0x1538];
    bool      m_1552;                   // +0x1552
    char      pad1553[0x1568 - 0x1553];
    CAiRacer *m_1568;                   // +0x1568
    float     m_156C;                   // +0x156C
    char      pad1570[0x1574 - 0x1570];
    float     m_1574;                   // +0x1574
    float     m_1578;                   // +0x1578
    float     m_157C;                   // +0x157C
};
extern float g_41A4AC;                  // 0x0041A4AC (.data, 0.5)

static __forceinline void Countdown105340(CPlayerCar *self, CAiCar *c)
{
        c->m_157C -= g_frameTime;
        if (c->m_157C <= 0.0f) {
            c->m_157C = 0.0f;
            if (g_k3A69C4 > c->m_BC) {
                c->m_157C = -1.0f;
                c->m_14C8 = 1;
                c->m_14A4 = 1;
                c->m_14A0 = 0.35f;
                c->m_1414 = 0.0f;
                c->m_1400 = 0.0f;
                c->m_1404 = 0.0f;
                return;
            }
            self->Func_104CA0(1.0f);
            c->m_1552 = true;
            return;
        }
        c->m_1414 = 0.0f;
        c->m_1400 = 0.0f;
        c->m_1404 = 1.0f;
        float d = ClampedDotR(*(CVec4 *)self->m_matrix, *(CVec4 *)((char *)c->m_13F4 + 0x18E0));
        if (-0.1f > d)
            c->m_1408 = -1.0f;
        else
            c->m_1408 = d > g_k3A69C4 ? 1.0f : 0.0f;
        return;
}

// FUNCTION: 0x00105340 (h1e 120 -> MATCH: (1) the near-racer tests are two inlined CRaceProgress
// members (TimeSinceMarkA 0x198190's body and a last-met getter) that reach the racer through the progress back
// pointer +0xC8: the two arms' opponent loads are then different trees and VC no longer hoists them above the mode
// test (92); (2) the pedal arms written out per arm, no shared labels: VC lays the arms out and merges the tails as
// the game does (71); (3) `else ramp = 1.0f` instead of an initialiser (65); (4) the sign union MATCH_VOLATILE (58);
// (5) the spelling of the two arms' last-met tests (13); (6) matching: the five redundant parentheses in the body
// (`revving`, the 5 mph test, `ramp`, the g_5A3A10 test, the 13.4112f test) decide which operand of the two
// `+0x5F0 + window` sums is loaded first; without them 13, with other subsets 0 / 2 / 13 / 55 / 60.
// esc441: the ClampedDotR stand-in must be opaque: the game re-loads 0/1/-1 after that call)
// Steering and throttle/brake for the AI-driven car (this=EDI; called from Func_104D30 when the racer's mode is 1): a
// reverse/recover countdown (+0x157C), a standstill detector (+0x1578), the steering from the driver's angle
// (drift lock when drifting) and the pedals from the speed difference to the target, with the ramp timer at +0x1574.
void CPlayerCar::Func_105340()
{
    CPlayerCar *self = this;
    CAiCar *c = (CAiCar *)this;
    CAiRacer *drv = c->m_1568;
    bool drifting = drv->m_2190 != 0 && drv->m_2189;
    bool revving = c->m_1470 <= (c->m_149C * 9.549296f);
    if (c->m_157C != -1.0f) {
        Countdown105340(this, c);
        return;
    }
    if (!(krLowThrottle > drv->m_190C) || !(drv->m_23C4 > 0.0f) || !((c->m_BC * 2.2369363f) < 5.0f)) {
        c->m_1578 = -1.0f;
    } else if (c->m_1578 == -1.0f) {
        c->m_1578 = 1.0f;
    } else {
        c->m_1578 -= g_frameTime;
        if (c->m_1578 <= 0.0f) {
            c->m_157C = 2.0f;
            c->m_1578 = -1.0f;
            c->m_14C8 = -1;
            c->m_14A4 = 1;
            c->m_14A0 = 0.35f;
            c->m_1414 = 0.0f;
            c->m_1400 = 0.0f;
            c->m_1404 = 0.0f;
            c->m_1408 = 0.0f;
            return;
        }
    }
    float lock;
    if (drv->m_2188 && (drv->m_2413 || drv->m_2414))
        lock = drv->m_23C0 * g_aiTuning.m_driftMaxLock180XDegrees;
    else
        lock = drv->m_23C0 * g_aiTuning.m_maxLock180XDegrees;
    float steer = ClampF(lock * -0.0055555557f, -1.0f, 1.0f);
    drv = c->m_1568;
    CAiRacer *r = c->m_13F4;
    if (drv->m_23F8 != 2) {
        CAiProgress *p = (CAiProgress *)((char *)r + 0x10D0);
        CAiRacer *met;
        if (MarkedWithin(p, c->m_13E4) && (met = MetWithin(p, c->m_13E4)) != 0 && met->m_1920 == 0) {
            c->m_1534 = 0.05f;
            switch (drv->m_23F8) {
            case 0:
                if (((CRaceProgress *)p)->TimeSinceMarkA(c->m_13E4 * g_41A4AC)) {
                    steer = c->m_1408;
                } else {
                    // MATCH_VOLATILE: only form found that loads the sign back into its own register (the
                    // game's `movss xmm1,[sign]; subss xmm0,xmm1`), as in ai_003.cpp 0x169E80 / 0x16A4E0
                    MATCH_VOLATILE union { float f; unsigned u; } sign;
                    sign.f = steer;
                    sign.u = (sign.u & 0xBF800000u) | 0x3F800000u;
                    steer = 0.0f - sign.f;
                }
                break;
            case 1:
                steer = c->m_1408;
                break;
            }
        }
    } else {
        CAiProgress *p = (CAiProgress *)((char *)r + 0x10D0);
        if (MarkedWithin(p, c->m_13E4) && p->m_5F0 != -1.0f && !(p->m_time > p->m_5F0 + c->m_13E4) &&
            p->m_5EC && p->m_5EC->m_1920 == 0)
            c->m_1534 = g_k3A69C4;
    }
    c->m_1408 = steer;
    if (drv->m_2188) {
        if (drv->m_2413) {
            if (drv->m_2415) {
                c->m_1524 = 2;
                c->m_1408 = 1.0f;
            }
        } else if (drv->m_2414 && drv->m_2415) {
            c->m_1524 = 1;
            c->m_1408 = -1.0f;
        }
        float diff = drv->m_23C4 - c->m_BC;
        if (diff > 1.0f) {
            c->m_1404 = 0.0f;
            c->m_1414 = 1.0f;
            c->m_1400 = 1.0f;
            goto ramp;
        }
        if ((0.0f - krBigMinSpeed) > diff)
            goto reverse;
        c->m_1404 = 0.0f;
        if (!revving) {
            c->m_1414 = 0.0f;
            c->m_1400 = 0.0f;
        } else {
            c->m_1414 = 1.0f;
            c->m_1400 = 1.0f;
        }
        goto ramp;
    } else {
        int st = c->m_1524;
        if (st != 2 && st != 1)
            c->m_1524 = 4;
        float diff = drv->m_23C4 - c->m_BC;
        if (diff > 1.0f) {
            c->m_1414 = 1.0f;
            if (r->m_134C == 0)
                goto ramp;
            c->m_1404 = 0.0f;
            c->m_1400 = 1.0f;
            goto ramp;
        }
        if (!drifting && 0.0f - krSlideSpeed > diff)
            goto reverse;
        if (!revving) {
            c->m_1414 = 0.0f;
            c->m_1400 = 0.0f;
            c->m_1404 = 0.0f;
        } else {
            c->m_1404 = 0.0f;
            c->m_1414 = 1.0f;
            c->m_1400 = 1.0f;
        }
        goto ramp;
    }
reverse:
    self->Func_104CA0(1.0f);
    drv = c->m_1568;
    if (8.9408f > drv->m_23C4)
        c->m_1552 = true;
tail:
    if (drv->m_11EE && !drv->m_11F1)
        drv->m_11EF = true;
done:
    drv = c->m_1568;
    if (drv->m_11EE) {
        c->m_13FC = 4;
        c->m_1404 = 0.0f;
        return;
    }
    c->m_13FC = 0;
    return;
ramp:
    {
        float ramp;
        if (c->m_1574 > g_worldTime)
            ramp = 1.0f - ((c->m_1574 - g_worldTime) * 0.5f);
        else
            ramp = 1.0f;
        if (c->m_1400 != c->m_156C) {
            if ((c->m_1400 == 1.0f) && (13.4112f > c->m_BC))
                c->m_1574 = -1.0f;
            else
                c->m_1574 = ramp * krBrakeRampTime + g_worldTime;
            ramp = 1.0f - ramp;
        }
        c->m_156C = c->m_1400;
        if (c->m_1400 == 1.0f) {
            c->m_1400 = ramp;
            c->m_1414 = ramp;
        } else {
            c->m_1400 = 1.0f - ramp;
            c->m_1414 = 1.0f - ramp;
        }
    }
    if (drv->m_2419 && c->m_14C8 > 0) {
        if (!drv->m_11EE)
            ((CBoostBar *)((char *)drv + 0x119C))->TryStart((CCarEntity *)self);
        goto done;
    }
    goto tail;
}

// What 0x105AA0 reads of the car beyond CCarFields.
struct CCarAimView
{
    char     pad0000[0x9F0];
    float    m_9F0;                     // +0x9F0 (the gearbox's y argument)
    char     pad9F4[0x1448 - 0x9F4];
    CGearbox m_gearbox;                 // +0x1448
};
// What it writes: the same block 0x1204C0 resets.
struct CCarAimState
{
    char     pad0000[0x148C];
    float    m_148C;                    // +0x148C
    float    m_1490;                    // +0x1490
    char     pad1494[0x149C - 0x1494];
    float    m_149C;                    // +0x149C
    float    m_14A0;                    // +0x14A0
    int      m_14A4;                    // +0x14A4
    char     pad14A8[0x14C8 - 0x14A8];
    int      m_gear;                    // +0x14C8
    char     pad14CC[0x14D0 - 0x14CC];
    float    m_14D0;                    // +0x14D0
    float    m_14D4;                    // +0x14D4
};
struct CCarDriverSpeed { char pad0000[0x23D8]; float m_23D8; };   // the object at +0x1568

// FUNCTION: 0x00105aa0
void CPlayerCar::Func_105AA0()
{
    CCarAimState *a = (CCarAimState *)this;
    CCarAimView *g = (CCarAimView *)this;
    if (!Func_125D70((CCarView *)this, true, 30.0f))
        return;
    float speed = ((CCarDriverSpeed *)((CCarSlotState *)this)->m_racer)->m_23D8;
    CVec4 dir;
    dir = *(CVec4 *)&m_B0;
    if (LengthSq(dir) < kVec4ZeroLenSq)
        dir = m_matrix->row[2];
    else
        dir.Normalise();
    dir *= speed;
    ((CVehicle *)this)->SetVelocityRatios(dir);
    a->m_149C = (a->m_1490 + a->m_148C) * 0.5f;
    a->m_gear = g->m_gearbox.Select(a->m_149C, 0.0f, m_BC, g->m_9F0);
    a->m_14D0 = -1.0f;
    a->m_14D4 = 1.0f;
    a->m_14A0 = -1.0f;
    a->m_14A4 = 0;
}
// 0x105FC0's result record (the stack block it fills).
struct CNearResult { float a; float b; bool x; bool y; bool z; };
void __stdcall Func_105FC0(CPlayerCar *car, CNearResult *out, CRacer *nearest, float best);

// What 0x105BD0 reads and writes of the car (this) and of the driver object at +0x1568.
struct CNearCarView
{
    char         pad0000[0x216];
    signed char  m_216;                 // +0x216 section index of the slot car being followed (0xFF = none)
    char         pad217[0x1534 - 0x217];
    float        m_1534;                // +0x1534
    char         pad1538[0x1550 - 0x1538];
    bool         m_1550;                // +0x1550
    char         pad1551[2];
    bool         m_1553;                // +0x1553
    char         pad1554[4];
    int          m_1558;                // +0x1558
    float        m_155C;                // +0x155C
    float        m_1560[2];             // +0x1560 squared distance of each local racer
    struct CNearDriverView *m_1568;     // +0x1568
};
struct CNearDriverView
{
    char         pad0000[0x1688];
    bool         m_1688;                // +0x1688
    char         pad1689[0x1920 - 0x1689];
    int          m_1920;                // +0x1920
    char         pad1924[0x19BC - 0x1924];
    signed char  m_19BC;                // +0x19BC
    char         pad19BD[0x1B93 - 0x19BD];
    bool         m_1B93;                // +0x1B93
    char         pad1B94[0x2100 - 0x1B94];
    float        m_2100;                // +0x2100
    char         pad2104[0x2198 - 0x2104];
    bool         m_2198;                // +0x2198
    char         pad2199[0x245D - 0x2199];
    bool         m_245D;                // +0x245D
    char         pad245E[0x27D9 - 0x245E];
    bool         m_27D9;                // +0x27D9
};
struct CNearSlotCarView { char pad0000[0x4ACC]; int m_4ACC; };      // +0x4ACC section of the slot car

// Picks the local racer nearest to the followed car (and its section), then derives the follow/blend flags and the
// 0x1534 ramp from 0x105FC0's result.
// The nearest local racer (squared distance into m_1560 per racer) that is inside a world stream.
// esc437: best and nearest are the caller's locals, updated through the pointers (the game keeps both in
// their stack slots, initialised at entry: [esp+4] = FLT_MAX, [esp+0x10] = 0).
static __forceinline void NearestRacer(CPlayerCar *car, CNearCarView *s, float *best, CRacer **nearest, int &i)
{
    s->m_1558 = 0;
    s->m_155C = 1.0f;
    for (i = 0; i < g_raceState.numLocal; i++) {
        CRacer *r = &g_raceState.racerPool[i];
        const CMatrix *m = car->m_matrix;
        CVec4 p;
        p = ((CB3PlayerCar *)r)->Slot5();
        CVec4 d = Vec4Sub(p, m->row[3]);
        float d2 = LengthSq(d);
        s->m_1560[i] = d2;
        if (WorldSectionAt(&g_worldStreams[i], &car->m_matrix->row[3]) != -1 && d2 < *best) {
            *nearest = r;
            *best = d2;
        }
    }
}
// The nearest local racer, the section of its slot car (0xFF = no racer) and the grades of its distance in *out.
static __forceinline void FollowNearest(CPlayerCar *car, CNearCarView *s, CNearResult *out, float *best, CRacer **nearest, int &i)
{
    NearestRacer(car, s, best, nearest, i);
    if (*nearest) {
        int sec = ((CNearSlotCarView *)g_slotCars[((CNearDriverView *)*nearest)->m_19BC].car)->m_4ACC;
        car->m_217 = (signed char)sec;
        s->m_216 = (signed char)WorldSectionAt(&g_worldStreams[(signed char)sec], &car->m_matrix->row[3]);
    } else {
        s->m_216 = (signed char)0xFF;
    }
    Func_105FC0(car, out, *nearest, *best);
}
// n4x 51 -> 0: `out` used in place behind the join (no a / b / x / z locals: copies of its members exchange the registers of z and the zero),
// the two "off" tests in one `||`, and `s->m_1568->m_2198 = out.a != 1.0f`. The three belong together: with the locals that store costs
// 104-111. Kept from earlier rounds: one counter for both loops, the same block in both arms, `CRacer *r` in the loop
// (docs/research/batches/n4x.md).
// FUNCTION: 0x00105bd0
void CPlayerCar::Func_105BD0()
{
    CNearCarView *s = (CNearCarView *)this;
    CNearResult out;
    float best = FLT_MAX;
    CRacer *nearest = 0;
    int i;                              // one counter for both racer loops (the game keeps both in [esp+0x14])
    out.a = 0.0f;
    out.b = 0.0f;
    out.x = false;
    out.y = false;
    out.z = false;
    if (s->m_1568->m_1920 == 0) {
        if (s->m_1568->m_27D9) {
            FollowNearest(this, s, &out, &best, &nearest, i);
        } else {
            out.x = true;
            out.y = true;
            out.z = true;
            out.a = 1.0f;
            out.b = 1.0f;
        }
    } else {
        FollowNearest(this, s, &out, &best, &nearest, i);
    }
    if (s->m_1568->m_1688)
        out.z = true;
    else if (s->m_1568->m_245D || !s->m_1568->m_1B93)
        out.z = false;
    s->m_1568->m_245D = false;
    if (out.x) {
        s->m_1568->m_2100 = 1.0f - out.a;
        s->m_1568->m_2198 = out.a != 1.0f;
        s->m_1534 = out.b * 0.97f + 0.03f;
    } else {
        s->m_1568->m_2100 = 0.0f;
        s->m_1568->m_2198 = true;
        s->m_1534 = 0.03f;
    }
    if (s->m_1568->m_1688)
        s->m_1534 = 0.03f;
    if (!out.y)
        m_flags1353 |= 2;
    if (s->m_1553 && out.x)
        s->m_1553 = false;
    else if (!out.z)
        m_flags1353 |= 0x18;
    if (s->m_1550 != out.x) {
        if (out.x)
            Func_106290();
        else
            Func_106150();
    }
}

// What 0x106370 reads of the racer record the car follows.
struct CFollowRacerView
{
    char         pad0000[0x1920];
    int          m_1920;                // +0x1920
    char         pad1924[0x19BC - 0x1924];
    signed char  m_19BC;                // +0x19BC local slot
    char         pad19BD[0x27D0 - 0x19BD];
    signed char  m_27D0;                // +0x27D0
};
struct CFollowState
{
    char         pad0000[0x153E];
    bool         m_153E;                // +0x153E
    char         pad153F[0x1554 - 0x153F];
    signed char  m_1554;                // +0x1554 slot of the racer being followed
    char         pad1555[3];
    int          m_1558;                // +0x1558 2 = ahead of it, 3 = behind (1 = no racer)
    float        m_155C;                // +0x155C
    float        m_1560[2];             // +0x1560
    CRacer      *m_1568;                // +0x1568
};

// 0x1942F0 CRaceProgress::RacerAhead (game/racers.h; score.cpp; this=EDI, y=ESI)
// The near-racer ranges when this car's racer is behind: .data floats that are 0 in the image and hold 140^2 / 125^2
// at run time (round 46 dump); the ahead case uses the same values as .rdata literals (0x39A850/0x39A854).
static const float kNearBands[5] = { 0.0f, 0.1f, 0.4f, 0.5f, 1.0f };    // 0x0039A85C

// FUNCTION: 0x00105fc0
// Grades the squared distance to the nearest local racer against a range (140^2 or 125^2 by +0x1550): out->x when
// inside it, out->a the ramp across the outer band (0.5-1.0 of the range), out->y inside 0.4, out->b/out->z the ramp
// across 0.1-0.4. Stack: car, result; racer in EAX, distance in XMM1, ret 8.
void __stdcall Func_105FC0(CPlayerCar *car, CNearResult *out, CRacer *nearest, float best)
{
    CONV_STACK(car);
    CNearCarView *s = (CNearCarView *)car;
    if (!nearest || s->m_216 == (signed char)0xFF)
        return;
    float range;
    if (((CRaceProgress *)((char *)s->m_1568 + 0x10D0))->RacerAhead((CRaceProgress *)((char *)nearest + 0x10D0)))
        range = s->m_1550 ? krNearRangeLongSq : krNearRangeShortSq;
    else
        range = s->m_1550 ? krBehindLongSq : krFollowCloseSq;
    if (best > range)
        return;
    out->x = true;
    float d[6];
    int i = 5;
    int band = i;
    do {                                // the first compare reads d[5], never written: any band >= 4 is the same
        i--;
        d[i] = kNearBands[i] * range;
        if (d[i + 1] >= best)
            band = i;
    } while (i != 0);
    if (band <= 3)
        out->a = 1.0f - ClampF((best - d[3]) / (d[4] - d[3]), 0.0f, 1.0f);
    if (band <= 2)
        out->y = true;
    if (band <= 1) {
        out->b = 1.0f - ClampF((best - d[1]) / (d[2] - d[1]), 0.0f, 1.0f);
        out->z = out->b > 0.0f;
    }
}

// 0x0064AE18, stride 0x3C: per racer slot timers (hud/countdownwidget.h has the full view).
struct CRacerTimerRec { float timeLeft; char pad04[0x3C - 4]; };
#define g_racerTimers IN_OBJECT(g_world, 0x3c418, CRacerTimerRec (*)[])  // 0x0064AE18

void __stdcall Func_114D10(CEntityTable *table, int index);     // 0x00114D10 (surfaces.cpp)

// The game-mode object at g_session+0x1B8; only slot 44 (+0xB0) is called here.
struct CSessionModeV44
{
    virtual void S00(); virtual void S01(); virtual void S02(); virtual void S03();
    virtual void S04(); virtual void S05(); virtual void S06(); virtual void S07();
    virtual void S08(); virtual void S09(); virtual void S10(); virtual void S11();
    virtual void S12(); virtual void S13(); virtual void S14(); virtual void S15();
    virtual void S16(); virtual void S17(); virtual void S18(); virtual void S19();
    virtual void S20(); virtual void S21(); virtual void S22(); virtual void S23();
    virtual void S24(); virtual void S25(); virtual void S26(); virtual void S27();
    virtual void S28(); virtual void S29(); virtual void S30(); virtual void S31();
    virtual void S32(); virtual void S33(); virtual void S34(); virtual void S35();
    virtual void S36(); virtual void S37(); virtual void S38(); virtual void S39();
    virtual void S40(); virtual void S41(); virtual void S42(); virtual void S43();
    virtual bool Slot44();
};
// What 0x106150 reads and clears of the racer record.
struct CResetRacer
{
    char   pad0000[0x19BC];
    signed char m_19BC;                 // +0x19BC local slot
    char   pad19BD[0x19C0 - 0x19BD];
    CVec4  m_19C0;                      // +0x19C0
    CVec4  m_19D0;                      // +0x19D0
};
struct CResetCar
{
    char          pad0000[0x210];
    char          m_210;                // +0x210 timer valid
    char          pad211[0x218 - 0x211];
    signed char   m_218;                // +0x218 racer slot
    char          pad219[0x1550 - 0x219];
    bool          m_1550;               // +0x1550
    char          pad1551[0x1568 - 0x1551];
    CResetRacer  *m_racer;              // +0x1568
};

// FUNCTION: 0x00106150
// sv80_08: ZeroForcesV, an `int slot` copy of m_218 and an __m128 zero with .v stores. esc138: the flags
// read-modify-write goes through a pointer local, which keeps the second `m_212 = 0` after it (as a
// member store it was hoisted above the `or`).
void CPlayerCar::Func_106150()
{
    CResetCar *c = (CResetCar *)this;
    CVtCar *v = (CVtCar *)this;
    c->m_1550 = false;
    if (c->m_210) {
        int slot = c->m_218;
        g_racerTimers[slot].timeLeft = -1.0f;
        Func_114D10((CEntityTable *)&g_carMgr, slot);
    } else if (((CSessionModeV44 *)*(void **)((char *)g_session + 0x1B8))->Slot44()) {
        ((CEntityTable *)&g_carMgr)->ResetRacerSlot(c->m_racer->m_19BC);
    }
    ZeroForcesV();
    m_1160 = 0;
    m_198 = 0;
    m_212 = 0;
    m_211 = 0;
    for (int i = 0; i < m_numWheels; i++) {
        m_wheels[i].m_63 = 0;
        m_wheels[i].m_60 = 0;
        m_wheels[i].m_28 = 0;
    }
    CVec4 *p160 = &v->m_160;
    unsigned char *flags = &m_flags1353;
    *flags |= 0x1F;
    m_212 = 0;
    __m128 z = _mm_setzero_ps();
    memset(p160, 0, 0x60);
    v->m_190 = 0;
    v->m_198 = 0;
    m_1524 = 0;
    v->m_170.v = z;
    v->m_194 = 0.0f;
    CResetRacer *r = c->m_racer;
    p160->v = z;
    r->m_19C0.v = z;
    r->m_19D0.v = z;
}

// FUNCTION: 0x00106290
// esc136: the forces are zeroed through CPlayerCar::ZeroForcesV (stores through the derived `this`); with
// the base-class CCarFields::ZeroForces the 0x11F890 pushes were interleaved with the movaps (14).
void CPlayerCar::Func_106290()
{
    CCarSlotState *s = (CCarSlotState *)this;
    CRacerLink *racer = (CRacerLink *)m_racer;
    if (racer->m_route && (racer->m_route->table->entries[racer->m_routeIndex * 10 + 3] & 7) == 5) {
        CB3AICar::Func_1709F0((CB3AICar *)s->m_racer, *((bool *)&g_raceState + 0x16));   // esc199: byte at 0x73A19A (CRaceState +0x16)
        return;
    }
    CDriverView *d = (CDriverView *)s->m_racer;
    float t;
    if (d->m_1BFC == 0 && d->m_1BF8 == 1)
        t = d->m_23D0;
    else
        t = m_BC;
    SetCarMatrix((CVtCar *)this, m_matrix);
    ZeroForcesV();
    if (Func_11F890(0, 0)) {
        Func_1204C0(t);
        s->m_1550 = true;
    }
}

// FUNCTION: 0x00106370
// IsAhead 0x194200 is called as the member form (this=EDX = our progress, b=ECX): the
// __fastcall RaceProgressAhead(b, a) view schedules the argument set-up differently.
void CPlayerCar::Func_106370()
{
    CFollowState *f = (CFollowState *)this;
    CFollowRacerView *r = (CFollowRacerView *)m_racer;
    if (r->m_1920 == 0) {
        f->m_1558 = 1;
        f->m_155C = 0.0f;
        f->m_1554 = r->m_27D0;
        f->m_153E = false;
        return;
    }
    if (g_raceState.numLocal == 1)
        f->m_1554 = 0;
    else
        f->m_1554 = r->m_19BC % 2;
    CRacer *other = g_raceState.numLocal ? &g_raceState.racerPool[f->m_1554] : 0;
    if (f->m_1568->progress.IsAheadOf(&other->progress))
        f->m_1558 = 2;
    else
        f->m_1558 = 3;
    f->m_155C = (f->m_1560[f->m_1554] - krNearRangeInnerSq) * 5.5555556e-5f;
    f->m_155C = ClampF(f->m_155C, 0.0f, 1.0f);
    f->m_153E = f->m_1558 == 3;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
float g_41A4AC = 0.5f;                                   // 0x0041A4AC
float g_slotValue[7];                                    // 0x00478934
CSlotRecord g_slotRec[6];                                // 0x00478950
int g_slotFlagA[6];                                      // 0x004789F8
CRandom g_slotRand;                                      // 0x00478A10
int g_slotFlagB[6];                                      // 0x00478A18
// ==== end of data ====
