// The entity manager at 0x0060EA00 (config/tu_split.csv tu 517, 0x1A98C0-0x1AEAA0): debug / tweak
// overlays. Xbox build only. The manager is a huge object whose layout is unknown; members are
// reached through Field<T>(this, offset) until it is understood. Names are placeholders.
#include <string.h>
#include "debug/entitymgr.h"
#include "app/racetask.h"
#include "assets/idlist.h"
#include "cg1/cgsid.h"
#include "cg1/raceclock.h"
#include "game/racers.h"
#include "game/raceobj.h"
#include "game/input.h"
#include "render/graphicsmgr.h"
#include "world/staticworld.h"
#include "world/worldstream.h"
#include "vehicle/netsnapshot.h"
#include "race/flowrecord.h"

template <class T>
static __forceinline T &Field(void *base, int offset)
{
    return *(T *)((char *)base + offset);
}

// Offsets inside the entity manager (0x60EA00).
enum
{
    kMgrName        = 0x1984,       // wchar_t[16]
    kMgrNumRacers   = 0x12B7C0,
    kMgrRacers      = 0x12B7D0,     // CRacer[], stride 0x27E0
    kMgrNumViews    = 0x12B79C,
    kMgrViews       = 0x12B7A8,     // pointers to per-view records (+0x18F8 = begin-frame flag)
};

// Leaves called from the functions below (stand-ins in the harness).
void __stdcall EntityMgr_Prepare(CEntityMgr *mgr, int flag);   // 0x1AE340 (mgr on the stack, ret 4, flag=EBX)
void Render_Begin();                                            // 0x38D10
void Render_End();                                              // 0x39140 (tail-called)
extern CMeshRenderer g_meshRenderer;                            // 0x007397B0 (g_flowRecords[2])
extern int g_numLocalRacers;                                    // 0x0073A1C0
// The object at g_session+0x1B8 (an interface; only slot 41 is used).
struct ISessionObj
{
    virtual void S00();
    virtual void S01();
    virtual void S02();
    virtual void S03();
    virtual void S04();
    virtual void S05();
    virtual void S06();
    virtual void S07();
    virtual void S08();
    virtual void S09();
    virtual void S10();
    virtual void S11();
    virtual void S12();
    virtual void S13();
    virtual void S14();
    virtual void S15();
    virtual void S16();
    virtual void S17();
    virtual void S18();
    virtual void S19();
    virtual void S20();
    virtual void S21();
    virtual void S22();
    virtual void S23();
    virtual void S24();
    virtual void S25();
    virtual void S26();
    virtual void S27();
    virtual void S28();
    virtual void S29();
    virtual void S30();
    virtual void S31();
    virtual void S32();
    virtual void S33();
    virtual void S34();
    virtual void S35();
    virtual void S36();
    virtual void S37();
    virtual void S38();
    virtual void S39();
    virtual void S40();
    virtual char Slot41();
};

// The embedded objects the constructor 0x1A9930 sets up (placeholders: only their vtables are known;
// the classes are C_vt_003B122C, C_vt_003B11A0, C_vt_003B1204 and C_vt_003B11C8).

// ---- 0x1A98D0: a virtual of the vehicle classes (slot 5) ----
// FUNCTION: 0x001a98d0
int SVehicleFlags::Func_1A98D0()
{
    if (m_216 != -1 && m_1352)
        return 0;
    return 1;
}

// FUNCTION: 0x001aaee0
// Sort callback: descending by the float at +4.
int __cdecl CompareByFloat4(const void *a, const void *b)
{
    if (((const float *)a)[1] > ((const float *)b)[1])
        return -1;
    return 1;
}

// FUNCTION: 0x001a98f0
// Copies a wide-character name (15 characters at most, always terminated) into the manager.
void EntityMgr_SetName(CEntityMgr *mgr, const short *src)
{
    short *dst = &Field<short>(mgr, kMgrName);
    short *end = dst + 15;
    *dst = *src;
    while (dst < end) {
        if (*src == 0)
            return;
        src++;
        dst++;
        *dst = *src;
    }
    *end = 0;
}

// FUNCTION: 0x001ae2f0 ?BeginReplayFrame@CEntityMgr@@QAEXXZ
void CEntityMgr::BeginReplayFrame()
{
    EntityMgr_Prepare(this, false);
    EntityMgr_Prepare(this, true);
    for (int i = 0; i < Field<int>(this, kMgrNumViews); i++)
        (&Field<char *>(this, kMgrViews))[i][0x18F8] = true;
}

// FUNCTION: 0x001ae2a0 ?BeginFrame@CEntityMgr@@QAEXXZ (NONMATCHING flag built with setne/movzx and the loop store hoisted to a register, original branches (xor/mov ebx) and stores imm 1; tried: bool/int/uchar flag, ternary, if/else, bool local, !=0)
void CEntityMgr::BeginFrame()
{
    int flag;
    if (Field<int>(&g_graphicsManager, 0x50))
        flag = 1;
    else
        flag = 0;
    EntityMgr_Prepare(this, flag);
    for (int i = 0; i < Field<int>(this, kMgrNumViews); i++)
        (&Field<char *>(this, kMgrViews))[i][0x18F8] = true;
}

// FUNCTION: 0x001ab5f0
// Clears a 0x24DC-byte buffer (two 0x2A0-dword tables and the counters behind them).
bool EntityMgr_ClearBuffers(void *buf)
{
    Field<int>(buf, 0x24C0) = 0;
    Field<int>(buf, 0x24C4) = 0;
    Field<int>(buf, 0x24C8) = 0;
    Field<char>(buf, 0x24D9) = 0;
    Field<char>(buf, 0x24D8) = 0;
    Field<int>(buf, 0x24D4) = -1;
    memset(buf, 0, 0x2A0 * 4);
    memset((char *)buf + 0xA80, 0, 0x2A0 * 4);
    Field<int>(buf, 0x24CC) = 0;
    Field<short>(buf, 0x24D0) = 0;
    return true;
}

// FUNCTION: 0x001aa920
void EntityMgr_Clock(CEntityMgr *mgr)
{
    bool ready = ((CWorldStream *)((char *)mgr + 0x12ADC8))->Follow();
    if (g_numLocalRacers == 2) {
        if (!((CWorldStream *)((char *)mgr + 0x12AF94))->Follow())
            ready = false;
    }
    bool waiting = !ready;
    Field<bool>(mgr, 0x144331) = waiting;
    CRaceClock *clock = (CRaceClock *)mgr;
    if (waiting) {
        if (clock->m_running) {
            clock->Update();
            clock->m_running = false;
        }
    } else if (!Field<bool>(mgr, 0x144330) && !clock->m_running) {
        clock->Update();
        clock->m_running = true;
    }
}

// FUNCTION: 0x001ad4a0
// The ring slot (0..m_numB-1) of the lighting block containing pos, searched over the nine slots
// around the camera's, or -1.
int __stdcall WorldSectionAt(CWorldStream *stream, const CVec4 *pos)
{
    if (!Field<char>(stream, 0x44))
        return -1;
    int first = Field<int>(stream, 0x4C) - 4;
    if (first < 0)
        first += stream->m_numB;
    int last = first + 9;
    int slot;
    if (first < last) {
        int n = stream->m_numB;
        int i = first;
        do {
            slot = i % n;
            if (BlockContains((const SBlockBounds *)((char *)Field<void *>(stream, 0x17C + slot * 4) + 0x70), pos))
                return slot;
            i++;
        } while (i < last);
    }
    return -1;
}

// FUNCTION: 0x001ab560
// Late in a race (past 1800 s, 2400 s with the front-end flag) retires every racer that hasn't finished.
void EntityMgr_RetireLate(CEntityMgr *mgr)
{
    float limit = 1800.0f;
    if (g_fe_5A3759)
        limit = 2400.0f;
    if (!Field<bool>(mgr, 0x144333) && Field<float>(mgr, 0x20) > limit) {
        for (int i = 0; i < Field<int>(mgr, kMgrNumRacers); i++) {
            CRacer *racer = (CRacer *)((char *)mgr + kMgrRacers + i * 0x27E0);
            if (Field<int>(racer, 0x10D8) == 0) {
                Field<short>(racer, 0x10D0) = 6 - Field<short>(racer, 0x27D0);
                racer->Retire(2);
                Field<float>(racer, 0x16DC) = Field<float>(mgr, 0x20);
            }
        }
    }
}

// FUNCTION: 0x001ae200 ?EntityMgr_RenderStream@@YAXPAX@Z (NONMATCHING only the order of lea edi / push imm before CMeshGroupList::Render; tried: hoisted index, nested ifs, early returns, inline call, separate renderer local)
void EntityMgr_RenderStream(void *task)
{
    if (!Field<char>(task, 0x44))
        return;
    SStreamIndex *index = g_streamIndex;
    if (Field<signed char>(Field<void *>(task, 0x1C8), 0x7D) < 0)
        return;
    if (Field<char>(&g_graphicsManager, 0x56)
        && !(&g_hudHidden)[Field<int>(task, 0x1C) * 0x27E0]
        && !g_752D33
        && (!g_race.IsShowingReplay()
            || !Field<ISessionObj *>(g_session, 0x1B8)->Slot41())) {
        Render_Begin();
        CMeshGroupList *list = (CMeshGroupList *)(Field<char *>(index, 0x28) + Field<signed char>(Field<void *>(task, 0x1C8), 0x7D) * 8);
        list->Render(&g_meshRenderer);
        Render_End();
    }
}

// FUNCTION: 0x001aae30
void __stdcall EntityMgr_SetTrack(CEntityMgr *mgr, CgsID track)
{
    Field<CgsID>(mgr, 0x12B790) = track;
    if (track != 0) {
        char name[16];
        CgsIDToString(track, name);
        Field<bool>(mgr, 0x12B799) = name[3] == 'M';
        Field<bool>(mgr, 0x12B798) = g_trackList.IsEnabled(track);
        bool v;
        if (g_trackList.Find(track) < 0)
            v = true;
        else
            v = g_trackList.enabled[g_trackList.Find(track) + 0x80] != 0;
        Field<bool>(mgr, 0x12B79A) = v;
    }
}

// FUNCTION: 0x001a9930 ??0SEntityLayout@@QAE@XZ (NONMATCHING vptr stores: original stores imm per element, ours CSEs the B vtable into eax and unrolls the C/D array chains differently; tried: placement new (null checks), member layout struct with arrays, b0/b1 members)
SEntityLayout::SEntityLayout()
{
}
