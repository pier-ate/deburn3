// gamemodes_r044: the game's source file of row 44 of config/xcu/header_profiles.csv. Part of gamemodes_007.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
// Game-mode rules: small per-mode overrides (config/tu_split.csv tu 39, 0x243D0-0x27CC0).
#define OWN_g_slotCars            // (b6x) config/inobject_keep.txt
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
#include "core/consts/distances.h"
#include "core/consts/oldnames.h"
#include "core/inobject.h"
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

// The file's own constants, in the game's order (row 44 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krShowTargetTime  = 2.5f;
const float krEarlyEndTime    = 2.8f;
const float krAiDriveTime     = 2.8f;
const float krSlotReleaseTime = 4.8f;
const float krSlotWindowTime  = 4.8f;
const float krTriggerMaxAge   = 1.5f;
const float krIdleTimeout     = 300.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants44(float r) { return r * krAiDriveTime + r * krSlotReleaseTime; }

// Raw field access for CRacer / CPlayerCar offsets that have no name yet.
template <class T>
static inline T &RawField(void *base, int off)
{
    return *(T *)((char *)base + off);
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

// FUNCTION: 0x00027700 ?V02@CModeSlots@@UAEXXZ
// CModeSlots's own slot 2 (esc56: base vtable dead; the concrete modes' V02 call it qualified).
void CModeSlots::V02()
{
    for (int i = 0; i < 2; i++)
        m_slots[i].Func_27AD0();
    if (PadIdleTime(0) > krIdleTimeout && PadIdleTime(1) > krIdleTimeout && !g_noFrontEndReturn && !g_feFade.m_screen)
        g_game.fe2E1E0 = 0;     // esc62: 0x4D5380, not feLocalPlayer (0x4D537C)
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

// FUNCTION: 0x000278a0 ?SlotActive@CB3GameMode@@UAEEH@Z
unsigned char CB3GameMode::SlotActive(int i) { return ((unsigned char *)this)[i * 16 + 0x2e]; }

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

// FUNCTION: 0x00027a60 ?Check@SModeSlot@@QAE_NXZ
bool SModeSlot::Check()
{
    CRacer *racer = &g_raceState.racerPool[player];
    CRacer *t = RawField<CRacer *>(racer, 0x15A4);
    if (t && RawField<char>(t, 0x18FA) && !RawField<char>(racer, 0x18FA) && !active && t != target) {
        float d = t->progress.time - RawField<float>(t, 0x140C);
        if (d >= 0.0f && d <= krTriggerMaxAge)
            return true;
    }
    return false;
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
    if (!(krSlotWindowTime > time)) {
        Release();
        return;
    }
    bool beforeWindowEnd = time < krSlotWindowTime;
    bool beforeEarlyEnd = krEarlyEndTime > time;
    bool aiMode = krEarlyEndTime > time;
    if (RawField<bool>(racer, 0x27D8) && !beforeEarlyEnd) {
        void *car = g_slotCars[racer->progress.slot].car;
        if (RawField<int>(car, 0x1524) == 4)
            RawField<int>(car, 0x1524) = 0;
    }
    SetAIControlled((CB3AICar *)racer, beforeEarlyEnd);
    g_60EA24 = aiMode ? 5 : 1;
    if (!m_0d && time >= krShowTargetTime && targetSlot != -1) {
        ((CStateMachine *)&g_playerFlows[player])->Notify(10, (int)&targetSlot);
        g_hudManager.players[player].SetState(1);
        m_0d = true;
    }
    if (armed && time >= krShowTargetTime && targetSlot != -1)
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
