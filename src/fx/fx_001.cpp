// In-game effects, first half (config/tu_split.csv tu 479, 0x17A8B0-0x17C0F0). Only the small
// helpers are decompiled so far. Placeholder names.
#define OWN_g_textBank            // (b6x) config/inobject_keep.txt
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
#include "debug/entitymgr.h"
#include "game/racers.h"
#include "audio/sound3d.h"
#include "race/flowrecord.h"

// ---- The crash-summary ("CRASHED!" reason line) recorder (mvp_loop72 drafts; Func_17A8B0 and FxBeginResult
// matched in round M8): the effect object at racer+0x2480 (CModelFx in vehiclemodel.cpp). FxBeginResult starts
// it at a crash, 0x17AF50 runs each frame while +0x11A is set and appends 0x10-byte records to the 16-entry ring
// at +0x00 (read by HudDrawPopupBar 0x4E450 via NextEntry). ----
#include "core/matrix.h"
#include <string.h>
#include "score/combo.h"
#include "core/inobject.h"
#include "core/defs.h"
#include "vehicle/carentity.h"
#include "camera/cartables.h"
#include "core/textbank.h"
#include <stdio.h>

// The file's own constants, in the game's order (row 476 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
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

// ---- score_003.cpp before the merge (tools/filemerge.py) ----
// Takedown/score messages (config/tu_split.csv tu 478, 0x17A6B0-0x17A8B0). Placeholder names.
// CarNameText and CScoreMessage::GetText (score/scoremessage.h).
extern int g_language;                 // 0x0045B9BC

// Traffic vehicles' ids, by traffic index (CCarEntity +0x242A). TODO(merge): CCarEntity field.
#define g_trafficCarIds IN_OBJECT(g_world, 0x39170, CgsID (*)[])  // 0x00647B70
extern const int g_trafficNameText[];   // 0x003A08D0 text ids of the traffic models

enum { TEXT_RACER_CAR = 0x8C5, TEXT_UNKNOWN_CAR = 0x797 };

// FUNCTION: 0x0017a6b0
// Caller 0x17A738. The text id naming a car: racers' cars share one, traffic by model.
int CarNameText(const CCarEntity *car)
{
    if (car) {
        switch (car->m_control) {
        case 1:
        case 2:
        case 3:
            return TEXT_RACER_CAR;
        case 4:
        case 5: {
            int i = FindTrafficIndex(g_trafficCarIds[*((const unsigned char *)car + 0x242A)]);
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
    TEXT_UNIT_7C6    = 0x7C6,           // the unit after a decimal amount
};

// FUNCTION: 0x0017a720
// Caller 0x4ED79 (dst pushed, msg in ESI).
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
// ---- end of it ----

template <class T> static inline T &FxRawAt(void *base, int off) { return *(T *)((char *)base + off); }

struct CModelFx;
struct CCarView;
struct CRaceResult;
bool __stdcall Func_125D70(CCarView *car, bool flag, float limit);   // 0x125D70 (traffic/carview.h)
void Func_17BBC0(char *fx);                                         // 0x17BBC0 (end-of-crash score event; not drafted)

#define FXF(T, off) FxRawAt<T>(fx, off)

static inline CFxRecord *FxNewRecord(char *fx) { return ((CFxSlot *)fx)->NewRecord(); }

// One crash-summary record (0x17B0A0: the arguments are read before the NewRecord call, the stores follow it).
static inline void FxAddRecord(char *fx, int a, int b, int c, float d)
{
    CFxRecord *r = FxNewRecord(fx);
    r->a = a;
    r->b = b;
    r->c = c;
    r->d = d;
}

// copysign(1, x) as the original computes it: (bits & 0xBF800000) | 0x3F800000.
// MATCH_VOLATILE: the game runs each sign through one stack slot in program order (0x17B0A0 reuses [esp+8]
// for both signs of a comparison: the esc345 shared-slot form); a plain union/pointer pun schedules the two
// signs interleaved in two slots (esc460: 577 with the pun).
static inline float FxSignOne(float x)
{
    MATCH_VOLATILE union { float f; unsigned int u; } s;
    s.f = x;
    s.u = (s.u & 0xBF800000u) | 0x3F800000u;
    return s.f;
}

// Both signs of one comparison through ONE slot (0x17B0A0: sign(a) is read back into XMM0 before b is stored
// to the same [esp+8]); the slot is reused per comparison.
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

// ---- the crash-summary step and its airborne tracker (promoted from the mvploop72 drafts, round M5) ----
struct CCarView;
bool __stdcall Func_125D70(CCarView *car, bool flag, float limit);   // 0x125D70 (traffic/carview.h)
void Func_17BBC0(char *fx);             // 0x17BBC0 (fx=ECX; end-of-crash score event)

// FUNCTION: 0x0017a8b0
// Resets the crash-summary recorder (fx=EAX): the 16-record ring (type 0x1F = empty), the counters, the
// timers (-1 = not started) and the per-axis/landing statistics.
void Func_17A8B0(CModelFx *obj)
{
    char *fx = (char *)obj;
    CFxRecord *ring = (CFxRecord *)fx;
    for (int i = 0; i < 16; i++) {
        ring[i].b = 0x1F;
        ring[i].c = 0;
        ring[i].a = 0;
        ring[i].d = 0.0f;
    }
    FXF(float, 0x120) = -1.0f;
    FXF(float, 0x124) = -1.0f;
    FXF(int, 0x100) = 0;
    FXF(int, 0x104) = 0;
    FXF(int, 0x108) = 0;
    FXF(char, 0x118) = 0;
    FXF(char, 0x119) = 0;
    FXF(int, 0x10C) = 0;
    FXF(int, 0x110) = 0;
    FXF(int, 0x114) = 0;
    FXF(char, 0x11A) = 0;
    FXF(char, 0x11B) = 0;
    FXF(char, 0x11C) = 0;
    FXF(float, 0x128) = 0.0f;
    FXF(int, 0x12C) = 0;
    FXF(CVec4, 0x130).v = _mm_setzero_ps();
    FXF(CVec4, 0x140).v = _mm_setzero_ps();
    FXF(CVec4, 0x150).v = _mm_setzero_ps();
    FXF(int, 0x17C) = 0;
    FXF(int, 0x1B8) = 0;
    FXF(int, 0x198) = 0;
    for (int i = 0; i < 3; i++) {
        FXF(char, 0x160 + i) = 0;
        FXF(int, 0x164 + i * 4) = 0;
        FXF(int, 0x170 + i * 4) = 0;
        FXF(float, 0x180 + i * 4) = 0.0f;
        FXF(float, 0x18C + i * 4) = 0.0f;
    }
    FXF(int, 0x19C) = 0;
    FXF(int, 0x1A0) = 0;
    FXF(int, 0x1A4) = 0;
    FXF(int, 0x1A8) = 0;
    FXF(int, 0x1AC) = 0;
    FXF(int, 0x1B0) = 0;
    FXF(int, 0x1B4) = 0;
    FXF(char, 0x1BC) = 0;
    FXF(char, 0x1BD) = 0;
    FXF(char, 0x1BE) = 0;
    FXF(int, 0x1D0) = 0;
    FXF(char, 0x1F0) = 0;
    FXF(char, 0x1F1) = 0;
    FXF(char, 0x1F2) = 0;
    FXF(char, 0x1F3) = 0;
    FXF(char, 0x1F4) = 0;
    FXF(int, 0x220) = 0;
    FXF(float, 0x1C0) = 0.0f;
    FXF(float, 0x1C4) = 0.0f;
    FXF(float, 0x1C8) = 0.0f;
    FXF(float, 0x1D4) = 0.0f;
    FXF(float, 0x1D8) = 0.0f;
    FXF(CVec4, 0x1E0).v = _mm_setzero_ps();
    for (int i = 0; i < 10; i++)
        FXF(float, 0x1F8 + i * 4) = 0.0f;
    FXF(char, 0x22E) = 0;
    FXF(int, 0x330) = 0;
    FXF(int, 0x334) = 0;
    FXF(int, 0x338) = 0;
    FXF(int, 0x33C) = 0;
    FXF(int, 0x340) = 0;
    FXF(int, 0x344) = 0;
    FXF(int, 0x348) = 0;
    FXF(short, 0x22C) = -1;
    for (int i = 0; i < 0x40; i++)
        FXF(int, 0x230 + i * 4) = 0;
}

// FUNCTION: 0x0017aac0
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
                        char *ob;
                        SFxEnt *c2 = c3[0];
                        char *oa = c2->owner;
                        ob = c3[1]->owner;
                        if (c2->type == 2)
                            FxListAdd((CFxList *)(*(char * *)(oa + 0x13f4) + 0x2480), (int) ob);
                        if (c->e[1]->type == 2)
                            FxListAdd((CFxList *)(*(char * *)(ob + 0x13f4) + 0x2480), (int) oa);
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
// Starts the crash summary (effect=ESI, result=EDI): reset, the car and its start position, the crash time;
// a first record (type 2, re-armed 0.1 s later) for a car already flagged at +0x1540, else a type-0 record for
// a takedown result and the other car's id at +0x12C.
void FxBeginResult(const CRaceResult *result, void *effect)
{
    char *fx = (char *)effect;
    SFxObj *o = (SFxObj *)fx;
    Func_17A8B0((CModelFx *)fx);
    char *owner = FXF(char *, 0x224);
    // Stored, then re-read through the field: a `car` local swaps the ECX/EDX homes (round M8).
    o->m_car = (SFxCar *)g_slotCars[FxRawAt<signed char>(owner, 0x19BC)].car;
    o->m_119 = false;
    FXF(bool, 0x11A) = true;
    FXF(char, 0x11B) = FxRawAt<char>(owner, 0x15D6);
    FXF(float, 0x120) = g_worldTime;
    FXF(CVec4, 0x130) = o->m_car->m_vecs->v30;
    FXF(CVec4, 0x140) = o->m_car->m_vecs->v30;
    o->m_1e0 = o->m_car->m_vecs->v30;
    o->m_220 = 1;
    FXF(bool, 0x11C) = false;
    FXF(int, 0x12C) = 0;
    if (FxRawAt<char>(o->m_car, 0x1540)) {
        CFxRecord *r = FxNewRecord(fx);
        r->d = 0.0f;
        r->a = 0;
        r->b = 2;
        r->c = 0;
        o->m_128 = g_worldTime + 0.1f;   // game loads 0x3A69C4; referencing it made the final link differ (p576)
        return;
    }
    if (result) {
        const char *res = (const char *)result;
        if (res[0]) {
            FXF(bool, 0x11C) = true;
            CFxRecord *r = FxNewRecord(fx);
            r->a = 0;
            r->b = 0;
            r->c = 0;
            r->d = 0.0f;
        }
        char *other = *(char *const *)(res + 8);
        if (other)
            FXF(int, 0x12C) = FxRawAt<signed char>(other, 0x173);
    }
}

// The effect object (racer+0x1348) as 0x17ACE0 sees it: an enable flag, the owner car and five
// per-player tallies of the cars sharing the owner's slot.
struct SFxTally
{
    char  pad000[0x11A];
    bool  m_enabled;                // +0x11A
    char  pad11b[0x228 - 0x11B];
    void *m_car;                    // +0x228
    char  pad22c[0x338 - 0x22C];
    int   m_cars;                   // +0x338
    int   m_kind5;                  // +0x33C
    int   m_kind1;                  // +0x340
    int   m_kind4;                  // +0x344
    int   m_slotCars;               // +0x348
};

// FUNCTION: 0x0017ace0
void Func_17ACE0(void *effect)
{
    SFxTally *fx = (SFxTally *)effect;
    void *owner = fx->m_car;
    if (owner == 0 || !fx->m_enabled)
        return;
    fx->m_cars = 0;
    fx->m_kind5 = 0;
    fx->m_kind1 = 0;
    fx->m_kind4 = 0;
    fx->m_slotCars = 0;
    int slot = FxRawAt<signed char>(owner, 0x218);
    for (int i = 0; i < g_hudCarCount; i++) {
        CFlowCar *c = g_flowCars[i];
        if (c != 0 && c->m_slot == slot) {
            fx->m_cars++;
            switch (FxRawAt<int>(c, 0x2420)) {
            case 1:
                fx->m_kind1++;
                break;
            case 4:
                fx->m_kind4++;
                break;
            case 5:
                fx->m_kind5++;
                break;
            }
        }
    }
    for (int i = 0; i < g_raceState.numRacers; i++) {
        CSlotCar *c = g_slotCars[i].car;
        if (c != 0 && c != owner && FxRawAt<signed char>(c, 0x218) == slot) {
            fx->m_cars++;
            fx->m_kind1++;
            fx->m_slotCars++;
        }
    }
}

// FUNCTION: 0x0017add0 ?NewRecord@CFxSlot@@QAEPAUCFxRecord@@XZ
CFxRecord *CFxSlot::NewRecord()
{
    SFxObj *o = (SFxObj *)this;
    CFxRecord *rec = (CFxRecord *)((char *)o + o->m_tail * 16);
    o->m_count++;
    o->m_tail = (o->m_tail + 1) % 16;
    if (o->m_tail == o->m_head)
        o->m_head = (o->m_head + 1) % 16;
    if (o->m_110 == rec)
        o->m_110 = 0;
    if (o->m_114 == rec)
        o->m_114 = 0;
    o->m_118 = true;
    o->m_last = rec;
    return rec;
}

// FUNCTION: 0x0017ae50
void *CFxSlot::NextEntry()
{
    if (!m_100)
        return 0;
    int cur = m_22c;
    char *entry = (char *)this + cur * 16;
    int next;
    if (m_22e) {
        if (cur == (m_104 + 15) % 16)
            return 0;
        next = cur + 15;
    } else {
        if (cur == m_108)
            return 0;
        next = cur + 1;
    }
    m_22c = (short)(next % 16);
    return entry;
}

// FUNCTION: 0x0017aec0
int SFxObj::ClassifyAxes()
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
void Fx17B0A0(char *fx);                // 0x17B0A0 (fx=ESI; rolls/spins/flips counters)
void Fx17B690(char *fx);                // 0x17B690 (fx=ECX; slide distance)
void Fx17B0A0(char *fx);
void FxTrackAir(char *fx);

// FUNCTION: 0x0017af50
// sv71_06: matched with the game inliner thresholds in the driver (TransformDirection out of line in
// Fx17B0A0, so fx stays in ESI) and a CVec4 operator= tail (`.v = .v` moved the `pop esi` up).
// Per-frame step while the crash summary is active (+0x11A; fx=EDI): classifies the car's orientation
// from its matrix (car+0x204), runs the trackers, flushes queued takedown items, adds the "wrecked"
// record (0x1B) once, closes an expired slide, and on +0x119 ends the summary. Keeps the car's
// position at +0x140.
void Func_17AF50(char *fx)
{
    SFxObj *o = (SFxObj *)fx;
    o->m_198 = ((SFxObj *)o->m_car->m_vecs)->ClassifyAxes();
    FxTrackAir(fx);
    o->UpdateTilt();
    Fx17B0A0(fx);
    Fx17B690(fx);
    o->FlushItems();
    o->UpdateBoost();
    if ((FxRawAt<unsigned char>(FxRawAt<char *>(o->m_car, 0xCC4), 0x1015) & 0x10) && !FxRawAt<char>(fx, 0x1F3)) {
        CFxRecord *r = o->NewRecord();
        r->a = 0;
        r->b = 0x1B;
        r->c = 0;
        r->d = 0.0f;
        FxRawAt<char>(fx, 0x1F3) = 1;
    }
    if (o->m_1bd)
        ((CFxSlot *)fx)->Expire();
    if (o->m_119) {
        FxRawAt<char>(fx, 0x11A) = 0;
        FxRawAt<float>(fx, 0x124) = g_worldTime;
        Func_17BBC0(fx);
    }
    FxRawAt<CVec4>(fx, 0x140) = o->m_car->m_vecs->v30;
}

// FUNCTION: 0x0017b030 ?FlushItems@SFxObj@@QAEXXZ
void SFxObj::FlushItems()
{
    for (; m_itemsLeft != 0;) {
        SFxCar *car = m_items[m_itemCount - m_itemsLeft];
        CFxRecord *r = NewRecord();
        r->a = (int) car;
        r->b = 1;
        r->c = 0;
        if (*(int *)(*(char * *)((char *)car + 0xcc4) + 0x1024) != 0) {
            r = NewRecord();
            r->a = 0;
            r->b = 0x18;
            r->c = 0;
            r->d = 0.0f;
        }
        m_itemsLeft--;
    }
}

// ---- drafts from mvp_loop72 (written from the disassembly), unified out of B3_MVP in round M12 ----

// The sum of two floats with the first operand in a local of the inline: decides which operand VC loads first (h10c).
static __forceinline float FxSum(const float &a, const float &b)
{
    float sum = a;
    return sum + b;
}

// FUNCTION: 0x0017b0a0 ?Fx17B0A0@@YAXPAD@Z
// h10c 14 -> 0: the two counters indexed through fx in all four accesses (no pointer locals: ECX / EBX, 14 -> 8), the
// second turn sum through FxSum (8 -> 2), the +0x184 time add as the documented M5 read (2 -> 0; ~180 forms without it).
// Older history (esc460 746 -> 64: rewritten from the disassembly (unrolled flag statements, FxSignsDiffer shared slot, while (i--) loops, switch, Abs, guarded static, case-0 field read before NewRecord, av scoped to the call; ltcg-matching.md "esc460"). Left: the game splits cnt[i]++/tot[i]++ into load/load/inc/inc/store/store (ECX/EBX), ours inc [mem]; the +0x180..0x188 += g_frameTime operand order (compiler's choice: = g_frameTime + x gave the same code); esc597 64 -> 18: the two counters loaded into locals before either store (`int c = cnt[i]; int t = tot[i]; cnt[i] = c + 1; tot[i] = t + 1;` 64 -> 30) and case 0's 6/7 select as an if/else (30 -> 18); left: c/t in EBX/ECX (game ECX/EBX; declaration order changes nothing), and the commutative order of the +0x180/+0x184/+0x188 frame-time adds (game global first, global first, field first; ours the reverse) and of acc[1] += w.y: every source order of each add (27-variant grid), a dt copy, a float pointer, acc[-3..-1] all leave 18; a neutral split `flag[0] = forced; flag[0] = flag[0] || ..` gives 16 (fixes +0x188/acc[2], flips acc[1]: VC's temporary numbering) and the permuter reached 8 only with dead new_var temporaries (not kept); w15a 18 -> 14 (cnt/tot declared after the time adds); f4b, 20 more forms, 14 unless noted (left: the +0x184 add loads the field first where the game loads g_frameTime, acc[2] += w.z the reverse, c/t in EBX/ECX): i declared at the top, a second counter for the second loop, flag[] declared before forced, tot before cnt, c/t at function scope or loaded t first or stored t first, `cnt[i] = ++c`, a Bump(int *, int *) helper with the two loads inside, `w = w * g_frameTime`, the +0x150 store as a CVec4 assignment; worse: cnt/tot declared first 18, `c = cnt[i] + 1` / `c++` before the stores 35, a Bump(int &, int &) `a++; b++` helper 54, an AddVec(acc, w) helper 30, an AddTime(float &) helper 158, forced through an if 130, a dt local 151; fx=ESI) half-turn counters about the car's local axes (rolls, spins, flips)
// f38h (14, f38f's 7 forms re-run): acc as a `for` loop 14 (either operand order), the three timers through a
// `float *tm` 16, the timers as a loop 206, the flags as a loop 398.
void Fx17B0A0(char *fx)
{
    const float kPi = 3.1415927f;
    CVec4 w;
    {
        // the angular velocity copy dies at the call: the game packs w into its slot (frame 0x28)
        char *car = FXF(char *, 0x228);
        CVec4 av = FxRawAt<CVec4>(car, 0xD0);
        w.v = TransformDirection(*(const CMatrix *)(car + 0x70), av).v;
    }
    float *acc = &FXF(float, 0x18C);
    bool forced = FXF(char, 0x119) || FXF(int, 0x334) > 0;
    bool flag[3];
    flag[0] = forced || FxSignsDiffer(w.x, FXF(float, 0x150));
    flag[1] = forced || FxSignsDiffer(w.y, FXF(float, 0x154));
    flag[2] = forced || FxSignsDiffer(w.z, FXF(float, 0x158));
    if (FxSignOne(w.x) > 0.01f)
        FXF(float, 0x180) += g_frameTime;
    if (FxSignOne(w.y) > 0.01f)
        FXF(float, 0x184) = *(MATCH_VOLATILE float *)&g_frameTime + FXF(float, 0x184);   // MATCH_VOLATILE: global first (M5)
    if (FxSignOne(w.z) > 0.01f)
        FXF(float, 0x188) += g_frameTime;
    // declared here, not with acc: the declaration position alone moved 18 -> 14 (w15a); acc moved down 16
    int *cnt = &FXF(int, 0x164);
    int i = 3;
    while (i--) {                       // the game tests the counter at the bottom, then decrements (not i >= 0)
        if (flag[i]) {
            // function-local static 0x754B64 (guard 0x754B68): a dynamic initialiser (kPi is not a constant
            // expression), so the game guards it and keeps it in XMM1 across the loop.
            static float quarter = kPi * 0.25f;
            if (!(Abs(acc[i]) >= kPi - quarter))    // core/maths.h Abs: fld/fabs/fstp through memory, SSE compare
                continue;
        } else if (acc[i] >= kPi) {
            acc[i] -= kPi;
        } else if (acc[i] <= -kPi) {
            acc[i] += kPi;
        } else {
            continue;
        }
        {   // both counters loaded before either store (the game: load/load/inc/inc/store/store, esc597)
            int c = FXF(int, 0x164 + i * 4);
            int t = FXF(int, 0x170 + i * 4);
            FXF(int, 0x164 + i * 4) = c + 1;
            FXF(int, 0x170 + i * 4) = t + 1;
        }
        FXF(int, 0x17C)++;
        if (i == 1) {
            if (FXF(char, 0x1BC))
                FXF(int, 0x19C + FXF(int, 0x198) * 4)++;
        } else if (i == 0 && FXF(float, 0x150) < 0.0f) {
            FXF(int, 0x1B8)++;
        }
    }
    i = 3;
    while (i--) {
        if (!flag[i])
            continue;
        if (cnt[i] > 0) {
            switch (i) {
            case 0: {
                // prev and the count are read before NewRecord, the 6/7 select after it (game 0x17B646)
                float prev = FXF(float, 0x150);
                int c = cnt[0];
                CFxRecord *r = FxNewRecord(fx);
                r->d = 0.0f;
                r->c = c;
                r->a = 0;
                if (prev > 0.0f)            // an if/else, not ?: (the game branches, esc597)
                    r->b = 6;
                else
                    r->b = 7;
                break;
            }
            case 1: {
                float ang = AngleBetween((const CVec4 *)(FxRawAt<char *>(FXF(char *, 0x228), 0x204) + 0x10), &g_vecUp);
                if (ang > krCrashFxSideAngle && ang > 130.0f)
                    FxAddRecord(fx, 0, 9, FXF(int, 0x168), 0.0f);
                else if (FXF(char, 0x1BE)) {
                    if (FXF(int, 0x198) == 1 || FXF(int, 0x198) == 2)
                        FxAddRecord(fx, 0, 8, FXF(int, 0x168), 0.0f);
                } else if (FXF(int, 0x198) == 2)
                    FxAddRecord(fx, 0, 0xD, FXF(int, 0x168), 0.0f);
                break;
            }
            case 2: {
                int n = FXF(int, 0x16C);
                int half = n / 2;
                if (half > 0)
                    FxAddRecord(fx, 0, 5, half, 0.0f);
                else if (n & 1) {
                    int m198 = FXF(int, 0x198);
                    if (m198 == 1)
                        FxAddRecord(fx, 0, 4, 0, 0.0f);
                    else if (m198 == 2)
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
    FXF(CVec4, 0x150).v = w.v;
}

// FUNCTION: 0x0017b690
// Slide distance per orientation ("42ft Skid"), fx=ECX.
// Shape notes: the car position is re-read at each use (no pos local), the distance is CVec4::Length of
// (fx+0x140 - pos), the idle arm (+0x1F2 clear) is placed last and shares the `+0x220 = +0x198` tail with
// the switch default and the run < 10 exit. match_m20 (permuter): the frame time through a `dt` copy local
// declared after `diff`, `+0x200 = +0x200 + d` (not `+=`) and the new-record arm first give the game's
// field-first adds.
void Fx17B690(char *fx)
{
#define FX_CARPOS (*(const CVec4 *)(FxRawAt<char *>(FXF(char *, 0x228), 0x204) + 0x30))
    if (FXF(char, 0x1F2)) {             // the game places the idle arm last
    if (FXF(char, 0x119) || FXF(char, 0x1F1) || FXF(int, 0x198) != FXF(int, 0x220) || FXF(int, 0x334) != 0) {
        FXF(CVec4, 0x1E0) = FX_CARPOS;
        FXF(char, 0x1F1) = 0;
        FXF(char, 0x1F2) = 0;
        FXF(float, 0x1F8) = 0.0f;
    }
    CVec4 diff;
    float dt = g_frameTime;             // copy local: without it (or with `+= d` below) the adds load d first
    FXF(float, 0x1FC) = dt + FXF(float, 0x1FC);
    diff.v = _mm_sub_ps(FXF(CVec4, 0x140).v, FX_CARPOS.v);
    float d = diff.Length();
    FXF(float, 0x204 + FXF(int, 0x198) * 4) += d;
    FXF(float, 0x200) = FXF(float, 0x200) + d;
    float run = FXF(float, 0x1F8) + d;
    FXF(float, 0x1F8) = run;
    int kind;
    switch (FXF(int, 0x220)) {
    case 1: kind = 0xF; break;
    case 2: kind = 0xE; break;
    case 3: kind = 0x12; break;
    case 4: kind = 0x11; break;
    case 5:
    case 6: kind = 0x10; break;
    default:
        goto done;
    }
    if (run >= g_k3A7F34) {
        CFxRecord *last;
        if (FXF(int, 0x198) != FXF(int, 0x220) || !(last = FXF(CFxRecord *, 0x110)) || last->b != kind) {
            CFxRecord *r = FxNewRecord(fx);
            r->a = 0;
            r->b = kind;
            r->c = 0;
            r->d = run;
            FXF(CFxRecord *, 0x110) = FXF(CFxRecord *, 0x10C);
            FXF(int, 0x114) = 0;
        } else {
            last->d += d;
            FXF(int, 0x114) = 0;
        }
    }
    } else {
        FXF(CVec4, 0x1E0) = FX_CARPOS;
    }
done:
    FXF(int, 0x220) = FXF(int, 0x198);
#undef FX_CARPOS
}

// FUNCTION: 0x0017b8b0
void SFxObj::UpdateBoost()
{
    if (m_1be && m_1c0 > g_k3A69B4) {
        if (!m_114 && m_last && m_last->b == 0x19)
            m_114 = m_last;
        if (m_114 && m_114->b == 0x19) {
            m_114->d = MaxF(m_1c0, m_114->d);
            return;
        }
        float v = m_1c0;
        CFxRecord *r = NewRecord();
        r->a = 0;
        r->b = 0x19;
        r->c = 0;
        r->d = v;
        m_114 = m_last;
    }
}

#undef FXF

// FUNCTION: 0x0017b980
// Airborne/landing tracker (fx=ESI): +0x1BE airborne, +0x1C0 time in the air, +0x1C4 time on the
// ground, +0x1C8 total air time; on landing, the fall speed (-velocity.y) updates the best drop
// (+0x1D4, with the orientation class at +0x1D0) and +0x1D8, and +0x1BD flags the landing frame.
void FxTrackAir(char *fx)
{
    SFxObj *o = (SFxObj *)fx;
    bool air = !Func_125D70((CCarView *)o->m_car, true, 30.0f);
    o->m_1be = air;
    if (air) {
        // The game loads the frame time first here (movss dt; addss [+0x1C8]) and the field first on
        // the next line; only a volatile read of g_frameTime reproduces that (M5: `+=`, `dt + x`, copy
        // locals, pointer/array forms all load the field first).
        FxRawAt<float>(fx, 0x1C8) = *(MATCH_VOLATILE float *)&g_frameTime +FxRawAt<float>(fx, 0x1C8);
        o->m_1c0 += g_frameTime;
        FxRawAt<float>(fx, 0x1C4) = 0.0f;
    } else {
        float ground = FxRawAt<float>(fx, 0x1C4);
        o->m_1c0 = 0.0f;
        FxRawAt<float>(fx, 0x1C4) = ground + g_frameTime;
    }
    o->m_1bd = false;
    if (!air) {
        if (!FxRawAt<bool>(fx, 0x1BC)) {
            CVec4 vel;
            vel.v = o->m_car->m_b0.v;
            float drop = 0.0f - vel.y;
            if (drop > FxRawAt<float>(fx, 0x1D4)) {
                FxRawAt<float>(fx, 0x1D4) = drop;
                FxRawAt<int>(fx, 0x1D0) = o->m_198;
            }
            if (drop > FxRawAt<float>(fx, 0x1D8))
                FxRawAt<float>(fx, 0x1D8) = drop;
            FxRawAt<bool>(fx, 0x1BC) = true;
            o->m_1bd = true;
        }
    } else if (FxRawAt<bool>(fx, 0x1BC) && o->m_1c0 > g_k3A69B4) {
        FxRawAt<bool>(fx, 0x1BC) = false;
    }
}

#pragma inline_depth(0)
// FUNCTION: 0x0017baa0
void SFxObj::UpdateTilt()
{
    if (m_1bd) {
        _mm_store_ps((float *)&m_1e0, m_car->m_vecs->v30.v);
        m_1f1 = false;
        m_1f2 = false;
        m_220 = m_198;
        return;
    }
    if (m_128 > g_worldTime)
        return;
    if (!m_1f1 && !(m_1c0 > g_k3A69B4) && !m_119) {
        CVec4 v;
        v.v = m_car->m_b0.v;
        if (!m_car->m_20e) {
            if (!(v.Length() < 5.0f)) {
                m_1f2 = true;
                return;
            }
        }
    }
    m_1f1 = true;
}
#pragma inline_depth()

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
// FUNCTION: 0x0017bb60
void CFxSlot::Expire()
{
    static const int s_messages[7] = { 31, 23, 19, 21, 20, 22, 22 };    // 0x003B03C0 (q37x: the function's own, it stands among the strings)
    if (m_198 && m_1d8 >= krCrashFxHoldTime) {
        int msg = s_messages[m_198];
        CFxRecord *r = NewRecord();
        r->b = msg;
        r->a = 0;
        r->c = 0;
        r->d = 0.0f;
        m_114 = 0;
    }
    m_1d8 = 0.0f;
}
// ==== end of data ====

// ---- fxcrashend.cpp before the merge (tools/filemerge.py) ----
template <class T> static inline T &FxEndAt(void *base, int off) { return *(T *)((char *)base + off); }

// FUNCTION: 0x0017bbc0
// FxCrashSummaryEnd (fx=ECX; called once by the summary step 0x17AF50 when +0x119 ends it). Picks the
// one score event that names the whole crash and posts it to the owner's combo (racer+0x11F4); only for
// human racers (CRaceProgress::kind == 0). The summary's per-orientation tallies: +0x19C int[7]
// half-turn counts, +0x204 float[7] slide distances; +0x170 int[3] the per-axis turn counts.
// Keeps fx_001's placeholder name Func_17BBC0 (its caller 0x17AF50 declares it so); MERGE ITEM: rename
// to FxCrashSummaryEnd together with that declaration.
void Func_17BBC0(char *fx)
{
    CRacer *owner = FxEndAt<CRacer *>(fx, 0x224);
    if (owner->progress.kind != 0)
        return;
    FxEndAt<int>(fx, 0x178) /= 2;

    // The orientation with the longest slide and the one with the most half-turns.
    const float *slide = &FxEndAt<float>(fx, 0x204);
    const int *turns = &FxEndAt<int>(fx, 0x19C);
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
    const int *axis = &FxEndAt<int>(fx, 0x170);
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
    // Read through fx, not `axis`: the game reloads +0x170 here (through `axis[0]` the compiler keeps the
    // loop's load in EDI and the slide index loses EBP; mvploop77 variants).
    bool half = FxEndAt<int>(fx, 0x1B8) >= FxEndAt<int>(fx, 0x170) / 2;

    int ev = SCOREEVENT_NONE;
    if (FxEndAt<bool>(fx, 0x11B))
        ev = 0x1D;
    else if (FxEndAt<int>(fx, 0x33C) >= 3)
        ev = 0x1C;
    else if (FxEndAt<int>(fx, 0x340) >= 5)
        ev = 0x1B;
    else if (FxEndAt<int>(fx, 0x344) >= 3)
        ev = 0x1A;
    else if (FxEndAt<float>(fx, 0x1D4) > 15.0f && FxEndAt<int>(fx, 0x1D0) != 0) {
        switch (FxEndAt<int>(fx, 0x1D0)) {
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
    else if (FxEndAt<float>(fx, 0x1C8) > 3.5f)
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
    } else if (FxEndAt<bool>(fx, 0x11C))
        ev = 1;
    else if (FxEndAt<int>(fx, 0x330) > 0) {
        char *hit = FxEndAt<char *>(fx, 0x230);
        switch (FxEndAt<signed char>(hit, 0x215)) {
        case 1:
        case 2:
        case 3:
            ev = 0;
            break;
        case 4:
        case 5:
            switch (FxEndAt<int>(hit, 0x2420)) {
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
        ((CScoreCombo *)((char *)owner + 0x11F4))->ScoreEvent(ev);
}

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
