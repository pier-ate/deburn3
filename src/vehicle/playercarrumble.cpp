// Player car simulation, small members (provisional; config/tu_split.csv tu 379, 0x117240-0x120800).
#include "core/hconst/h1.h"
#include "core/hconst/h2.h"
#include "core/hconst/h3.h"
#include "core/hconst/h5.h"
#include "core/hconst/h4.h"
#include "net/netsession_min.h"
#include "vehicle/vehiclesim.h"
#include "vehicle/vtcar.h"
#include "core/maths.h"
#include "gamemodes/modes007.h"
#include "audio/soundmgr.h"
#include "score/scoreshadow.h"
#include "debug/entitymgr.h"
#include <string.h>
#include "game/raceobj.h"
#include "audio/sfxplayer.h"
#include "vehicle/netsnapshot.h"
#include "cg1/cgsid.h"

// The tail of the network player record (CNetPlayer is 0x4DB0 bytes; netsession_min.h stops at +0x4D8C).
struct SPlayerTail
{
    char pad000[0x4D99];
    bool m_4D99;                // +0x4D99
    char pad4D9A[0x4DA0 - 0x4D9A];
    int  m_4DA0;                // +0x4DA0
};

// FUNCTION: 0x001176f0
void ResetPeerStates(CNetSession *session)
{
    for (int i = 0; i < session->m_numPlayers; i++) {
        SPlayerTail *p = (SPlayerTail *)session->m_players[i];
        if (p) {
            p->m_4DA0 = 5;
            p->m_4D99 = true;
        }
    }
}

// FUNCTION: 0x00118e10
void CVehicle::MarkRacerFlag()
{
    if (m_racer->m_1171)
        m_flags1353 |= 2;
}

// FUNCTION: 0x00118e30
void CVehicle::Func_118E30(int a, int b)
{
    Func_118E60(m_partState, m_3A80);
    Func_11FC60(a, b);
}

// FUNCTION: 0x0011a470
void CVehicle::ClearTarget()
{
    m_220 = 0;
    m_224 = -1.0f;
}

// FUNCTION: 0x0011a7b0
void CListCursor::Next()
{
    if (m_index >= 0 && m_index < m_count) {
        m_index++;
        m_5C = 1;
        m_58 = 0.35f;
    }
}

// FUNCTION: 0x0011a7e0
void CListCursor::Prev()
{
    if (m_index >= 2) {
        m_index--;
        m_5C = 1;
        m_58 = 0.35f;
    }
}

// FUNCTION: 0x0011a8b0
void CTuningBank::Release(CVehicleTuning *tuning)
{
    for (int i = 0; i < 6; i++) {
        if (m_slots[i] == tuning) {
            m_slots[i]->Unregister();
            m_slots[i] = 0;
            return;
        }
    }
}

// FUNCTION: 0x0011fc10
void CVehicle::Refresh()
{
    m_216 = WorldSectionAt(&g_worldStreams[m_217], &m_matrix->row[3]);
    Func_11BC60(0);
    Func_1239C0();
    Func_123FD0(g_frameTime);
}

// FUNCTION: 0x00120470
void CVehicle::SetVelocityRatios(const CVec4 &v)
{
    SetVelocity(v);
    float speed = m_speed;
    for (int i = 0; i < m_numWheels; i++)
        m_wheels[i].m_0C = speed / m_wheels[i].m_00;
}

// The mesh surface record seen by the callback: type byte + flag byte (0x1000 = word bit 12).
struct CSurfaceFlags { char pad00[4]; unsigned short word; };
struct CContactItem { char pad00[0x10]; CVec4 normal; char pad20[0x60 - 0x20]; CSurfaceFlags *surface; };
struct CContactCar { char pad00[0xB0]; CVec4 m_b0; };

// FUNCTION: 0x0011abb0
bool PointsClose(const CVec4 *a, const CVec4 *b)
{
    CVec4 d = Vec4Sub(*b, *a);
    if (Abs(d.y) < 0.5f && d.x * d.x + d.z * d.z < 0.2f)
        return true;
    return false;
}

// Header/stand-in: 0x13C60 CVec4::Dot is called out of line here.
#pragma inline_depth(0)
// FUNCTION: 0x0011bbe0
bool PlayerContactCallback(CMeshItem *item, CVtCar *car)
{
    CContactItem *it = (CContactItem *)item;
    unsigned short word = it->surface->word;
    int type = word & 0xFF;
    if (type != 0x23 && type != 0x22 && !(word & 0x1000)) {
        if (type >= 0x15 && type <= 0x20) {
            CVec4 n;
            n.v = ((CContactCar *)car)->m_b0.v;
            if (n.Dot(it->normal) > 0.5f)
                return true;
        }
        if (-0.7f > it->normal.y)
            return true;
        return AddContactTri(item, car);
    }
    return true;
}
#pragma inline_depth()

// FUNCTION: 0x00117730
void CVehicle::ResetNetState()
{
    Func_122500(this);
    int lead = g_netStampLead8;
    ((char *)this)[0x1169] = 4;
    ((char *)this)[0x116A] = 4;
    m_tuning = 0;
    ((char *)this)[0x215] = 2;
    if (lead == -1)
        g_netStampLead8 = 0;
    if (!g_netClockFlag)
        g_netClockFlag = true;
    ((char *)this)[0x215] = 1;
    *(int *)((char *)this + 0x3A50) = 0;
    *(int *)((char *)this + 0x3A54) = 0;
    *(int *)((char *)this + 0x3A58) = 0;
    ((char *)this)[0x3A69] = 0;
    ((char *)this)[0x4AC3] = 1;
    ((char *)this)[0x4AC2] = 0;
    ((char *)this)[0x4AC4] = 0;
}

// FUNCTION: 0x0011f800 (NONMATCHING: the game reloads vel [+0xE0] for the final subps and keeps the d/k temporaries in separate slots (+8 for k, +0xC for d) with both splats loaded before the multiplies; ours keeps vel in a register and reuses slot +0xC; tried: operator-= vs Vec4Sub, n by reference vs copy, k before/after d, k inline)
void CVehicle::ClipVelocity()
{
    CVec4 &vel = *(CVec4 *)((char *)this + 0xE0);
    CVec4 n;
    n = m_matrix->row[2];
    float k = *(float *)((char *)this + 0x13D8);
    float d = n.Dot(vel);
    vel -= n * d * k;
}

// Raw field access for the parts of the player car that vehiclesim.h doesn't name yet.
template <class T> static inline T &CarAt(void *base, int offset) { return *(T *)((char *)base + offset); }
struct CDefTable { char pad00[0xC]; signed char m_count; };     // the table at CarDef+0x40: count at +0xC

// FUNCTION: 0x00119c00 (NONMATCHING one instruction: the loop's `lea eax,[ecx+edx+0x4b2]` is [edx+ecx+0x4b2] here (base/index swapped); tried: ptr+int, int+ptr, array index, (char*)(i+K)+ptr, store/local order for g_60EA24 (fixed by escaping it in the driver))
void CVehicle::Func_119C00()
{
    if (CarAt<char>(CarAt<void *>(this, 0x1580), 0x19BE)) {
        Func_11FE90();
        g_60EA24 = 1;
        void *ps = CarAt<void *>(this, 0xCC4);
        char *sub = &CarAt<char>(this, 0x3A80);
        g_audio3EBFD0 = 1.0f;
        Func_118E60(sub, ps);
        int i = 0;
        if (CarAt<CDefTable *>(CarAt<char *>(this, 0xCC0), 0x40)->m_count > 0) {
            do {
                char *state = &((char *)CarAt<void *>(this, 0xCC4))[i + 0x4B2];
                if (*state == 3)
                    *state = 4;
                i++;
            } while (i < CarAt<char *>(CarAt<char *>(this, 0xCC0), 0x40)[0xC]);
        }
        CarAt<char>(this, 0x4AC5) = 0;
    }
}

// FUNCTION: 0x0011c720
void CVehicle::Func_11C720()
{
    CarAt<float>(CarAt<void *>(this, 0xCC0), 0x54) = m_speed;
    CarAt<int>(CarAt<void *>(this, 0xCC4), 0x1028) = CarAt<int>(this, 0x14C8);
    CarAt<int>(CarAt<void *>(this, 0xCC4), 0x102C) = (int)(CarAt<float>(this, 0x149C) * 9.549296f);
    CarAt<char>(CarAt<void *>(this, 0xCC4), 0x1030) = CarAt<char>(this, 0x1168);
    bool drive = CarAt<int>(this, 0x1524) == 2 || CarAt<int>(this, 0x1524) == 1;
    CarAt<char>(CarAt<void *>(this, 0xCC4), 0x1032) = drive;
    CarAt<char>(CarAt<void *>(this, 0xCC4), 0x1031) = CarAt<char>(this, 0x1444);
    CarAt<char>(CarAt<void *>(this, 0xCC4), 0x1033) = CarAt<char>(this, 0x1446);
}

// The cross products are open-coded: inline_depth(0) keeps the out-of-line CVec4::Normalise (0x11640)
// call but would also stop the header inlines.
#define CROSS(r, a, b)     { __m128 a1 = _mm_shuffle_ps((a), (a), 0xC9);       __m128 b1 = _mm_shuffle_ps((b), (b), 0xD2);       __m128 a2 = _mm_shuffle_ps(a1, a1, 0xC9);       __m128 b2 = _mm_shuffle_ps(b1, b1, 0xD2);       (r) = _mm_sub_ps(_mm_mul_ps(a1, b1), _mm_mul_ps(a2, b2)); }

#pragma inline_depth(0)
// FUNCTION: 0x0011a720
CMatrix LookAt(const CVec4 &fwd, const CVec4 &up)
{
    CMatrix m;
    m.row[1].v = fwd.v;
    m.row[2].v = up.v;
    CROSS(m.row[0].v, m.row[1].v, m.row[2].v);
    m.row[0].Normalise();
    CROSS(m.row[2].v, m.row[0].v, m.row[1].v);
    return m;
}
#pragma inline_depth()

// Racer record fields read by AcquireTuning: the id at +0x1970.
struct SRacerId { char pad000[0x1970]; CgsID m_id; };

// FUNCTION: 0x0011a810 (NONMATCHING regalloc: game keeps i=ESI, car=EDI/EBX reloaded from the stack, bank=EBP; ours i=ESI,bank=EBX; Register(0x132D10) stand-in could not get car into EBX (callee EAX=record,EBX=car); tried: PIN_FUNC, volatile car, 3 stand-in shapes)
CVehicleTuning * __stdcall AcquireTuning(CVehicleTuning *bank, CVehicle *volatile car)
{
    CTuningBank *b = (CTuningBank *)bank;
    for (int i = 0; i < 6; i++) {
        CVehicleTuning *t = b->m_slots[i];
        if (!t) {
            t = &bank[i];
            b->m_slots[i] = t;
            RegisterTuning(t, car);
            CopyTuning(car, t);
            return b->m_slots[i];
        }
        SRacerId *id = (SRacerId *)car->m_racer;
        if (t->m_id == id->m_id) {
            CopyTuning(car, b->m_slots[i]);
            return b->m_slots[i];
        }
    }
    return 0;
}

// FUNCTION: 0x001177b0 (NONMATCHING one swap: the game stores [+0x3A78]=0.0 before [+0x4ACC]=(int)m_217, ours after; tried: local slot (movsx moves late), store before/after 3A78, 3A78 moved up)
bool CVehicle::InitRacerSlot(void *racer)
{
    extern char g_racers[];
    char *p = (char *)this;
    *(void **)(p + 0x1580) = racer;
    Func_1049A0(racer);
    EntityMgr_ClearBuffers(p + 0x1590);
    *(float *)(p + 0x3A70) = 1.0f;
    if (*(void **)(p + 0x1580))
        m_217 = *(void **)(p + 0x1580) != g_racers;
    *(int *)(p + 0x4ACC) = m_217;
    *(float *)(p + 0x3A70) = 1.0f;
    p[0x13FC] = 0;
    *(float *)(p + 0x3A74) = -1.0f;
    p[0x4AC0] = 0;
    p[0x4AC1] = 0;
    p[0x4AC4] = 0;
    p[0x4AC6] = 0;
    p[0x4AC7] = 0;
    p[0x4AC8] = 0;
    *(int *)(p + 0x3A7C) = 0;
    *(float *)(p + 0x3A78) = 0.0f;
    memset(p + 0x3A80, 0, 0x410 * 4);
    return true;
}

// The racer's replay/crash timer block at racer+0x11F4, as 0x119C90 sees it.
struct CReplayTimers
{
    char  pad00[0x10];
    bool  m_10;                 // +0x10
    bool  m_11;                 // +0x11
    char  pad12[0x130 - 0x12];
    int   m_130;                // +0x130 frames in the state (0xCF = limit)
    int   m_134;                // +0x134
    int   m_138;                // +0x138 (the racer's race time when the limit was reached)
    char  pad13C[0x148 - 0x13C];
    char *m_148;                // +0x148 the opponent's racer record
};

// The session's mode object, as 0x119C90 calls it: slot 16 (+0x40) returns a flag.
struct ISessionMode16
{
    virtual void S00(); virtual void S01(); virtual void S02(); virtual void S03();
    virtual void S04(); virtual void S05(); virtual void S06(); virtual void S07();
    virtual void S08(); virtual void S09(); virtual void S10(); virtual void S11();
    virtual void S12(); virtual void S13(); virtual void S14(); virtual void S15();
    virtual int  Slot16();
};

// Max is called out of line here.
#pragma inline_depth(0)
// FUNCTION: 0x00119c90
void CVehicle::Func_119C90()
{
    CReplayTimers *t = (CReplayTimers *)((char *)m_racer + 0x11F4);
    *((char *)this + 0x4AC6) = 1;
    if (!g_race.IsShowingReplay() && t->m_130 > 0xCF) {
        if (((ISessionMode16 *)*(void **)((char *)g_session + 0x1B8))->Slot16())
            t->m_134 = Max(0, t->m_134);
    } else {
        t->m_11 = true;
        ((ISessionMode16 *)*(void **)((char *)g_session + 0x1B8))->Slot16();
        t->m_130 = 0xCF;
        t->m_134 = Max(0, t->m_134);
        t->m_138 = *(int *)(t->m_148 + 0x10DC);
        t->m_10 = true;
    }
    g_sfx.Play(g_sfx.m_channelA, 0x5975A035F95C0000ui64, 1.0f, 1.0f, false, 0.0f);
}
#pragma inline_depth()

// FUNCTION: 0x001203a0
void CVehicle::Func_1203A0()
{
    Func_109190(0.0008f, 0.0011f, 0.0013f);
    if (!m_racer)
        return;
    char name[13];
    CgsIDToTrimmedString(((SRacerId *)m_racer)->m_id, name);
    if (strcmp(name, "HEVYCAR5") == 0 || strcmp(name, "HEVYCAR6") == 0)
        Func_109190(0.00075f, 0.0008f, 0.0011f);
    else if (!strncmp(name, "HEVY", 4))
        Func_109190(g_hevyTuning[2], g_hevyTuning[1], g_hevyTuning[0]);
}
