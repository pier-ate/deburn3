// Game-mode rules: small per-mode overrides (config/tu_split.csv tu 39, 0x243D0-0x27CC0).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "gamemodes/modes007.h"
#include "core/rdataconst.h"
#include "gamemodes/racestats.h"
#include "game/raceobj.h"
#include "audio/sfxplayer.h"
#include "gamemodes/modec.h"
#include "race/playerflow.h"
#include "vehicle/netsnapshot.h"
#include "audio/soundmgr.h"
#include "game/savegame.h"
#include "audio/sound3d.h"
#include "hud/hudplayer_min.h"
#include "debug/entitymgr.h"
#include "frontend/menuflow.h"
#include "render/graphicsmgr.h"
#include "game/input.h"
#include "hud/racestate.h"
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "game/eventrequest.h"
#include "frontend/flow.h"
#include "frontend/C_vt_003AB4E8.h"
#include "app/racetask.h"
#include "score/boostbar.h"
#include "score/combo.h"
#include "score/scoreprogress.h"
#include "vehicle/vehiclemodel.h"
#include "ai/aidriver.h"
#include "game/gameobj.h"
#include "audio/musicplayer.h"
#include "audio/musicplayerdata.h"
#include "input/options.h"
#include "fx/fxtypes.h"
#include "core/conv.h"
#include <string.h>

// Link-only escape (p572): see gamemodes_013.cpp. The game reloads/orders its stores around g_60EA24.
__declspec(selectany) void *volatile g_linkEscapeModes007[] = { &g_60EA24, &g_raceOver, &g_752D81 };

// Boost tables by their original addresses (the game's references name them so).

// FUNCTION: 0x000243d0
bool C_vt_003A9B18::V01()
{
    m_4c = true;
    m_4d = true;
    if (!Func_26CC0())
        return false;
    m_4c = true;
    m_4d = false;
    return true;
}

// FUNCTION: 0x00024940
void C_vt_003A9048::OnRacerResult(CRacer *racer, const CRaceResult *result)
{
    SetRaceResult(result, &racer->progress.opponent->progress);
}

// FUNCTION: 0x000247d0
int C_vt_003A9048::Slot13()
{
    CTaskView *owner = (CTaskView *)g_game.current->owner;
    if (owner) {
        switch (owner->m_state) {
        case 0:
            return 8;
        case 1:
            return 1;
        }
    }
    return 8;
}

// FUNCTION: 0x00024b20
bool C_vt_003A9048::V53()
{
    if (g_game.current && g_game.current->owner == (CTask *)&g_game.series)
        return false;
    return g_raceState.racerPool[0].progress.lap > 0 ? true : false;
}

// FUNCTION: 0x00024b60
int C_vt_003A9048::V10()
{
    if (g_game.current && g_game.current->owner == (CTask *)&g_game.series)
        return 4;
    return 5;
}

// FUNCTION: 0x00024ee0
bool C_vt_003A9D50::V33(int id)
{
    // racerPool[0].progress + 8 (0x73B2A8) is not a named field yet.
    if (*(signed char *)((char *)g_playerCar + 0x218) == id
        && *(int *)((char *)&g_raceState.racerPool[0].progress + 8) == 2)
        return false;
    return true;
}

// FUNCTION: 0x000268a0
int C_vt_003A9170::Slot13()
{
    CTaskView *owner = (CTaskView *)g_game.current->owner;
    if (owner) {
        switch (owner->m_state) {
        case 0:
            return 10;
        case 1:
            return 6;
        case 2:
            return 15;
        }
    }
    return 10;
}

// FUNCTION: 0x000269a0
void C_vt_003A9170::V06()
{
    g_game.state = 4;
    g_4D538C = false;
    g_752D80 = false;
    m_50 = true;
}

// FUNCTION: 0x00026a30
bool C_vt_003A9170::V09()
{
    m_51 = false;
    m_40 = 3;
    CStateMachine *flow0 = &g_playerFlows[0];
    flow0->Notify(0x14, 0);
    CStateMachine *flow1 = &g_playerFlows[1];
    flow1->Notify(0x14, 0);
    return true;
}

// FUNCTION: 0x00026b50
void C_vt_003A9170::V20(CCarEntity *car)
{
    CRacer *other = car->m_racer;
    if (other->progress.kind == 0) {
        int player = other->progress.playerIndex;
        m_timerB[player] = 4.0f;
        m_timerC[player] = 4.0f;
    }
}

// FUNCTION: 0x00026bd0
void C_vt_003A9170::ResetForRace()
{
    CB3GameMode::ResetForRace();
    for (int i = 0; i < g_raceState.numLocal; i++)
        g_raceState.racerPool[i].progress.startTimer = g_k3A7964;
}

// FUNCTION: 0x000273d0
void C_vt_003A9048::V21(CRacer *racer, int arg)
{
    Func_197920(&racer->progress.opponent->progress, arg);
}

// FUNCTION: 0x00024df0
void C_vt_003A9D50::ResetForRace()
{
    CB3GameMode::ResetForRace();
    m_4c = 0;
    for (int i = 0; i < g_raceState.numRacers; i++)
        *(int *)((char *)g_raceState.racers[i] + 0x1394) = g_raceState.numRacers - 1;
}

// FUNCTION: 0x00025930
int C_vt_003A9B18::Slot13()
{
    CTaskView *owner = *(CTaskView **)((char *)g_session + 0x1BC);
    if (owner) {
        switch (owner->m_state) {
        case 0:
            return (((g_raceState.numLocal <= 1) - 1U) & 3) + 9;
        case 1:
            return 2;
        }
    }
    return 9;
}

// FUNCTION: 0x000276c0
// ResetSlots: CModeSlots's own slot 9 (esc56: base vtable dead; the concrete modes' V09 call it qualified).
bool CModeSlots::V09()
{
    for (int i = 0; i < 2; i++) {
        SModeSlot &s = m_slots[i];
        if (s.active)
            s.Release();
        s.time = -1.0f;
        s.active = false;
        s.armed = false;
        s.m_0f = false;
        s.target = 0;
    }
    return true;
}

// FUNCTION: 0x00027670
bool CModeSlots::V01()
{
    for (int i = 0; i < 2; i++) {
        SModeSlot &s = m_slots[i];
        if (s.active)
            s.Release();
        s.time = -1.0f;
        s.active = false;
        s.armed = false;
        s.m_0f = false;
        s.target = 0;
    }
    return m_05 = true;
}

// FUNCTION: 0x00024960
void C_vt_003A9048::V20(CCarEntity *car)
{
    CRacer *other = car->m_racer;
    if (other->progress.kind == 0) {
        int player = other->progress.playerIndex;
        m_timerB[player] = 4.0f;
        m_timerC[player] = 4.0f;
    }
    Func_197840(&car->m_racer->progress);
}

// FUNCTION: 0x000248f0
bool C_vt_003A9048::V09()
{
    ResetSlots();
    m_04 = false;
    m_40 = 1;
    CStateMachine *flow0 = &g_playerFlows[0];
    flow0->Notify(0x14, 0);
    CStateMachine *flow1 = &g_playerFlows[1];
    flow1->Notify(0x14, 0);
    m_48 = -1.0f;
    return true;
}

// FUNCTION: 0x00024770
bool C_vt_003A9048::V01()
{
    if (!ResetSlotsAndFlag())
        return false;
    m_04 = false;
    m_40 = 1;
    CStateMachine *flow0 = &g_playerFlows[0];
    flow0->Notify(0xf, 0);
    CStateMachine *flow1 = &g_playerFlows[1];
    flow1->Notify(0xf, 0);
    m_48 = -1.0f;
    return true;
}

// FUNCTION: 0x000269d0
bool C_vt_003A9170::V33(int id)
{
    CRacer *racer = g_raceState.racers[id];
    int state = *(int *)((char *)racer + 0x16D8);
    if (state != 1 && state != 2)
        racer->Retire(6);
    g_60EA24 = 1;
    g_audio3EBFD0 = 1.0f;
    m_44 = -1.0f;
    m_52 = false;
    return false;
}

// FUNCTION: 0x000271f0
bool C_vt_003A9B18::V09()
{
    ResetSlots();
    m_04 = false;
    m_40 = 1;
    if (CanRestart()) {
        CStateMachine *flow0 = &g_playerFlows[0];
        flow0->Notify(0x10, 0);
        CStateMachine *flow1 = &g_playerFlows[1];
        flow1->Notify(0x10, 0);
    } else {
        CStateMachine *flow0 = &g_playerFlows[0];
        flow0->Notify(0x11, 0);
        CStateMachine *flow1 = &g_playerFlows[1];
        flow1->Notify(0x11, 0);
    }
    m_48 = -1.0f;
    return true;
}

// FUNCTION: 0x00026cc0 ?Func_26CC0@C_vt_003A9B18@@QAE_NXZ
bool C_vt_003A9B18::Func_26CC0()
{
    if (!ResetSlotsAndFlag())
        return false;
    m_04 = false;
    m_40 = 1;
    CStateMachine *flow0 = &g_playerFlows[0];
    flow0->Notify(0xf, 0);
    CStateMachine *flow1 = &g_playerFlows[1];
    flow1->Notify(0xf, 0);
    m_48 = -1.0f;
    m_46 = false;
    m_45 = false;
    if (g_raceState.numRacers == 2)
        m_45 = true;
    return true;
}

// FUNCTION: 0x00027170
int C_vt_003A9770::Slot13()
{
    CTaskView *owner = *(CTaskView **)((char *)g_session + 0x1BC);
    if (owner) {
        switch (owner->m_state) {
        case 0:
            return g_raceState.numLocal > 1 ? 11 : 7;
        case 1:
            if (*(int *)(*(char **)(g_game.series.pad + 8) + 0x38) > 1)
                return 5;
            return g_raceState.numRemote != 1 ? 0 : 3;
        }
    }
    return 7;
}

// FUNCTION: 0x000278b0 ?V23@CModeSlotsBase@@UAEXPAUCRacer@@0@Z (esc601 MATCH: the driver's RecordGoals
// stand-in now reads `this` (convverdict DIFF: ours regs[-], game ECX), body unchanged; history, formerly not matching: callee-saved reg rotation: this=EDI/b=ESI vs orig this=ESI/b=EDI, the slot-65 `test al` matches since BothKindZero returns bool, esc20; tried: early-return form, nested ifs, no player local = 36, slot pointer local = 54, local copy of m_slots = 35, condition order; suspect: the BothKindZero/RecordGoals stand-ins or the driver's call `OnRaceEvent with racer,racer` give the use-count tie to b; esc574: the driver's call with distinct a/b (`racer, (CRacer *)car`) instead of `racer, racer`: 14, reverted; permuter 600 s mix 14; best score 14)
// esc680: the slot-pair base's own slot 23 (modes007.h): virtual, so thiscall + ret 8 in the whole program too.
void CModeSlotsBase::V23(CRacer *a, CRacer *b)
{
    RecordGoals((const CRaceEvent *)a, b);
    if (b->progress.kind == 0) {
        int player = b->progress.playerIndex;
        if (a && *((char *)&g_options + 0x3B) && BothKindZero(b, a)) {      // 0x004AE1DB
            if (m_slots[player].Check())
                m_slots[player].Activate();
        }
    }
}

// Raw field access for CRacer / CPlayerCar offsets that have no name yet.
template <class T>
static inline T &RawField(void *base, int off)
{
    return *(T *)((char *)base + off);
}

// FUNCTION: 0x00027920 ?Activate@SModeSlot@@QAEXXZ
void SModeSlot::Activate()
{
    CRacer *racer = &g_raceState.racerPool[player];
    if (!active) {
        target = RawField<CRacer *>(racer, 0x15A4);
        active = true;
        armed = true;
        time = 0.0f;
        m_0d = false;
        m_0f = RawField<bool>(racer, 0x11EE);
        g_60EA24 = 5;
        int slot = target->progress.slot;
        if (RawField<int>(racer, 0x1320) == -1)
            ((CStateMachine *)&g_playerFlows[player])->Notify(9, (int)&slot);
        else
            ((CStateMachine *)&g_playerFlows[player])->Notify(0xB, (int)&slot);
        g_hudManager.players[player].SetState(3);
    }
}

// SetAIControlled 0x18CB60 (src/vehicle/vehiclemodel.cpp) as LTCG expands it into Release with on = false. The
// `on` arm is dead there, but its CVec4 store still costs the game's push/pop of EDI, so the twin keeps
// the whole body (esc140).
static __forceinline void SetModelOutInline(CB3AICar *self, bool on)
{
    if (on == RawField<bool>(self, 0x27D8))
        return;
    RawField<bool>(self, 0x27D8) = on;
    if (on) {
        self->m_19d0 = CVec4(_mm_setzero_ps());
        self->m_planner.Reset();
        return;
    }
    void *car = RawField<void *>(self, 0x2440);
    RawField<float>(car, 0x1534) = 1.0f;
    car = RawField<void *>(self, 0x2440);
    if (RawField<int>(car, 0x1524) == 4)
        RawField<int>(car, 0x1524) = 0;
}

// FUNCTION: 0x000279c0 ?Release@SModeSlot@@QAEXXZ
void SModeSlot::Release()
{
    CRacer *racer = &g_raceState.racerPool[player];
    RawField<char>(racer, 0x245D) = 0;
    SetModelOutInline((CB3AICar *)racer, false);
    void *car = g_slotCars[racer->progress.slot].car;
    if (RawField<int>(car, 0x1524) == 4)
        RawField<int>(car, 0x1524) = 0;
    g_60EA24 = 1;
    armed = false;
    active = false;
    target = 0;
    time = -1.0f;
}

// FUNCTION: 0x00027ad0 ?Func_27AD0@SModeSlot@@QAEXXZ
// Per-frame update of an active trigger slot: advances its timer and releases the slot when the
// racer is out or the 4.8 s window has ended. Before 2.8 s the racer is AI-controlled; from 2.5 s
// the target's slot is reported to the player flow and the HUD.
void SModeSlot::Func_27AD0()
{
    if (!active)
        return;
    time = g_timeStep + time;
    CRacer *racer = &g_raceState.racerPool[player];
    if (RawField<int>(racer, 0x134C) == 3 || RawField<bool>(racer, 0x18FA)) {
        Release();
        return;
    }
    int targetSlot = -1;
    if (target)
        targetSlot = target->progress.slot;
    if (!(g_k385A00 > time)) {
        Release();
        return;
    }
    bool beforeWindowEnd = time < g_k385A00;
    bool beforeEarlyEnd = g_k395E88 > time;
    bool aiMode = g_k395E88 > time;
    if (RawField<bool>(racer, 0x27D8) && !beforeEarlyEnd) {
        void *car = g_slotCars[racer->progress.slot].car;
        if (RawField<int>(car, 0x1524) == 4)
            RawField<int>(car, 0x1524) = 0;
    }
    SetAIControlled((CB3AICar *)racer, beforeEarlyEnd);
    g_60EA24 = aiMode ? 5 : 1;
    if (!m_0d && time >= g_k3A2D50 && targetSlot != -1) {
        ((CStateMachine *)&g_playerFlows[player])->Notify(10, (int)&targetSlot);
        g_hudManager.players[player].SetState(1);
        m_0d = true;
    }
    if (armed && time >= g_k3A2D50 && targetSlot != -1)
        armed = false;
    if (beforeEarlyEnd) {
        if (m_0f && !RawField<bool>(racer, 0x11F1))
            RawField<char>(racer, 0x2417) = 1;
        RawField<bool>(racer, 0x245D) = beforeWindowEnd;
    } else if (beforeWindowEnd) {
        void *car = g_slotCars[racer->progress.slot].car;
        RawField<unsigned char>(car, 0x1353) |= 0x18;
    }
}

// FUNCTION: 0x00027a60 ?Check@SModeSlot@@QAE_NXZ
bool SModeSlot::Check()
{
    CRacer *racer = &g_raceState.racerPool[player];
    CRacer *t = RawField<CRacer *>(racer, 0x15A4);
    if (t && RawField<char>(t, 0x18FA) && !RawField<char>(racer, 0x18FA) && !active && t != target) {
        float d = t->progress.time - RawField<float>(t, 0x140C);
        if (d >= 0.0f && d <= 1.5f)
            return true;
    }
    return false;
}

// FUNCTION: 0x00024750 ?V00@C_vt_003A9048@@UAEXXZ
void C_vt_003A9048::V00()
{
    m_slots[0].player = 0;
    m_slots[1].player = 1;
    m_05 = false;
    m_04 = false;
    m_40 = 0;
}

// FUNCTION: 0x00026ca0 ?V00@C_vt_003A9770@@UAEXXZ
void C_vt_003A9770::V00()
{
    m_04 = false;
    m_40 = 0;
    m_slots[0].player = 0;
    m_slots[1].player = 1;
    m_05 = false;
}

// FUNCTION: 0x00025fb0 ?GetQueryValue@C_vt_003A9B18@@UAEXHPBUCModeQuery@@PAH@Z
void C_vt_003A9B18::GetQueryValue(int, const CModeQuery *query, int *out)
{
    *out = *(const int *)((const char *)query + 0x68);
}

// FUNCTION: 0x00026bb0 ?GetQueryValue@C_vt_003A9170@@UAEXHPBUCModeQuery@@PAH@Z
void C_vt_003A9170::GetQueryValue(int, const CModeQuery *query, int *out)
{
    *out = *(const int *)((const char *)query + 0x84);
}

// FUNCTION: 0x000249d0 ?V26@C_vt_003A9048@@UAEXPAUCRacer@@@Z
void C_vt_003A9048::V26(CRacer *)
{
    if (g_session && *(void **)((char *)g_session + 0x1BC) == (void *)&g_game.series)
        return;
    if (300.0f > g_k3A5FF0 - g_worldTime) {
        for (int i = 0; i < g_raceState.numLocal; i++) {
            CRacer *racer = &g_raceState.racerPool[i];
            if (RawField<int>(racer, 0x10D8) == 0)
                racer->Retire(1);
        }
    }
}

// FUNCTION: 0x00024e30 ?V26@C_vt_003A9D50@@UAEXPAUCRacer@@@Z
void C_vt_003A9D50::V26(CRacer *racer)
{
    if (RawField<int>(racer, 0x10D8) != 2) {
        int count = 0;
        int best = -1;
        int bestLap = 0x7FFFFFFF;
        for (int i = 0; i < g_raceState.numRacers; i++) {
            CRacer *r = g_raceState.racers[i];
            if (RawField<char>(r, 0x19A8)) {
                int lap = r->progress.lap;
                if (lap < bestLap) {
                    count = 1;
                    best = i;
                    bestLap = lap;
                } else if (lap == bestLap) {
                    count++;
                }
            }
        }
        if (count == 1)
            Func_24F10(g_raceState.racers[best]);
        if (racer->progress.kind == 0)
            g_sfx.Play(g_sfx.m_channelA, 0x5A48FEB638600000ui64, 0.75f, 1.0f, false, 0.0f);
    }
}

// FUNCTION: 0x00025a30 ?V23@C_vt_003A99A8@@UAEXPAUCRacer@@0@Z
void C_vt_003A99A8::V23(CRacer *a, CRacer *b)
{
    CModeSlots::V23(a, b);
    if (RawField<bool>(b, 0x11F1) && b->progress.kind == 0)
        RawField<char>(this, 0x68 + b->progress.playerIndex) = 1;
    if (a->progress.kind == 1 && b->progress.kind == 0)
        Func_25CC0(a, b);
    if (a->progress.kind == 0 && 0.3f > a->progress.boost)
        Func_25CC0(a, b);
}

// FUNCTION: 0x00025c50 ?V29@C_vt_003A99A8@@UAEXPAUCRacer@@@Z
void C_vt_003A99A8::V29(CRacer *racer)
{
    Func_25CC0(racer, 0);
    int slot = racer->progress.slot;
    CSlotCar *car = g_slotCars[slot].car;
    Func_10DCA0(&g_64ACE8, car, slot, 0, 0);
    car->Func_125100(10, 0.3f, RawField<char *>(car, 0x204) + 0x10);
    RawField<unsigned char>(RawField<void *>(car, 0xCC4), 0x1015) |= 0x18;
}

// FUNCTION: 0x00025f40 ?V33@C_vt_003A99A8@@UAE_NH@Z
bool C_vt_003A99A8::V33(int id)
{
    if (m_4c) {
        for (int i = 0; i < g_raceState.numLocal; i++) {
            CRacer *racer = &g_raceState.racerPool[i];
            if (racer && RawField<signed char>(RawField<void *>(racer, 0x2440), 0x218) == id) {
                if (racer->progress.boost == 0.0f || RawField<int>(racer, 0x16C8) == 0)
                    return false;
            }
        }
    }
    return true;
}

// FUNCTION: 0x00025970 ?OnV25@C_vt_003A99A8@@QAE_NHPAUCRacer@@00@Z
bool C_vt_003A99A8::OnV25(int kind, CRacer *a, CRacer *b, CRacer *c)
{
    bool ok = Func_27500(kind, a, b, c);
    if (ok) {
        switch (kind) {
        case 1:
            DrainBoost(b->progress.opponent, (int)a->progress.opponent, 5);
            break;
        case 2:
            DrainBoost(b->progress.opponent, (int)a->progress.opponent, 4);
            break;
        case 3:
            DrainBoost(b->progress.opponent, (int)a->progress.opponent, 2);
            break;
        case 4:
            DrainBoost(b->progress.opponent, (int)a->progress.opponent, 3);
            break;
        case 5:
            DrainBoost(b->progress.opponent, (int)a->progress.opponent, 0);
            DetachNextPart(b->progress.opponent);
            break;
        case 6:
            DrainBoost(b->progress.opponent, (int)a->progress.opponent, 1);
            DetachNextPart(b->progress.opponent);
            break;
        }
    }
    return ok;
}

extern bool g_raceOver;
static const unsigned __int64 kStateRacePause = 0x94413EA3518C496Cui64;   // app/C_vt_003A939C.cpp's name

// FUNCTION: 0x00025fd0 ?V01@C_vt_003A9170@@UAE_NXZ
bool C_vt_003A9170::V01()
{
    if (!static_cast<CModeSlots *>(static_cast<CB3GameMode *>(this))->ResetSlotsAndFlag())
        return false;
    m_51 = false;
    if (!g_raceOver) {
        g_752D80 = true;
        CStateMachine *flow0 = &g_playerFlows[0];
        flow0->Notify(0xF, 0);
        CStateMachine *flow1 = &g_playerFlows[1];
        flow1->Notify(0xF, 0);
        m_40 = 1;
        m_50 = false;
    }
    g_752D81 = false;
    RawField<short>(this, 0x4C) = 0;
    RawField<short>(this, 0x4E) = 0;
    m_52 = false;
    m_44 = -1.0f;
    RawField<float>(this, 0x48) = -1.0f;
    RawField<char>(&g_graphicsManager, 0x63) = 0;
    RawField<bool>(this, 0x53) = false;
    return true;
}

// m11s (14 forms, 7 holds): `x ? x : x` on the flag / session / mode, the flag through memcpy, a memset zero 18-28.
// m8s (36 forms, 7 holds, 7-35): equal arms and volatile reads on the session, mode, vtable and flag. The game's session load wants EDX with the
// vtable in EAX.
// m17s (38 forms, 7 holds): chained, typed and memset stores of true, equal arms on flag, session, mode 7-31.
// FUNCTION: 0x00026c20 ?Func_26C20@C_vt_003A9170@@QAEXXZ (NONMATCHING score 7 (h10c: session / mode / quit inlines with locals, 27 forms: 7 or 9;esc565: an inline session member `QuitMode()` 17, a free forceinline helper 9, `!paused && this` 7, `bool &flag = m_51` chain 7, g_noFrontEndReturn un-escaped in the driver 7, 2x600 s permuter 7 (the 64-bit state literal is now the named kStateRacePause so the permuter can parse the body); esc272: reading g_noFrontEndReturn through a `const bool &` reference, or storing m_51 through a `bool &`, moves the vtable load to EAX like the game (9 -> 7 in the 2026-11-01 context); left: only g_session's load register, EAX here, EDX in the game (5- vs 6-byte mov, so 4 jcc operands shift); tried with it: refs on b2E21E, chained store, mode local (9); removing the driver PIN_METHOD and calling it like 0x675F5 changes nothing). Older: g_session loaded into EAX where the original uses EDX (vtable then in EAX); everything else identical; tried: local mode ptr, ModeIface, volatile local, CSessionView cast, typed owner local, session local, bool paused local, chained m_51/b2E21E store, session local for the second test, CTask base ptr, typed CRaceSetup::m_owner, CRaceSetup locals for both tests, one bool true local, goto skip, nested ifs - all 7; note the sibling copies 0x25271/0x26F51 take session=EAX/vtable=EDX, here vtable=EAX so session avoids EAX: something live in EAX across the session load in the original; suspect: harness PIN_METHOD on this function (game has one direct caller 0x675F5) or the AL web; best score 7; esc323 class: pure scratch-register tie (one load EDX vs EAX), skip; esc611: a 500 s permuter run's 6 needs `((char *)session)[0x1BC]` (a BYTE read of the mode pointer: a behaviour change the semantic guard does not see), rejected; its other edits (chained `b2E21E = m_51 = true`, a direct g_noFrontEndReturn test, nested session ifs, swapped compare) are all 7 without it; esc660, 20 forms: the session, the mode pointer or the paused flag copied as aggregates / by memcpy (7, mode 9), one bool variable for `true` and the flag, `b2E21E = m_51`, `== false`, an int flag, a second `!paused` test after the mode load (9), mode or session loaded before the test (25-28), `CB3GameMode **` / typed mode locals (9))
// f3a (9 forms, none kept): `bool quit = !g_noFrontEndReturn` 7 (the vtable takes EAX without the reference too),
// session declared at the top, an empty-then / else form, m_51 through a `self` copy of this: 7; the mode slot
// through a `CB3GameMode *&` or `void **` local, g_session read in place, g_session through a reference: 9 (the
// vtable goes back to EDX). The inlined copies at 0x25271 / 0x26F51 have session EAX, vtable EDX.
void C_vt_003A9170::Func_26C20()
{
    m_51 = true;
    g_game.b2E21E = true;
    const bool &paused = g_noFrontEndReturn;      // a reference (esc272): the vtable load then takes EAX as in the game
    if (!paused) {
        void *session = (void *)g_session;
        ((CB3GameMode *)*(void **)((char *)session + 0x1BC))->OnQuit();
        Func_61FC0(&g_463C78);
        g_menuFlow.SetState(kStateRacePause, 0);
    }
    if (g_session && (void *)g_session == (void *)&g_game.crashSetup2P)
        g_graphicsManager.SetSplitViews();
    g_752D80 = false;
    g_752D81 = false;
}

// FUNCTION: 0x000277e0 ?V03@C_vt_003A9048@@UAEXXZ
void C_vt_003A9048::V03()
{
    if (!V66())
        return;
    for (int i = 0; i < g_raceState.numLocal; i++) {
        bool paused = g_noFrontEndReturn;
        CPad *pad = (CPad *)&g_onlinePlayers[(&g_onlineActivePlayer)[(char)i]];
        if (!paused) {
            if (RawField<unsigned char>(&g_playerCars[i], 0x13FC) & 0x10) {
                if (!m_slots[i].armed) {
                    CStateMachine *flow = &g_playerFlows[i];
                    flow->Notify(8, 0);
                }
            } else {
                if (pad->Button19Press() != 0.0f) {
                    CStateMachine *flow = &g_playerFlows[i];
                    flow->Notify(7, 0);
                }
            }
        }
    }
}

// FUNCTION: 0x00024800 ?OnQuit@C_vt_003A9048@@UAEXXZ
// Slot 7 (shared by 0x3A9770, 0x3A99A8, 0x3A9B18): back to the front end's idle state.
void C_vt_003A9048::OnQuit()
{
    ChangeState(&g_menuFlow, kState_030, 0);
    if (CanRestart()) {
        CStateMachine *flow0 = &g_playerFlows[0];
        flow0->Notify(0x10, 0);
        CStateMachine *flow1 = &g_playerFlows[1];
        flow1->Notify(0x10, 0);
    } else {
        CStateMachine *flow0 = &g_playerFlows[0];
        flow0->Notify(0x11, 0);
        CStateMachine *flow1 = &g_playerFlows[1];
        flow1->Notify(0x11, 0);
        m_40 = 2;
    }
    g_752D30 = false;
    if (!g_752D31 && !g_raceClock.m_running) {
        g_raceClock.Update();
        g_raceClock.m_running = true;
    }
}

// FUNCTION: 0x000268d0 ?OnQuit@C_vt_003A9170@@UAEXXZ
// Slot 7 (shared by 0x3A93E8, 0x3A9650, 0x3A9C40).
void C_vt_003A9170::OnQuit()
{
    ChangeState(&g_menuFlow, kState_030, 0);
    m_40 = 3;
    CStateMachine *flow0 = &g_playerFlows[0];
    flow0->Notify(0x11, 0);
    CStateMachine *flow1 = &g_playerFlows[1];
    flow1->Notify(0x11, 0);
    g_752D30 = false;
    if (!g_752D31 && !g_raceClock.m_running) {
        g_raceClock.Update();
        g_raceClock.m_running = true;
    }
    g_40FC80 = false;
}

// FUNCTION: 0x00024a40 ?ResetForRace@C_vt_003A9048@@UAEXXZ
// The tables are indexed through the stored level field (bar.m_30), not the literal 3: that
// fixes the XMM order of the hoisted loads.
// Slot 27: the base reset, the lap source's three tuning floats, and the level-3 boost bar for
// every local racer.
void C_vt_003A9048::ResetForRace()
{
    CB3GameMode::ResetForRace();
    g_3C84A8[0] = RawField<float>(g_735524, 0x3A8);
    g_3C84A8[1] = RawField<float>(g_735524, 0x3A4);
    g_3C84A8[2] = RawField<float>(g_735524, 0x3A0);
    for (int i = 0; i < g_raceState.numLocal; i++) {
        CRacer *racer = &g_raceState.racerPool[i];
        CBoostBar &bar = racer->progress.boostBar;
        CSnapSession *session = g_session;
        bar.m_30 = 3;
        bar.m_size = g_boostBarSizes[bar.m_30];
        bar.m_rate = g_boostRate[bar.m_30];
        bar.m_multiplier = g_boostEarningMult[bar.m_30];
        bar.m_minFill = bar.m_rate * g_minBoostTime;
        if (session && *(void **)((char *)session + 0x1BC) == (void *)&g_game.series) {
            RawField<float *>(racer, 0x114C) = g_3C84A8;
        } else {
            RawField<float *>(racer, 0x114C) = 0;
            if (!g_raceState.pointToPoint)
                RawField<int>(racer, 0x1394) = 0;
        }
    }
}

// The bar's per-level tuning, as the game expands it in both arms of OnRacerResult (esc583: one inline
// helper with the level as a parameter gives the else arm's `mov edx,eax` level copies and the game's
// m_rate reload order; written out per arm 20).
static __forceinline void SetBoostBarLevel(CBoostBar *b, int level)
{
    b->m_30 = level;
    b->m_size = g_boostBarSizes[level];
    b->m_rate = g_boostRate[level];
    b->m_multiplier = g_boostEarningMult[level];
    b->m_minFill = b->m_rate * g_minBoostTime;
}

// Sets the bar's "keep full" flag; a bar that is now kept full is topped up by its whole size (the same
// setter as gamemodes_013.cpp's, f38a). The test reads the stored flag back: with a constant false the
// branch is dead, but VC removes it late, so the bar pointer keeps a second use and the game's
// OnRacerResult has `add eax,0x119c; mov byte [eax+0x50],dl` instead of a folded `[ecx+0x11ec]` (f38p).
static __forceinline void BarSetFull(CBoostBar &bar, bool full)
{
    bar.m_full = full;
    if (bar.m_full)
        bar.Add(bar.m_size);
}

// FUNCTION: 0x00027250 ?OnRacerResult@C_vt_003A99A8@@UAEXPAUCRacer@@PBUCRaceResult@@@Z (f38p MATCH: esc583's doubled m_full store is now BarSetFull(bar, false) above, one store whose dead read-back gives the pointer its second use, same code; esc583 MATCH: the m_full store written twice 20 -> 8 (one store folds opp+0x119C into [ecx+0x11ec]; `first->m_full = first->m_full = false` also matches), m_size read through opp 8 -> 6 (mulss operand order), the SetBoostBarLevel helper for both arms 6 -> 0; without the double store 31, without the opp read 2). History: NONMATCHING esc334: 46 -> 20. Behaviour fix: the game clears m_full (bar+0x50) right after SetRaceResult, before the tests, and the tail clears only m_55/m_56 (the old source cleared m_full at the end); the arms read through an `opp` local (no reload inside an arm), `fill <= 0` gives the game's comiss order. Left: the first store keeps opp+0x119C in EAX (`add eax,0x119c; mov [eax+0x50],dl`), ours folds it into [ecx+0x11ec] (tried a bool* local, a CRaceProgress* local, a static inline helper (27)); mulss operand order (m_size loaded) does not follow the source order (both orders give multiplier first; opp->...m_size * bar->m_multiplier 24). Older notes: logic and registers match; the game keeps "opponent + 0x119C" in EAX for the first/tail stores (add eax,0x119c, [eax+0x50]) and branches to the level-down arm out of line first (je 0x2733c); ours folds the offsets into [ecx+0x11ec] and lays the drain arm first; mulss operands swapped; tried: bar pointer local at top (150), local per arm, m_size*m_mult vs m_mult*m_size, 0<fill vs fill>0, drain temp, arm swap with ||/!(&&) (70, tie); suspect: the game's EAX pointer comes from a CBoostBar* temp shared across the first store and the drain tail; best score 70)
// Slot 18 (ret 8; shared by 0x3A9B18/0x3A9770/0x3A9D50): copies the result to the opponent and
// resets its boost bar to level 0, or steps it down one level when both flags are set.
void C_vt_003A99A8::OnRacerResult(CRacer *racer, const CRaceResult *result)
{
    SetRaceResult(result, &racer->progress.opponent->progress);
    BarSetFull(racer->progress.opponent->progress.boostBar, false);
    CRacer *opp = racer->progress.opponent;
    if (opp->progress.boostBar.m_55 && opp->progress.boostBar.m_56) {
        CBoostBar *bar = &opp->progress.boostBar;
        if (!bar->m_full) {
            if (!bar->m_infinite) {
                bar->m_fill -= opp->progress.boostBar.m_size * bar->m_multiplier;  // matching: m_size via opp (mulss operand order)
                if (bar->m_fill <= 0.0f) {
                    bar->m_fill = 0.0f;
                    if (bar->m_boosting) {
                        if (!bar->m_55) {
                            bar->m_53 = true;
                        }
                    }
                }
            }
        }
        SetBoostBarLevel(&racer->progress.opponent->progress.boostBar, 0);
    } else {
        CBoostBar *bar = &opp->progress.boostBar;
        int level = bar->m_30;
        if (level > 0) {
            level--;
            SetBoostBarLevel(bar, level);
            if (bar->m_fill > bar->m_size) {
                bar->m_fill = bar->m_size;
            }
            bar->m_full = false;
        }
    }
    CBoostBar *last = &racer->progress.opponent->progress.boostBar;
    last->m_55 = false;
    last->m_56 = false;
}

extern int g_463B28;                    // 0x00463B28 (scales the human racers' 0x16C4 handicap by 1%)

// A racer record seen through its vtable (the 0x27E0-byte records are polymorphic vehicle objects).
struct CRacerVtView
{
    virtual void S0(); virtual void S1(); virtual void S2(); virtual void S3();
    virtual void S4(); virtual void S5(); virtual void S6(); virtual void S7();
    virtual void Slot8(bool restart);
};

// FUNCTION: 0x00025ab0 ?ResetForRace@C_vt_003A99A8@@UAEXXZ
// Race-start reset (shared with 0x3A9B18): activates every racer, resets its handicap and
// lap-tuning pointers, and clears the per-player flag/state arrays at +0x68/+0x6C.
void C_vt_003A99A8::ResetForRace()
{
    CB3GameMode::ResetForRace();
    for (int racerIdx = 0; racerIdx < g_raceState.numRacers; racerIdx++) {
        CRacer *racer = g_raceState.racers[racerIdx];
        bool wasInactive = (RawField < int > (racer, 0x16C8)) == 0;
        RawField < int > (racer, 0x16C8) = 1;
        if (wasInactive != false) {
            if (wasInactive)
                g_raceState.numHumanRacers++;
            else
                g_raceState.numHumanRacers--;
        }
        if (racer->progress.kind == 0)
            RawField < float > (racer, 0x16C4) = 1.0f - (float) g_463B28 * g_k3A7ED8;
        else
            RawField < float > (racer, 0x16C4) = 1.0f;
        if (racer->progress.kind == 1) {
            if (RawField < char > (racer, 0x19A8)) {
                RawField < char > (racer, 0x19A8) = 0;
                ((CRacerVtView *)racer)->Slot8(false);
            }
            bool wasInactive2 = (RawField < int > (racer, 0x16C8)) == 0;
            RawField < int > (racer, 0x16C8) = 0;
            if (wasInactive2 != true) {
                if (wasInactive2)
                    g_raceState.numHumanRacers++;
                else
                    g_raceState.numHumanRacers--;
            }
        }
        RawField < float > (this, 0x50 + racerIdx * 4) = 0.0f;
    }
    int *tuning = 0;
    if (g_raceState.numLocal == 1) {
        g_3C84B4[0] = (int) RawField < float > (g_735524, 0x3A8);
        g_3C84B4[1] = (int) RawField < float > (g_735524, 0x3A4);
        g_3C84B4[2] = (int) RawField < float > (g_735524, 0x3A0);
        tuning = g_3C84B4;
    }
    for (int playerIdx = 0; playerIdx < g_raceState.numLocal; playerIdx++) {
        CRacer *localRacer = &g_raceState.racerPool[playerIdx];
        RawField < int > (localRacer, 0x1340) = 0x87;
        RawField < char > (this, 0x68 + playerIdx) = 0;
        if (g_session) {
            if (*(void * *)((char *)g_session + 0x1BC) == (void *)& g_game.series) {
                RawField < int * > (localRacer, 0x1150) = tuning;
                RawField < float > (localRacer, 0x13A0) = 180.0f;
            }
        }
        RawField < int > (this, 0x6C + playerIdx * 4) = 4;
    }
}

// FUNCTION: 0x00025850 ?V19@C_vt_003A99A8@@UAEXPAUCCarEntity@@@Z
// Slot 19 (ret 4; shared by 0x3A9B18): a car's racer is released.
void C_vt_003A99A8::V19(CCarEntity *car)
{
    CRacer *racer = car->m_racer;
    if (RawField<bool>(racer, 0x15D6) && RawField<int>(racer, 0x15DC))
        DrainBoost(racer, RawField<int>(racer, 0x15DC), 7);
    else
        DrainBoost(racer, 0, 8);
    if (RawField<int>(racer, 0x16C8) && racer->progress.boost == 0.0f && racer->progress.kind == 0)
        Func_25CC0(racer, 0);
    if (RacerEffect(car->m_racer))
        Func_17ACE0(RacerEffect(car->m_racer));
    if (racer->progress.kind == 0) {
        char &flag = RawField<char>(this, racer->progress.playerIndex + 0x68);
        if (flag) {
            flag = 0;
            // The AI drivers live in g_raceState, so each store may alias numRemote (reloaded).
            for (int i = 0; i < g_raceState.numRemote; i++)
                g_raceState.aiDrivers[i].m_23F8 = 2;
        }
    }
}

// The kick of OnV21: its CVec4 sits in an inlined helper, so OnV21's own body holds no aligned object
// (esc44) and Func_111750 keeps racer=EBX (without it: 27).
static __forceinline void KickSlotCar(CSlotCar *car)
{
    CVec4 dir;
    dir = g_40ADF0;
    car->Func_125100(0x10, 0.5f, &dir);
    car->Func_125100(0x80, 1.6f, RawField<char *>(car, 0x204) + 0x20);
}

// FUNCTION: 0x00026a70 ?OnV21@C_vt_003A9170@@QAEXPAUCRacer@@0@Z
// esc144: MATCH once the 0x111750 stand-in has the game's registers (racer=EBX, mgr=ESI, two own values in EDI/EBP).
// Slot 21 (ret 8): the other car's flags say it was hit hard; flag the racer and kick the slot car.
void C_vt_003A9170::OnV21(CRacer *racer, CRacer *other)
{
    Func_197920(&racer->progress.opponent->progress, (int)other);
    unsigned char flags = RawField<unsigned char>(other, 0x174);
    if ((flags & 8) && !(flags & 2)) {
        unsigned char state = RawField<unsigned char>(racer, 0x1353) | 2;
        RawField<bool>(racer, 0x153F) = true;
        RawField<unsigned char>(racer, 0x1353) = state;
        RawField<float>(racer, 0x1538) = g_worldTime;
        CSlotCar *car = Func_111750(&g_carMgr, other, racer, 0);
        KickSlotCar(car);
        m_44 = g_worldTime + 0.05f;
        m_52 = true;
    }
}

// A frame's idle time of the pads a player may use (CInput::IdleTime, 0x181C0, inlined).
static __forceinline float PadIdleTime(char player)
{
    float idle = 100000000.0f;
    CPad *list[kNumPads];
    g_game.input.GetPads(list, player);
    float now = g_timeNow;
    for (char i = 0; i < kNumPads; i++) {
        if (list[i]) {
            float t = now - list[i]->lastActive;
            if (t < idle)
                idle = t;
        }
    }
    return idle;
}

// FUNCTION: 0x00027700 ?V02@CModeSlots@@UAEXXZ
// CModeSlots's own slot 2 (esc56: base vtable dead; the concrete modes' V02 call it qualified).
void CModeSlots::V02()
{
    for (int i = 0; i < 2; i++)
        m_slots[i].Func_27AD0();
    if (PadIdleTime(0) > 300.0f && PadIdleTime(1) > 300.0f && !g_noFrontEndReturn && !g_feCurrentScreen)
        g_game.fe2E1E0 = 0;     // esc62: 0x4D5380, not feLocalPlayer (0x4D537C)
}

extern float g_boostEarnBase;           // 0x003F73FC (720.0)

// Steps a boost bar up one level (never past 3) and loads that level's tuning.
static __forceinline void StepBoostLevel(CBoostBar &bar)
{
    if (bar.m_30 < 3) {
        int level = ++bar.m_30;
        bar.m_size = g_boostBarSizes[level];
        bar.m_rate = g_boostRate[level];
        bar.m_multiplier = g_boostEarningMult[level];
        bar.m_minFill = bar.m_rate * g_minBoostTime;
    }
}

// FUNCTION: 0x000273f0 ?V23@CModeSlots@@UAEXPAUCRacer@@0@Z
// Race-event handler (vtable slot 23): runs the base race-event handling, steps the second racer's boost level
// up (capped at 3) and awards boost, scaled by the game mode; no award during replays.
void CModeSlots::V23(CRacer *racerA, CRacer *racerB)
{
    CModeSlotsBase::V23(racerA, racerB);
    if (racerB->progress.boostBar.m_30 < 3)
        StepBoostLevel(racerB->progress.boostBar);
    float boostEarned = g_boostEarnBase;
    if (g_game.IsShowingReplay()) {
        return;
    }
    CB3GameMode *mode;
    boostEarned = (racerB->progress.boostBar.m_multiplier + racerB->progress.boostBar.m_bonus) * boostEarned;
    if (g_game.current) {
        if (g_game.current && (mode = g_game.current->mode) != 0)
            boostEarned = boostEarned * ((*mode).GetBoostEarnScale());
    }
    racerB->progress.boostBar.m_earned += boostEarned;
    racerB->progress.boostBar.m_fill += boostEarned;
    if (racerB->progress.boostBar.m_size < racerB->progress.boostBar.m_fill) {
        racerB->progress.boostBar.m_fill = racerB->progress.boostBar.m_size;
    }
}

extern char g_649B9E;                   // 0x00649B9E (byte +3 of g_taskFlag649B9B's block; set when a human finishes)

#pragma inline_depth(0)
// FUNCTION: 0x00024f10
// A racer has finished: assign the next finishing place and retire it. For non-AI racers, post a place
// message to every other human racer's score combo.
void C_vt_003A9D50::Func_24F10(CRacer *finisher)
{
    *(short *)((char *)finisher + 0x10D2) = (short)++m_4c;
    finisher->Retire(2);
    bool wasZero = *(int *)((char *)finisher + 0x16C8) == 0;
    *(int *)((char *)finisher + 0x16C8) = 0;
    if (wasZero != true) {
        if (wasZero)
            g_raceState.numHumanRacers++;
        else
            g_raceState.numHumanRacers--;
    }
    int slot = finisher->progress.slot;
    CSlotCar *car = g_slotCars[slot].car;
    if (!*((char *)finisher + 0x18FA)) {
        Func_10DCA0(g_64ACE8, car, slot, 0, 0);
        car->Func_125100(10, 0.4f, *(char **)((char *)car + 0x204) + 0x10);
        *(unsigned char *)(*(char **)((char *)car + 0xCC4) + 0x1015) |= 0x18;
    }
    if (finisher->progress.kind == 0)
        g_649B9E = 1;
    for (int i = 0; i < g_raceState.numLocal; i++) {
        CRacer *other = &g_raceState.racerPool[i];
        if (other && *((char *)other + 0x19A8) && other != finisher) {
            int place = 5 - g_raceState.numHumanRacers;
            if (place >= 0 && place < 4)
                ((CScoreCombo *)((char *)other + 0x11F4))->Post(0x89 + place, 0, -1, false);
        }
    }
}
// FUNCTION: 0x00027500 ?Func_27500@C_vt_003A99A8@@QAE_NHPAUCRacer@@00@Z
// Rule check for OnV25's event kinds 1..6 (the jump table at 0x27658): kind 1 marks the two opponents'
// progress as met, 2 compares them, 3/4 and 5/6 call the score tests; for 5/6 the result also counts
// towards the "second hit" bonus (m_46 reaching 2 posts message 0x90 to the opponent's combo).
bool C_vt_003A99A8::Func_27500(int kind, CRacer *racerA, CRacer *racerB, CRacer *extra)
{
    bool passed;
    bool bonusEligible = false;
    switch (kind) {
    case 1:
        ScoreMarkMet(&racerA->progress.opponent->progress, racerB->progress.opponent);
        ScoreMarkMet(&racerB->progress.opponent->progress, racerA->progress.opponent);
        passed = true;
        break;
    case 2:
        passed = Func_197EA0(racerA->progress.opponent, racerB->progress.opponent);
        break;
    case 3:
        passed = Func_197D20((CCarEntity *)racerA, (CCarEntity *)racerB, (int)extra, 0);
        break;
    case 4:
        passed = Func_197D20((CCarEntity *)racerA, (CCarEntity *)racerB, (int)extra, 1);
        break;
    case 5:
        passed = Func_197BE0((CCarEntity *)racerA, false, (CCarEntity *)racerB, (int)extra);
        if (racerB->progress.opponent->progress.kind == 0)
            bonusEligible = true;
        else
            m_45 = false;
        break;
    case 6:
        passed = Func_197BE0((CCarEntity *)racerA, true, (CCarEntity *)racerB, (int)extra);
        if (racerB->progress.opponent->progress.kind == 0)
            bonusEligible = true;
        else
            m_45 = false;
        break;
    default:
        passed = false;
        break;
    }
    if (m_45 && bonusEligible && passed) {
        char &hitCount = reinterpret_cast<char &>(m_46);
        if (++hitCount == 2) {
            ((CScoreCombo *)((char *)racerB->progress.opponent + 0x11F4))->Post(0x90, 0, -1, false);
            m_45 = false;
        }
    }
    return passed;
}

#pragma inline_depth()

// ---- p138_tiny: tiny slot bodies shared by several mode vtables (owners: gamemodes/gamemode.h, modes007.h) ----

// FUNCTION: 0x000249b0 ?V22@CB3GameMode@@UAEXH@Z
void CB3GameMode::V22(int) {}

// FUNCTION: 0x000249c0 ?V25@C_vt_003A9048@@UAE_NHPAUCCarEntity@@0H@Z
bool C_vt_003A9048::V25(int, CCarEntity *, CCarEntity *, int) { return false; }

// FUNCTION: 0x00024b90 ?V14@CB3GameMode@@UAEHXZ
int CB3GameMode::V14() { return 0; }

// FUNCTION: 0x00024ba0 ?V31@CB3GameMode@@UAEXPAUCRacer@@H@Z
void CB3GameMode::V31(CRacer *, int) {}

// FUNCTION: 0x00026b40 ?V08@C_vt_003A9170@@UAE_NXZ
bool C_vt_003A9170::V08() { return m_51; }

// FUNCTION: 0x00026b90 ?V23@C_vt_003A9048@@UAEXPAUCRacer@@0@Z
void C_vt_003A9048::V23(CRacer *a, CRacer *b) { CModeSlotsBase::V23(a, b); }

// FUNCTION: 0x00026ba0 ?V25@C_vt_003A9170@@UAE_NHPAUCCarEntity@@0H@Z
bool C_vt_003A9170::V25(int, CCarEntity *, CCarEntity *, int) { return true; }

// ---- p142_tiny ----

// FUNCTION: 0x00024b80 ?V10@C_vt_003A93E8@@UAEHXZ
int C_vt_003A93E8::V10() { return 14; }

// FUNCTION: 0x000269c0 ?V10@C_vt_003A9170@@UAEHXZ
int C_vt_003A9170::V10() { return 10; }

// FUNCTION: 0x000271e0 ?Slot11@C_vt_003A9770@@UAEHXZ
int C_vt_003A9770::Slot11() { return 2; }

// FUNCTION: 0x00024b50 ?GetBoostEarnScale@C_vt_003A9048@@UAEMXZ
float C_vt_003A9048::GetBoostEarnScale() { return 3.0f; }

// FUNCTION: 0x00026c10 ?Slot63@C_vt_003A9170@@UAE_NXZ
bool C_vt_003A9170::Slot63() { if (m_40 == 4) return true; return false; }

// FUNCTION: 0x00025fc0 ?V00@C_vt_003A9170@@UAEXXZ
void C_vt_003A9170::V00() { m_51 = false; m_40 = 0; }

// FUNCTION: 0x000247c0 ?V04@CModeSlots@@UAEXXZ
void CModeSlots::V04() { m_04 = false; m_40 = 0; m_05 = false; }

// FUNCTION: 0x00026890 ?V04@C_vt_003A9170@@UAEXXZ
void C_vt_003A9170::V04() { m_51 = false; m_40 = 0; m_05 = false; }

// SetMode(6) with the scaled fade (the music player's inline SetMode; the old modes all take StopTrack).
static __forceinline void SetMusicMode6()
{
    g_musicPlayer.SetModeForwarded(6);
}

// FUNCTION: 0x00026050 ?V02@C_vt_003A9170@@UAEXXZ
// w49h 399 -> MATCH: (1) the harness stand-ins of CB3HUDManager::Setup (this=EBX, the esc77 loop recipe) and
// BreakerRefresh (real body over a BreakerId stand-in) now have the game's conventions: `this` stays in EBP;
// (2) the racer-timer loop is `i = 0; if (i < numRacers) do {} while (++i < numRacers)` (the for form unrolls x4);
// (3) the music mode 6 is the forwarded SetMode (the game skips the m_mode == 4 test on the default path);
// (4) `hidden` is declared before the m_52 block (the zero register is shared), m_40 = 4 before Func_72A30.
// The game tests AL after NoFlowActive, hence the (char) cast: its body sets all of EAX (`mov eax,1`), and
// race_003.cpp's definition loses its MATCH as `bool` (0 -> 6, checked 2026-11-22), so it stays int.
// Slot 2 of the single-race modes. State 1: with the intro flag (m_50) the music switches to mode 6
// and, once the front end has released the flows, the race starts (state 2); without it the front
// end screen is left when the music state is 13. State 2: music mode 6, then the view flag.
// State 3: arms the racers' timers (3 s) and ends the race once every local racer has finished
// (hud hidden; laps; or the delay), going to state 4 or 5. State 5: back to the front end.
// Every state ends with the per-racer score update.
struct CB3EffectsManager;
extern CB3EffectsManager g_effectsManager;                  // 0x005A9A00 (its head is a timer: value, limit, state)
struct SModeTimer { float value; float limit; int state; };
extern char g_55A120[];                 // 0x0055A120 (placeholder; passed to 0x72A30)
int  NoFlowActive();                    // 0x00167DF0
void FeExitScreen();                    // 0x00073C60
void NotifyLeader();                    // 0x00167EC0
void ReturnToFrontEnd();                // 0x00023BD0
bool __stdcall Func_72A30(void *screen);    // 0x00072A30 (one stack argument, ret 4; realigns the stack)

void C_vt_003A9170::V02()
{
    CONV_ALIGN_NEED();
    static_cast<CModeSlots *>(static_cast<CB3GameMode *>(this))->Func_27700();
    int numRacers = g_raceState.numRacers;
    int i;
    switch (m_40) {
    case 1:
        if (m_50) {
            SetMusicMode6();
            if (g_4D538C) {
                CStateMachine *flow0 = &g_playerFlows[0];
                flow0->Notify(0xf, 0);
                CStateMachine *flow1 = &g_playerFlows[1];
                flow1->Notify(0xf, 0);
                g_menuFlow.SetState(0x94413E497BA7576Bui64, 0);
                m_40 = 2;
                m_50 = false;
                g_40FC80 = true;
                if (g_game.Is390())
                    g_graphicsManager.SetSplitViews();
                g_752D30 = true;
                if (g_raceClock.m_running) {
                    g_raceClock.Update();
                    g_raceClock.m_running = false;
                }
            }
        } else {
            g_musicPlayer.SetModeOol(4);
            if (!m_53) {
                g_menuFlow.SetState(0x94413E532FEFE99Eui64, 0);
                m_53 = true;
                m_54 = false;
            }
            if ((char)NoFlowActive()) {
                if (g_musicPlayer.m_state == 13) {
                    if (!m_54) {
                        FeExitScreen();
                        m_54 = true;
                    }
                }
            }
        }
        break;
    case 2:
        SetMusicMode6();
        if (!RawField<bool>(&g_graphicsManager, 0x63))
            RawField<bool>(&g_graphicsManager, 0x63) = true;
        break;
    case 3:
        SetMusicMode6();
        i = 0;
        if (i < numRacers) {
            do {
                CRacer *r = g_raceState.racers[i];
                if (RawField<float>(r, 0x1350) < 0.0f)
                    RawField<float>(r, 0x1350) = 3.0f;
            } while (++i < numRacers);
        }
        if (m_52) {
            float t = g_worldTime - m_44;
            if (t > 0.35f) {
                g_60EA24 = 1;
                g_audio3EBFD0 = 1.0f;
                m_44 = -1.0f;
                m_52 = false;
            } else if (t > 0.0f) {
                g_60EA24 = 6;
                g_audio3EBFD0 = 0.75f;
            }
        }
        {
            bool allDone = true;
            for (int i = 0; i < g_raceState.numLocal; i++) {
                CRacer *r = &g_raceState.racerPool[i];
                CStateMachine *flow = &g_playerFlows[i];
                if (!RawField<bool>(r, 0x18FA) && RawField<int>(r, 0x134C) == 3) {
                    flow->Notify(0x12, 0);
                    RawField<char>(r, 0x27D9) = 1;
                }
                if (RawField<int>(r, 0x134C) != 3)
                    allDone = false;
            }
            bool finish = allDone;
            if (allDone && !g_noFrontEndReturn) {
                SModeTimer *t = reinterpret_cast<SModeTimer *>(&g_effectsManager);
                if (t->state == 0) {
                    t->value = 0.0f;
                    t->state = 1;
                    t->limit = 0.5f;
                    finish = false;
                } else if (t->state == 1 && !(t->value > t->limit * 0.5f)) {
                    finish = false;
                }
            }
            if (finish) {
                bool hidden = false;
                if (m_52) {
                    g_60EA24 = 1;
                    g_audio3EBFD0 = 1.0f;
                    m_44 = -1.0f;
                    m_52 = false;
                }
                if (!g_noFrontEndReturn && g_raceState.numLocal > 0) {
                    for (int i = 0; i < g_raceState.numLocal; i++) {
                        if ((&g_hudHidden)[i * 0x27E0])
                            hidden = true;
                    }
                }
                if (hidden) {
                    if (RawField<int>(&g_raceState.racerPool[0], 0x1758) < RawField<int>(g_735524, 0x3AC) - 2) {
                        m_51 = true;
                        if (!g_noFrontEndReturn) {
                            g_game.current->owner->Slot7();
                            Func_61FC0(g_463C78);
                            g_menuFlow.SetState(0x94413EA3518C496Cui64, 0);
                        }
                    } else {
                        g_hudManager.m_174 = 0;
                        g_hudManager.Setup();
                        m_40 = 4;
                        Func_72A30(g_55A120);
                        NotifyLeader();
                        BreakerRefresh(&g_breakerState);
                        g_60EA24 = 1;
                        g_audio3EBFD0 = 1.0f;
                        m_44 = -1.0f;
                        m_52 = false;
                        RawField<bool>(&g_game, 0x2E21D) = true;
                        if (!g_noFrontEndReturn) {
                            g_752D80 = true;
                            g_752D81 = true;
                        }
                    }
                } else {
                    m_48 = g_worldTime;
                    m_40 = 5;
                }
            } else if (g_game.feLocalPlayer == -1 && !g_noFrontEndReturn) {
                for (char p = 0; p < 2; p++) {
                    if ((&g_raceViewReset)[p * 0x24]) {
                        if (g_game.input.ButtonAPressed(true, p))
                            RawField<int>(&g_game, 0x2E1E0) = p;
                    }
                }
            }
        }
        break;
    case 5:
        if (g_worldTime - m_48 > 3.0f) {
            m_51 = true;
            if (!g_noFrontEndReturn)
                ReturnToFrontEnd();
            m_40 = 6;
        }
        break;
    }
    for (int i = 0; i < numRacers; i++)
        ScoreUpdate(&g_raceState.racers[i]->progress);
}

static __forceinline void ArmRacerTimers()
{
    for (int i = 0; i < g_raceState.numRacers; i++) {
        CRacer *r = g_raceState.racers[i];
        if (RawField<float>(r, 0x1350) < 0.0f)
            RawField<float>(r, 0x1350) = 4.5f;
    }
}

// FUNCTION: 0x00025050 ?V02@C_vt_003A99A8@@UAEXXZ
// Slot 2 (the mode's per-frame state machine; shared with 0x3A9B18). State 2 (starting): switches the
// music to mode 5, then arms the racers' timers and, once every local racer has finished (state 3),
// ends the race (or lets a pad press pick the local player); state 1 (finished): back to the front
// end after a delay. Both end by running the per-racer score update and releasing the show cars.
void C_vt_003A99A8::V02()
{
    Func_27700();
    switch (m_40) {
    case 2: {
        int prevMusicMode = g_musicPlayer.m_mode;
        bool canRestartMusic = true;
        bool restarted = false;
        bool canStopMusic = true;
        g_sfxMixFlagsB |= 4;
        g_musicPlayer.m_fade = g_sfxScaleD;
        g_musicFlag_40FBAE = true;
        if (prevMusicMode != 5) {
            g_musicPlayer.m_mode = 5;
            switch (prevMusicMode) {
            case 4:
                if (g_musicPlayer.m_state != 13) {
                    canRestartMusic = false;
                    canStopMusic = false;
                }
                // fall through
            case 1:
            case 2:
            case 3:
            case 5:
                if (g_musicPlayer.m_state != 1) {
                    if (canStopMusic) {
                        g_musicPlayer.Func_155330();
                        if (g_musicPlayer.m_mode == 3)
                            goto stopped;
                    }
                    if (canRestartMusic) {
                        if (g_musicPlayer.IsIdle() || !g_musicPlayer.IsReady()) {
                            g_musicPlayer.Restart();
                            restarted = true;
                        }
                        if (g_musicPlayer.m_d0)
                            g_musicPlayer.m_state = 11;
                        else {
                            g_musicPlayer.Func_153230();
                            g_musicPlayer.m_state = 0;
                        }
                    }
                stopped:
                    if (g_musicPlayer.m_mode == 4) {
                        g_musicPlayer.Func_1552E0();
                        if (!restarted && (!g_musicPlayer.m_538 || g_musicPlayer.m_566 || !g_musicPlayer.IsReady()))
                            g_musicPlayer.Restart();
                        g_musicPlayer.m_state = 0;
                    }
                }
                break;
            }
        }
        m_48 = -1.0f;
        if (!CanRestart())
            ArmRacerTimers();
        bool allFinished = true;
        for (int i = 0; i < g_raceState.numLocal; i++) {
            CStateMachine *flow = &g_playerFlows[i];
            char *done = &RawField<char>(&g_raceState.racerPool[i], 0x27D9);
            if (RawField<int>(&g_raceState.racerPool[i], 0x134C) == 3) {
                flow->Notify(0x12, 0);
                *done = 1;
            } else {
                allFinished = false;
            }
        }
        if (allFinished) {
            m_40 = 3;
            if (!g_noFrontEndReturn) {
                g_game.current->owner->Slot7();
                Func_61FC0(g_463C78);
                ChangeState(&g_menuFlow, 0x94413EA3518C496Cui64, 0);
            }
        } else {
            UpdateCarParts();
            V67();
            if (g_game.feLocalPlayer == -1 && !g_noFrontEndReturn) {
                for (char pad = 0; pad < 2; pad++) {
                    if ((&g_raceViewReset)[pad * 0x24]) {
                        if (g_game.input.ButtonAPressed(true, pad))
                            RawField<int>(&g_game, 0x2E1E0) = pad;
                    }
                }
            }
        }
        break;
    }
    case 1:
        g_musicPlayer.SetModeOol(4);
        {
            bool armed = m_05;
            m_48 = -1.0f;
            if (armed) {
                g_menuFlow.SetState(0x94413E497BA7576Bui64, 0);
                g_752D30 = true;
                if (g_raceClock.m_running) {
                    g_raceClock.Update();
                    g_raceClock.m_running = false;
                }
                m_05 = false;
                if (CanRestart()) {
                    OnQuit();
                    ArmRacerTimers();
                }
            } else if (CanRestart()) {
                if (g_worldTime > RawField<float>(&g_raceState.racerPool[0], 0x1350))
                    m_40 = 2;
            }
        }
        break;
    }
    for (int i = 0; i < g_raceState.numRacers; i++)
        ScoreUpdate(&g_raceState.racers[i]->progress);
    for (int i = 0; i < g_raceState.numRemote; i++) {
        CAIDriverSlot *driver = &g_raceState.aiDrivers[i];
        if (g_raceState.pointToPoint && RawField<int>(driver, 0x18D0) >= g_raceState.numSplits - 20 &&
            RawField<char>(driver, 0x19A8)) {
            RawField<char>(driver, 0x19A8) = 0;
            ((CRacerVtView *)driver)->Slot8(false);
        }
    }
}

// FUNCTION: 0x00025040 ?V01@C_vt_003A99A8@@UAE_NXZ
bool C_vt_003A99A8::V01()
{
    C_vt_003A9B18 *self = (C_vt_003A9B18 *)this;
    self->m_4c = true;
    self->m_4d = true;
    return self->Func_26CC0();
}

// FUNCTION: 0x000278a0 ?SlotActive@CB3GameMode@@UAEEH@Z
unsigned char CB3GameMode::SlotActive(int i) { return ((unsigned char *)this)[i * 16 + 0x2e]; }

extern bool g_64B30C;                   // 0x0064B30C
void ProgressReplayHook(CRaceProgress *p);      // 0x198390 (this=EAX)

// FUNCTION: 0x00024bb0 ?V02@C_vt_003A9D50@@UAEXXZ
// Slot 2: a retired AI racer that is still active is deactivated; with exactly one human racer,
// the first racer in state 2 is finished (state 3) and its progress is graded by the lap source's
// tuning and copied to +0x16D0. Ends in a tail call of the shared 0x26D30.
void C_vt_003A9D50::V02()
{
    for (int i = 0; i < g_raceState.numRacers; i++) {
        CRacer *racer = g_raceState.racers[i];
        if (RawField<int>(racer, 0x10D8) == 2 && !RawField<char>(racer, 0x18FA) && RawField<char>(racer, 0x19A8) &&
            RawField<int>(racer, 0x1920) == 1) {
            RawField<char>(racer, 0x19A8) = 0;
            ((CRacerVtView *)racer)->Slot8(false);
        }
    }
    if (g_raceState.numHumanRacers == 1) {
        for (int i = 0; i < g_raceState.numRacers; i++) {
            CRacer *racer = g_raceState.racers[i];
            if (RawField<int>(racer, 0x134C) != 2)
                continue;
            ((CB3GameMode *)*(void **)((char *)g_session + 0x1B8))->V31(racer, 5);
            RawField<int>(racer, 0x18F0) = RawField<int>(racer, 0x18D0);
            RawField<int>(racer, 0x18F4) = RawField<signed char>(g_slotCars[racer->progress.slot].car, 0x216);
            CRaceProgress *progress = &racer->progress;
            RawField<int>(progress, 8) = 5;
            RawField<int>(progress, 0x27C) = 3;
            if (g_session) {
                CB3GameMode *mode = *(CB3GameMode **)((char *)g_session + 0x1B8);
                if (mode && (mode->V36() == 6 || mode->V37() == 3 || mode->V37() == 4 || mode->V37() == 5)) {
                    if (!g_64B30C)
                        ProgressReplayHook(progress);
                }
                if (g_session) {
                    mode = *(CB3GameMode **)((char *)g_session + 0x1B8);
                    if (mode && (mode->V36() == 6 || mode->V37() == 3 || mode->V37() == 4 || mode->V37() == 5)) {
                        if (g_64B30C)
                            break;
                        int score = RawField<int>(progress, 0x98);
                        int threshold0 = (int)RawField<float>(g_735524, 0x3A8);
                        int threshold1 = (int)RawField<float>(g_735524, 0x3A4);
                        int threshold2 = (int)RawField<float>(g_735524, 0x3A0);
                        if (score >= threshold2)
                            RawField<int>(progress, 0x78) = 2;
                        else if (score >= threshold1)
                            RawField<int>(progress, 0x78) = 1;
                        else
                            RawField<int>(progress, 0x78) = score >= threshold0 ? 0 : 4;
                    }
                }
            }
            if (!g_64B30C)
                memcpy(&RawField<char>(racer, 0x16D0), progress, 200);
            break;
        }
    }
    Func_26D30();
}

// FUNCTION: 0x00026d30 ?Func_26D30@C_vt_003A9D50@@QAEXXZ
// Slot 2 of 0x3A9048/0x3A9770/0x3A9FB8 (tail of 0x3A9D50's): the race mode's per-frame state machine, the
// sibling of C_vt_003A99A8::V02 0x25050 without its car-part/V67/AI-driver steps. State 1 (intro): music
// mode 4, then on the armed frame the menu flow goes to the in-race state 0x94413E497BA7576B (g_752D30 set:
// the loading overlay ends), the race clock restarts and racer timers are armed; afterwards state 2 once
// g_worldTime passes racer 0's start time. State 2 (racing): music mode 5; when every local racer is out
// (racer+0x134C == 3) state 3 and back to the front end, else a pad A press picks the local player.
void C_vt_003A9D50::Func_26D30()
{
    CModeSlots *self = (CModeSlots *)this;
    self->Func_27700();
    switch (self->m_40) {
    case 2: {
        int prevMusicMode = g_musicPlayer.m_mode;
        bool canRestartMusic = true;
        bool restarted = false;
        bool canStopMusic = true;
        g_sfxMixFlagsB |= 4;
        g_musicPlayer.m_fade = g_sfxScaleD;
        g_musicFlag_40FBAE = true;
        if (prevMusicMode != 5) {
            g_musicPlayer.m_mode = 5;
            switch (prevMusicMode) {
            case 4:
                if (g_musicPlayer.m_state != 13) {
                    canRestartMusic = false;
                    canStopMusic = false;
                }
                // fall through
            case 1:
            case 2:
            case 3:
            case 5:
                if (g_musicPlayer.m_state != 1) {
                    if (canStopMusic) {
                        g_musicPlayer.Func_155330();
                        if (g_musicPlayer.m_mode == 3)
                            goto stopped;
                    }
                    if (canRestartMusic) {
                        if (g_musicPlayer.IsIdle() || !g_musicPlayer.IsReady()) {
                            g_musicPlayer.Restart();
                            restarted = true;
                        }
                        if (g_musicPlayer.m_d0)
                            g_musicPlayer.m_state = 11;
                        else {
                            g_musicPlayer.Func_153230();
                            g_musicPlayer.m_state = 0;
                        }
                    }
                stopped:
                    if (g_musicPlayer.m_mode == 4) {
                        g_musicPlayer.Func_1552E0();
                        if (!restarted && (!g_musicPlayer.m_538 || g_musicPlayer.m_566 || !g_musicPlayer.IsReady()))
                            g_musicPlayer.Restart();
                        g_musicPlayer.m_state = 0;
                    }
                }
                break;
            }
        }
        self->m_48 = -1.0f;
        if (!self->CanRestart())
            ArmRacerTimers();
        bool allFinished = true;
        for (int i = 0; i < g_raceState.numLocal; i++) {
            CStateMachine *flow = &g_playerFlows[i];
            char *done = &RawField<char>(&g_raceState.racerPool[i], 0x27D9);
            if (RawField<int>(&g_raceState.racerPool[i], 0x134C) == 3) {
                flow->Notify(0x12, 0);
                *done = 1;
            } else {
                allFinished = false;
            }
        }
        if (allFinished) {
            self->m_40 = 3;
            if (!g_noFrontEndReturn) {
                g_game.current->owner->Slot7();
                Func_61FC0(g_463C78);
                ChangeState(&g_menuFlow, 0x94413EA3518C496Cui64, 0);
            }
        } else if (g_game.feLocalPlayer == -1 && !g_noFrontEndReturn) {
            for (char pad = 0; pad < 2; pad++) {
                if ((&g_raceViewReset)[pad * 0x24]) {
                    if (g_game.input.ButtonAPressed(true, pad))
                        RawField<int>(&g_game, 0x2E1E0) = pad;
                }
            }
        }
        break;
    }
    case 1:
        g_musicPlayer.SetModeOol(4);
        {
            bool armed = self->m_05;
            self->m_48 = -1.0f;
            if (armed) {
                g_menuFlow.SetState(0x94413E497BA7576Bui64, 0);
                g_752D30 = true;
                if (g_raceClock.m_running) {
                    g_raceClock.Update();
                    g_raceClock.m_running = false;
                }
                self->m_05 = false;
                if (self->CanRestart()) {
                    self->OnQuit();
                    ArmRacerTimers();
                }
            } else if (self->CanRestart()) {
                if (g_worldTime > RawField<float>(&g_raceState.racerPool[0], 0x1350))
                    self->m_40 = 2;
            }
        }
        break;
    }
    for (int i = 0; i < g_raceState.numRacers; i++)
        ScoreUpdate(&g_raceState.racers[i]->progress);
}

extern int g_3F7530[];            // 0x003F7530 (score per award step: 100, 250, 500, 1000, ...)

#pragma inline_depth(0)                 // esc550: the game calls Min (0x114E0) and Max (0x11510) out of line here
static __forceinline int GmMin(int a, int b) { return Min(a, b); }
static __forceinline int GmMax(int a, int b) { return Max(a, b); }
#pragma inline_depth()
// m11s (44 forms, 18 holds): `*last = kind + nil` with nil made by memset gives the copy, but leaves nil's own `xor` behind (19); `cur = kind;
// BLOCK_BORDER; kind = reload; *last = cur` 12 (the reload in EDX in front of the store). memcpy, loops, 64-bit, dead conditions 18.
// m8s (28 forms, 18 holds, 18-25): integer zero / one, equal arms, aggregate and bordered copies of the kind.
// m17s (15 forms, 18 holds): volatile, aggregate, memcpy and equal-arm copies of the kind 18; through prev or a joined local 23.
// FUNCTION: 0x00025cc0 ?Func_25CC0@C_vt_003A99A8@@QAEXPAUCRacer@@0@Z (NONMATCHING h19c: 18 after 46 more forms of the
// kind copy (switch getters, small arrays, wrapper structs with operators, unions, update helpers). h16c: 18 after 16 forms of the kind
// copy (aggregate, AssignRef, inline setters, `prev` reused 23). h8p 31 -> 18: Max called directly
// for +0x1328 instead of through GmMax; left: the game's `mov edx,eax; mov [esi],edx` copy of the kind before the `*last`
// store, which also rotates the third ScoreFlags() site's registers (190 forms of the three sites and the store). A
// ModeScores() helper with `!= 0` scores 14 but emits `shr / test 1`, so it is not used. f42j 35 -> 31: g_session through a named local at the second ScoreFlags() site (the `> 0x85` arm) gives the game's two registers (`mov eax,[g_session]; mov ecx,[eax+0x1B8]`); the same local at the third site scores 37 and at the first no change, both together 33; an inline accessor / view-struct member / mode local at the sites, the chased racer + GmMax result as locals, kind local or aggregate for the `*last` store on top: no change. Left: site 3's registers (game chased ECX / flag AL, session EDX), the +0x133C load ahead of the result store, the `mov edx,eax; mov [esi],edx` copy. esc660 40 -> 35: the previous step copied as a 4-byte aggregate (`SStepView prev = *(const SStepView *)last`) gives the game's `mov ecx,[esi]` before the kind load and `cmp ecx,eax`; left at that spot: the game stores through a copy (`mov edx,eax; mov [esi],edx`), which an aggregate `cur` + aggregate store, a second aggregate copy, by-value/by-ref inline setters, by-value KDiff(a, b) (40), int locals and memcpy loads/stores (19 forms) do not give; best score 35. esc550 42 -> 40: out of the function-wide inline_depth(0), Min/Max through GmMin/GmMax wrappers; left: the `*last != kind` compare (the game loads both into registers and copies kind through EDX; prev/kind locals 44); logic and convention match (this=ECX racer=EAX, callers V19/V23/V29 still match); the game's loop strength-reduces on racer+0x117C (edi=0x73B34C, +0x54C for the 0x16C8 test) and keeps 0x85 in ESI, ours picks racer+0x1150/0 as the base and uses cmp [mem],0x85, plus load order of session/table differs; tried: raw-offset macros under inline_depth(0), explicit b=r+0x117C pointer, IV pointer walk, score int* local, countdown/shown/stage temps; esc332 (score 42): the loop base now matches; left are three local spots: tuning (+0x1150) in EAX where the game uses ECX (switch value in EAX), the award-table load after the vtable load (the game loads it between the mode and vtable loads; `amount` before `mode`: 45), and `*last != kind` folded into cmp [esi] where the game loads *last first and stores through a copy (`mov edx,eax; mov [esi],edx`; prev/kind locals: no change))
// Releases a racer (counts it out of the active racers and drains its boost to 0); a human racer
// retires (and ends the mode), and the opponent's counter +0x113C goes up. Each local racer
// that is the opponent then collects the award for its combo step, scaled by the mode's score flags.
// f9a (35 holds): locals do not move this function. A `mode` local for the two later ScoreFlags() calls, the
// GmMax result and the chased racer (+0x133C) read into locals before the +0x1328 store (the game loads +0x133C
// into EDX before storing the result), a local for the +0x18FA test and a kind local for the `*last` store: all
// eight combinations give the same code as before. xmmclobber.py --gp: no callee pair differs.
void C_vt_003A99A8::Func_25CC0(CRacer *racer, CRacer *other)
{
    int active = (*(int *)((char *)(racer) + (0x16C8)));
    if (active != -1) {
        if (active > 0) {
            (*(int *)((char *)(racer) + (0x16C8))) = --active;
            if (active == 0) {
                g_raceState.numHumanRacers--;
            }
        }
    }
    (*(float *)((char *)(racer) + (0x16C4))) -= 1.0f;
    if ((*(float *)((char *)(racer) + (0x16C4))) < 0.0f) {
        (*(float *)(((char *)(racer)) + (0x16C4))) = 0.0f;
    }
    if ((*(int *)((char *)(racer) + (0x16C8))) != 0) {
        (*(float *)((char *)(racer) + (0x16C4))) = 1.0f;
        return;
    }
    if (racer->progress.kind == 0) {
        if (!m_4c) {
            return;
        }
        if ((*(int *)((char *)(racer) + (0x10D8))) == 0) {
            if (4 == (*(int *)((char *)(racer) + (0x1144)))) {
                racer->Retire(4);
            } else {
                racer->Retire(5);
            }
        }
        g_60EA24 = 5;
        g_649B9E = 1;
    }
    if (other) {
        (*(int *)((char *)(other) + (0x113C)))++;
    }
    for (int i = 0; i < g_raceState.numLocal; i++) {
        CRacer *r = &g_raceState.racerPool[i];
        if ((*(int *)((char *)r + 0x16C8)) == 0) {
            continue;
        } else if (other != r) {
            continue;
        }
        int *points = (int *)((char *)r + 0x117C);
        void *tuning = (*(void * *)((char *)r + 0x1150));
        int amount = 0;
        if (tuning) {
            int step;
            switch ((*(int *)((char *)r + 0x1144))) {
            case 0 :
                step = 1;
                break;
            case 1 :
                step = 2;
                break;
            case 2 :
                step = GmMin((*(int *)((char *)r + 0x1138)) - (*(int *)((8) + (char *)(tuning))) + 3, 7);
                break;
            default :
                step = 0;
                break;
            }
            CB3GameMode *mode = (CB3GameMode *) * (void * *)((char *) g_session + 0x1B8);
            amount = g_3F7530[step];
            if (mode->ScoreFlags() & 2) {
                int d = (int)(float) amount;
                (*(int *)((char *)r + 0x111C)) += d;
                *points += d;
            }
            int *last = (int *)((char *)(this) + (0x6C + i * 4));
            // The previous step is copied as a 4-byte aggregate (esc660): the copy is the game's
            // `mov ecx,[esi]` ahead of the kind load; a scalar read folds into `cmp [esi], eax`.
            struct SStepView { int value; };
            SStepView prev = *(const SStepView *)last;
            if (prev.value != (*(int *)((char *)r + 0x1144))) {
                *last = (*(int *)((char *)r + 0x1144));
                ((CScoreCombo *)((char *)r + 0x11F4))->PostAward((*(int *)((char *)r + 0x1144)), 0);
            }
        }
        bool seen = (*(bool *)((char *)r + 0x1205));
        if (g_game.IsShowingReplay()) {
            continue;
        }
        if ((*(int *)((char *)r + 0x1324)) > 0x85) {
            // f42j: the session through a named local here (35 -> 31: the game keeps it in its own register,
            // `mov eax,[g_session]; mov ecx,[eax+0x1B8]`; read in place both loads share ECX).
            void *session = g_session;
            if (((CB3GameMode *) * (void * *)((char *) session + 0x1B8))->ScoreFlags() & 2) {
                (*(int *)((char *)r + 0x1328)) = Max(amount, (*(int *)((char *)r + 0x1328)));
            }
        } else {
            (*(bool *)((char *)r + 0x1205)) = seen;
            if (*(char *)((char *)(*(CRacer **)((char *)r + 0x133C)) + (0x18FA))) {
                if (!seen) {
                    continue;
                }
            }
            if (!(((CB3GameMode *) * (void * *)((char *) g_session + 0x1B8))->ScoreFlags() & 2)) {
                amount = 0;
            }
            (*(int *)((char *)r + 0x1324)) = 0x85;
            (*(int *)((char *)r + 0x1328)) = Max(amount, (*(int *)((char *)r + 0x1328)));
            (*(int *)((char *)r + 0x132C)) = (*(int *)((char *)(*(CRacer **)((char *)r + 0x133C)) + (0x10DC)));
            (*(bool *)((char *)r + 0x1204)) = true;
        }
    }
}

// Function-local statics with a dynamic-looking initialiser: the game guards them with bits of one
// per-function flag dword (0x754B84), so the initialiser must not fold to a plain constant.
static inline float StaticIdentity(float v) { return v; }

// FUNCTION: 0x00025500 ?V67@C_vt_003A99A8@@UAEXXZ
// Slot 67: each remote (AI) racer that is not out is released into the race on a timer against
// the local racer it is chasing (the per-slot timers are at this+0x50). A racer far ahead of or
// behind the player, or one that has not started yet, gets its position moved by 30, its boost
// refilled and its car kicked (0x1204C0), then the timer restarts at +4 s.
// Per-frame update of the extra (remote) racers: while a racer is active, every 4 seconds it is moved
// 30 splits ahead of or behind its target racer when the gap is large (catch-up); a racer that has not
// started yet is placed near its target and given a full boost once its staggered start time passes.
void C_vt_003A99A8::V67()
{
    for (int i = 0; i < g_raceState.numRemote; i++) {
        CRacer *racer = (CRacer *)&g_raceState.aiDrivers[i];
        void **pcar = &RawField < void * > (racer, 0x2440);
        if (!RawField < char > (racer, 0x18FA)) {
            CRacer *target = g_raceState.numLocal == 0 ? 0 : &g_raceState.racerPool[RawField < signed char > (*pcar, 0x1554)];
            if (!g_raceState.pointToPoint || RawField < int > (target, 0x18D0) < g_raceState.numSplits - 0x1E) {
                if (RawField < char > (racer, 0x19A8)) {
                    if (RawField < float > (this, 0x50 + RawField < signed char > (racer, 0x19BC) * 4) < g_worldTime) {
                        float gap = RawField < float > (racer, 0x18A4 + RawField < signed char > (target, 0x19BC) * 4);
                        if ((!*pcar || !RawField < char > (*pcar, 0x1550)) && RawField < int > (*pcar, 0x1558) == 3 && gap > 140.0f) {
                            if (!g_raceState.pointToPoint || RawField < int > (target, 0x18D0) + 0x1E < g_raceState.numSplits - 0x19) {
                                Func_1714F0(RawField < int > (target, 0x18D0) + 0x1E, RawField < void * > (RawField < void * > (target, 0x2440), 0x204), racer);
                                RefillBoost(racer);
                                static float s0 = StaticIdentity(13.4112f);
                                ((CVehicle *) *pcar)->Func_1204C0(s0);
                                RawField < float > (this, 0x50 + RawField < signed char > (racer, 0x19BC) * 4) = g_worldTime + 4.0f;
                            }
                        } else if ((!*pcar || !RawField < char > (*pcar, 0x1550)) && RawField < int > (*pcar, 0x1558) == 2 && gap < -160.0f) {
                            if (!g_raceState.pointToPoint || RawField < int > (target, 0x18D0) - 0x1E > 0) {
                                Func_1714F0(RawField < int > (target, 0x18D0) - 0x1E, RawField < void * > (RawField < void * > (target, 0x2440), 0x204), racer);
                                RefillBoost(racer);
                                static float s1 = StaticIdentity(44.704f);
                                ((CVehicle *) *pcar)->Func_1204C0(s1);
                                RawField < float > (this, 0x50 + RawField < signed char > (racer, 0x19BC) * 4) = g_worldTime + 4.0f;
                            }
                        }
                    }
                } else {
                    bool startTimePassed;
                    if (g_raceState.numLocal == 1)
                        startTimePassed = g_worldTime > i * 5.0f;
                    else
                        startTimePassed = g_worldTime > (i / 2) * 5.0f;
                    if (RawField < int > (racer, 0x16C8) == 0) {
                        if (startTimePassed) {
                            Func_1714F0(RawField < int > (target, 0x18D0) + 0x1E, RawField < void * > (RawField < void * > (target, 0x2440), 0x204), racer);
                            bool wasZero = RawField < int > (racer, 0x16C8) == 0;
                            RawField < int > (racer, 0x16C8) = 1;
                            if (wasZero != false) {
                                if (wasZero)
                                    g_raceState.numHumanRacers++;
                                else
                                    g_raceState.numHumanRacers--;
                            }
                            RawField < float > (racer, 0x16C4) = 1.0f;
                            ((CRacerSlotObject *) g_slotCars[RawField < signed char > (racer, 0x19BC)].car)->OnBoostRefilled();
                            if (RawField < char > (racer, 0x19A8) != 1) {
                                RawField < char > (racer, 0x19A8) = 1;
                                ((CRacerVtView *) racer)->Slot8(true);
                            }
                            static float s2 = StaticIdentity(13.4112f);
                            ((CVehicle *) *pcar)->Func_1204C0(s2);
                            RawField < float > (this, 0x50 + RawField < signed char > (racer, 0x19BC) * 4) = g_worldTime + 4.0f;
                        }
                    }
                }
            }
        }
    }
}

extern unsigned char g_463C60;          // 0x00463C60

// The racer `r` is done for the local player: tell the mode, remember its position/car, mark its
// progress as finished (state 3) and, outside replays, copy the progress block to +0x16D0.
static __forceinline void FinishLocalRacer(CRacer *r, int kind)
{
    ((CB3GameMode *)*(void **)((char *)g_session + 0x1B8))->V31(r, kind);
    RawField<int>(r, 0x18F0) = RawField<int>(r, 0x18D0);
    RawField<int>(r, 0x18F4) = RawField<signed char>(g_slotCars[r->progress.slot].car, 0x216);
    CRaceProgress *p = &r->progress;
    RawField<int>(p, 8) = kind;
    RawField<int>(p, 0x27C) = 3;
    if (g_game.IsShowingReplay() && !g_64B30C)
        ProgressReplayHook(p);
    if (g_game.IsShowingReplay()) {
        if (g_64B30C)
            return;
        int v = RawField<int>(p, 0x98);
        int t0 = (int)RawField<float>(g_735524, 0x3A8);
        int t1 = (int)RawField<float>(g_735524, 0x3A4);
        int t2 = (int)RawField<float>(g_735524, 0x3A0);
        if (v >= t2)
            RawField<int>(p, 0x78) = 2;
        else if (v >= t1)
            RawField<int>(p, 0x78) = 1;
        else
            RawField<int>(p, 0x78) = v >= t0 ? 0 : 4;
    }
    if (!g_64B30C)
        memcpy(&RawField<char>(r, 0x16D0), p, 200);
}

// FUNCTION: 0x00024400 ?V67@C_vt_003A9B18@@UAEXXZ
// h18c 27 -> MATCH: the lap count is a per-racer array like the other three (`laps[i]`); a scalar local folds into the
// compare for both racers, the game loads racer 0's into ECX first (0x24421). Older notes (h12c: 27 holds, 8 forms incl. the racer pool through g_world; h10c: 27 after 39 forms of the two tests as inlines with locals or a 4-byte view; prologue, frame (0x18) and everything from the loop at 0x244a0 on follow the original, but the unrolled flag set-up allocates lim=ECX/temps=AL/anyAbsent=DL where the game has lim=EAX, the field in ECX, temps and anyAbsent in CL, and cmp [mem],reg for racer 1; tried: first draft (frame 0x14), locals initialised before the V67 call (frame now right), lim local with <= and >= forms, level local; sv18_10: no lim local, racer pointer local, walked pointer, bool temps, assignment-in-if, inline Reached helper (expr and if/return forms), statement/flag order swaps, anyAbsent declared after the call: all 27 or worse; suspect: pure allocation tie in the unrolled first iteration, probably a cross-module LTCG effect; best score 27; esc662: esc660's aggregate / memcpy copies of lap and/or the lap count (in the loop or hoisted; the racers sit at constant addresses after unrolling, so the copies are forwarded) and the count read first: 27, `laps <= lap` 32, hoisted byte aggregate 29 (11 forms). The game's two iterations differ: racer 0 loads lap into ECX and `cmp ecx,eax; setge cl`, racer 1 `cmp [lap],eax; setge al`: the setcc result takes the register of an operand that dies; f5c: 10 more forms, all 27: the lap count read before the loop, lap/laps at function scope in either order, no locals, an unsigned char laps local, lap read through racers[i], `!(lap < laps)`, `? true : false`; worse: a bool local stored into reached[i] 147, a do-while walking the pool 146. The game never uses EDX in the unrolled part yet takes ESI for the absent field: its EAX/ECX/EDX rotation saw one more temp than ours; f38r, 8 more forms: the lap count read first with r / lap in three orders, racers[i] set first and read back, no r local, the lap read inside the compare: 27; racers[i] stored after the flag 38, `missing` declared first 33; no look-alike)
// Slot 67: run the 0x3A99A8 slot 67 on this object, then finish the local racers of a split-screen
// race: when a local racer is out, the other one that has reached the finish count (or the last
// one standing) is finished too.
void C_vt_003A9B18::V67()
{
    bool anyReached = false;
    bool anyAbsent = false;
    int missing = 0;
    ((C_vt_003A99A8 *)this)->C_vt_003A99A8::V67();
    CRacer *racers[2];
    bool reached[2];
    bool absent[2];
    int laps[2];
    int i;
    for (i = 0; i < 2; i++) {
        CRacer *r = &g_raceState.racerPool[i];
        racers[i] = r;
        laps[i] = RawField<int>(r, 0x1138);
        reached[i] = laps[i] >= g_463C60;
        if (reached[i])
            anyReached = true;
        absent[i] = RawField<int>(r, 0x16C8) == 0;
        if (absent[i]) {
            anyAbsent = true;
            missing++;
        }
    }
    if (anyAbsent) {
        for (i = 0; i < 2; i++) {
            if (!absent[i] && RawField<int>(racers[i], 0x10D8) == 0 && missing == g_raceState.numLocal - 1)
                FinishLocalRacer(racers[i], 5);
        }
    } else if (anyReached) {
        for (i = 0; i < 2; i++) {
            if (RawField<int>(racers[i], 0x10D8) == 0) {
                if (reached[i])
                    FinishLocalRacer(racers[i], 5);
                else
                    FinishLocalRacer(racers[i], 4);
            }
        }
    }
}
