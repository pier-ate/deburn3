// Pickups and environment state changes (config/tu_split.csv tu 487, 0x18B250-0x18BF70,
// .CRT$XCU segment 468). 0x18B250 (the 2.5 KB state machine) is not decompiled.
// Placeholder names.
#include "core/consts/barrier.h"
#include "core/consts/randomfloat.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/smallranges.h"
#include "core/consts/objectaxes.h"
#include "core/consts/frametime.h"
#include "core/consts/fifty.h"
#include "core/consts/speeds.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/screen.h"
#include "core/consts/fadelevel.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "world/worldenv.h"
#include "core/rdataconst.h"
#include "game/statustable.h"
#include "game/racers.h"
#include "debug/entitymgr.h"           // g_worldTime
#include "track/texdict.h"
#include "hud/hudwidget.h"
#include "ai/airoad.h"
#include "world/trafficnet.h"
#include "world/trafficlight.h"
#include "camera/trackscene.h"
#include "camera/trackdata.h"
#include "game/locks.h"
#include "cg1/hddfile.h"
#include "core/loadqueue.h"
#include "vehicle/netsnapshot.h"
#include "gamemodes/statustable_aae48.h"

// The file's own constants, in the game's order (row 484 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krPickupFull      = 1.0f;
const float krPickupStep      = 0.12f;
const float krPickupSmallStep = 0.025f;
const float krPickupScale     = 1.0f;
const float krPickupShade     = 0.8f;
const float krPickupHalf      = 0.5f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants484(float r) { return r * krPickupFull + r * krPickupStep + r * krPickupSmallStep + r * krPickupScale + r * krPickupShade + r * krPickupHalf + r * krTwoPi + r * krHalfFrame; }


static inline void ClearTimer(CEnvTimer *t)
{
    t->m_04 = 0;
    t->m_00 = 0;
    t->m_08 = 0;
    t->m_0C = false;
}

// ---- 0x0018B250 CB3GameData::Prepare: the load state machine ---------------------------------
// The environment file reader's real slots (CEnvFile in worldenv.h only declares Poll).
class CEnvReader
{
public:
    virtual void V0();
    virtual void Close();                           // slot 1
    virtual void Read(void *dest, int size);        // slot 2
    virtual void V3();
    virtual void Seek(__int64 offset, int whence);  // slot 4
    virtual void V5();
    virtual void V6();
    virtual int  Poll();                            // slot 7
};

// The pad object at g_session+0x1B8 (vtable slots 36, 37, 39, 40).
class CSessionPads
{
public:
    virtual void V00(); virtual void V01(); virtual void V02(); virtual void V03();
    virtual void V04(); virtual void V05(); virtual void V06(); virtual void V07();
    virtual void V08(); virtual void V09(); virtual void V10(); virtual void V11();
    virtual void V12(); virtual void V13(); virtual void V14(); virtual void V15();
    virtual void V16(); virtual void V17(); virtual void V18(); virtual void V19();
    virtual void V20(); virtual void V21(); virtual void V22(); virtual void V23();
    virtual void V24(); virtual void V25(); virtual void V26(); virtual void V27();
    virtual void V28(); virtual void V29(); virtual void V30(); virtual void V31();
    virtual void V32(); virtual void V33(); virtual void V34(); virtual void V35();
    virtual int  Kind();                            // slot 36
    virtual int  Mode();                            // slot 37
    virtual void V38();
    virtual char FlagB();                           // slot 39
    virtual char FlagA();                           // slot 40
};

struct CSessionView { char pad[0x1B8]; CSessionPads *pads; };

// Raw view of the CB3GameData fields Prepare touches (offsets as the original reads them).
struct CEnvRaw
{
    struct Slot { char *rec; char pad4[4]; char m_08, m_09; signed char m_0A; char pad0B; CTexture *tex; };
    struct Box  { char *rec; CTexture *tex; CTexture *tex2; char flag; char pad[3]; };
    struct Pair { char *rec; CTexture *tex; };
    Slot    slots[20];                              // +0x000
    char    pad140[0x370 - 0x140];
    char   *ptrs[6];                                // +0x370
    Box     boxes[4];                               // +0x388
    Pair    pairs[12];                              // +0x3C8
    int     f428, f42C;                             // +0x428
    CTexture *names[9];                             // +0x430
    CTexture *f454;                                 // +0x454
    char    path[0x558 - 0x458];                    // +0x458
    int     idLo, idHi;                             // +0x558
    char   *lock;                                   // +0x560 (a CLock in the file buffer, or 0)
    char   *buf564;                                 // +0x564
    char   *buf568;                                 // +0x568
    char   *data;                                   // +0x56C
    char   *splines;                                // +0x570
    char   *trackData;                              // +0x574
    CEnvReader *file;                               // +0x578
    int     kind, value;                            // +0x57C
    int     mode;                                   // +0x584
    char    b588, b589, b58A, b58B;
    unsigned char numSlots;                         // +0x58C
};

// 0x003F7344: the texture of each pickup kind.
const char *g_pickupNames[9] = {
    "pickup_boost", "pickup_score01", "pickup_score02", "pickup_score03", "pickup_multiplier_skull",
    "pickup_multiplierx2", "pickup_multiplierx4", "pickup_gamebreaker", "pickup_stealer",
};


extern CB3World g_world;                            // 0x0060EA00
// The parts of the world object the loader fills in. They are fields of g_world, not objects of their own: the
// game re-reads pickupState[1] after every store into roadSegs.
struct SWorldPickupView
{
    char      m_pad00[0x2C];
    CRoadSeg  roadSegs[64];                         // +0x2C (g_roadSegs)
    char      m_pad22C[0x12B760 - 0x22C];
    int       numPaths;                             // +0x12B760 (0x73A160: the number of g_trafficPaths)
    int       pickupState[10];                      // +0x12B764 (g_pickupState)
};
// An accessor, not a local pointer or reference: with those the segment loop does not match (136 against 47).
static __forceinline SWorldPickupView *WorldPickups() { return (SWorldPickupView *)&g_world; }

// Takes the next free slot for a pickup record. Called in each arm of the test below: VC merges the three copies, but only
// after it has counted the three -1 stores, so the constant gets a register over the loop (`or dl,0xff`, 0x18BB2B).
static __forceinline void AddSlot(CEnvRaw *e, char *rec)
{
    CEnvRaw::Slot *s = &e->slots[e->numSlots];
    s->rec = rec;
    s->m_08 = 0;
    s->m_09 = 0;
    s->m_0A = -1;
    s->tex = e->names[(unsigned char)rec[0x10]];
    e->numSlots++;
}

// FUNCTION: 0x0018b250 ?Prepare@CB3GameData@@ (h14c: the path count of case 13 is a field of g_world
// too; as a global of its own it did not alias e->splines in the whole-program link (39 there). h13c 47 -> MATCH: AddSlot called once per arm of an if / else-if chain, its stores
// in ascending order (the merge turns them round). h12c 140 -> 47: case 15 writes the road segments and the pickup
// state through g_world (SWorldPickupView): the segment loop and the eight stores above it are equal now.
// h9c 140 unchanged:`e->trackData = e->splines; e->trackData += size;`
// scores 127 but stores twice where the game stores once, so it is not used; 26 forms of the road-segment loop (inline setters,
// pointer walks, g_pickupState escaped) and of the slot block change nothing. w16c 208 -> 140: case 11's end pointer: `char *end = g_trafficSystem; if (b58B) end += A; else end += B; e->splines = end;` (the game loads the traffic pointer before the branch and stores once after it: 208 -> 155); one function-scope `int i` for the three case-0x17 table loops (the game's loop counter and offset slots [esp+0x10]/[esp+0x14] are shared by all three: 155 -> 140, stack-slot rows 13 -> 0); left: the road-segment loop re-reads g_pickupState[1] in the game (an int-typed store, escaping: no change) and that shifts the register choices of the eight g_pickupState stores above it (game eax/ecx/edx rotation); the last loop keeps `or dl,0xff` (m_0A = -1) and plain in BL in the game, ESI = byte offset, EBP = counter (a `signed char none = -1` local is propagated; stmtsweep: 138 by moving `s->rec = rec`, not kept); esc662 254 -> 208: case 5's loop bound written `((int *)e->lock)[0x98]` (re-read through e each pass; the id is then hoisted by the compiler); an `__int64 id` local 257, with the new bound 307, compare reversed 266, `ids` pointer 271; esc523 377 -> 254: id compared as __int64 (offset now in the game's
// slot), ptrs[] filled by an unrolled loop (e->data re-read per store), one whole Seek/Read call per b58B arm (common
// prefix hoisted), `int n = 0; if (lock) n = ..` presets; left: case 5 hoists id (ebx/eax) and re-reads e->lock per pass,
// case 11 splines = traffic + size (traffic loaded first), road-seg loop re-reads g_pickupState[1] (escaping it: no change),
// a 0xFF byte kept in DL; esc440 378 -> 377: idLo/idHi read into locals before the case-5 search loop (the game hoists both into EBX/EAX); left: the game keeps offset's 0 in a stack slot ([esp+0x14], reloaded on the not-found exit) and walks `lea ecx,[tab+8]` re-reading e->lock->count through e each pass; earlier: frame 0xc vs 8 (game keeps flag bytes/loop counters in stack slots); case 5 table-search loop reloads m_560 per iteration and hoists idLo/idHi in the game; tried: seek as __int64, case order, offset=0 removal, e0/e4 order)
bool CB3GameData::Prepare()
{
    CEnvRaw *e = (CEnvRaw *)this;
    if (!e->b589 || !e->b58A)
        return true;
    switch (e->mode) {
    case 1:
    case 0x18:
        e->b588 = 0;
        e->lock = 0;
        e->lock = (char *)(g_statusTable.mode == 2 ? g_statusTable.m_rec804.TryAcquire(g_statusTable.mode)
                                               : g_statusTable.m_rec344.TryAcquire(g_statusTable.mode));
        if (!e->lock)
            return false;
        e->mode = 2;
    case 2:
        e->file = (CEnvReader *)g_fileDevice->OpenFile(e->path, 0x11);
        if (!e->file)
            return false;
        e->mode = 3;
    case 3:
        if (!IsIdle())
            return false;
        e->file->Read(e->lock, 0x800);
        e->mode = 4;
    case 4:
        if (!IsIdle())
            return false;
        e->buf568 = e->lock + 0x800;
        e->file->Read(e->buf568, 0x2800);
        e->mode = 5;
    case 5:
        {
            if (!IsIdle())
                return false;
            int *tab = (int *)e->lock;
            int offset = 0;
            // esc662: the bound re-reads e->lock each pass (mov ebp,[edi+0x560]; cmp edx,[ebp+0x260]); with
            // it the compiler hoists the id into EBX/EAX as the game does.
            for (int i = 0; i < ((int *)e->lock)[0x98]; i++) {
                // esc523: 64-bit compare (mov ebp,[ecx]; cmp ebp,ebx; .. 0x18B390)
                if (((__int64 *)(tab + 2))[i] == *(__int64 *)&e->idLo) {
                    offset = tab[i + 0x66];
                    break;
                }
            }
            e->buf564 = e->buf568 + 0x2800;
            e->file->Seek(offset, 0);
            e->mode = 6;
        }
    case 6:
        if (e->file->Poll() - 1 != 0)
            return false;
        e->file->Read(e->buf564, 0x800);
        e->mode = 7;
    case 7:
        if (!IsIdle())
            return false;
        if (e->b58B) {
            g_pickupState[3] = (int)(e->buf568 + e->kind * 0x390);
            g_pickupState[7] = *(int *)(e->buf568 + 0x2010 + e->kind * 4);
        } else {
            g_pickupState[3] = (int)e->buf564;
            g_pickupState[7] = *(int *)(e->buf564 + 0x3B4);
        }
        e->data = e->buf564 + 0x800;
        {
            int off = *(int *)(e->buf564 + 0x3C0);
            e->file->Seek(off, 0);
        }
        e->mode = 8;
    case 8:
        if (!IsIdle())
            return false;
        e->file->Read(e->data, *(int *)(e->buf564 + 0x3BC));
        e->mode = 9;
    case 9:
        if (!IsIdle())
            return false;
        {
            char *d = e->data;
            *(int *)(d + 0x3E0) += (int)d;
            *(int *)(d + 0x3E4) += (int)d;
        }
        *(int *)&g_trafficSystem = *(int *)(e->buf564 + 0x3BC) + (int)e->data;
        // esc523: one whole call per arm; the compiler hoists the common e->file / vtable / push 0
        // above the branch (0x18B542, 0x18B596)
        if (e->b58B)
            e->file->Seek(*(int *)(e->buf568 + 0x2040 + e->value * 4), 0);
        else
            e->file->Seek(*(int *)(e->buf564 + 0x3C8), 0);
        e->mode = 10;
    case 10:
        if (!IsIdle())
            return false;
        if (e->b58B)
            e->file->Read((void *)*(int *)&g_trafficSystem, *(int *)(e->buf568 + 0x2034 + e->value * 4));
        else
            e->file->Read((void *)*(int *)&g_trafficSystem, *(int *)(e->buf564 + 0x3C4));
        e->mode = 11;
    case 11:
        if (!IsIdle())
            return false;
        ((CTrackScene *)*(int *)&g_trafficSystem)->Relocate(*(int *)&g_trafficSystem);
        {
            char *end = (char *)*(int *)&g_trafficSystem;   // w16c: loaded before the branch, one store after it (0x18B3A9..0x18B3DD)
            if (e->b58B)
                end += *(int *)(e->buf568 + 0x2034 + e->value * 4);
            else
                end += *(int *)(e->buf564 + 0x3C4);
            e->splines = end;
        }
        {
            int off = *(int *)(e->buf564 + 0x3D0);
            e->file->Seek(off, 0);
        }
        e->mode = 12;
    case 12:
        if (!IsIdle())
            return false;
        e->file->Read(e->splines, *(int *)(e->buf564 + 0x3CC));
        e->mode = 13;
    case 13:
        if (!IsIdle())
            return false;
        ((CTrackSplines *)e->splines)->Relocate((int)e->splines);
        for (int i = 0; i < ((CTrackSplines *)e->splines)->numRecs; i++)
            *(char **)&g_trafficPaths[i] = (char *)((CTrackSplines *)e->splines)->recs + i * 0x14;
        WorldPickups()->numPaths = ((CTrackSplines *)e->splines)->numRecs;
        e->trackData = e->splines + *(int *)(e->buf564 + 0x3CC);
        {
            int off = *(int *)(e->buf564 + 0x3D8);
            e->file->Seek(off, 0);
        }
        e->mode = 14;
    case 14:
        if (!IsIdle())
            return false;
        e->file->Read(e->trackData, *(int *)(e->buf564 + 0x3D4));
        e->mode = 15;
    case 15:
        if (!IsIdle())
            return false;
        e->file->Close();
        e->file = 0;
        ((CTrackData *)e->trackData)->Relocate();
        WorldPickups()->pickupState[0] = (int)e->trackData;
        WorldPickups()->pickupState[4] = *(int *)(e->trackData + 0x20);
        WorldPickups()->pickupState[1] = *(int *)(e->trackData + 0x14);
        WorldPickups()->pickupState[2] = *(int *)(e->trackData + 0x1C);
        WorldPickups()->pickupState[8] = *(int *)(e->trackData + 0x18);
        WorldPickups()->pickupState[5] = *(int *)(e->trackData + 4);
        WorldPickups()->pickupState[6] = *(int *)(e->trackData + 0xC);
        WorldPickups()->pickupState[9] = *(int *)(e->trackData + 8);
        for (int i = 0; i < *(int *)(e->trackData + 4); i++)
            WorldPickups()->roadSegs[i].m_track = (CRoadTrack *)(WorldPickups()->pickupState[1] + i * 0x10);
        e->mode = 0x17;
        return false;
    case 0x17:
        for (int k = 0; k < 6; k++)   // unrolled; e->data re-read per store (0x18B84A..)
            e->ptrs[k] = e->data + k * 0x50;
        int i;      // w16c: one counter for the three table loops (the game's slots [esp+0x10] / [esp+0x14] are shared)
        for (i = 0; i < 2; i++) {
            int n = 0;   // esc523: preset before the test (xor eax,eax 0x18B8C6)
            if (e->lock)
                n = *(int *)(e->data + 0x3EC);
            if (i < n) {
                CEnvRaw::Box *b = &e->boxes[i];
                char *rec = e->data + 0x1E0 + i * 0x20;
                b->flag = 0;
                if (!b->tex)
                    b->tex = g_hudTextures->Find("check");
                b->rec = rec;
            }
        }
        for (i = 0; i < 2; i++) {
            int n = 0;
            if (e->lock)
                n = *(int *)(e->data + 0x3F0);
            if (i < n) {
                CEnvRaw::Box *b = &e->boxes[2 + i];
                char *rec = e->data + 0x220 + i * 0x20;
                b->flag = 1;
                if (!b->tex2)
                    b->tex2 = g_hudTextures->Find("finish");
                if (!b->tex)
                    b->tex = g_hudTextures->Find("check");
                b->rec = rec;
            }
        }
        for (i = 0; i < 12; i++) {
            int n = 0;
            if (e->lock)
                n = *(int *)(e->data + 0x3F4);
            if (i < n) {
                char *rec = e->data + 0x260 + i * 0x20;
                if (!e->pairs[i].tex)
                    e->pairs[i].tex = g_hudTextures->Find("check");
                e->pairs[i].rec = rec;
            }
        }
        e->numSlots = 0;
        {
            CSessionView *session = (CSessionView *)g_session;
            if (!session)
                return true;
            CSessionPads *pads = session->pads;
            if (!pads)
                return true;
            if (pads->Kind() != 6 && pads->Mode() != 3 && pads->Mode() != 4 && pads->Mode() != 5)
                return true;
            pads = ((CSessionView *)g_session)->pads;
            char flagA = pads->FlagA();
            char flagB = pads->FlagB();
            bool plain = !flagA && !flagB;
            for (int i = 0; i < 9; i++)
                e->names[i] = g_hudTextures->Find(g_pickupNames[i]);
            for (int i = 0; i < *(int *)(e->data + 0x3F8); i++) {
                char *rec = *(char **)(e->data + 0x3E0) + i * 0x20;
                if (plain && (rec[0x11] & 1)) {
                    AddSlot(e, rec);
                } else if (flagA && (rec[0x11] & 4)) {
                    AddSlot(e, rec);
                } else if (flagB && (rec[0x11] & 2)) {
                    AddSlot(e, rec);
                }
            }
            e->f454 = g_hudTextures->Find("ramp");
            for (int i = 0; i < *(int *)(e->data + 0x3FC); i++)
                ((CEnvChannel *)(e->pad140 + i * 0x70))->Setup(*(char **)(e->data + 0x3E4) + i * 0x50);
            e->f428 = 4;
            e->f42C = 4;
        }
        return true;
    default:
        return true;
    }
}

// FUNCTION: 0x0018bc90
// Per-frame update: the slots get the world time, the channels the racer count.
void CB3GameData::Update()
{
    if (!Data())
        return;
    int numRacers = g_raceState.numRacers;
    float b = g_k3A7950;
    float a = g_k3A7950;
    float time = g_worldTime;
    for (int i = 0; i < m_numSlots; i++)
        m_slots[i].Update(time);
    // Two counters set through a pointer (direct member stores let the next load move above them).
    int *counts = &Field428();
    counts[0] = 4;
    counts[1] = 4;
    for (int i = 0; i < Data()->m_numChannels; i++)
        m_channels[i].Update(&b, &a, numRacers);
}

// FUNCTION: 0x0018bd60 ?Shutdown@CB3GameData@@
// Once both halves have finished, clear everything and release the environment's lock.
void CB3GameData::Shutdown()
{
    if (!m_589 || !m_58A)
        return;
    m_560 = 0;
    m_mode = 0x18;
    m_589 = false;
    m_58A = false;
    g_pickupState[0] = 0;
    g_pickupState[4] = 0;
    g_pickupState[1] = 0;
    g_pickupState[2] = 0;
    g_pickupState[8] = 0;
    g_pickupState[3] = 0;
    g_pickupState[5] = 0;
    g_pickupState[6] = 0;
    g_pickupState[9] = 0;
    g_pickupState[7] = 0;
    m_370[0] = 0;
    m_370[1] = 0;
    m_370[2] = 0;
    m_370[3] = 0;
    m_370[4] = 0;
    m_370[5] = 0;
    for (int i = 0; i < 4; i++)
        ClearTimer(&m_timers[i]);
    for (int i = 0; i < 12; i++) {
        m_pairs[i].m_04 = 0;
        m_pairs[i].m_00 = 0;
    }
    for (int i = 0; i < 20; i++) {
        m_slots[i].m_00 = 0;
        m_slots[i].m_08 = 0;
        m_slots[i].m_09 = 0;
        m_slots[i].m_0A = -1;
    }
    for (int i = 0; i < 5; i++)
        m_channels[i].m_60 = 0;
    if (g_statusTable.mode == kStatusDone)
        g_statusTable.m_rec804.busy = kStatusDone;
    else
        g_statusTable.m_rec344.busy = kStatusDone;
}

// FUNCTION: 0x0018bed0 ?Configure@CB3GameData@@
void CB3GameData::Configure(int kind, int value, bool flag)
{
    m_580 = value;
    m_58B = flag;
    switch (kind) {
    case 0:
        m_kind = 1;
        return;
    case 1:
        m_kind = 4;
        return;
    case 2:
        m_kind = 3;
        return;
    case 3:
        m_kind = 2;
        return;
    case 4:
        m_kind = 5;
        return;
    default:
        m_kind = 0;
        return;
    }
}

// FUNCTION: 0x0018bf50 ?IsIdle@CB3GameData@@
bool CB3GameData::IsIdle()
{
    switch (m_file->Poll()) {
    case 1:
        return true;
    default:
        return false;
    }
}

// (q38x) The same two vectors as in physics/corona.cpp, so of a header both files include: factors of a pseudo-random function by the look of them
// (8388608 is 2^23, the first float without a fraction). Nothing reads them.
#include "core/vec4init.h"
CVec4F g_unread416340(491.15646f, 721.33453f, 551.7273f, 301.12344f); // 0x00416340
CVec4F g_unread416350(8388608.0f, 8388608.0f, 8388608.0f, 8388608.0f); // 0x00416350
