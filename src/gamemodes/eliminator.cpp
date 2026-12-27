// The Eliminator (CB3OfflineLapEliminatorLogic): at the end of each lap the last racer is out, until one is left.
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
#include "core/inobject.h"
#include "gamemodes/offlinemodes.h"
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
#include "frontend/online/lobbypage.h"
#include "game/eventrequest.h"
#include "frontend/flow.h"
#include "frontend/carview.h"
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

// Raw field access for CRacer / CPlayerCar offsets that have no name yet.
template <class T>
static inline T &RawField(void *base, int off)
{
    return *(T *)((char *)base + off);
}

// A racer record seen through its vtable (the 0x27E0-byte records are polymorphic vehicle objects).
struct CRacerVtView
{
    virtual void S0(); virtual void S1(); virtual void S2(); virtual void S3();
    virtual void S4(); virtual void S5(); virtual void S6(); virtual void S7();
    virtual void Slot8(bool restart);
};

#define g_649B9E IN_OBJECT(g_world, 0x3b19e, char *)  // 0x00649B9E (byte +3 of g_taskFlag649B9B's block; set when a human finishes)

#define g_64B30C IN_OBJECT(g_world, 0x3c90c, bool *)  // 0x0064B30C
void ProgressReplayHook(CRaceProgress *p);      // 0x198390

// FUNCTION: 0x00024bb0 ?Update@CB3OfflineLapEliminatorLogic@@UAEXXZ
// Slot 2: an AI racer that is out is taken off the road; when only one racer is left (numActiveRacers counts all that still
// race), that racer has won (state 3, result 5), and the result is copied to +0x16D0. Then the shared 0x26D30.
void CB3OfflineLapEliminatorLogic::Update()
{
    for (int i = 0; i < g_raceState.numRacers; i++) {
        CRacer *racer = g_raceState.racers[i];
        if (RawField<int>(racer, 0x10D8) == 2 && !RawField<char>(racer, 0x18FA) && RawField<char>(racer, 0x19A8) &&
            RawField<int>(racer, 0x1920) == 1) {
            RawField<char>(racer, 0x19A8) = 0;
            ((CRacerVtView *)racer)->Slot8(false);
        }
    }
    if (g_raceState.numActiveRacers == 1) {
        for (int i = 0; i < g_raceState.numRacers; i++) {
            CRacer *racer = g_raceState.racers[i];
            if (RawField<int>(racer, 0x134C) != 2)
                continue;
            ((CB3StageLogic *)*(void **)((char *)g_session + 0x1B8))->OnRaceCarFinished(racer, 5);
            RawField<int>(racer, 0x18F0) = RawField<int>(racer, 0x18D0);
            RawField<int>(racer, 0x18F4) = RawField<signed char>(g_slotCars[racer->progress.slot].car, 0x216);
            CRaceProgress *progress = &racer->progress;
            RawField<int>(progress, 8) = 5;
            RawField<int>(progress, 0x27C) = 3;
            if (g_session) {
                CB3StageLogic *mode = *(CB3StageLogic **)((char *)g_session + 0x1B8);
                if (mode && (mode->GetOfflineGameModeType() == 6 || mode->GetOnlineGameModeType() == 3 || mode->GetOnlineGameModeType() == 4 || mode->GetOnlineGameModeType() == 5)) {
                    if (!g_64B30C)
                        ProgressReplayHook(progress);
                }
                if (g_session) {
                    mode = *(CB3StageLogic **)((char *)g_session + 0x1B8);
                    if (mode && (mode->GetOfflineGameModeType() == 6 || mode->GetOnlineGameModeType() == 3 || mode->GetOnlineGameModeType() == 4 || mode->GetOnlineGameModeType() == 5)) {
                        if (g_64B30C)
                            break;
                        int score = RawField<int>(progress, 0x98);
                        int threshold0 = (int)RawField<float>(g_currentEvent, 0x3A8);
                        int threshold1 = (int)RawField<float>(g_currentEvent, 0x3A4);
                        int threshold2 = (int)RawField<float>(g_currentEvent, 0x3A0);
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
    CModeRaceSlots::Update();
}

// FUNCTION: 0x00024df0
void CB3OfflineLapEliminatorLogic::OnWorldPrepared()
{
    CB3StageLogic::OnWorldPrepared();
    m_4c = 0;
    for (int i = 0; i < g_raceState.numRacers; i++)
        *(int *)((char *)g_raceState.racers[i] + 0x1394) = g_raceState.numRacers - 1;
}

// FUNCTION: 0x00024e30 ?OnRaceCarStartNewLap@CB3OfflineLapEliminatorLogic@@UAEXPAUCRacer@@@Z
// A racer has finished a lap. If exactly one racer still has fewer laps than all others, that one is out.
void CB3OfflineLapEliminatorLogic::OnRaceCarStartNewLap(CRacer *racer)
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
            EliminateRacer(g_raceState.racers[best]);
        if (racer->progress.kind == 0)
            g_sfx.Play(g_sfx.m_channelA, 0x5A48FEB638600000ui64, 0.75f, 1.0f, false, 0.0f);
    }
}

// FUNCTION: 0x00024ee0
bool CB3OfflineLapEliminatorLogic::ClearUpCrash(int id)
{
    // racerPool[0].progress + 8 (0x73B2A8) is not a named field yet.
    if (*(signed char *)((char *)g_playerCar + 0x218) == id
        && *(int *)((char *)&g_raceState.racerPool[0].progress + 8) == 2)
        return false;
    return true;
}

#pragma inline_depth(0)
// FUNCTION: 0x00024f10
// Puts a racer out of the race: it gets the next number (m_4c), retires, and its car is thrown off the road. The other players
// see a message with the number of racers left.
void CB3OfflineLapEliminatorLogic::EliminateRacer(CRacer *finisher)
{
    *(short *)((char *)finisher + 0x10D2) = (short)++m_4c;
    finisher->Retire(2);
    bool wasZero = *(int *)((char *)finisher + 0x16C8) == 0;
    *(int *)((char *)finisher + 0x16C8) = 0;
    if (wasZero != true) {
        if (wasZero)
            g_raceState.numActiveRacers++;
        else
            g_raceState.numActiveRacers--;
    }
    int slot = finisher->progress.slot;
    CSlotCar *car = g_slotCars[slot].car;
    if (!*((char *)finisher + 0x18FA)) {
        StartCrashOfRaceCar(g_crashActionDirector, car, slot, 0, 0);
        car->FireAirRamWithDirection(10, 0.4f, *(char **)((char *)car + 0x204) + 0x10);
        *(unsigned char *)(*(char **)((char *)car + 0xCC4) + 0x1015) |= 0x18;
    }
    if (finisher->progress.kind == 0)
        g_649B9E = 1;
    for (int i = 0; i < g_raceState.numLocal; i++) {
        CRacer *other = &g_raceState.racerPool[i];
        if (other && *((char *)other + 0x19A8) && other != finisher) {
            int place = 5 - g_raceState.numActiveRacers;
            if (place >= 0 && place < 4)
                ((CScoreCombo *)((char *)other + 0x11F4))->Post(0x89 + place, 0, -1, false);
        }
    }
}
#pragma inline_depth()
