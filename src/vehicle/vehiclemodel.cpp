// Vehicle model / racer object accessors (config/tu_split.csv: 0x18C2C0-0x18E820).
#include "core/inobject.h"
#include <new>
#include "core/defs.h"
#include "core/conv.h"
#include "core/basis.h"                 // LookBasisCall (0xBFB50)
#include "ai/aidriver.h"
#include "camera/cartables.h"
#include "game/racers.h"
#include "gamemodes/modec.h"
#include "hud/hudplayer_min.h"
#include "race/playerflow.h"
#include "cg1/statemachine.h"
#include "ai/airoad.h"
#include "game/input.h"
#include "vehicle/vehiclemodel.h"
#include "audio/sound3d.h"
#include "audio/vehicleaudiomgr.h"
#include "vehicle/netsnapshot.h"
#include "vehicle/playercar.h"
#include "world/worldstream.h"
#include "game/eventrequest.h"
#include "app/feloader.h"
#include "camera/cameratuning.h"
#include "vehicle/crashprops.h"
#include "vehicle/vtcar.h"
#include "render/water.h"
#include "core/matrix.h"
#include "gamemodes/modes007.h"
#include "game/raceobj.h"
#include "world/worldenv.h"
#include <stddef.h>
#include <string.h>
#include "game/locks.h"
#include "app/feloadtask.h"
#include "app/racetask.h"
#include "cg1/audioengine.h"

extern const int g_vehicleCategory[0x43];                   // 0x0039FEA8 (frontend/online/screens_C_vt_003ABECC.h)

// Placement new without the null check (the original constructs straight into the caller's result slot).
inline void *operator new(size_t, void *p, int) throw() { return p; }
inline void operator delete(void *, void *, int) throw() {}

// Views of the CB3AICar members that aidriver.h leaves as padding.
struct CAIDriverView
{
    char    pad00[0x40];
    int     m_40[4];                    // +0x40
    char    pad50[0x54 - 0x50];
    float   m_54, m_58, m_5c, m_60;     // +0x54
};
struct CAIDriverView2
{
    char    pad00[0x19AB];
    bool    m_19ab;                     // +0x19AB
};
// What the racer-id check reads of another racer.
struct CRacerIdView
{
    char    pad00[0x18C4];
    int     m_18c4;                     // +0x18C4
    short   m_18c8;                     // +0x18C8
};

// What 0x18CB60 reads of the model's car (+0x2440).
struct CModelCar
{
    char  pad0000[0x1524];
    int   m_1524;                       // +0x1524
    char  pad1528[0x1534 - 0x1528];
    float m_1534;                       // +0x1534
};
struct CModelCarView
{
    char       pad0000[0x2440];
    CModelCar *m_car;                   // +0x2440
};

// Every field 0x18D020 clears.
struct CModelFlat
{
    char    pad0000[0x50];
    int     m_50;
    char    pad54[0x390 - 0x54];
    int     m_390, m_394;
    int     m_pad398;
    char    pad39C[0x3A4 - 0x39C];
    int     m_3a4, m_3a8;
    char    pad3AC[0x3D4 - 0x3AC];
    char    m_3d4;
    char    pad3D5[0x42C - 0x3D5];
    float   m_42c;
    char    pad430[0x45C - 0x430];
    float   m_45c;
    char    pad460[0x48C - 0x460];
    float   m_48c;
    char    pad490[0x4BC - 0x490];
    float   m_4bc;
    char    pad4C0[0x133C - 0x4C0];
    struct { int m_00; char pad04[8]; } m_133c[2];  // 0x133C, 0x1348: 12-byte entries, cleared by a loop in 0x18D020
    char    pad1354[0x1360 - 0x1354];
    int     m_1360, m_1364;
    char    pad1368[0x13B0 - 0x1368];
    int     m_13b0, m_13b4;
    char    pad13B8[0x18A0 - 0x13B8];
    int     m_18a0;
    char    pad18A4[0x1924 - 0x18A4];
    int     m_1924;
    char    pad1928[0x1970 - 0x1928];
    int     m_1970, m_1974, m_1978, m_197c, m_1980;
    char    pad1984[0x19A4 - 0x1984];
    int     m_19a4;
    char    pad19A8[0x19AA - 0x19A8];
    bool    m_19aa;
};

// 0x1AD4A0 (entitymgr.cpp, stdcall): vehiclesim.h still declares it as returning char.
int __stdcall WorldSectionAt(CWorldStream *stream, const CVec4 *pos);

// The racer's fields that 0x18CAF0 and 0x18E050 read beyond racers.h.
struct CRacerView
{
    char          pad0000[0x18D0];
    int           m_18d0;               // +0x18D0
    char          pad18D4[0x18F0 - 0x18D4];
    int           m_18f0;               // +0x18F0
    int           m_18f4;               // +0x18F4
    char          pad18F8[0x19BC - 0x18F8];
    signed char   m_19bc;               // +0x19BC index into g_slotCars
    char          pad19BD[0x27D0 - 0x19BD];
    int           m_27d0;               // +0x27D0 local player index
    char          pad27D4[0x27D9 - 0x27D4];
    bool          m_27d9;               // +0x27D9
};
// What of the local-player record 0x18CAF0 reads: a signed byte at +0x216; records are 0x4AD0 apart.
struct CLocalSlotView
{
    char        pad000[0x216];
    signed char m_216;
    char        pad217[0x4AD0 - 0x217];
};

// The task's mode object (g_session->mode, +0x1B8), seen only through slot 31 (+0x7C).
class CRetireListener
{
public:
    virtual void S00(); virtual void S01(); virtual void S02(); virtual void S03();
    virtual void S04(); virtual void S05(); virtual void S06(); virtual void S07();
    virtual void S08(); virtual void S09(); virtual void S10(); virtual void S11();
    virtual void S12(); virtual void S13(); virtual void S14(); virtual void S15();
    virtual void S16(); virtual void S17(); virtual void S18(); virtual void S19();
    virtual void S20(); virtual void S21(); virtual void S22(); virtual void S23();
    virtual void S24(); virtual void S25(); virtual void S26(); virtual void S27();
    virtual void S28(); virtual void S29(); virtual void S30();
    virtual void OnRetire(CRacer *racer, int reason);   // slot 31
    virtual void S32(); virtual void S33(); virtual void S34(); virtual void S35();
    virtual void S36(); virtual void S37(); virtual void S38(); virtual void S39();
    virtual void S40(); virtual void S41(); virtual void S42(); virtual void S43();
    virtual void S44(); virtual void S45(); virtual void S46(); virtual void S47();
    virtual void S48(); virtual void S49(); virtual void S50(); virtual void S51();
    virtual void S52(); virtual void S53(); virtual void S54(); virtual void S55();
    virtual bool PlayerWaiting(int player);             // slot 56 (+0xE0), used by 0x18C510
};
struct CSessionView
{
    char             pad000[0x1B8];
    CRetireListener *m_mode;            // +0x1B8
};
// What 0x18E050 reads of a slot car: a signed byte at +0x216.
struct CSlotCarView
{
    char        pad000[0x216];
    signed char m_216;
};
#define g_64B30C IN_OBJECT(g_world, 0x3c90c, bool *)  // 0x0064B30C
struct CProgressCopy { int d[0x32]; };  // the 0xC8 bytes at +0x10D0 / +0x16D0

// The in-use flag at +0xC5 of an AI engine voice (vehicleaudiomgr.h pads it).
struct CAIVoiceView
{
    char pad00[0xC5];
    bool m_c5;
    char pad_c6[0x168 - 0xC6];
};

// FUNCTION: 0x0018c6c0
void CB3PlayerCar::Slot2()
{
    m_2410 = 0xFF;
    ((CB3AICar *)this)->Func_18DD20();
    m_2464 = 0x18;
    m_27d9 = false;
}

// FUNCTION: 0x0018c7d0
void CB3PlayerCar::Slot3(int a)
{
    m_19ab = false;
    m_54 = 0.0f;
    m_58 = 1.0f;
    m_5c = 0.0f;
    m_60 = 1.0f;
    m_18fa = true;
    g_hudManager.players[m_27d0].SetState(2);
}

// FUNCTION: 0x0018ca70
CVec4 CB3PlayerCar::Slot5()
{
    if (m_27d9)
        return *(CVec4 *)(g_playerFlows[m_27d0].m_context + 0x30);
    return m_40;
}

// FUNCTION: 0x0018cac0
int CB3PlayerCar::Slot6()
{
    if (m_27d9 && !g_752D80)
        return m_18f0;
    return m_18d0;
}

// FUNCTION: 0x0018dfd0 ?Slot5@CB3AICar@@
// The position (+0x40), returned through the hidden result pointer.
CVec4 CB3AICar::Slot5()
{
    return *(const CVec4 *)((const char *)this + 0x40);
}

// FUNCTION: 0x0018e000 ?Slot6@CB3AICar@@
// Returns the int at +0x18D0.
int CB3AICar::Slot6()
{
    return *(int *)((char *)this + 0x18D0);
}

// FUNCTION: 0x0018e040 ?Slot4@C_vt_003B11C8@@
void C_vt_003B11C8::Slot4()
{
    CB3AICar *d = (CB3AICar *)this;
    d->m_18fa = false;
    d->m_18fb = true;
}

// FUNCTION: 0x0018e010
void CB3AICar::Slot3(int a)
{
    ((CAIDriverView2 *)this)->m_19ab = false;
    CAIDriverView *v = (CAIDriverView *)this;
    v->m_54 = 0.0f;
    v->m_58 = 1.0f;
    v->m_5c = 0.0f;
    v->m_60 = 1.0f;
    m_18fa = true;
}

// FUNCTION: 0x0018e2a0
bool __stdcall IsRacerIdFree(CRacer *self, int id, short stamp)
{
    bool free = true;
    for (int i = 0; i < g_raceState.numRacers; i++) {
        if (i == self->progress.slot)
            continue;
        CRacerIdView *r = (CRacerIdView *)g_raceState.racers[i];
        if (r->m_18c4 == id && r->m_18c8 == stamp) {
            free = false;
            break;
        }
    }
    return free;
}

// FUNCTION: 0x0018e670
void CB3PlayerCar::SetCar(CgsID id)
{
    m_1970 = (int)id;
    m_1974 = (int)(id >> 32);
    int index = FindCarIndex(id);
    if (index == -1)
        m_1980 = 0;
    else
        m_1980 = g_vehicleCategory[index];
}

// ---- views of the model object (CB3PlayerCar / CB3AICar / C_vt_003B11C8 share one layout) ----

// What the position holder at +0x1798 exposes.
struct CPosHolder
{
    char pad00[0x40];
    int  m_40;                          // +0x40
};
// The effect sub-object at model+0x2480.
struct CModelFx
{
    char  pad000[0x11A];
    char  m_11a;                        // +0x11A
    char  pad11B[0x224 - 0x11B];
    void *m_224;                        // +0x224 back pointer to the model
    int   m_228;                        // +0x228
};
struct CModelView
{
    char          pad0000[0x1798];
    CPosHolder  **m_1798;               // +0x1798
    char          pad179C[0x2474 - 0x179C];
    unsigned char m_2474;               // +0x2474
    unsigned char m_2475;               // +0x2475
    unsigned char m_2476;               // +0x2476
    char          pad2477[0x2480 - 0x2477];
    CModelFx      m_fx;                 // +0x2480
    char          pad_fx[0x27D0 - 0x2480 - sizeof(CModelFx)];
    int           m_27d0;               // +0x27D0
    float         m_27d4;               // +0x27D4
    bool          m_27d8;               // +0x27D8
    bool          m_27d9;               // +0x27D9
};
extern void Func_17A8B0(CModelFx *fx);  // 0x17A8B0 (fx_001.cpp; fx=EAX)
// 0x1706A0 is CB3AICar::Slot0 (this=ECX, result in AL), called directly (qualified, non-virtual).

// FUNCTION: 0x0018c470
bool CB3PlayerCar::Slot0()
{
    CModelView *v = (CModelView *)this;
    v->m_2474 = 0;
    v->m_2475 = 0;
    v->m_2476 &= 0xE0;
    bool ok = ((CB3AICar *)this)->CB3AICar::Slot0();
    if (ok && v->m_1798 && *v->m_1798)
        (&g_streamPool.m_section)[v->m_27d0] = (*v->m_1798)->m_40;
    v->m_27d4 = -1.0f;
    v->m_27d8 = false;
    v->m_27d9 = false;
    CModelFx *fx = &v->m_fx;
    fx->m_224 = this;
    fx->m_228 = 0;
    Func_17A8B0(fx);
    fx->m_11a = 0;
    return ok;
}

// FUNCTION: 0x0018cb60
void SetAIControlled(CB3AICar *self, bool on)
{
    CModelView *v = (CModelView *)self;
    if (on == v->m_27d8)
        return;
    v->m_27d8 = on;
    if (on) {
        self->m_19d0 = CVec4(_mm_setzero_ps());
        self->m_planner.Reset();
        return;
    }
    CModelCar *car = ((CModelCarView *)self)->m_car;
    car->m_1534 = 1.0f;
    car = ((CModelCarView *)self)->m_car;
    if (car->m_1524 == 4)
        car->m_1524 = 0;
}

// Carves the world-stream copy out of a locked block with a bump allocator (limit/cursor/alignment in a local
// CFeStreamBuffer-shaped record): the matrix table, the byte table, the per-section pointer tables and the
// run-length entry lists copied from g_streamIndex. Returns false only when the lock can't be taken.
extern CFeStreamBuffer *g_memHookOwner;    // 0x004A1ED8
struct SStreamArena
{
    char     used;                      // +0x00 set by the first request (CFeStreamBuffer's flag byte)
    char     pad01[3];
    void    *buf;                       // +0x04
    unsigned base;                      // +0x08
    unsigned end;                       // +0x0C
    unsigned cur;                       // +0x10 the cursor moves even when the request fails
    unsigned align;                     // +0x14 alignment of the last request
    unsigned result;                    // +0x18 the last result (0 = no room)

    void Init(unsigned b, unsigned size)
    {
        base = b;
        end = b + size;
        cur = b;
        used = 1;
    }
    void *Alloc(unsigned size, unsigned al)
    {
        align = al;
        unsigned p = (cur + align - 1) & ~(align - 1);     // the member, not `al` (h2c: 160 -> 35)
        cur = p + size;
        if (cur > end) {
            result = 0;
            return 0;
        }
        result = p;
        return (void *)p;
    }
    // Alloc for byte arrays. Both arms of `align ? ..` are the same sum, so it decides nothing and leaves no instruction, but
    // it keeps the sum a value of its own, which gives the game's `lea r,[p + n]` in both requests (m4v: 2 -> 0). `n` is
    // widened after the align store: widened by the caller, its spill comes before that store.
    void *AllocBytes(unsigned char size)
    {
        align = 1;
        unsigned n = size;
        unsigned p = (cur + align - 1) & ~(align - 1);
        cur = align ? p + n : p + n;
        if (cur > end) {
            result = 0;
            return 0;
        }
        result = p;
        return (void *)p;
    }
    void Release() { ((CFeStreamBuffer *)this)->Release(); }
    // What is left of an inlined Release() once buf is known to be 0 (the field resets are dead): the hook-table
    // owner guard. The game has one copy per late exit.
    void ReleaseHooks()
    {
        if ((CFeStreamBuffer *)this == g_memHookOwner) {
            *GetOnlineMemHooks() = g_defaultMemHooks;
            g_memHookOwner = 0;
        }
    }
};
struct SStreamRun { unsigned short value; unsigned char index; unsigned char zero; };
struct SStreamCopy
{
    unsigned     base;                  // +0x00 the locked block's address (TryAcquire's value)
    CMatrix     *matrices;              // +0x04
    unsigned char *bytes;               // +0x08
    int          m_0c;                  // +0x0C
    unsigned short m_10;                // +0x10
    unsigned char  m_12;                // +0x12
    char         pad13;
    unsigned char **counts;             // +0x14 [section] -> byte table
    SStreamRun ***lists;                // +0x18 [section] -> [byte] -> entries
    int          m_1c[0x20];            // +0x1C
};
struct SStreamIndexView
{
    char            pad00[0x36];
    unsigned char   m_36;               // +0x36
    char            pad37[0x40 - 0x37];
    unsigned short  m_40;               // +0x40
    char            pad42[2];
    unsigned char  *m_44;               // +0x44
    CMatrix        *m_48;               // +0x48
    unsigned char **m_4c;               // +0x4C
    SStreamRun ***m_50;               // +0x50
    short           m_54;               // +0x54
};
extern CLock g_lockOwner2;              // 0x003FA4D4 (its +8 word is the block size)
extern CLock g_lockOther;               // 0x003FA014
// FUNCTION: 0x0018cbc0
// h2c levers: TryAcquire's result through one `held` local (self->base is then re-read after the join, 181 -> 160);
// Alloc rounds with the member `align`, not its parameter (160 -> 35); size and Init before the index, count before
// nbytes (35 -> 2). m4v: the byte requests' `lea [p + nbytes]` order from SStreamArena::AllocBytes (2 -> 0).
// esc653: `and esp,-16` comes from the CVec4 row copies (CVec4::operator= temporaries); Alloc's early `result = 0;
// return 0` gives jbe/xor where result stays live and sbb/not/and where it is dead; Release twice on the first three
// failures, one inlined-Release guard per late exit (lists / lists[j][i] failures share the success tail); harness
// escapes g_streamIndex/g_localOwnerId (p289).
bool Func_18CBC0(SStreamCopy *self)
{
    SStreamArena a;
    a.buf = 0;
    a.used = 0;
    a.align = 4;
    if (self->base == 0) {
        unsigned held;
        if (g_localOwnerId == 2)
            held = g_lockOwner2.TryAcquire(g_localOwnerId);
        else
            held = g_lockOther.TryAcquire(g_localOwnerId);
        self->base = held;
        if (self->base == 0) {
            a.Release();
            return false;
        }
    }
    unsigned lockSize = g_localOwnerId == 2 ? g_lockOwner2.pad : g_lockOther.pad;
    a.Init(self->base, lockSize);
    SStreamIndexView *idx = (SStreamIndexView *)g_streamIndex;
    unsigned short count = idx->m_40;
    unsigned char nbytes = idx->m_36;
    self->matrices = (CMatrix *)a.Alloc(count * 0x40, 0x10);
    if (!self->matrices) { a.Release(); a.Release(); return true; }
    for (int i = 0; i < count; i++) {
        const CMatrix *s = &idx->m_48[i];
        CMatrix *d = &self->matrices[i];
        d->row[0] = s->row[0];
        d->row[1] = s->row[1];
        d->row[2] = s->row[2];
        d->row[3] = s->row[3];
    }
    self->bytes = (unsigned char *)a.AllocBytes(nbytes);
    if (!self->bytes) { a.Release(); a.Release(); return true; }
    for (int i = 0; i < nbytes; i++)
        self->bytes[i] = idx->m_44[i];
    self->counts = (unsigned char **)a.Alloc(idx->m_54 * 4, 4);
    if (!self->counts) { a.Release(); a.Release(); return true; }
    for (int j = 0; j < idx->m_54; j++) {
        self->counts[j] = (unsigned char *)a.AllocBytes(nbytes);
        if (!self->counts[j]) {
            a.ReleaseHooks();
            return true;
        }
    }
    for (int j = 0; j < idx->m_54; j++)
        for (int i = 0; i < nbytes; i++)
            self->counts[j][i] = idx->m_4c[j][i];
    self->lists = (SStreamRun ***)a.Alloc(idx->m_54 * 4, 4);
    if (!self->lists)
        goto out;
    for (int j = 0; j < idx->m_54; j++) {
        self->lists[j] = (SStreamRun **)a.Alloc(nbytes * 4, 0x10);
        if (!self->lists[j]) {
            a.ReleaseHooks();
            return true;
        }
        for (int i = 0; i < nbytes; i++) {
            self->lists[j][i] = (SStreamRun *)a.Alloc(self->counts[j][i] * 4, 2);
            if (!self->lists[j][i])
                goto out;
        }
    }
    for (int j = 0; j < idx->m_54; j++)
        for (int i = 0; i < nbytes; i++)
            for (int k = 0; k < self->counts[j][i]; k++) {
                self->lists[j][i][k].value = idx->m_50[j][i][k].value;
                self->lists[j][i][k].index = (unsigned char)i;
                self->lists[j][i][k].zero = 0;
            }
    self->m_10 = count;
    self->m_12 = nbytes;
    self->m_0c = 0;
    memset(self->m_1c, 0, sizeof(self->m_1c));
out:
    a.ReleaseHooks();
    return true;
}

// FUNCTION: 0x0018d020
// esc48_constsched: the +0x133C/+0x1348 pair is a two-trip loop; the fully unrolled loop ends a scheduling
// region, so the shared `mov edx,1` is loaded right after it (before the +0x19AA store), as in the game.
void ResetModelState(CB3AICar *self)
{
    CModelFlat *m = (CModelFlat *)self;
    m->m_1970 = 0;
    m->m_1974 = 0;
    m->m_1980 = 8;
    m->m_50 = 0;
    m->m_3d4 = 0;
    m->m_3a4 = 0;
    m->m_3a8 = 0;
    m->m_42c = 0.0f;
    m->m_45c = 0.0f;
    m->m_48c = 0.0f;
    m->m_4bc = 0.0f;
    m->m_394 = 0x02B9D6F8;
    m->m_390 = 0xFD462907;
    m->m_1924 = 0;
    m->m_1360 = 0;
    m->m_1364 = 0;
    m->m_13b0 = 0;
    m->m_13b4 = 0;
    for (int i = 0; i < 2; i++)
        m->m_133c[i].m_00 = 0;
    m->m_19aa = true;
    m->m_19a4 = 0;
    m->m_18a0 = 0;
    m->m_197c = 0;
    m->m_1978 = 1;
}

// ---- racer accessors ----

// FUNCTION: 0x0018caf0
int RacerSection(CRacer *racer)
{
    CRacerView *r = (CRacerView *)racer;
    if (r->m_27d9) {
        if (g_752D80)
            return WorldSectionAt(&g_worldStreams[r->m_27d0], (const CVec4 *)(g_playerFlows[r->m_27d0].m_context + 0x30));
        return r->m_18f4;
    }
    CLocalSlotView *slot = (r->m_27d0 < g_localCountA) ? (CLocalSlotView *)&g_localSlotA + r->m_27d0 : 0;
    return slot->m_216;
}

// ---- retiring a racer ----

// FUNCTION: 0x0018e050
void CRacer::Retire(int reason)
{
    // esc66: reason stays on the stack as in the game even when no aligned caller forces it (ScoreUpdate
    // 0x1935F0 calls through a wrapper so this subtree keeps its register params).
    CONV_STACK(reason);
    CRacerView *r = (CRacerView *)this;
    ((CSessionView *)g_session)->m_mode->OnRetire(this, reason);
    r->m_18f0 = r->m_18d0;
    r->m_18f4 = ((CSlotCarView *)g_slotCars[r->m_19bc].car)->m_216;
    progress.Func_1986A0(reason);    // 0x1986A0, score.cpp (CRaceProgress in ESI)
    if (!g_64B30C) {
        *(CProgressCopy *)((char *)this + 0x16D0) = *(CProgressCopy *)&progress;
        if (reason == 1) {
            int *counter = (int *)((char *)&g_raceState + 8);
            ++*counter;
            *(short *)((char *)this + 0x16D0) = (short)*counter;
        }
    }
}

// ---- C_vt_003B11C8 ----

// 0x10A960 (this=EAX, the slot car; src/vehicle/C_vt_003B1108.cpp): re-seeds the car's force accumulators.
extern void Func_10A960(CPlayerCar *car);

// FUNCTION: 0x0018c3d0
bool C_vt_003B11C8::Slot7()
{
    if (m_voice == 0) {
        // esc204: the claim is the loop's own arm (the game places it after the return and jumps back to the
        // store); `unsigned i` gives the `cmp offset,0x708; jb` exit; the set pointer gives the found arm's
        // set+i*0x168 base (flag +0x615, voice +0x550).
        CVehicleAudioAI *found;
        if (g_session != (CSnapSession *)&g_tracker && g_session != (CSnapSession *)&g_frontEnd) {
            CVehicleAudioSet *set = &g_vehicleAudioMgr.m_set;
            for (unsigned i = 0; i < 5; i++) {
                if (!((CAIVoiceView *)&set->m_ai[i])->m_c5) {
                    ((CAIVoiceView *)&set->m_ai[i])->m_c5 = true;
                    found = &set->m_ai[i];
                    goto have;
                }
            }
        }
        found = 0;
    have:
        m_voice = found;
    }
    CVehicleAudioAI *v = m_voice;
    if (v) {
        CgsID id = *(CgsID *)&m_1970;
        return v->Init(id, m_slot);
    }
    return true;
}

// FUNCTION: 0x0018e6b0
void C_vt_003B11C8::Slot8(bool restart)
{
    CPlayerCar *car = (CPlayerCar *)g_slotCars[m_slot].car;
    if (restart) {
        m_179c = 1;
        Func_10A960(car);
        return;
    }
    car->m_flags1353 |= 0x18;
    Func_104840(0, car);
    m_179c = 3;
    Func_10A960(car);
}

// ---- 0x18E710: speed history of a model (four samples) and the spread between its fastest and slowest ----
struct CModelSpeedView
{
    char  pad0000[0x40];
    CVec4 m_velocity;                   // +0x40
    char  pad0050[0x1908 - 0x50];
    int   m_head;                       // +0x1908 index of the next sample
    float m_spread;                     // +0x190C max - min of the samples
    float m_samples[4];                 // +0x1910
};

// FUNCTION: 0x0018e710
void UpdateSpeedSpread(CModelSpeedView *m)
{
    m->m_samples[m->m_head] = m->m_velocity.Length();
    m->m_head = (m->m_head + 1) % 4;
    float hi = m->m_samples[0];
    float lo = hi;
    for (int i = 1; i < 4; i++) {
        if (lo > m->m_samples[i])
            lo = m->m_samples[i];
        else if (m->m_samples[i] > hi)
            hi = m->m_samples[i];
    }
    m->m_spread = hi - lo;
}

// ---- CB3PlayerCar slot 1 (0x18C510): per-frame update of the front-end/AI model ----
#include "debug/entitymgr.h"
// hud/racestate.h redefines CPlayerCar (clashes with vehicle/playercar.h): the CCarMgr view it declares,
// same layout, with the out-of-line GetPlayerCar at 0x1A8F0 (this=ECX, player=EAX).
// esc681 (behaviour fix): the two cars are 0x4AD0 apart (racestate.h's CPlayerCar). This TU sees
// vehicle/playercar.h's shorter CPlayerCar, so `&cars[player]` had the wrong stride here, and the whole-program
// link kept THIS copy of ?GetPlayerCar@CCarMgr@@ (one COMDAT per name): 0x1A8F0 differed by `imul eax,eax,0x1560`
// for the game's 0x4AD0, and player 2's car would have been wrong. The stride is written out so both copies agree.
struct CCarMgr
{
    enum { kPlayerCarStride = 0x4AD0 };
    char        pad00000[0x1CB80];
    char        cars[2 * kPlayerCarStride];     // +0x1CB80: CPlayerCar[2]
    char        pad26120[0xE6C80 - 0x1CB80 - 2 * kPlayerCarStride];
    int         numPlayers;             // +0xE6C80
    __declspec(noinline) CPlayerCar *GetPlayerCar(int player)
    {
        if (player < numPlayers)
            return (CPlayerCar *)&cars[player * kPlayerCarStride];
        return 0;
    }
};
#define g_carMgr IN_OBJECT(g_world, 0x3c910, CCarMgr *)  // 0x0064B310
struct CModelSlot1View
{
    char          pad0000[0x18FA];
    bool          m_18fa;               // +0x18FA
    char          pad18FB[0x190C - 0x18FB];
    float         m_190c;               // +0x190C
    char          pad1910[0x19D0 - 0x1910];
    CVec4         m_19d0;               // +0x19D0
    char          pad19E0[0x1A00 - 0x19E0];
    CAIPlanner    m_planner;            // +0x1A00
};
struct CModelStateView
{
    char          pad0000[0x134C];
    int           m_134c;               // +0x134C
    char          pad1350[0x2440 - 0x1350];
    char         *m_car;                // +0x2440 (speed at +0xBC)
    char          pad2444[0x2480 - 0x2444];
    char          m_fx[0x34C];          // +0x2480 (bytes +0x118, +0x11A, dword +0x334)
    char          pad27cc[0x27D0 - 0x2480 - 0x34C];
    int           m_27d0;               // +0x27D0
    float         m_27d4;               // +0x27D4
    bool          m_27d8;               // +0x27D8
};
// The model object as 0x18D790 sees it (vtable 0x3B11C8 family): the road-key tracking fields and the slots it calls.
class CModelSlot1
{
public:
    // esc680: 0x18D790 IS the family base's own slot 1 (esc56's dead base-class virtual: its three callers are the
    // slot-1 overrides 0x18C3B0 / 0x18C510 / 0x170820, which call it qualified; the base vtable is discarded).
    // Virtual, it keeps thiscall (this=ECX) in the whole program and the 0x18C3B0 override is the game's bare
    // `jmp`; as a plain member the whole-program link gave it this=EDI. Always call it qualified.
    virtual void S0(); virtual void Func_18D790(); virtual void S2(); virtual void S3(int a);
    virtual void Slot4();
    virtual void S5(); virtual void S6(); virtual void S7();
    virtual void Slot8(bool restart);

    char            pad10[0x30 - 0x10];
    CVec4           m_30;               // +0x30
    CVec4           m_40;               // +0x40 (the position the key is acquired for)
    char            pad50[0x10D8 - 0x50];
    int             m_10d8;             // +0x10D8
    char            pad10DC[0x1798 - 0x10DC];
    int            *m_1798;             // +0x1798
    char            pad179C[0x18C4 - 0x179C];
    CKeyHandle     *m_key;              // +0x18C4
    unsigned short  m_node;             // +0x18C8
    unsigned char   m_keyFlag;          // +0x18CA
    char            pad18CB;
    float           m_keyOut;           // +0x18CC
    int             m_18d0;             // +0x18D0
    char            pad18D4[0x18E0 - 0x18D4];
    CVec4           m_18e0;             // +0x18E0
    char            pad18F0[0x18F8 - 0x18F0];
    bool            m_18f8;             // +0x18F8
    char            pad18F9;
    bool            m_18fa;             // +0x18FA
    bool            m_18fb;             // +0x18FB
    bool            m_18fc;             // +0x18FC
    char            pad18FD[2];
    bool            m_18ff;             // +0x18FF
    char            pad1900[4];
    int             m_1904;             // +0x1904
    char            pad1908[0x1920 - 0x1908];
    int             m_1920;             // +0x1920
    char            pad1924[0x19A8 - 0x1924];
    bool            m_19a8;             // +0x19A8
    char            pad19A9[2];
    bool            m_19ab;             // +0x19AB
    char            pad19AC[0x19BC - 0x19AC];
    signed char     m_slot;             // +0x19BC
    bool            m_19bd;             // +0x19BD
    char            pad19BE[0x27D0 - 0x19BE];
    int             m_27d0;             // +0x27D0
};
typedef char CheckSize_CModelSlot1[offsetof(CModelSlot1, m_27d0) == 0x27D0 && offsetof(CModelSlot1, m_1920) == 0x1920 && offsetof(CModelSlot1, m_slot) == 0x19BC ? 1 : -1];
extern void Func_17AF50(char *fx);                          // 0x17AF50 (fx=EDI; fx_001.cpp)
extern void __stdcall Func_18C940(CB3PlayerCar *self, bool pointToPoint);   // 0x18C940 (ret 8)
// The player's respawn placement (0x114D10 -> 0x119C00 -> 0x11FE90 -> racer slot 4 0x18C820 -> here -> 0x18E3E0); as
// a trap the car stayed where it crashed, and a wreck off the road was respawned in the terrain and re-crashed by
// 0x11C24E at once (mvploop58). Compiled in harness builds since esc500: FindFreeRoadNode 0x18E2F0 is an `inline`
// member (see there), which stops Slot4's aligned frame from re-homing IsRacerIdFree's EBX id. History below.
// esc76: promotion tried and reverted (IsRacerIdFree 0x18E2A0 MATCH -> differs). With this body compiled,
// FindFreeRoadNode 0x18E2F0 gets its second caller (as in the game) and its own (NONMATCHING) allocation
// changes: it holds the track pointer in EBX in the loop (`mov ebx,[edx+8]`) and grows to sub esp,8 (game:
// push ecx), so it can no longer pass IsRacerIdFree's id in EBX and LTCG moves that parameter to the stack
// (`push ebp; push ecx; call`). The fix is FindFreeRoadNode's body (keep EBX free for the id: the game
// keeps dir in EBP and the flag byte in BL), not this function. build/agent_esc76/showvm.txt.
// esc471 bisect (drafts build, build/agent_esc471/vehicle_vehiclemodel_e*.txt): the flip of IsRacerIdFree's id from EBX
// to the stack comes from 0x18C940's two FindFreeRoadNode calls (both replaced by byte reads: IsRacerIdFree MATCH,
// FindFreeRoadNode back to 27). NOT the cause: the driver's direct IsRacerIdFree call, out pointers into self
// (static locals instead: same), the driver's extra FindFreeCalls sites (3 -> 1: same), `int` vs `(unsigned short)`
// node (same). With the calls FindFreeRoadNode spills `s` and keeps nextNode in BX (game: s in EBX, nextNode in a slot).
// esc481 (drafts build: 0x18C940 107, FindFreeRoadNode 27 -> 93, IsRacerIdFree 28): also NOT the cause: `found` kept in
// a stack byte as in the game (0x18C98A mov byte [esp+0x13],0; MATCH_VOLATILE diagnostic: 104, no flip change), and
// dropping all three driver FindFreeRoadNode call sites (0x18C940's two remain): no change.
// esc498 (3 s mini, build/agent_esc498/m0.cpp): any __m128 holder above the chain re-homes the id, even a deleted
// `_mm_setzero_ps()` member store like Slot4's; FindFreeRoadNode body variants cannot win EBX back (ltcg-matching.md).
// esc500: the aligned context does not travel through a call edge whose caller is an inline candidate. With
// FindFreeRoadNode `inline` (still called out of line, as in the game) IsRacerIdFree MATCHes with this body compiled;
// `inline` on this function instead does the same in the harness but leaves the 0x18C820 -> 0x1709F0 path open.
// Where a racer stands on the road graph (0x18C940): its segment and node.
struct CRoadPos
{
    char            pad0000[0x18C4];
    CRoadSeg       *m_seg;              // +0x18C4
    unsigned short  m_node;             // +0x18C8
};
extern void __stdcall Func_18E3E0(CB3PlayerCar *self);     // 0x18E3E0 (ret 4; not decompiled)
// esc646: 0x18C940 calls the 16-aligned 0x18E3E0 through this wrapper. Called directly, 0x18E3E0 (an `and esp,-16`
// function) makes 0x18C940 a NEED callee: the aligned Slot4 0x18C820 pads for it and then CB3PlayerCar::Slot1
// 0x18C510, its other caller, grows an `and esp,-16; sub esp,8` frame the game doesn't have (15 -> 65 since esc500
// compiled this body). NEED is judged before inlining (esc97), so the wrapper hides the W callee: Slot1 15, this 107 -> 60.
static __forceinline void PlaceAtFreeNode(CB3PlayerCar *self) { Func_18E3E0(self); }

// FUNCTION: 0x0018c940
// w20a: 60 -> MATCH by porting the whole source shape of the matched twin 0x1709F0 (CB3AICar::Func_1709F0, ai/C_vt_003B1204.cpp):
// `side = pointToPoint != 0`, a `nodes` local, `pnode = &P->m_node` read once, the walk, then `pseg = &P->m_seg` taken AFTER
// the walk, `done = Find(..) ? true : found` with `found` MATCH_VOLATILE (the game's zeroed byte [esp+0x13]), `start = node`
// after the first call and the retry loop as `if (Find(..) || node == start) break`, final flags read through *pseg/*pnode.
// (Before: score 107 / 60 with the PlaceAtFreeNode wrapper; ECX/EDX order, the start slot and `found` all came from this shape.)
// Walks the racer's road position to the end of the chain of linked segments in the travel direction, then
// searches (wrapping on a looped track) from there for the first free node and handles its node flags.
void __stdcall Func_18C940(CB3PlayerCar *self, bool pointToPoint)
{
#define P ((CRoadPos *)self)
    // w20a: the shape of the matched twin 0x1709F0 (CB3AICar::Func_1709F0): `side`, a `nodes` local, the node
    // position read through a pointer to the driver's m_node, the seg pointer taken after the walk.
    CRoadSeg *seg = P->m_seg;
    if (!seg)
        return;
    int side = pointToPoint != 0;
    CRoadNode *nodes = seg->m_track->m_nodes;
    unsigned short *pnode = &P->m_node;
    int node = *pnode;
    unsigned char next = nodes[node].m_seg[side];
    unsigned short nextNode = nodes[node].m_next[side];
    MATCH_VOLATILE bool found = false;   // MATCH_VOLATILE: the game's zeroed byte local [esp+0x13], read only after a failed first call (as 0x1709F0)
    while (next != 0xFF) {
        seg = &g_roadSegs[next];
        node = nextNode;
        nodes = seg->m_track->m_nodes;
        next = nodes[node].m_seg[side];
        nextNode = nodes[node].m_next[side];
    }
    CRoadSeg **pseg = &P->m_seg;
    bool done = seg->FindFreeRoadNode(node, (CRacer *)self, pointToPoint, pseg, pnode) ? true : found;
    int start = node;
    while (!done) {
        CRoadTrack *t = seg->m_track;
        node++;
        if (node >= t->m_count) {
            if (t->m_loops)
                node -= t->m_count;
            else
                node = start;
        }
        if (seg->FindFreeRoadNode(node, (CRacer *)self, pointToPoint, pseg, pnode) || node == start)
            break;
    }
    if ((*pseg)->m_track->m_nodes[*pnode].m_flags & 0xC0)
        PlaceAtFreeNode(self);
    else
        PlaceAtFreeNode(self);
}

#undef P

// What 0x18C820 reads of the racer beyond the declared members.
struct CSlot4View
{
    char    pad0000[0x10D8];
    int     m_10d8;                     // +0x10D8
    char    pad10DC[0x27D8 - 0x10DC];
    bool    m_27d8;                     // +0x27D8
};

// FUNCTION: 0x0018c820
void CB3PlayerCar::Slot4()
{
    CLocalSlotView *MATCH_VOLATILE slot;   // MATCH_VOLATILE: only form found (plain loses MATCH 0x18C820)
    if (m_27d0 < g_localCountA)
        slot = (CLocalSlotView *)&g_localSlotA + m_27d0;
    else
        slot = 0;
    // esc199: the game reads the byte at 0x73A19A (CRaceState +0x16), not pointToPoint (+0x14); TODO(merge): name it in game/racers.h
    Func_18C940(this, *((bool *)&g_raceState + 0x16));
    if (((CSlot4View *)this)->m_27d8) {
        CB3AICar *ai = (CB3AICar *)this;
        CB3AICar::Func_1709F0(ai, *((bool *)&g_raceState + 0x16));
        m_18fa = false;
        ai->m_18fb = true;
        ai->m_19c0.v = _mm_setzero_ps();
        ai->m_19d0.v = _mm_setzero_ps();
        ai->m_planner.Reset();
    } else {
        m_18fa = false;
        ((CB3AICar *)this)->m_18fb = true;
    }
    CPlayerFlow *flow = &g_playerFlows[m_27d0];
    if (CurrentStateId(&g_playerFlows[m_27d0]) != 0xBA38E7C8878337FFui64) {
        if (!g_noFrontEndReturn && ((CSlot4View *)this)->m_10d8 != 1 && ((CSlot4View *)this)->m_10d8 != 5)
            flow->Notify(0x11, 0);
        else
            flow->Notify(0x14, 0);
    }
    g_hudManager.players[m_27d0].SetState(1);
}

// FUNCTION: 0x0018c3b0 ?Slot1@C_vt_003B11C8@@UAEXXZ
void C_vt_003B11C8::Slot1() { ((CModelSlot1 *)this)->CModelSlot1::Func_18D790(); }

// FUNCTION: 0x0018c3c0 ?Slot2@C_vt_003B11C8@@UAEXXZ
void C_vt_003B11C8::Slot2() { ((CB3AICar *)this)->Func_18DD20(); }

// esc598: the CVec4 zero store lives in a call-free forceinline helper. Written in Slot1's own body it makes Slot1 a
// 16-class caller of CB3AICar::Slot1 0x170820, and in the whole-program link that re-homes TargetSpeedA/B's EBX
// `this` (0x172BC0/0x172D20, four levels down: Slot1 -> Update 0x171A10 -> CalculateDesiredSpeed/UpdateTargetSpeed)
// on the stack (sublink ai_016 + C_vt_003B1204 + vehiclemodel; the same rule as CopyDriverDir in ai_016, esc570).
static __forceinline void ZeroModelDir(CModelSlot1View *v)
{
    v->m_19d0 = CVec4(_mm_setzero_ps());
}

// FUNCTION: 0x0018c510 (MATCH l2w 15 -> 0: a ternary with equal arms at the 0x18C940 call. Before: esc288 behaviour fix: the byte is CRaceState +0x16 (0x73A19A, as Slot4 reads it), the
// body read pointToPoint (+0x14) and the masked diff hid it; score unchanged at 15. The byte is pushed via xor ecx,ecx / mov cl, the game uses xor eax,eax / mov al (+1 byte); all else identical; tried: bool/int/!= 0/unsigned char argument, inline_depth(0) (breaks CVec4 inlining), noinline GetPlayerCar view, real-body / EAX-clobbering Func_10A960 stand-in (no change); suspect: the Func_18C940 stand-in or its declaration, since Slot4 0x18C820 shows the same xor/mov pattern at its call; best score 15; esc646: 65 from esc500 to esc645 (aligned frame through 0x18C940's direct call of the aligned 0x18E3E0; PlaceAtFreeNode wrapper there), 15 again)
// f38h (15, 15 forms, docs/research/batches/f38h.md): a `bool side` local after Func_10A960, `(CB3PlayerCar *)s`,
// car declared at the top, a CVehicle local, `int idx = m_27d0`, Func_11F890's result in a local, a `CCarMgr *mgr`
// local: no change; the local before Func_10A960 74, `(int)byte != 0` 21, the m_27d4 store after GetPlayerCar 35.
// Diagnostic: without the Func_10A960 call the byte load is scheduled above `mov edi,eax` and takes ECX because
// EAX holds the car; with the call it stays ECX. The game's 0x10A960 keeps EAX and writes ECX, as the stand-in does.
// f42a (15): the Func_10A960 stand-in as `extern inline __declspec(noinline)` (COMDAT = clobber-all, RULES f1d):
// no change in any function of the TU, so the ECX pick is not the callee's clobber set.
void CB3PlayerCar::Slot1()
{
    CModelStateView *s = (CModelStateView *)this;
    char *fx = s->m_fx;
    if (fx[0x11A]) {
        fx[0x118] = 0;
        Func_17AF50(fx);
        *(int *)(fx + 0x334) = 0;
    }
    if (s->m_27d8) {
        ((CB3AICar *)this)->CB3AICar::Slot1();
        if (!m_18fa && ((CModelSlot1View *)this)->m_190c < 0.5f
            && 5.0f > *(float *)(s->m_car + 0xBC) * 2.2369363f
            && g_session && ((CSessionView *)g_session)->m_mode
            && ((CSessionView *)g_session)->m_mode->PlayerWaiting(m_27d0)) {
            if (s->m_27d4 == -1.0f) {
                s->m_27d4 = 0.25f;
                return;
            }
            s->m_27d4 -= g_frameTime;
            if (s->m_27d4 <= 0.0f) {
                s->m_27d4 = -1.0f;
                CPlayerCar *car = g_carMgr.GetPlayerCar(m_27d0);
                Func_10A960(car);
                // esc288: +0x16 (0x73A19A) as in Slot4, not pointToPoint (+0x14). l2w: the ternary decides nothing (equal arms) and
                // leaves no instruction; it only turns the scratch registers one step (15 without it).
                Func_18C940(this, s ? *((bool *)&g_raceState + 0x16) : *((bool *)&g_raceState + 0x16));
                ((CVehicle *)car)->Func_11F890(1, 0);
            }
        } else {
            s->m_27d4 = -1.0f;
        }
    } else {
        ((CModelSlot1 *)this)->CModelSlot1::Func_18D790();
        ((CB3AICar *)this)->Func_1711B0();
        if (s->m_134c == 3) {
            if (s->m_27d8 != true) {
                s->m_27d8 = true;
                ZeroModelDir((CModelSlot1View *)this);
                ((CModelSlot1View *)this)->m_planner.Reset();
            }
            g_hudManager.players[m_27d0].SetState(4);
        }
    }
}

// What 0x18C6F0 reads of the model: the claimed audio voice, the car id and the slot.
struct CVoiceHolderView
{
    char          pad00[0x1924];
    CVehicleSound *m_voice;             // +0x1924
    char          pad1928[0x1970 - 0x1928];
    CgsID         m_id;                 // +0x1970
    char          pad1978[0x19BC - 0x1978];
    signed char   m_slot;               // +0x19BC
};
// The in-use flag at +0xC5 of a player engine voice (stride 0x1A0).
struct CPlayerVoiceView
{
    char pad00[0xC5];
    bool m_c5;
    char pad_c6[0x1A0 - 0xC6];
};

// FUNCTION: 0x0018c6f0
// esc204: it returns bool (the hoisted `mov al,1` is the `return true`), 0x18C3D0's loop form. esc244 (ddc): the
// voice in a local, the id read through a CgsID cast, the slot inline in the Init call (Init's argument
// registers then agree: slot=EDI, id=EAX/EDX).
bool CB3PlayerCar::Slot7()
{
    CVoiceHolderView *self = (CVoiceHolderView *)this;
    if (self->m_voice == 0) {
        // esc204: 0x18C3D0's form (claim in the loop arm, unsigned index, set pointer, goto to the store).
        CVehicleSound *found;
        if (g_session != (CSnapSession *)&g_tracker && g_session != (CSnapSession *)&g_frontEnd) {
            CVehicleAudioSet *set = &g_vehicleAudioMgr.m_set;
            for (unsigned i = 0; i < 2; i++) {
                if (!((CPlayerVoiceView *)&set->m_player[i])->m_c5) {
                    ((CPlayerVoiceView *)&set->m_player[i])->m_c5 = true;
                    found = &set->m_player[i];
                    goto have;
                }
            }
            for (unsigned i = 0; i < 5; i++) {
                if (!((CAIVoiceView *)&set->m_ai[i])->m_c5) {
                    ((CAIVoiceView *)&set->m_ai[i])->m_c5 = true;
                    found = &set->m_ai[i];
                    goto have;
                }
            }
        }
        found = 0;
    have:
        self->m_voice = found;
    }
    CVehicleSound *v = self->m_voice;
    if (v) {
        CgsID id = *(CgsID *)&self->m_id;
        return v->Init(id, self->m_slot);
    }
    return true;
}

// ---- p90_veh ----
#include "core/loadqueue.h"
#include "frontend/screenload.h"
#include "app/racetask.h"
#include "gamemodes/carparts.h"
#include "ai/airoad.h"
#include "physics/corona.h"
#include "cg1/viewcamera.h"
#include "render/graphicsmgr.h"
#include "core/matrix.h"

// What 0x18C2C0 resets of the model object: the input record at +0x19C0 (CPlayerInput's layout).
struct CModelInputView
{
    char          pad0000[0x19C0];
    CVec4         m_19c0, m_19d0, m_19e0, m_19f0;   // +0x19C0 basis and position
    CVec4         m_1a00, m_1a10;                   // +0x1A00
    unsigned char m_throttle : 5, m_hi : 3;         // +0x1A20
    signed char   m_steer;                          // +0x1A21
    unsigned char m_gear : 3, m_f8 : 1, m_f10 : 1, m_top : 3; // +0x1A22
    bool          m_1a23, m_1a24, m_1a25, m_1a26;   // +0x1A23
    int           m_1a28;                           // +0x1A28
    char          pad1A2C[4];
    CVec4         m_1a30;                           // +0x1A30
    bool          m_1a40;                           // +0x1A40
    char          pad1A41[0x1A50 - 0x1A41];
    CVec4         m_1a50, m_1a60, m_1a70, m_1a80;   // +0x1A50
    int           m_1a90;                           // +0x1A90
    bool          m_1a94, m_1a95;                   // +0x1A94
    char          pad1A96[0x1AA0 - 0x1A96];
    bool          m_1aa0;                           // +0x1AA0
};

// FUNCTION: 0x0018c2c0
// (esc244: matches with ddc's body, the chained `m_1a94 = m_1a23 = false` and the +0x1A22 byte masked through a
// byte pointer. Earlier history, when it differed: the game stores the masked +0x1A22 byte right after +0x1A21 (before +0x1A24..0x1A28), ours after +0x1A28; tried: |= mask in place, local keep byte; esc85: five 1-bit bitfields cleared (same code), the clear before the +0x1A20/21 stores, the three stores in a forceinline helper (no change); sv47_10: char bitfields for +0x1A20/+0x1A22 in either order, the &= after +0x1A28 (all score 10), one unsigned-int bitfield word for +0x1A20..23 (15, dword and/or); sv82_10: the +0x1A20..22 group before the vector stores (47: the whole RMW moves up with it); suspect: scheduler priority from something outside this body, e.g. the original reset was an inline CPlayerInput helper; best score 10)
void C_vt_003B11C8::Slot0()
{
    CModelInputView *v = (CModelInputView *)this;
    v->m_1a94 = v->m_1a23 = false;
    v->m_1a95 = false;
    v->m_19c0 = g_vecX;
    v->m_19d0 = g_vecY;
    v->m_19e0 = g_vecZ;
    v->m_19f0 = g_vecOrigin;
    v->m_1a00 = CVec4(_mm_setzero_ps());
    v->m_1a10 = CVec4(_mm_setzero_ps());
    // esc244 (ddc): the +0x1A22 byte read before the +0x1A20/21 stores and written back masked after them
    // (gear/f8/f10 cleared, top kept) puts its store right after +0x1A21's, as the game.
    unsigned char *flags = (unsigned char *)&v->m_steer + 1;
    unsigned char keep = *flags;
    v->m_throttle = 0;
    v->m_hi = 0;
    v->m_steer = 0;
    *flags = keep & 0xE0;
    v->m_1a24 = false;
    v->m_1a25 = false;
    v->m_1a26 = false;
    v->m_1a28 = 0;
    v->m_1a30 = CVec4(_mm_setzero_ps());
    v->m_1a40 = false;
    v->m_1a50 = g_vecX;
    v->m_1a60 = g_vecY;
    v->m_1a70 = g_vecZ;
    v->m_1a80 = g_vecOrigin;
    v->m_1a90 = 0;
    v->m_1aa0 = true;
    ((CModelBase *)this)->CModelBase::Slot0();
}

// ---- p349_vehi: 0x18D0E0, the .bgv model loader state machine ----
#include "assets/idlist.h"
#include "vehicle/vehiclemodelset.h"
#include "game/locks.h"
// The session's mode object (g_session+0x1B8): only slot 60 (+0xF0) is called here, with the model slot.
class CSessionSlotMap
{
public:
    virtual void V00(); virtual void V01(); virtual void V02(); virtual void V03(); virtual void V04(); virtual void V05(); virtual void V06(); virtual void V07(); virtual void V08(); virtual void V09(); virtual void V10(); virtual void V11(); virtual void V12(); virtual void V13(); virtual void V14(); virtual void V15(); virtual void V16(); virtual void V17(); virtual void V18(); virtual void V19(); virtual void V20(); virtual void V21(); virtual void V22(); virtual void V23(); virtual void V24(); virtual void V25(); virtual void V26(); virtual void V27(); virtual void V28(); virtual void V29(); virtual void V30(); virtual void V31(); virtual void V32(); virtual void V33(); virtual void V34(); virtual void V35(); virtual void V36(); virtual void V37(); virtual void V38(); virtual void V39(); virtual void V40(); virtual void V41(); virtual void V42(); virtual void V43(); virtual void V44(); virtual void V45(); virtual void V46(); virtual void V47(); virtual void V48(); virtual void V49(); virtual void V50(); virtual void V51(); virtual void V52(); virtual void V53(); virtual void V54(); virtual void V55(); virtual void V56(); virtual void V57(); virtual void V58(); virtual void V59();
    virtual int MapSlot(int slot);          // slot 60 (+0xF0)
};
// g_session itself: slot 6 (+0x18) returns a value the loader stores at +0x1394.
class CSessionHandle
{
public:
    virtual void V0(); virtual void V1(); virtual void V2(); virtual void V3(); virtual void V4(); virtual void V5();
    virtual int  Slot6();
};
// The loaded .bgv model data at +0x50 (the value CLock::TryAcquire returns).
struct CBgvData
{
    char          pad00[0x0C];
    signed char   m_0c;                     // +0x0C number of matrices copied to +0x210
    signed char   m_0d;                     // +0x0D number copied to +0x90 (and of scaled values at +0x1C)
    char          pad0e[0x18 - 0x0E];
    float         m_18;                     // +0x18 scale
    float         m_1c[1];                  // +0x1C values
    char          pad20[0x60 - 0x20];
    CBgvData     *m_60;                     // +0x60
    char          pad64[0x69 - 0x64];
    signed char   m_69;                     // +0x69
    char          pad6a[0xB80 - 0x6A];
    CMatrix       m_b80[6];                 // +0xB80
    CMatrix       m_d00[6];                 // +0xD00
};
// A key handle's table: handle+4 -> +8 -> 10-byte records whose first short 0x18D0E0 reads.
struct CKeyRecs { char pad00[8]; unsigned char *m_8; };
struct CKeyHandleView { char pad00[4]; CKeyRecs *m_4; };
struct CKeyPosHolder { char pad00[0x30]; };
// What 0x18D0E0 touches of the model object. The offsets are the game's; the object is a C_vt_003B11C8.
struct CBgvModelView
{
    void             *vptr;                 // +0x00
    char              pad04[0x0C];
    CMatrix           m_10;                 // +0x10 the model matrix
    CBgvData         *m_50;                 // +0x50
    float             m_54, m_58, m_5c, m_60, m_64;
    bool              m_68;                 // +0x68
    signed char       m_69;                 // +0x69
    unsigned char     m_6a;                 // +0x6A
    bool              m_6b;                 // +0x6B
    char              pad6c[0x90 - 0x6C];
    CMatrix           m_90[6];              // +0x90
    CMatrix           m_210[6];             // +0x210
    char              m_390[0x520 - 0x390]; // +0x390 the part-effects object (0x1318F0)
    float             m_520, m_524, m_528;  // +0x520
    int               m_52c;                // +0x52C
    char              pad530[0x560 - 0x530];
    float             m_560[6];             // +0x560
    float             m_578[6];             // +0x578
    char              pad590[0xFF0 - 0x590];
    float             m_ff0, m_ff4, m_ff8, m_ffc, m_1000, m_1004;     // +0xFF0
    char              pad1008[0x1360 - 0x1008];
    void             *m_1360, *m_1364;      // +0x1360
    char              pad1368[0x1394 - 0x1368];
    int               m_1394;               // +0x1394
    char              pad1398[0x13B0 - 0x1398];
    int               m_13b0;               // +0x13B0
    void             *m_13b4;               // +0x13B4
    char              pad13b8[0x1798 - 0x13B8];
    CKeyPosHolder   **m_1798;               // +0x1798
    int               m_179c;               // +0x179C
    char              pad17a0[0x18A0 - 0x17A0];
    int               m_18a0;               // +0x18A0
    float             m_18a4, m_18a8, m_18ac, m_18b0, m_18b4, m_18b8, m_18bc, m_18c0;   // +0x18A4
    CKeyHandle       *m_18c4;               // +0x18C4
    unsigned short    m_18c8;               // +0x18C8
    unsigned char     m_18ca;               // +0x18CA
    char              pad18cb;
    float             m_18cc;               // +0x18CC
    int               m_18d0;               // +0x18D0
    char              pad18d4[0x18F0 - 0x18D4];
    int               m_18f0, m_18f4;       // +0x18F0
    bool              m_18f8, m_18f9, m_18fa, m_18fb, m_18fc, m_18fd, m_18fe, m_18ff, m_1900, m_1901;   // +0x18F8
    char              pad1902[2];
    int               m_1904, m_1908;       // +0x1904
    float             m_190c, m_1910, m_1914, m_1918, m_191c;   // +0x190C
    char              pad1920[0x1930 - 0x1920];
    CVec4             m_1930[4];            // +0x1930
    int               m_1970, m_1974, m_1978;   // +0x1970
    char              pad197c[0x19A4 - 0x197C];
    int               m_19a4;               // +0x19A4 the load request id
    bool              m_19a8;               // +0x19A8
    bool              m_19a9;               // +0x19A9
    bool              m_19aa;               // +0x19AA set when the load completes
    bool              m_19ab;               // +0x19AB
    float             m_19ac;               // +0x19AC
    float             m_19b0, m_19b4, m_19b8;   // +0x19B0
    signed char       m_19bc;               // +0x19BC
    bool              m_19bd, m_19be;       // +0x19BD
};
typedef char CheckSize_CBgvModelView[offsetof(CBgvModelView, m_19bc) == 0x19BC ? 1 : -1];
typedef char CheckSize_CBgvModelView2[offsetof(CBgvModelView, m_1978) == 0x1978 ? 1 : -1];

// The score objects 0x18D0E0 prepares (src/score/score.cpp; MERGE ITEM: declare in a score header).
struct CB3Score { bool Prepare(int slot); };            // 0x192EA0 (slot=EAX, this=EDI)
struct CB3FinishedScore { bool Prepare(short id); };    // 0x192D70 (this=EAX, id on the stack, ret 4)
struct CSlotState16 { int m_state; char pad[12]; };
extern CSlotState16 g_slotStateA[];     // 0x003FA5A4 (local owner 0)
extern CSlotState16 g_slotStateB[];     // 0x003FA0E4 (local owner 2)
extern CSlotState16 g_slotStateC[];     // 0x003F9DC4 (any other owner)
extern int g_localOwnerId;
bool FixupLoadedModel(void *buffer);    // 0x000310F0 (buffer=ESI)
// esc65: 0x18D0E0 below is aligned (and esp); called directly from it, FixupLoadedModel's callee
// RelocateBlurFile 0x31010 lost its EBX parameter in the final link (esc57). A wrapper with no aligned object.
static __forceinline bool CallFixupLoadedModel(void *buffer) { return FixupLoadedModel(buffer); }

#ifdef B3_MVP   // MVP glue (p593, kept: not proven unneeded): physics/cardamage.h declares the part-effects/damage views (SCarPartFx, CPartEffects) this TU casts to
#include "physics/cardamage.h"
#endif
// esc575: 0x18D0E0 is aligned; called directly from it, Func_1318F0's callees ModelPartMatrix 0x128680 and
// PartProbeExtents 0x131780 lost their EBX parameter in the whole-program link. Called through this forceinline
// wrapper (esc500) they keep it. The body below is under inline_depth(0), where a forceinline helper is not
// expanded (esc568: 0x18D0E0 lost its harness MATCH), so the one call statement is wrapped in inline_depth(1):
// the pragma switches per statement inside a body (esc392), the helper expands, its own call stays out of line.
static __forceinline void PartFxSetup(SCarPartFx *fx, SCarDefinition *def, SCarDamage *damage)
{
    fx->Func_1318F0(def, damage);
}
// esc593: the realigned frame of 0x18D0E0 from a call-free forceinline helper, not a dead CVec4 in the body
// (an __m128 holder above RenderWater 0x3D9E0 in the whole program, esc591's 0x828F0 rule).
static __forceinline void ModelAlign16()
{
    CVec4 frame16_;                     // dead 16-aligned local: the game's frame is realigned (and esp,-16)
    (void)frame16_;
}
// esc681: the same for CIdList::GetVehiclePath 0x157210 (`ebxhunt hunt --ltcgfull 0x157210:eax` names this object
// alone): called directly from the aligned 0x18D0E0 its `out` went to the stack in the whole program (game EAX).
// The helper takes the id's address and does the IndexOf lookup itself: with the lookup left in the caller a
// by-value CgsID parameter loads the low dword first (0x18D0E0 0 -> 78 in its harness), a `const CgsID &` leaves a
// dead `lea` (55), and an `int index` parameter flips an unrelated `lea edi,[esi+eax]` tie 140 rows later (2).
static __forceinline void ModelVehiclePath(const CgsID *id, char *path)
{
    g_vehicleList.GetVehiclePath(path, g_vehicleList.ids[g_vehicleList.IndexOf(*id)]);
}
#pragma inline_depth(0)                 // the game calls GetAltValue (0x18C260) out of line
// FUNCTION: 0x0018d0e0
// Under inline_depth(0): matrix rows copied inline as .v moves (CMatrix::operator= would be a call).
// esc246: matched with ddc's case-23 body (was 248); g_raceState.f10 | f0c order fixes ddc's swapped DATA.
// esc680: the family base's own slot 0 (vehicle/modelbase.h; esc56's dead base-class virtual: its callers are the
// slot-0 overrides 0x18C2C0 (tail jmp) and 0x1706A0). Virtual, so thiscall as in the game.
bool CModelBase::Slot0()
{
    CBgvModelView *v = (CBgvModelView *)this;
#pragma inline_depth(1)                 // esc593: only this statement, so ModelAlign16 expands
    ModelAlign16();
#pragma inline_depth(0)
    switch (v->m_1978) {
    case 1:
    case 24: {
        v->m_19a9 = false;
        int idx;
        if (g_session && *(CSessionSlotMap **)((char *)g_session + 0x1B8))
            idx = (*(CSessionSlotMap **)((char *)g_session + 0x1B8))->MapSlot(v->m_19bc);
        else
            idx = v->m_19bc;
        v->m_1798 = (CKeyPosHolder **)((char *)&g_vehicleModelSet + 0x370 + idx * 4);
        if (g_vehicleModelSet.m_loaded && g_vehicleModelSet.m_altData->m_numBrakeLights > 0 && v->m_18a0 >= 0) {
            int off = v->m_18a0 << 4;
            v->m_1360 = (char *)&g_vehicleModelSet.m_brakeLights + off;
            v->m_1364 = (char *)&g_vehicleModelSet.m_rearLights + off;
            v->m_13b0 = g_vehicleModelSet.GetAltValue();
            v->m_13b4 = &g_vehicleModelSet.m_indicators;
        }
        v->m_1394 = ((CSessionHandle *)g_session)->Slot6();
        v->m_1978 = 2;
    }
    // fall through
    case 2: {
        int owner = g_localOwnerId;
        CLock *lock;
        if (owner == 0)
            lock = (CLock *)&g_slotStateA[v->m_19bc];
        else if (owner == 2)
            lock = (CLock *)&g_slotStateB[v->m_19bc];
        else
            lock = (CLock *)&g_slotStateC[v->m_19bc];
        v->m_50 = (CBgvData *)lock->TryAcquire(owner);
        if (!v->m_50)
            return false;
        char path[0x28];
#pragma inline_depth(1)                 // esc681: only this statement, so ModelVehiclePath expands (see above)
        ModelVehiclePath((CgsID *)&v->m_1970, path);
#pragma inline_depth(0)
        strcat(path, ".bgv");
        int size;
        if (g_localOwnerId == 0)
            size = ((CLock *)&g_slotStateA[0])->pad;
        else if (g_localOwnerId == 2)
            size = ((CLock *)&g_slotStateB[0])->pad;
        else
            size = ((CLock *)&g_slotStateC[0])->pad;
        v->m_19a4 = g_loadQueue.Load(path, &v->m_19aa, v->m_50, size);
        v->m_1978 = 3;
    }
    // fall through
    case 3:
        if (!v->m_19aa)
            return false;
        if (v->m_19a4)
            CallFixupLoadedModel(v->m_50);
        v->m_19a4 = 0;
        v->m_1978 = 23;
    // fall through
    case 23: {
        // esc246 (ddc): the placement through a `def` pointer, the matrix copies as inline row loops, and the
        // six-float blocks (+0xFF0, +0x18A4) zeroed by i<6 loops through float pointers.
        v->m_10.row[0].v = g_vecX.v;
        CMatrix *def = &v->m_10;
        def->row[1].v = g_vecY.v;
        def->row[2].v = g_vecZ.v;
        def->row[3].v = g_vecOrigin.v;
        for (int i = 0; i < v->m_50->m_0d; i++) {
            CMatrix *d = &v->m_90[i];
            const CMatrix *s = &v->m_50->m_b80[i];
            d->row[0].v = s->row[0].v;
            d->row[1].v = s->row[1].v;
            d->row[2].v = s->row[2].v;
            d->row[3].v = s->row[3].v;
        }
        for (int i = 0; i < v->m_50->m_0c; i++) {
            CMatrix *d = &v->m_210[i];
            const CMatrix *s = &v->m_50->m_d00[i];
            d->row[0].v = s->row[0].v;
            d->row[1].v = s->row[1].v;
            d->row[2].v = s->row[2].v;
            d->row[3].v = s->row[3].v;
        }
        float *ff = &v->m_ff0;
        for (int i = 0; i < 6; i++)
            ff[i] = 0.0f;
        if (v->m_69 >= v->m_50->m_60->m_69)
            v->m_69 = v->m_69 % v->m_50->m_60->m_69;
        // The real 0x1318F0 is SCarPartFx::Func_1318F0(def, damage) with this = the part effects (v+0x390), def = v+0x10
        // (its +0x40 is m_50) and damage = v+0x90. (p586: the 3-argument stdcall alias Func_1318F0Part left the
        // target with its declared convention in the final link.)
#pragma inline_depth(1)                 // esc575: only this statement, so PartFxSetup expands (see above)
        PartFxSetup((SCarPartFx *)v->m_390, (SCarDefinition *)def, (SCarDamage *)v->m_90);
#pragma inline_depth(0)
        for (int i = 0; i < v->m_50->m_0d; i++) {
            v->m_560[i] = v->m_50->m_1c[i] * v->m_50->m_18;
            v->m_578[i] = 0.0f;
        }
        v->m_18fa = false;
        float *gaps = &v->m_18a4;
        for (int i = 0; i < 6; i++)
            gaps[i] = 0.0f;
        int idLo = v->m_1970;
        int idHi = v->m_1974;
        v->m_64 = 0.0f;
        v->m_68 = false;
        v->m_6a = 0xFF;
        v->m_6b = false;
        v->m_1900 = false;
        if (idLo == (int)0x81EB4000 && idHi == (int)0x961647D1)
            v->m_1900 = true;
        if (idLo == (int)0x82AE9000 && idHi == (int)0x961647D1)
            v->m_1900 = true;
        v->m_1901 = false;
        if (idLo == (int)0x95EE2E00 && idHi == 0x5B55839B)
            v->m_1901 = true;
        if (idLo == (int)0x81EE2E00 && idHi == (int)0x961647D1)
            v->m_1901 = true;
        if (idLo == (int)0xE2EE2E00 && idHi == 0x5C3791C1)
            v->m_1901 = true;
        if (idLo == 0x21EE2E00 && idHi == (int)0xB8A15FE9)
            v->m_1901 = true;
        if (idLo == 0x4FEE2E00 && idHi == (int)0xB959BADE)
            v->m_1901 = true;
        v->m_18bc = 0.0f;
        v->m_18fd = false;
        v->m_18c0 = 0.0f;
        v->m_179c = 0;
        v->m_18fc = false;
        v->m_19a8 = true;
        v->m_18c4 = 0;
        v->m_18c8 = 0xFF;
        v->m_18ca = 0xFF;
        v->m_18cc = 0.0f;
        v->m_18d0 = -1;
        v->m_19ab = false;
        CVec4 *m = v->m_1930;
        m[0].v = g_vecX.v;
        m[1].v = g_vecY.v;
        m[2].v = g_vecZ.v;
        m[3].v = g_vecOrigin.v;
        v->m_58 = 1.0f;
        v->m_60 = 1.0f;
        float *sc = &v->m_54;
        sc[0] = 0.0f;
        sc[2] = 0.0f;
        float *fx = &v->m_520;
        fx[1] = 1.0f;
        fx[0] = 0.0f;
        fx[2] = 0.0f;
        ((int *)fx)[3] = *(int *)&v->m_50->m_18;
        v->m_19ac = -1.0f;
        v->m_19b4 = 0.0f;
        v->m_19b0 = 0.0f;
        v->m_18f9 = true;
        v->m_18f8 = true;
        v->m_19b8 = 1.2f;
        v->m_18ff = false;
        CKeyPosHolder *holder = *v->m_1798;
        if (holder && g_pickupState[5] > 0) {
            KeyAcquire(&v->m_18c4, &v->m_18ca, &v->m_18cc, false, &v->m_18c8, (CKeyCtx *)((char *)holder + 0x30));
            v->m_18d0 = *(short *)(((CKeyHandleView *)v->m_18c4)->m_4->m_8 + v->m_18c8 * 10);
        }
        v->m_1904 = 0;
        v->m_1908 = 0;
        v->m_190c = 0.0f; v->m_1910 = 0.0f; v->m_1914 = 0.0f; v->m_1918 = 0.0f; v->m_191c = 0.0f;
        if (g_raceState.f10 | g_raceState.f0c) {    // f10 first: f0c | f10 matched with DATA? WRONG (swapped)
            ((CB3Score *)((char *)v + 0x10D0))->Prepare(v->m_19bc);
            if (!g_raceOver)
                ((CB3FinishedScore *)((char *)v + 0x16D0))->Prepare((short)(unsigned)v->m_19bc);
        }
        v->m_18fb = true;
        v->m_18fe = false;
        v->m_19bd = true;
        v->m_19be = true;
        v->m_18f0 = -1;
        v->m_18f4 = -1;
        break;
    }
    }
    return ((C_vt_003B11C8 *)this)->Slot7();    // virtual (the view base only declares slots 0-2)
}
#pragma inline_depth()

// What 0x18DD20 clears on the model object.
struct CModelResetView
{
    char              pad0000[0x50];
    int               m_50;                         // +0x50 set while the part effects are live
    char              pad54[0x1360 - 0x54];
    int               m_1360, m_1364;               // +0x1360
    char              pad1368[0x13B0 - 0x1368];
    int               m_13b0, m_13b4;               // +0x13B0
    char              pad13B8[0x1924 - 0x13B8];
    CVehicleAudioAI  *m_voice;                      // +0x1924
    char              pad1928[0x1978 - 0x1928];
    int               m_1978;                       // +0x1978
    char              pad197C[0x19A4 - 0x197C];
    int               m_19a4;                       // +0x19A4 queued load id
    char              pad19A8[0x19AA - 0x19A8];
    bool              m_19aa;                       // +0x19AA
    char              pad19AB[0x19BC - 0x19AB];
    signed char       m_slot;                       // +0x19BC
};
// CSlotState16 and g_slotStateA/B/C are declared above (p349_vehi, before 0x18D0E0).

// What 0x18DA00 reads and writes of the model object (and of the object at +0x1198, which has the same layout).
struct CModelShakeSrc { char pad00[0x50]; float pad50; };
struct CModelShakeView
{
    char    pad00[0x10];
    CMatrix m_10;                       // +0x10 placement
    CModelShakeSrc *m_50;               // +0x50 (its +0xE88 is the pivot height)
    float   m_54, m_58, m_5c, m_60;     // +0x54 sin/cos pairs of the two wobbles
    char    pad64[0x10DC - 0x64];
    float   m_10dc;                     // +0x10DC
    char    pad10E0[0x1198 - 0x10E0];
    CModelShakeView *m_1198;            // +0x1198 the model it follows
    char    pad119C[0x158C - 0x119C];
    float   m_158c;                     // +0x158C
    char    pad1590[0x1598 - 0x1590];
    float   m_1598;                     // +0x1598
    char    m_159c;                     // +0x159C wobble kind (0 = body roll, 1 = pitch kick)
    char    pad159D[0x1920 - 0x159D];
    int     m_1920;                     // +0x1920
    char    pad1924[0x1930 - 0x1924];
    CMatrix m_1930;                     // +0x1930 replay placement (row 3 = +0x1960)
    char    pad1970[0x19AB - 0x1970];
    bool    m_19ab;                     // +0x19AB
};
// The model-wobble constants (.data 0x3F7368-0x3F7384, non-const so they are loaded, not folded).
static float kShakeDur = 1.25f;         // 0x3F7368
static float kShakeAmpA = 7.5f;         // 0x3F736C
static float kShakeAmpB = 15.0f;        // 0x3F7370
static float kShakeAmpC = 7.5f;         // 0x3F7374
static float kShakeSpinA = 720.0f;      // 0x3F7378
static float kShakeDurB = 0.75f;        // 0x3F737C
static float kShakeAmpD = 10.0f;        // 0x3F7380
static float kShakeSpinB = 720.0f;      // 0x3F7384

// The mark-window test of CRaceProgress::TimeSinceMarkA (0x198190) and its siblings, expanded: true while the
// followed racer's race time (+0x10DC) is within `margin` of its mark at +markOff (a negative mark = unset). Like
// those members it reads the followed racer through the progress pointer (progress +0xC8 = racer +0x1198) at
// every use.
static __forceinline void *ShakeFollowed(CRaceProgress *q) { return *(void **)((char *)q + 0xC8); }
static __forceinline bool ShakeMarkWithin(CRaceProgress *q, int markOff, float margin)
{
    if (0.0f > *(float *)((char *)ShakeFollowed(q) + markOff))
        return false;
    if (*(float *)((char *)ShakeFollowed(q) + 0x10DC) > *(float *)((char *)ShakeFollowed(q) + markOff) + margin)
        return false;
    return true;
}

// racer=ESI. Replay model wobble: for a short window after the follow-time mark, tilts the replay placement about
// the pivot and stores the sin/cos pair of the wobble angle (m_54/m_58 for kind 0, m_5c/m_60 for kind 1).
// FUNCTION: 0x0018da00
// f6a 19 -> MATCH: both window tests are the inlined mark test of CRaceProgress (TimeSinceMarkA's body with the
// mark offset and margin as parameters), called on &racer->progress: the followed racer is then read through the
// progress pointer at each use, which gives the game's scratch registers in the first block and the
// `mov eax,edx` pointer copy in the second (m->m_1198 re-read by hand: 24; an f local or helpers taking f: 19).
// History (esc667: still 19:the second block as nested ifs, one `||` return, one `&&`
// (all 19, same code), `0.0f <= x` / `x >= 0.0f &&` forms (33), first test through m->m_1198 then the f local (19),
// the first block's window test with an extra && (97); esc585: still 19; the scratch picks of the first block (m_50 load, the three
// return-slot lea pushes) are all rotated by one register against the game (game ECX/EDX/EAX/ECX, ours
// EAX/ECX/EDX/EAX) and the second block's `mov eax,edx` copy is missing; tried: m_1198 re-read at both tests or the
// window test (24), a `g = m->m_1198` after the first test, `float lim` (19), one function-level f assigned in both
// blocks with the second block's first test through m->m_1198 (19, the copy does not appear), permuter --gen mix
// 600 s (19); esc296: the game's second block tests f->m_158c through EDX and then a copy (`mov eax,edx`) for the window test, and the first block takes ECX for m_50 while f (EAX) is dead; one `f` shared by both blocks and a `g = f` copy before the window test are both unchanged (19); esc254 from ddc 117 -> 19 (rot declared at the top, t/w shared, nested ifs, the m_1930 copy row by row through a `place` pointer, `const CMatrix &r = rot * *place`, early returns in the second block; frame now 0xBC as the game's); left: register choices (ECX/EDX/EAX) for the lea pushes and the f pointer; earlier: body flow and constants match (fade before angle, per-branch sin*amp, rot*m, row3 -/+ pivot); esc31: the Rotation (0x11900) convention now matches (axis=EAX, pushed return slot) with the driver's game inliner thresholds (HARNESS-LINK /d2:"-inlT56 -inlfcsw20": Rotation then calls Normalise out of line); left: frame 0xAC vs 0xBC because the game copies `ang` into a fresh slot for each inlined Sin(ang) (x not coalesced with ang; one more float slot), and operator* results are read back from the caller's temp ([esp+0x80]) where ours uses [eax] (55 of 82 game operator* call sites read the temp); Sin(<expr>) per call gives the copy but a larger frame; also the game lea edi,[esi+0x1930] after the first row copy; tried: inline_depth(0) in src (inlines nothing else), real vec4.cpp as callee (harness/vehicle/vehiclemodel.vec4.cpp), ternary vs per-branch amplitude, ang-before-fade)
void Func_18DA00(void *racer)
{
    CModelShakeView *m = (CModelShakeView *)racer;
    CMatrix rot;
    CVec4 up;
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    CVec4 pivot;
    pivot.x = 0.0f;
    pivot.y = 0.0f;
    pivot.z = 0.0f;
    float t, w;
    if (!m->m_159c) {
        if (ShakeMarkWithin(&((CRacer *)m)->progress, 0x1598, kShakeDur)) {
            pivot.z = ((float *)m->m_50)[0xE88 / 4];
            m->m_1930.row[0] = m->m_10.row[0];
            CMatrix *place = &m->m_1930;
            place->row[1] = m->m_10.row[1];
            place->row[2] = m->m_10.row[2];
            place->row[3] = m->m_10.row[3];
            t = m->m_10dc - m->m_1598;
            float fade = 1.0f - t / kShakeDur;
            if (m->m_1920 == 0)
                rot = CMatrix::Rotation(up, Sin(kShakeSpinA * t * DEG_TO_RAD) * kShakeAmpA * fade);
            else
                rot = CMatrix::Rotation(up, Sin(kShakeSpinA * t * DEG_TO_RAD) * kShakeAmpB * fade);
            m->m_1930.row[3] -= pivot;
            const CMatrix &r = rot * *place;
            *place = r;
            m->m_1930.row[3] += pivot;
            w = Sin(kShakeSpinA * t * DEG_TO_RAD) * kShakeAmpC * fade;
            m->m_54 = Sin(w);
            m->m_58 = Cos(w);
            m->m_19ab = true;
        }
    }
    if (m->m_159c != 1)
        return;
    if (!ShakeMarkWithin(&((CRacer *)m)->progress, 0x158C, kShakeDurB))
        return;
    t = m->m_10dc - m->m_158c;
    w = (1.0f - t / kShakeDurB) * Sin(kShakeSpinB * t * DEG_TO_RAD) * kShakeAmpD;
    m->m_5c = Sin(w);
    m->m_60 = Cos(w);
}

// FUNCTION: 0x0018dd20
// The family base's own slot 2 (vehicle/modelbase.h, esc56): virtual, so thiscall (this=ECX) as in the game.
void CModelBase::Slot2()
{
    {
        CModelResetView *v = (CModelResetView *)this;
        if (!v->m_19aa) {
            g_loadQueue.Cancel(v->m_19a4);
            v->m_19a4 = 0;
        }
        if (v->m_voice) {
            v->m_voice->Stop();
            if (v->m_voice)
                ((CAIVoiceView *)v->m_voice)->m_c5 = false;
            v->m_voice = 0;
        }
        {
            int slot = v->m_slot;
            if (g_localOwnerId == 0)
                g_slotStateA[slot].m_state = 2;
            else if (g_localOwnerId == 2)
                g_slotStateB[slot].m_state = 2;
            else
                g_slotStateC[slot].m_state = 2;
        }
        if (v->m_50) {
            {
                ((CPartEffects *)((char *)this + 0x390))->Func_12FEE0((CCarDef *)((char *)this + 0x10), (CCarDamage *)((char *)this + 0x90));
            }
            v->m_50 = 0;
        }
        if (g_raceState.f10 | g_raceState.f0c) {     // esc62: the game loads 0x73A190 first (the operands load in reverse)
            v->m_1360 = 0;
            v->m_1364 = 0;
            {
                CModelResetView *tmp5 = v;
                CModelResetView *tmp2 = tmp5;
                tmp2->m_13b0 = 0;
            }
            v->m_13b4 = 0;
        }
        v->m_1978 = 0x18;
    }
}

// FUNCTION: 0x0018e2f0 ?FindFreeRoadNode@CRoadSeg@@QAE_NHPAUCRacer@@_NPAPAU1@PAG@Z
// (h12v 18 -> MATCH: every node read in the loop goes through the segment's own accessor, s->Node(n)->field, with no local
// for the node array. History: esc407: 146 -> 27, f9b 27 -> 18, notes below)
// f9b: the segment index as ONE int local `k = next` used by both `&g_roadSegs[k]` and the flag read: VC then
// keeps the zero-extended index and uses `[k*8 + ..]` twice as the game does instead of sharing `next*8`
// (shl eax,3). Left (18): the game keeps k in EBX (s's register) across the m_nodes load, ours in EAX with the
// `lea ebx` one row earlier, and n / n*10 still sit in EDI/ESI (game ESI/EDI). Tried f9b (85 variants, none
// below 18): `unsigned k`, `g_roadSegs + next`, k for only one of the two uses (27), every order of the k / s /
// n / f statements, a `nodes` / `nd` local for the flag read, the tail through `&nodes[n]` (132), nextNode read
// before next (152), the tail through `g_roadSegs[k].m_track` (129), `int n` / `unsigned n` (66), nextNode in
// place of n in the read, the call or the tail (same code).
// f38h (18, 10 more forms, build/agent_f38h/s18e2f0_a.py): the node array of g_roadSegs[k] through the function's
// `nodes` variable or a block local, placed before or after s and n; a `CRoadTrack *` local; IsRacerIdFree's
// argument as `(int)&g_roadSegs[k]`: all 18 (f before s 19, no k 27). The game loads the node array BEFORE
// `lea ebx,[ebx*8+g_roadSegs]`, which is what keeps k out of EAX; no statement order moves our lea below that load.
// esc407: the game's convention (node=ECX, this=EDX, ret 0x10) now agrees: `int node` (callers pass their int node
// without the (unsigned short) cast: 0x1709F0 stays MATCH), `dir` computed before the m_track load, ONE
// `return found` that the success path reaches through `found = true; break;` + `if (found)` stores (the game
// reads found back from flag's slot, esc405), and the flag read through `g_roadSegs[next].m_track` (index
// form, so it is not CSE'd with the tail's `s->m_track` re-read). Left (27): the loop head shares `next*8`
// (shl eax,3) where the game indexes [ebx*8+..] twice, and n/n*10 sit in EDI/ESI (game ESI/EDI); tried: s
// assigned after f (29), `int n` (67).
// Older notes (esc293: an unpinned CRoadSeg member (node=ECX, this=EDX in the game, set up ECX first
// at all 3 calls, 0x1709F0 MATCH with it); `int node` scored 142 here but cost 0x1709F0 a `movzx ecx,si` (18)
// while its calls kept the (unsigned short) cast. Our body still got
// a different LTCG convention (this in EAX or on the stack, ret 0x14; the game: ECX/EDX, ret 0x10): the game's
// body takes EAX first for `xor eax,eax; sete al` (dir), keeps flag in BL, dir in EBP and stores found (0) into
// flag's slot, ours has 74 of its 85 instructions; HEAD's free __fastcall form was no better in a final link:
// unpinned it is re-homed to seg=ECX, node on the stack, ret 0x14 (build/agent_esc293/ff.cpp). Earlier: register assignment: with the pinned fastcall the node/dir temporaries land in other registers (ours dir in ECX, node in EDX; the game keeps dir=EBP, flag read from its stack slot into BL, the next-node local stored as a dword at [esp+0xC] and the flag slot reused as the result byte); tried: written params vs locals, found local, CONV_STACK(flag), PIN_FUNC)
// esc500: `inline` (probably a class-body definition in the original's road header; never expanded: 4 call sites in
// 2 functions): an inline candidate does not pass its callers' aligned context (Slot4 0x18C820) on to its callees,
// so IsRacerIdFree keeps its EBX id under 0x18C940. Without it the id is re-homed on the stack (28) and this is 93.
inline bool CRoadSeg::FindFreeRoadNode(int node, CRacer *self, bool flag, CRoadSeg **outSeg,
                                unsigned short *outNode)
{
    CONV_STACK(flag);
    int dir = !flag;
    CRoadNode *nodes = m_track->m_nodes;
    unsigned char next = nodes[node].m_seg[dir];
    unsigned short nextNode = nodes[node].m_next[dir];
    bool found = false;
    CRoadSeg *s;
    while (next != 0xFF) {
        int k = next;
        s = &g_roadSegs[k];
        unsigned short n = nextNode;
        unsigned char f = s->Node(n)->m_flags;
        int kind = f & 7;
        if (kind != 7 && kind != 5 && (f & 0xC0) && IsRacerIdFree(self, (int)s, n)) {
            found = true;
            break;
        }
        next = s->Node(n)->m_seg[dir];
        nextNode = s->Node(n)->m_next[dir];
    }
    if (found) {
        *outSeg = s;
        *outNode = nextNode;
    }
    return found;
}

// How far the race position of `racer` is along the track: the split position, plus whole laps for a circuit
// (the inlined CRaceProgress::LapDistance, 0x194380).
static __forceinline float RacerDistance(CRacer *racer)
{
    CRaceProgress *p = &racer->progress;
    if (g_raceState.numSplits == 0)
        return 0.0f;
    CSplit *sp = g_raceState.splits;
    float start = 0.0f;
    if (p->split)
        start = sp[p->split - 1].distance;
    float seg = sp[p->split].distance - start;
    if (g_raceState.pointToPoint)
        return p->splitFrac * seg + start;
    return RaceLength(*(int *)((char *)p + 0x350) + 1) + (p->splitFrac * seg + start);
}

// FUNCTION: 0x0018e0e0
// esc246: matched with ddc's body (own distance written out with a zero arm, others through RacerDistance,
// gaps stored by index; was 64 with a gap pointer walk and two RacerDistance calls).
// Rubber-band gap of a racer: the distance to every other racer is stored at +0x18A4[i]; the biggest 0.005-scaled
// lead of an AI-controlled racer (or of a racer in last place) goes to +0x11E8, capped at 8.
void __stdcall UpdateRacerGaps(CRacer *me)
{
    float best = 0.0f;
    int last = g_raceState.numRacers - 1;
    for (long i = 0; i < g_raceState.numRacers; i++) {
        if (i == me->progress.slot)
            continue;
        CRacer *other = g_raceState.racers[i];
        // esc246 (ddc): our own distance written out here (RacerDistance's body with a zero arm for no
        // splits), the other's through RacerDistance; the gap stored by index.
        float mine;
        if (g_raceState.numSplits == 0) {
            mine = 0.0f;
        } else {
            CRaceProgress *p = &me->progress;
            CSplit *sp = g_raceState.splits;
            float start = 0.0f;
            if (p->split)
                start = sp[p->split - 1].distance;
            float seg = sp[p->split].distance - start;
            float d;
            if (g_raceState.pointToPoint)
                d = p->splitFrac * seg + start;
            else
                d = RaceLength(*(int *)((char *)p + 0x350) + 1) + (p->splitFrac * seg + start);
            mine = d;
        }
        float gap = RacerDistance(other) - mine;
        ((float *)((char *)me + 0x18A4))[i] = gap;
        if (other->progress.kind == 2) {
            if (gap > 0.0f) {
                float v = gap * 0.005f;
                if (v > best)
                    best = v;
            }
        }
        if (other->progress.rank == last) {
            if (other->progress.kind == 1) {
                float v = 0.005f * gap;
                if (v > best)
                    best = v;
            }
        }
    }
    if (best > 8.0f)
        *(float *)((char *)me + 0x11E8) = 8.0f;
    else
        *(float *)((char *)me + 0x11E8) = best;
}

// What 0x18DE00 reads and rewrites of the model object.
struct CModelDrawView
{
    char    pad00[0x10];
    CMatrix m_10;                       // +0x10 placement (row 3 = position at +0x40)
    char    pad50[0x54 - 0x50];
    float   m_54, m_58, m_5c, m_60;     // +0x54 (reset to 0, 1, 0, 1)
    char    pad64[0x90 - 0x64];
    char    m_90[1];                    // +0x90 (a block handed to the draw routine)
    char    pad91[0x18F8 - 0x91];
    bool    m_18f8;                     // +0x18F8 drawn at all
    char    pad18F9[1];
    bool    m_18fa;                     // +0x18FA no corona/effects pass
    char    pad18FB[0x18FE - 0x18FB];
    bool    m_18fe;                     // +0x18FE keep the blur flag set across the draw
    char    pad18FF[0x1930 - 0x18FF];
    CMatrix m_1930;                     // +0x1930 replay placement
    char    pad1970[0x19AB - 0x1970];
    bool    m_19ab;                     // +0x19AB draw at the replay placement
};
// The draw block at 0x4D6C90; its byte at +0x18 (0x4D6CA8) is the blur flag.
struct CModelBlurState
{
    char pad00[0x18];
    bool m_blur;                        // +0x18
};
extern char g_blurSlotTable[];  // 0x004D6C90
#define g_modelBlurState IN_OBJECT(g_blurSlotTable, 0, CModelBlurState *)  // 0x004D6C90
extern CB3EffectsManager g_effectsManager;                          // 0x005A9A00
// 0x303D0 (radialblur.cpp, not decompiled): lod=EAX, three stack args, ret 0xC.
void __stdcall DrawModelAtLod(CModelBlurState *state, CMatrix *placement, void *block, int lod);
// esc568: DrawModel aligns (and esp); its direct call into the effects manager took EBX away from
// FxSub187C70 0x187C70 below it in ltcgfull (esc57/esc65). A forceinline wrapper carries no aligned context.
static __forceinline void DrawModelCarEffects(SFxCar *car)
{
    g_effectsManager.Func_17F730(car);
}

// FUNCTION: 0x0018de00
// Draws the model at the level of detail its distance to the view allows (this=ESI).
// Harness MATCH; in ltcgfull it matched with the pre-w32a draft of DrawModelAtLod 0x303D0 and lost it to the
// w32a rewrite (lod in ECX, the 0x19ab/0x18fe byte loads in EAX: EAX/ECX swapped, 10 rows; 2026-11-21 test link
// with only the old radialblur.cpp: MATCH again). The callee's body decides the caller's EAX/ECX choice here.
// g12: fixed in the callee (its LOD walk works the slot out again between the two loops, lod = EAX): MATCH in the
// whole-program relink of build/ltcgfull_g10.
void DrawModel(CModelDrawView *m)
{
    if (!m->m_18f8)
        return;
    if (!*(bool *)((char *)&g_graphicsManager + 0x5E))
        return;
    CViewCamera *view = g_currentView;
    CVec4 d;
    d.v = _mm_sub_ps(m->m_10.row[3].v, view->m_target->m_placement.pos.v);
    float distSq = LengthSq(d);
    float t0 = *(float *)((char *)&g_graphicsManager + 0x70) * *(float *)((char *)view + 0x90);
    int lod;
    if (distSq > t0 * t0) {
        lod = 0;
    } else {
        float t1 = *(float *)((char *)&g_graphicsManager + 0x6C) * *(float *)((char *)view + 0x90);
        if (distSq > t1 * t1) {
            lod = 1;
        } else {
            float t2 = *(float *)((char *)&g_graphicsManager + 0x68) * *(float *)((char *)view + 0x90);
            lod = distSq > t2 * t2 ? 2 : 3;
        }
    }
    m->m_5c = 0.0f;
    m->m_60 = 1.0f;
    m->m_54 = 0.0f;
    m->m_58 = 1.0f;
    CMatrix saved;
    if (m->m_19ab) {
        saved = m->m_10;
        m->m_10 = m->m_1930;
    }
    bool prevBlur;
    if (m->m_18fe) {
        prevBlur = g_modelBlurState.m_blur;
        g_modelBlurState.m_blur = true;
    }
    DrawModelAtLod(&g_modelBlurState, &m->m_10, m->m_90, lod);
    if (m->m_18fe)
        g_modelBlurState.m_blur = prevBlur;
    if (!m->m_18fa)
        DrawModelCarEffects((SFxCar *)m);
    if (m->m_19ab)
        m->m_10 = saved;
}

// 0x18D790 (this=ECX; vehiclemodel.cpp's slot 1 of the frontend model): keeps the model's road key up to date and
// refreshes the per-frame state (progress, gaps, rumble, speed spread).
extern void __stdcall UpdateRacerGaps(CRacer *me);          // 0x18E0E0
struct CModelSpeedView;
void UpdateSpeedSpread(CModelSpeedView *m);                 // 0x18E710

#pragma inline_depth(0)
static __forceinline void VmNormaliseOutOfLine(CVec4 &v) { v.Normalise(); }
#pragma inline_depth()
// FUNCTION: 0x0018d790 (m9v MATCH, see the last note; m5v 27, 17 forms: the members read into locals before the by-reference
// copies in six orders 28-43, volatile reads and stores 27-28. h3c 27 unchanged, ~75 forms: every KeyAcquire parameter order (27 or 55), declaration orders, value / reference wrappers, a TrackKey member helper (29-44), a stored bool (72-75); left: game mode=EDI, idx=EAX, the key stored after the idx load. Earlier: layout and prologue now match (and esp,-16, this=EBX, ctx=ESI, early-out block last); the original spills the `m_19bd != 0` argument of Func_11F890 through a stack byte at [esp+0x1c] and reloads it as a dword (ours keeps it in EBX), keeps the flag byte at [esp+0x13] (ours 0x12) and loads m_18c4/m_1920 before m_18ca; tried: CONV_ALIGN_NEED vs a dead CVec4 local, operator= (calls out of line under inline_depth(0)), unsigned short vs unsigned idx, local declaration orders, flat vs nested early-out)
// f10a 78 -> 62: the Func_11F890 flag as `bool b = true; if (!m_19bd) b = false;` (the game's two byte stores
// around a jne; `!= 0` and `? true : false` give setne). f11a 62 -> 57: CVehicle::Func_11F890's first parameter is
// a bool (vehiclesim.h; the game keeps it in its own dword slot 0x1C and pushes it with a dword load: the slot rows
// are gone).
// h1c 57 -> 27: idx a real `unsigned short` whose address is passed (`xor eax,eax; mov ax,[m]`, as KeyAcquire's own
// copy) and declared last, with a `mode` local after key. Left: register picks before the KeyAcquire call only (game
// mode=EDI, idx=EAX; ours mode=EAX, idx=EDX, key stored earlier). Tried: `!!mode`, `mode ? true : false`, `0 != mode`,
// a ctx local (27), unsigned mode 29, idx first 35, no mode local 44-46, a bool local 72-75.
// m9v 27 -> 10 -> MATCH: an equal-arm condition on the ctx argument, `idx && flag && key`, in that order: each variable in
// it takes the first free scratch register, one after the other (idx EAX, flag ECX, key EDX), which leaves EDI to mode;
// `key && idx` 15, `idx && key && flag` 14. Then the four stores behind the call as key, node, flag, out (10 -> 0).
void CModelSlot1::Func_18D790()
{
    if (*m_1798 == 0)
        return;
    if (!m_19a8) {
        CPlayerCar *car = (CPlayerCar *)g_slotCars[m_slot].car;
        car->m_flags1353 |= 0x18;
        Func_104840(0, car);
    }
    if (g_pickupState[5] > 0) {
        CKeyHandle *key = m_key;
        int mode = m_1920;
        unsigned char flag = m_keyFlag;
        float out = m_keyOut;
        unsigned short idx = m_node;
        // m9v: both arms are the same address; the condition only sets the order in which idx, flag and key get registers
        if (!KeyAcquire(&key, &flag, &out, mode != 0, &idx, (CKeyCtx *)(idx && flag && key ? &m_40 : &m_40)))
            m_1904++;
        if (key) {
            m_key = key;
            m_node = idx;
            m_keyFlag = flag;
            m_keyOut = out;
            CRoadSeg *seg = (CRoadSeg *)key;
            m_18fc = (seg->m_track->m_nodes[idx].m_flags & 7) == 1 || (seg->m_track->m_nodes[idx].m_flags & 7) == 3;
            m_18d0 = *(const short *)&seg->m_track->m_nodes[idx];
            seg->Point(idx, &m_18e0);
            VmNormaliseOutOfLine(m_18e0);
        } else {
            CPlayerCar *car = (CPlayerCar *)g_slotCars[m_slot].car;
            if (m_1920 != 2) {
                if (m_18fa) {
                    ClearRecordSpeed(*((signed char *)car + 0x218), (CCrashRecords *)g_64ACE8);
                } else {
                    bool b = true;          // f10a: the game's `mov byte [slot],1; jne; mov byte [slot],0`
                    if (!m_19bd)
                        b = false;
                    Slot4();
                    ((CVehicle *)car)->Func_11F890(b, 0);
                }
                CVec4 keep;
                keep.v = m_30.v;
                m_18e0.v = keep.v;
                m_18fb = true;
            }
        }
        if (m_10d8 != 0 && g_raceState.pointToPoint && m_18d0 >= g_raceState.numSplits - 16 && m_19a8) {
            m_19a8 = false;
            Slot8(false);
        }
        UpdateRacerGaps((CRacer *)this);
        m_18ff = false;
        if (m_18fa && m_1920 == 0)
            g_game.input.SetLargeHold((char)m_27d0, 0.0f, 0xFFFF);
        if (!m_19a8)
            m_18f8 = false;
        UpdateSpeedSpread((CModelSpeedView *)this);
        m_18fb = false;
        m_19ab = false;
    } else {
        m_18fc = false;
        m_18d0 = -1;
    }
}

// 0x18E3E0 (self on the stack, ret 4): places the car on the road point between the model's road node and the next one,
// facing along the road, and normalises its matrix. Callers 0x170B0B, 0x170B1D (AI driver) and 0x18CA47, 0x18CA59 (0x18C940).
struct CModelTrackView
{
    char            pad0000[0x18C4];
    CRoadSeg       *m_seg;              // +0x18C4
    unsigned short  m_node;             // +0x18C8
    char            pad18CA[0x18CC - 0x18CA];
    float           m_progress;         // +0x18CC
    char            pad18D0[0x18E0 - 0x18D0];
    CVec4           m_18e0;             // +0x18E0 (road direction)
    char            pad18F0[0x19BC - 0x18F0];
    signed char     m_slot;             // +0x19BC
};
struct SRoadPtPair2 { unsigned short m_a, m_b; };

// The look-at basis of a direction with the world's up vector.
static __forceinline CMatrix UprightBasis(const CVec4 &dir)
{
    CVec4 up;
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    return LookBasis(dir, up);
}

// FUNCTION: 0x0018e3e0
// h2c 153 -> MATCH: no pointer locals for the pair table / point table (146 -> 107 -> 38: the m_seg->m_track reload
// after the switch), `up` local to an inlined helper (its slot is the Lerp temporary's), the direction in row 2 of an
// otherwise unused CMatrix (three dead 16-byte slots, 38 -> 26), the real LookBasis in the harness, the point names.
void __stdcall Func_18E3E0(CB3PlayerCar *self)
{
    CModelTrackView *m = (CModelTrackView *)self;
    float t;
    switch (m->m_seg->m_track->m_nodes[m->m_node].m_flags >> 6) {
    case 1:
        t = 0.2f;
        break;
    case 2:
        t = 0.8f;
        break;
    default:
        t = 0.5f;
        break;
    }
    // The road edge points of the node and the next one (the four 16-bit indices are read before any vector load;
    // no local for the pair table or the point table: a named pointer keeps m_seg->m_track alive across the switch).
#define PAIRS ((const SRoadPtPair2 *)m->m_seg->m_track->m_points)
#define ROADPT(i) (((const CVec4 *)g_pickupState[4])[i])
    unsigned short a0 = PAIRS[m->m_node].m_a, b0 = PAIRS[m->m_node].m_b;
    unsigned short a1 = PAIRS[m->m_node + 1].m_a, b1 = PAIRS[m->m_node + 1].m_b;
    float progress = m->m_progress;
    // The four names set the stack order (the compiler's symbol hash): keep them.
    CVec4 fromA, fromB, toA, toB;
    fromA.v = ROADPT(a0).v;
    fromB.v = ROADPT(b0).v;
    toA.v = ROADPT(a1).v;
    toB.v = ROADPT(b1).v;
#undef ROADPT
#undef PAIRS
    CVec4 a = Lerp(toA, toB, t);
    CVec4 b = Lerp(fromA, fromB, t);
    // Only the forward row of `road` is used (the game's frame has a whole CMatrix here).
    CMatrix road;
    m->m_seg->Point(m->m_node, &road.row[2]);
    road.row[2].Normalise();
    m->m_18e0 = road.row[2];
    CMatrix mat = UprightBasis(road.row[2]);
    mat.row[3] = Lerp(a, b, progress);
    CVtCar *car = (CVtCar *)g_slotCars[m->m_slot].car;
    *((CPlayerCar *)car)->m_matrix = mat;
    // Row by row through a pointer, as CEntityTable::InitRacerSlot (the push then follows the third store).
    CMatrix *look = &car->m_70;
    look->row[0] = mat.row[0];
    look->row[1] = mat.row[1];
    look->row[2] = mat.row[2];
    look->row[3] = mat.row[3];
    NormaliseLook(look);
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
CSlotState16 g_slotStateC[1];                            // 0x003F9DC4
CSlotState16 g_slotStateB[1];                            // 0x003FA0E4
CLock g_lockOwner2;                                      // 0x003FA4D4
CSlotState16 g_slotStateA[1];                            // 0x003FA5A4
// ==== end of data ====
