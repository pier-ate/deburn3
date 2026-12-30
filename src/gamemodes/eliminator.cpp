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
#include "game/b3game.h"
#include "audio/sfxplayer.h"
#include "gamemodes/onlinemodeglobals.h"
#include "race/playerflow.h"
#include "vehicle/snapshotbuffer.h"
#include "audio/soundmgr.h"
#include "game/savegame.h"
#include "audio/sound3d.h"
#include "hud/hudplayer_min.h"
#include "world/entitymgr.h"
#include "frontend/menuflow.h"
#include "render/graphicsmgr.h"
#include "game/input.h"
#include "hud/playercars.h"
#include "frontend/online/lobbypage.h"
#include "game/eventrequest.h"
#include "frontend/flow.h"
#include "frontend/carview.h"
#include "app/racetask.h"
#include "world/eventmarkers.h"         // CEventHeader
#include "score/boostbar.h"
#include "score/combo.h"
#include "score/scoreprogress.h"
#include "vehicle/vehiclemodel.h"
#include "ai/b3aicar.h"
#include "game/gameobj.h"
#include "audio/musicplayer.h"
#include "audio/musicplayerdata.h"
#include "input/options.h"
#include "fx/fxtypes.h"
#include "physics/cardamage.h"
#include "core/conv.h"
#include <string.h>

#define g_trafficSpawnStopped IN_OBJECT(g_world, 0x3b19e, char *)  // 0x00649B9E (byte +3 of g_trafficActive's block; set when a human finishes)

#define g_snapshotReplaying IN_OBJECT(g_world, 0x3c90c, bool *)  // 0x0064B30C
void FillCrashScore(CRaceProgress *p);      // 0x198390

// FUNCTION: 0x00024bb0 ?Update@CB3OfflineLapEliminatorLogic@@UAEXXZ
// Slot 2: an AI racer that is out is taken off the road once its crash is over; when only one racer is left (numActiveRacers
// counts all that still race), that racer has won, and the score is copied to finalScore. Then the shared 0x26D30.
// The end of the race is CRacer::Retire written out; its parts for the crash events never run here.
void CB3OfflineLapEliminatorLogic::Update()
{
    for (int i = 0; i < g_raceState.numRacers; i++) {
        CRacer *racer = g_raceState.racers[i];
        if (racer->progress.finishReason == FINISH_OUT && !racer->progress.crashing && racer->progress.active &&
            racer->progress.kind == RACERKIND_AI) {
            racer->progress.active = false;
            ((CB3RaceCar *)racer)->OnSetActive(false);
        }
    }
    if (g_raceState.numActiveRacers == 1) {
        for (int i = 0; i < g_raceState.numRacers; i++) {
            CRacer *racer = g_raceState.racers[i];
            if (racer->progress.state != RACESTATE_RACING)
                continue;
            g_session->mode->OnRaceCarFinished(racer, FINISH_WON);
            racer->progress.retiredSlice = racer->progress.slice;
            racer->progress.retiredSection = ((CCarEntity *)g_slotCars[racer->progress.slot].car)->m_streamSection;
            CRaceProgress *progress = &racer->progress;
            progress->finishReason = FINISH_WON;
            progress->state = RACESTATE_FINISHED;
            if (g_session) {
                CB3StageLogic *mode = g_session->mode;
                if (mode && (mode->GetOfflineGameModeType() == OFFLINETYPE_CRASH || mode->GetOnlineGameModeType() == ONLINETYPE_CRASH_TURNS || mode->GetOnlineGameModeType() == ONLINETYPE_CRASH_COMPETITIVE || mode->GetOnlineGameModeType() == ONLINETYPE_CRASH_COOPERATIVE)) {
                    if (!g_snapshotReplaying)
                        FillCrashScore(progress);
                }
                if (g_session) {
                    mode = g_session->mode;
                    if (mode && (mode->GetOfflineGameModeType() == OFFLINETYPE_CRASH || mode->GetOnlineGameModeType() == ONLINETYPE_CRASH_TURNS || mode->GetOnlineGameModeType() == ONLINETYPE_CRASH_COMPETITIVE || mode->GetOnlineGameModeType() == ONLINETYPE_CRASH_COOPERATIVE)) {
                        if (g_snapshotReplaying)
                            break;
                        int score = progress->crashTotal;
                        int bronze = (int)g_currentEvent->m_medalLimits[CEventHeader::LIMIT_BRONZE];
                        int silver = (int)g_currentEvent->m_medalLimits[CEventHeader::LIMIT_SILVER];
                        int gold = (int)g_currentEvent->m_medalLimits[CEventHeader::LIMIT_GOLD];
                        if (score >= gold)
                            progress->crashMedal = MEDAL_GOLD;
                        else if (score >= silver)
                            progress->crashMedal = MEDAL_SILVER;
                        else
                            progress->crashMedal = score >= bronze ? MEDAL_BRONZE : MEDAL_NONE;
                    }
                }
            }
            if (!g_snapshotReplaying)
                memcpy(&racer->progress.finalScore, progress, sizeof(CB3FinishedScore));
            break;
        }
    }
    CModeRaceSlots::Update();
}

// FUNCTION: 0x00024df0
// One lap for each racer but the winner.
void CB3OfflineLapEliminatorLogic::OnWorldPrepared()
{
    CB3StageLogic::OnWorldPrepared();
    m_numEliminated = 0;
    for (int i = 0; i < g_raceState.numRacers; i++)
        g_raceState.racers[i]->progress.numLaps = g_raceState.numRacers - 1;
}

// FUNCTION: 0x00024e30 ?OnRaceCarStartNewLap@CB3OfflineLapEliminatorLogic@@UAEXPAUCRacer@@@Z
// A racer has finished a lap. If exactly one racer still has fewer laps than all others, that one is out.
void CB3OfflineLapEliminatorLogic::OnRaceCarStartNewLap(CRacer *racer)
{
    if (racer->progress.finishReason != FINISH_OUT) {
        int count = 0;
        int best = -1;
        int bestLap = 0x7FFFFFFF;
        for (int i = 0; i < g_raceState.numRacers; i++) {
            CRacer *r = g_raceState.racers[i];
            if (r->progress.active) {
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
        if (racer->progress.kind == RACERKIND_PLAYER)
            g_sfx.Play(g_sfx.m_gameBank, SOUND_CHECK, 0.75f, 1.0f, false, 0.0f);
    }
}

// FUNCTION: 0x00024ee0
// Every car goes back on the road after a crash, except the player's once they are out.
bool CB3OfflineLapEliminatorLogic::ClearUpCrash(int racerIndex)
{
    if (g_playerCar->m_racerIndex == racerIndex && g_raceState.racerPool[0].progress.finishReason == FINISH_OUT)
        return false;
    return true;
}

#pragma inline_depth(0)
// FUNCTION: 0x00024f10
// Puts a racer out of the race: it gets the next number, retires, and its car blows up, sent spinning by a kick from below. The
// players who still race see which place is out ("6th PLACE ELIMINATED!" to "3rd", the four messages from AWARD_6TH_ELIMINATED).
void CB3OfflineLapEliminatorLogic::EliminateRacer(CRacer *racer)
{
    racer->progress.eliminationOrder = (short)++m_numEliminated;
    racer->Retire(FINISH_OUT);
    bool wasZero = racer->progress.livesLeft == 0;
    racer->progress.livesLeft = 0;
    if (wasZero != true) {
        if (wasZero)
            g_raceState.numActiveRacers++;
        else
            g_raceState.numActiveRacers--;
    }
    int slot = racer->progress.slot;
    CSlotCar *car = g_slotCars[slot].car;
    if (!racer->progress.crashing) {
        StartCrashOfRaceCar(&g_crashActionDirector, car, slot, 0, 0);
        car->FireAirRamWithDirection(RAM_REAR | RAM_RIGHT, 0.4f, &((CCarEntity *)car)->m_matrix->row[1]);
        ((CCarEntity *)car)->m_damage->pending |= DAMAGEFX_EXPLOSION | DAMAGEFX_BURNT;
    }
    if (racer->progress.kind == RACERKIND_PLAYER)
        g_trafficSpawnStopped = 1;
    for (int i = 0; i < g_raceState.numLocal; i++) {
        CRacer *other = &g_raceState.racerPool[i];
        if (other && other->progress.active && other != racer) {
            int place = 5 - g_raceState.numActiveRacers;
            if (place >= 0 && place < 4)
                other->progress.combo.Post(AWARD_6TH_ELIMINATED + place, 0, -1, false);
        }
    }
}
#pragma inline_depth()
