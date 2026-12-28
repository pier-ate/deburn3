// The crash recorder: from the start of a crash it watches the car (turns, slides, time in the air, cars hit), keeps the
// last 16 things that happened for the HUD, and at the end names the whole crash with one score event. In front of it the
// texts of the score messages.
#define OWN_g_textBank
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
#include "fx/fxtypes.h"
#include "core/rdataconst.h"
#include "score/scoremessage.h"
#include "cg1/wstring.h"
#include "hud/strikeout.h"
#include "core/conv.h"
#include "core/maths.h"
#include "ai/airoad.h"
#include "world/entitymgr.h"
#include "game/racers.h"
#include "audio/sound3d.h"
#include "race/flowrecord.h"

// The recorder is the object at racer+0x2480. FxBeginResult starts it at a crash; 0x17AF50 runs each frame while +0x11A is
// set and appends 0x10-byte records to the 16-entry ring at +0x00, which HudDrawCrashComboLine 0x4E450 reads through NextEntry.
#include "core/matrix.h"
#include <string.h>
#include "score/combo.h"
#include "core/inobject.h"
#include "core/defs.h"
#include "vehicle/carentity.h"
#include "physics/cardamage.h"          // SCarDamage
#include "vehicle/poolcar.h"
#include "camera/cartables.h"
#include "core/textbank.h"
#include <stdio.h>

// The file's own constants, in the game's order.
const float krCrashFxValueA    = 0.2f;
const float krCrashFxNearAngle = 40.0f;
const float krCrashFxValue10   = 10.0f;
const float krCrashFxHoldTime  = 2.0f;
const float krCrashFxValueB    = 0.2f;
const float krCrashFxValue15   = 15.0f;
const float krCrashFxSideAngle = 50.0f;
const float krCrashFxValue35   = 3.5f;
extern const CScoreMessageType g_scoreMessageTypes[30] = { // 0x003A2F70
    { { 1833, 0 } }, { { 1834, 0 } }, { { 1835, 0 } }, { { 1836, 0 } }, { { 1837, 0 } }, { { 1838, 1, 2246, 2249 } },
    { { 1839, 1, 2247, 2250 } }, { { 1840, 1, 2248, 2251 } }, { { 1841, 3, 0 } }, { { 1842, 3, 0 } }, { { 1843, 3, 0 } },
    { { 1844, 3, 0 } }, { { 1845, 3, 0 } }, { { 1846, 3, 0 } }, { { 1847, 4, 0 } }, { { 1848, 4, 0 } }, { { 1849, 4, 0 } },
    { { 1850, 4, 0 } }, { { 1851, 4, 0 } }, { { 1852, 0 } }, { { 1853, 0 } }, { { 1854, 0 } }, { { 1855, 0 } }, { { 1856, 0 } },
    { { 1857, 0 } }, { { 1858, 8, 0 } }, { { 1859, 0 } }, { { 1860, 0 } }, { { 1861, 0 } }, { { 1862, 0 } },
};

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants476(float r) { return r * krCrashFxValueA + r * krCrashFxValue10 + r * krCrashFxValueB + r * krCrashFxValue15 + r * krCrashFxValue35; }

// ---- The texts of the score messages (score/scoremessage.h) ----
extern int g_language;                 // 0x0045B9BC

// Traffic vehicles' ids, by traffic index (CCarEntity +0x242A).
#define g_trafficCarIds IN_OBJECT(g_world, 0x39170, CgsID (*)[])  // 0x00647B70
extern const int g_trafficNameText[];   // 0x003A08D0 text ids of the traffic models

enum { TEXT_RACER_CAR = 0x8C5, TEXT_UNKNOWN_CAR = 0x797 };

// FUNCTION: 0x0017a6b0
// The text id naming a car: racers' cars share one, traffic by model.
int CarNameText(const CCarEntity *car)
{
    if (car) {
        switch (car->m_driverKind) {
        case 1:
        case 2:
        case 3:
            return TEXT_RACER_CAR;
        case 4:
        case 5: {
            int i = FindTrafficIndex(g_trafficCarIds[((const CPoolCar *)car)->m_modelIndex]);
            if (i > -1)
                return g_trafficNameText[i];
            break;
        }
        }
    }
    return TEXT_UNKNOWN_CAR;
}

enum
{
    TEXT_UNIT_METRES = 0x7C4,
    TEXT_UNIT_FEET   = 0x7C5,
    TEXT_UNIT_7C6    = 0x7C6,           // "s", the seconds of a time in the air
};

// FUNCTION: 0x0017a720
// The text of a message with its amount: a distance (in feet for languages 0 and 1, else in metres), a number with one
// decimal, a count, or degrees (counts of 180).
void GetScoreMessageText(const CScoreMessage *msg, UTF16 *dst)
{
    const UTF16 *text;
    if (msg->type == 1)
        text = g_textBank->strings[CarNameText(msg->car)];
    else
        text = g_textBank->strings[g_scoreMessageTypes[msg->type].ids[0]];
    int flags = g_scoreMessageTypes[msg->type].ids[1];
    if (flags & SCOREMSG_DISTANCE) {
        const UTF16 *unit;
        float scale;
        if (g_language == 0 || g_language == 1) {
            unit = g_textBank->strings[TEXT_UNIT_FEET];
            scale = krMetresToFeet;
        } else {
            unit = g_textBank->strings[TEXT_UNIT_METRES];
            scale = 1.0f;
        }
        int value = (int)(msg->amount * scale);
        FormatIntUnit(&value, dst, text, &unit);
    } else if (flags & SCOREMSG_DECIMAL) {
        char buf[16];
        UTF16 wbuf[16];
        sprintf(buf, "%.1f", msg->amount);
        Utf8ToUnicode(buf, wbuf, 16);
        const UTF16 *unit = g_textBank->strings[TEXT_UNIT_7C6];
        FormatStrUnit(wbuf, dst, text, &unit);
    } else if (flags & SCOREMSG_COUNT) {
        if (flags & SCOREMSG_DEGREES) {
            int degrees = msg->count * 180;
            FormatInt(&degrees, dst, text);
        } else if (msg->count >= 2 && msg->count <= 3) {
            WStrCopy(dst, g_textBank->strings[g_scoreMessageTypes[msg->type].ids[msg->count]]);
        } else {
            FormatInt(&msg->count, dst, text);
        }
    } else {
        WStrCopy(dst, text);
    }
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
// ==== end of data ====

template <class T> static inline T &FxRawAt(void *base, int off) { return *(T *)((char *)base + off); }

struct CCarView;
struct CRaceResult;
bool __stdcall IsTouchingLevelSurface(CCarView *car, bool flag, float limit);   // 0x125D70 (traffic/carview.h)
void CalculateCrashDescription(char *fx);                                         // 0x17BBC0 (end-of-crash score event)

enum { kRacerCrashRecorder = 0x2480 };      // a racer's SFxObj (inside CRacer, game/racers.h)

static inline CFxRecord *FxNewRecord(char *fx) { return ((CFxSlot *)fx)->NewRecord(); }

// Adds one record. Must stay a helper: the arguments are read before the NewRecord call.
static inline void FxAddRecord(char *fx, int a, int b, int c, float d)
{
    CFxRecord *r = FxNewRecord(fx);
    r->a = a;
    r->b = b;
    r->c = c;
    r->d = d;
}

// copysign(1, x) as the original computes it: (bits & 0xBF800000) | 0x3F800000.
// ONLY-MATCHING: volatile, here and in FxSignsDiffer: all signs go through one stack slot, one after the other.
static inline float FxSignOne(float x)
{
    MATCH_VOLATILE union { float f; unsigned int u; } s;
    s.f = x;
    s.u = (s.u & 0xBF800000u) | 0x3F800000u;
    return s.f;
}

static inline bool FxSignsDiffer(float a, float b)
{
    MATCH_VOLATILE union { float f; unsigned int u; } s;
    s.f = a;
    s.u = (s.u & 0xBF800000u) | 0x3F800000u;
    float sa = s.f;
    s.f = b;
    s.u = (s.u & 0xBF800000u) | 0x3F800000u;
    return sa != s.f;
}

// ---- the recorder ----
struct CCarView;
bool __stdcall IsTouchingLevelSurface(CCarView *car, bool flag, float limit);   // 0x125D70 (traffic/carview.h)
void CalculateCrashDescription(char *fx);             // 0x17BBC0 (end-of-crash score event)

// FUNCTION: 0x0017a8b0
// Resets the crash-summary recorder: the 16-record ring (type 0x1F = empty), the counters, the
// timers (-1 = not started) and the per-axis/landing statistics.
void ResetCrashCombo(SFxObj *o)
{
    CFxRecord *ring = (CFxRecord *)o;
    for (int i = 0; i < 16; i++) {
        ring[i].b = 0x1F;
        ring[i].c = 0;
        ring[i].a = 0;
        ring[i].d = 0.0f;
    }
    o->m_startTime = -1.0f;
    o->m_endTime = -1.0f;
    o->m_count = 0;
    o->m_head = 0;
    o->m_tail = 0;
    o->m_hasNewRecord = false;
    o->m_endRequested = false;
    o->m_last = 0;
    o->m_slideRecord = 0;
    o->m_airRecord = 0;
    o->m_active = false;
    o->m_takenDown = 0;
    o->m_takedownResult = false;
    o->m_slideTestTime = 0.0f;
    o->m_otherModel = 0;
    o->m_startPos.v = _mm_setzero_ps();
    o->m_lastPos.v = _mm_setzero_ps();
    o->m_turn.v = _mm_setzero_ps();
    o->m_numHalfTurns = 0;
    o->m_backFlips = 0;
    o->m_orientation = 0;
    for (int i = 0; i < 3; i++) {
        o->m_160[i] = 0;
        o->m_halfTurns[i] = 0;
        o->m_allHalfTurns[i] = 0;
        o->m_turnTime[i] = 0.0f;
        o->m_turnAngle[i] = 0.0f;
    }
    o->m_spinsLying[0] = 0;
    o->m_spinsLying[1] = 0;
    o->m_spinsLying[2] = 0;
    o->m_spinsLying[3] = 0;
    o->m_spinsLying[4] = 0;
    o->m_spinsLying[5] = 0;
    o->m_spinsLying[6] = 0;
    o->m_onGround = false;
    o->m_landed = false;
    o->m_airborne = false;
    o->m_bestDropOrientation = 0;
    o->m_1F0 = 0;
    o->m_slideEnded = false;
    o->m_sliding = false;
    o->m_wreckRecorded = 0;
    o->m_1F4 = 0;
    o->m_slideOrientation = 0;
    o->m_airTime = 0.0f;
    o->m_groundTime = 0.0f;
    o->m_allAirTime = 0.0f;
    o->m_bestDrop = 0.0f;
    o->m_landingSpeed = 0.0f;
    o->m_slideStart.v = _mm_setzero_ps();
    for (int i = 0; i < 10; i++)
        (&o->m_slideLength)[i] = 0.0f;          // m_slideLength .. m_slideLying[6]
    o->m_readBackwards = 0;
    o->m_itemCount = 0;
    o->m_itemsLeft = 0;
    o->m_slotAll = 0;
    o->m_slotKind5 = 0;
    o->m_slotKind1 = 0;
    o->m_slotKind4 = 0;
    o->m_slotRacers = 0;
    o->m_readIndex = -1;
    for (int i = 0; i < 0x40; i++)
        o->m_items[i] = 0;
}

// FUNCTION: 0x0017aac0
// Goes through this frame's contacts and enters each car that touched a racer's car (type 2) in that racer's list.
void FxContactsAddAll()
{
    if (g_fxContactCount > 0) {
        SFxContact *c = g_fxContacts;
        int n = g_fxContactCount;
        do {
            SFxEnt **c3 = c->e;
            if (c->active) {
                if (((*c3)->type) == 2 || ((*c3)->type) == 0 || ((*c3)->type) == 1 || ((*c3)->type) == 4) {
                    unsigned char tb = c3[1]->type;
                    if (tb == 2 || tb == 0 || tb == 1 || tb == 4) {
                        CCarEntity *ob;
                        SFxEnt *c2 = c3[0];
                        CCarEntity *oa = (CCarEntity *)c2->owner;
                        ob = (CCarEntity *)c3[1]->owner;
                        if (c2->type == 2)
                            FxListAdd((CFxList *)((char *)oa->m_racer + kRacerCrashRecorder), (int) ob);
                        if (c->e[1]->type == 2)
                            FxListAdd((CFxList *)((char *)ob->m_racer + kRacerCrashRecorder), (int) oa);
                    }
                }
            }
            c++;
            n--;
        } while (n != 0);
    }
}

// FUNCTION: 0x0017ab50
void FxListAdd(CFxList *l, int v)
{
    if (l->m_enabled) {
        int n = l->m_count;
        if (n != 0x40) {
            for (int i = 0; i < l->m_count; i++) {
                if (l->m_items[i] == v)
                    return;
            }
            l->m_items[n] = v;
            l->m_count++;
            l->m_total++;
        }
    }
}

// FUNCTION: 0x0017abb0
// Starts the crash summary: reset, the car and its start position, the crash time;
// a first record of type 2, "Hit A Ramp", for a car that used a ramp (no slide is tested for the first 0.1 s); else one of
// type 0, "Into The Wall", when the result says so, and the id of the car hit, if any, at +0x12C.
void FxBeginResult(const CRaceResult *result, void *effect)
{
    char *fx = (char *)effect;
    SFxObj *o = (SFxObj *)fx;
    ResetCrashCombo(o);
    CRacer *owner = o->m_racer;
    // m_car must stay read through the field, not through a local.
    o->m_car = (SFxCar *)g_slotCars[(signed char)owner->progress.slot].car;
    o->m_endRequested = false;
    o->m_active = true;
    o->m_takenDown = owner->progress.takenDown;
    o->m_startTime = g_worldTime;
    o->m_startPos = o->m_car->m_matrix->row[3];
    o->m_lastPos = o->m_car->m_matrix->row[3];
    o->m_slideStart = o->m_car->m_matrix->row[3];
    o->m_slideOrientation = 1;
    o->m_takedownResult = false;
    o->m_otherModel = 0;
    if (o->m_car->m_usedRamp) {
        CFxRecord *r = FxNewRecord(fx);
        r->d = 0.0f;
        r->a = 0;
        r->b = 2;
        r->c = 0;
        o->m_slideTestTime = g_worldTime + 0.1f;   // 0x003A69C4; must stay a number
        return;
    }
    if (result) {
        const char *res = (const char *)result;
        if (res[0]) {
            o->m_takedownResult = true;
            CFxRecord *r = FxNewRecord(fx);
            r->a = 0;
            r->b = 0;
            r->c = 0;
            r->d = 0.0f;
        }
        char *other = *(char *const *)(res + 8);
        if (other)
            o->m_otherModel = FxRawAt<signed char>(other, 0x173);
    }
}

// FUNCTION: 0x0017ace0
// Counts the cars that share the owner's slot: all of them, the traffic by its kinds 1, 4 and 5, and the racers' cars.
void UpdateComboCollidingPairs(void *effect)
{
    SFxObj *fx = (SFxObj *)effect;
    SFxCar *owner = fx->m_car;
    if (owner == 0 || !fx->m_active)
        return;
    fx->m_slotAll = 0;
    fx->m_slotKind5 = 0;
    fx->m_slotKind1 = 0;
    fx->m_slotKind4 = 0;
    fx->m_slotRacers = 0;
    int slot = owner->m_slot;
    for (int i = 0; i < g_numFlowCars; i++) {
        SFxCar *c = (SFxCar *)g_flowCars[i];
        if (c != 0 && c->m_slot == slot) {
            fx->m_slotAll++;
            switch (c->m_trafficKind) {
            case 1:
                fx->m_slotKind1++;
                break;
            case 4:
                fx->m_slotKind4++;
                break;
            case 5:
                fx->m_slotKind5++;
                break;
            }
        }
    }
    for (int i = 0; i < g_raceState.numRacers; i++) {
        SFxCar *c = (SFxCar *)g_slotCars[i].car;
        if (c != 0 && c != owner && c->m_slot == slot) {
            fx->m_slotAll++;
            fx->m_slotKind1++;
            fx->m_slotRacers++;
        }
    }
}

// FUNCTION: 0x0017add0 ?NewRecord@CFxSlot@@QAEPAUCFxRecord@@XZ
// The next record of the ring. A full ring loses its oldest record.
CFxRecord *CFxSlot::NewRecord()
{
    SFxObj *o = (SFxObj *)this;
    CFxRecord *rec = (CFxRecord *)((char *)o + o->m_tail * 16);
    o->m_count++;
    o->m_tail = (o->m_tail + 1) % 16;
    if (o->m_tail == o->m_head)
        o->m_head = (o->m_head + 1) % 16;
    if (o->m_slideRecord == rec)
        o->m_slideRecord = 0;
    if (o->m_airRecord == rec)
        o->m_airRecord = 0;
    o->m_hasNewRecord = true;
    o->m_last = rec;
    return rec;
}

// FUNCTION: 0x0017ae50
// Reads the ring one record at a time, backwards when m_readBackwards is set; 0 at the end.
void *CFxSlot::NextEntry()
{
    if (!m_count)
        return 0;
    int cur = m_readIndex;
    char *entry = (char *)this + cur * 16;
    int next;
    if (m_readBackwards) {
        if (cur == (m_head + 15) % 16)
            return 0;
        next = cur + 15;
    } else {
        if (cur == m_tail)
            return 0;
        next = cur + 1;
    }
    m_readIndex = (short)(next % 16);
    return entry;
}

// FUNCTION: 0x0017aec0
// How a car lies, from the matrix it is called on: 1 on its wheels, 2 on its roof, 3 / 4 with its nose up / down,
// 5 / 6 on one side or the other, 0 between these.
int SFxObj::ClassifyOrientation()
{
    float a = AngleBetween(&g_vecUp, &m_axes[1]);
    if (a < krCrashFxNearAngle)
        return 1;
    if (a > 140.0f)
        return 2;
    a = AngleBetween(&g_vecUp, &m_axes[2]);
    if (a < krCrashFxNearAngle)
        return 3;
    if (a > 140.0f)
        return 4;
    a = AngleBetween(&g_vecUp, &m_axes[0]);
    if (a < krCrashFxNearAngle)
        return 6;
    if (a > 140.0f)
        return 5;
    return 0;
}
void UpdateComboSpins(char *fx);                // 0x17B0A0 (rolls/spins/flips counters)
void UpdateComboSkids(char *fx);                // 0x17B690 (slide distance)
void UpdateComboSpins(char *fx);
void FxTrackAir(char *fx);

// FUNCTION: 0x0017af50
// Per-frame step while the crash summary is active (+0x11A): classifies the car's orientation
// from its matrix (car+0x204), runs the trackers, adds records for the vehicles hit (FlushItems), "Exploded" (0x1B)
// once and a landing, and on +0x119 ends the summary. Keeps the car's position at +0x140.
void UpdateCrashCombo(char *fx)
{
    SFxObj *o = (SFxObj *)fx;
    o->m_orientation = ((SFxObj *)o->m_car->m_matrix)->ClassifyOrientation();
    FxTrackAir(fx);
    o->UpdateSlideState();
    UpdateComboSpins(fx);
    UpdateComboSkids(fx);
    o->FlushItems();
    o->UpdateAirTime();
    if ((o->m_car->m_damage->pending & 0x10) && !o->m_wreckRecorded) {
        CFxRecord *r = o->NewRecord();
        r->a = 0;
        r->b = 0x1B;
        r->c = 0;
        r->d = 0.0f;
        o->m_wreckRecorded = 1;
    }
    if (o->m_landed)
        ((CFxSlot *)fx)->AddLandingRecord();
    if (o->m_endRequested) {
        o->m_active = false;
        o->m_endTime = g_worldTime;
        CalculateCrashDescription(fx);
    }
    o->m_lastPos = o->m_car->m_matrix->row[3];
}

// FUNCTION: 0x0017b030 ?FlushItems@SFxObj@@QAEXXZ
// Adds a record (type 1) for each car hit since the last call, and one more (type 0x18) if the car carried a load.
void SFxObj::FlushItems()
{
    for (; m_itemsLeft != 0;) {
        SFxCar *car = m_items[m_itemCount - m_itemsLeft];
        CFxRecord *r = NewRecord();
        r->a = (int) car;
        r->b = 1;
        r->c = 0;
        if (car->m_damage->payload != 0) {
            r = NewRecord();
            r->a = 0;
            r->b = 0x18;
            r->c = 0;
            r->d = 0.0f;
        }
        m_itemsLeft--;
    }
}

// ONLY-MATCHING: a sum whose first operand is loaded first.
static __forceinline float FxSum(const float &a, const float &b)
{
    float sum = a;
    return sum + b;
}

// FUNCTION: 0x0017b0a0 ?UpdateComboSpins@@YAXPAD@Z
// Counts half turns about the car's own axes: the turn rate is added up per axis until it reaches pi. When the rate changes
// its sign, or the crash ends, the axis' count becomes a record: 0 end over end (6 front flip, 7 back flip), 1 spins
// (8 helicopter, 9 cartwheel, 0xD head spin), 2 rolls (5 barrel roll with the number of full ones; a half one: 3 rollover or
// 4 rightsided).
void UpdateComboSpins(char *fx)
{
    const float kPi = 3.1415927f;
    SFxObj *o = (SFxObj *)fx;
    CVec4 w;
    {
        // the turn rate in the car's own axes; must stay a block of its own
        SFxCar *car = o->m_car;
        CVec4 av = car->m_angVelocity;
        w.v = TransformDirection(car->m_invMatrix, av).v;
    }
    float *acc = o->m_turnAngle;
    bool forced = o->m_endRequested || o->m_itemsLeft > 0;
    bool flag[3];
    flag[0] = forced || FxSignsDiffer(w.x, o->m_turn.x);
    flag[1] = forced || FxSignsDiffer(w.y, o->m_turn.y);
    flag[2] = forced || FxSignsDiffer(w.z, o->m_turn.z);
    if (FxSignOne(w.x) > 0.01f)
        o->m_turnTime[0] = *(MATCH_VOLATILE float *)&g_frameTime + o->m_turnTime[0];   // ONLY-MATCHING: as the next
    if (FxSignOne(w.y) > 0.01f)
        o->m_turnTime[1] = *(MATCH_VOLATILE float *)&g_frameTime + o->m_turnTime[1];   // ONLY-MATCHING: volatile, so that the global is loaded first
    if (FxSignOne(w.z) > 0.01f)
        o->m_turnTime[2] += g_frameTime;
    int *cnt = o->m_halfTurns;          // must be declared here
    int i = 3;
    while (i--) {
        if (flag[i]) {
            // 0x00754B64, set at the first call (guard 0x00754B68)
            static float quarter = kPi * 0.25f;
            if (!(Abs(acc[i]) >= kPi - quarter))
                continue;
        } else if (acc[i] >= kPi) {
            acc[i] -= kPi;
        } else if (acc[i] <= -kPi) {
            acc[i] += kPi;
        } else {
            continue;
        }
        {   // both counters must be loaded before either store
            int c = o->m_halfTurns[i];
            int t = o->m_allHalfTurns[i];
            o->m_halfTurns[i] = c + 1;
            o->m_allHalfTurns[i] = t + 1;
        }
        o->m_numHalfTurns++;
        if (i == 1) {
            if (o->m_onGround)
                o->m_spinsLying[o->m_orientation]++;
        } else if (i == 0 && o->m_turn.x < 0.0f) {
            o->m_backFlips++;
        }
    }
    i = 3;
    while (i--) {
        if (!flag[i])
            continue;
        if (cnt[i] > 0) {
            switch (i) {
            case 0: {
                // prev and the count must be read before NewRecord
                float prev = o->m_turn.x;
                int c = cnt[0];
                CFxRecord *r = FxNewRecord(fx);
                r->d = 0.0f;
                r->c = c;
                r->a = 0;
                if (prev > 0.0f)            // must stay an if/else, not ?:
                    r->b = 6;
                else
                    r->b = 7;
                break;
            }
            case 1: {
                float ang = AngleBetween(&o->m_car->m_matrix->row[1], &g_vecUp);
                if (ang > krCrashFxSideAngle && ang > 130.0f)
                    FxAddRecord(fx, 0, 9, o->m_halfTurns[1], 0.0f);
                else if (o->m_airborne) {
                    if (o->m_orientation == 1 || o->m_orientation == 2)
                        FxAddRecord(fx, 0, 8, o->m_halfTurns[1], 0.0f);
                } else if (o->m_orientation == 2)
                    FxAddRecord(fx, 0, 0xD, o->m_halfTurns[1], 0.0f);
                break;
            }
            case 2: {
                int n = o->m_halfTurns[2];
                int half = n / 2;
                if (half > 0)
                    FxAddRecord(fx, 0, 5, half, 0.0f);
                else if (n & 1) {
                    int orientation = o->m_orientation;
                    if (orientation == 1)
                        FxAddRecord(fx, 0, 4, 0, 0.0f);
                    else if (orientation == 2)
                        FxAddRecord(fx, 0, 3, 0, 0.0f);
                }
                break;
            }
            }
        }
        acc[i] = 0.0f;
        cnt[i] = 0;
    }
    w *= g_frameTime;
    acc[0] += w.x;
    acc[1] = FxSum(acc[1], w.y);
    acc[2] += w.z;
    o->m_turn.v = w.v;
}

// FUNCTION: 0x0017b690
// Slide distance per orientation ("42ft Skid"): from 10 units on a slide is a record (type by orientation), which grows
// while the slide goes on. Must stay: the car's position read again at each use, dt behind diff, and `x = x + d` for m_allSlides.
void UpdateComboSkids(char *fx)
{
    SFxObj *o = (SFxObj *)fx;
#define FX_CARPOS (o->m_car->m_matrix->row[3])
    if (o->m_sliding) {
    if (o->m_endRequested || o->m_slideEnded || o->m_orientation != o->m_slideOrientation || o->m_itemsLeft != 0) {
        o->m_slideStart = FX_CARPOS;
        o->m_slideEnded = false;
        o->m_sliding = false;
        o->m_slideLength = 0.0f;
    }
    CVec4 diff;
    float dt = g_frameTime;
    FxRawAt<float>(fx, 0x1FC) = dt + FxRawAt<float>(fx, 0x1FC);     // ONLY-MATCHING: m_slideTime, written through its offset
    diff.v = _mm_sub_ps(o->m_lastPos.v, FX_CARPOS.v);
    float d = diff.Length();
    o->m_slideLying[o->m_orientation] += d;
    o->m_allSlides = o->m_allSlides + d;
    float run = o->m_slideLength + d;
    o->m_slideLength = run;
    int kind;
    switch (o->m_slideOrientation) {
    case 1: kind = 0xF; break;
    case 2: kind = 0xE; break;
    case 3: kind = 0x12; break;
    case 4: kind = 0x11; break;
    case 5:
    case 6: kind = 0x10; break;
    default:
        goto done;
    }
    if (run >= kTen) {
        CFxRecord *last;
        if (o->m_orientation != o->m_slideOrientation || !(last = o->m_slideRecord) || last->b != kind) {
            CFxRecord *r = FxNewRecord(fx);
            r->a = 0;
            r->b = kind;
            r->c = 0;
            r->d = run;
            o->m_slideRecord = o->m_last;
            o->m_airRecord = 0;
        } else {
            last->d += d;
            o->m_airRecord = 0;
        }
    }
    } else {
        o->m_slideStart = FX_CARPOS;
    }
done:
    o->m_slideOrientation = o->m_orientation;
#undef FX_CARPOS
}

// FUNCTION: 0x0017b8b0
// A jump: once the car has been in the air longer than 0.2 s it gets a record (type 0x19) that follows the time in the air.
void SFxObj::UpdateAirTime()
{
    if (m_airborne && m_airTime > kFifth) {
        if (!m_airRecord && m_last && m_last->b == 0x19)
            m_airRecord = m_last;
        if (m_airRecord && m_airRecord->b == 0x19) {
            m_airRecord->d = MaxF(m_airTime, m_airRecord->d);
            return;
        }
        float v = m_airTime;
        CFxRecord *r = NewRecord();
        r->a = 0;
        r->b = 0x19;
        r->c = 0;
        r->d = v;
        m_airRecord = m_last;
    }
}

// FUNCTION: 0x0017b980
// Times the car's jumps; at a landing the fall speed (-velocity.y) updates m_bestDrop and m_landingSpeed.
void FxTrackAir(char *fx)
{
    SFxObj *o = (SFxObj *)fx;
    bool air = !IsTouchingLevelSurface((CCarView *)o->m_car, true, 30.0f);
    o->m_airborne = air;
    if (air) {
        // ONLY-MATCHING: volatile, so that the frame time is loaded before the field
        o->m_allAirTime = *(MATCH_VOLATILE float *)&g_frameTime + o->m_allAirTime;
        o->m_airTime += g_frameTime;
        o->m_groundTime = 0.0f;
    } else {
        float ground = o->m_groundTime;
        o->m_airTime = 0.0f;
        o->m_groundTime = ground + g_frameTime;
    }
    o->m_landed = false;
    if (!air) {
        if (!o->m_onGround) {
            CVec4 vel;
            vel.v = o->m_car->m_velocity.v;
            float drop = 0.0f - vel.y;
            if (drop > o->m_bestDrop) {
                o->m_bestDrop = drop;
                o->m_bestDropOrientation = o->m_orientation;
            }
            if (drop > o->m_landingSpeed)
                o->m_landingSpeed = drop;
            o->m_onGround = true;
            o->m_landed = true;
        }
    } else if (o->m_onGround && o->m_airTime > kFifth) {
        o->m_onGround = false;
    }
}

#pragma inline_depth(0)
// FUNCTION: 0x0017baa0
// Decides whether the car slides (m_sliding: on the ground and at least 5 fast) or its slide has ended (m_slideEnded). A landing
// begins a new slide.
void SFxObj::UpdateSlideState()
{
    if (m_landed) {
        _mm_store_ps((float *)&m_slideStart, m_car->m_matrix->row[3].v);
        m_slideEnded = false;
        m_sliding = false;
        m_slideOrientation = m_orientation;
        return;
    }
    if (m_slideTestTime > g_worldTime)
        return;
    if (!m_slideEnded && !(m_airTime > kFifth) && !m_endRequested) {
        CVec4 v;
        v.v = m_car->m_velocity.v;
        if (!m_car->m_atRest) {
            if (!(v.Length() < 5.0f)) {
                m_sliding = true;
                return;
            }
        }
    }
    m_slideEnded = true;
}
#pragma inline_depth()

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
// FUNCTION: 0x0017bb60
// Called at a landing: a fall speed of krCrashFxHoldTime or more gives a record named after the way the car came down.
void CFxSlot::AddLandingRecord()
{
    static const int s_messages[7] = { 31, 23, 19, 21, 20, 22, 22 };    // 0x003B03C0
    if (m_orientation && m_landingSpeed >= krCrashFxHoldTime) {
        int msg = s_messages[m_orientation];
        CFxRecord *r = NewRecord();
        r->b = msg;
        r->a = 0;
        r->c = 0;
        r->d = 0.0f;
        m_airRecord = 0;
    }
    m_landingSpeed = 0.0f;
}
// ==== end of data ====

// FUNCTION: 0x0017bbc0
// The end of the crash (called once by the summary step 0x17AF50 when m_endRequested ends it). Picks the
// one score event that names the whole crash and posts it to the owner's combo (racer+0x11F4); only for
// human racers (CRaceProgress::kind == 0).
void CalculateCrashDescription(char *fx)
{
    SFxObj *o = (SFxObj *)fx;
    CRacer *owner = o->m_racer;
    if (owner->progress.kind != 0)
        return;
    o->m_allHalfTurns[2] /= 2;

    // The orientation with the longest slide and the one with the most half-turns.
    const float *slide = o->m_slideLying;
    const int *turns = o->m_spinsLying;
    float bestSlide = 0.0f;
    int slideDir = 0;
    int bestTurns = 0;
    int turnDir = 0;
    for (int i = 0; i < 7; i++) {
        if (slide[i] > bestSlide) {
            bestSlide = slide[i];
            slideDir = i;
        }
        if (turns[i] > bestTurns) {
            bestTurns = turns[i];
            turnDir = i;
        }
    }

    // The axis that turned most (first) and the runner-up (second); "close" when the runner-up turned
    // at least twice and within a third of the leader.
    const int *axis = o->m_allHalfTurns;
    int first = -1;
    int second = -1;
    int most = 0;
    for (int a = 0; a < 3; a++) {
        if (axis[a] >= most) {
            second = first;
            most = axis[a];
            first = a;
        }
    }
    bool close = false;
    if (second != -1 && axis[second] >= 2 && axis[first] - axis[second] <= axis[first] / 3)
        close = true;
    // Must be read through the object, not through `axis`.
    bool half = o->m_backFlips >= o->m_allHalfTurns[0] / 2;

    int ev = SCOREEVENT_NONE;
    if (o->m_takenDown)
        ev = 0x1D;
    else if (o->m_slotKind5 >= 3)
        ev = 0x1C;
    else if (o->m_slotKind1 >= 5)
        ev = 0x1B;
    else if (o->m_slotKind4 >= 3)
        ev = 0x1A;
    else if (o->m_bestDrop > 15.0f && o->m_bestDropOrientation != 0) {
        switch (o->m_bestDropOrientation) {
        case 1: ev = 0x19; break;
        case 2: ev = 0x15; break;
        case 3: ev = 0x18; break;
        case 4: ev = 0x17; break;
        case 5:
        case 6: ev = 0x16; break;
        }
    } else if (slideDir != 0 && slideDir != 3 && slideDir != 4 && slide[slideDir] > 50.0f) {
        switch (slideDir) {
        case 1: ev = 0x13; break;
        case 2: ev = 0x12; break;
        case 5:
        case 6: ev = 0x14; break;
        }
    } else if (turnDir == 2 && turns[2] * 180 >= 540)
        ev = 0x11;
    else if (o->m_allAirTime > 3.5f)
        ev = 0xD;
    else if (first != -1 && axis[first] >= 2) {
        if (!close) {
            if (axis[first] < 3) {
                switch (first) {
                case 0: ev = half ? 0xB : 9; break;
                case 1: ev = 0xC; break;
                case 2: ev = 8; break;
                }
            } else {
                switch (first) {
                case 0: ev = half ? 0xB : 0xA; break;
                case 1: ev = 0xC; break;
                case 2: ev = 7; break;
                }
            }
        } else if (first == 2) {
            ev = second == 0 ? (half ? 0xF : 0xE) : 0x10;
        } else if (second == 2) {
            ev = first == 0 ? (half ? 0xF : 0xE) : 0x10;
        }
    } else if (o->m_takedownResult)
        ev = 1;
    else if (o->m_itemCount > 0) {
        SFxCar *hit = o->m_items[0];
        switch (hit->m_driverKind) {
        case 1:
        case 2:
        case 3:
            ev = 0;
            break;
        case 4:
        case 5:
            switch (hit->m_trafficKind) {
            case 1: ev = 2; break;
            case 2: ev = 3; break;
            case 3: ev = 3; break;
            case 4: ev = 4; break;
            case 5: ev = 5; break;
            case 11: ev = 6; break;
            }
            break;
        }
    }
    if (ev != SCOREEVENT_NONE)
        owner->progress.combo.ScoreEvent(ev);
}

// A text to put into another one. `ptr` is the text; `buf` only gives an empty one a place.
struct SFmtStr
{
    UTF16        buf[30];
    const UTF16 *ptr;
};

// FUNCTION: 0x0017c0a0 FormatStrUnit
void FormatStrUnit(const UTF16 *str, UTF16 *dst, const UTF16 *fmt, const UTF16 **unit)
{
    SFmtStr s, u;
    s.buf[0] = 0;
    s.ptr = str;
    u.buf[0] = 0;
    u.ptr = *unit;
    WStrFormat(dst, fmt, s.ptr ? s.ptr : s.buf, u.ptr ? u.ptr : u.buf, 0, 0);
}
