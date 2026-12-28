// Road Rage for two players on a split screen (CB3Offline2PRoadRageLogic): the rules of roadrage.cpp, and it ends when a player has
// enough takedowns or only one player's car is left.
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

// Boost tables by their original addresses (the game's references name them so).

// FUNCTION: 0x000243d0
bool CB3Offline2PRoadRageLogic::Prepare()
{
    m_playerCanBeWrecked = true;
    m_4d = true;
    if (!CModeRaceSlots::Prepare())
        return false;
    m_playerCanBeWrecked = true;
    m_4d = false;
    return true;
}

#define g_snapshotReplaying IN_OBJECT(g_world, 0x3c90c, bool *)  // 0x0064B30C
void ProgressReplayHook(CRaceProgress *p);      // 0x198390

#define g_takedownTarget IN_OBJECT(g_eventRequest, 0x170, unsigned char *)  // 0x00463C60

// The racer `r` is done for the local player: tell the mode, remember its position/car, mark its
// progress as finished and, outside replays, copy the score to finalScore.
static __forceinline void FinishLocalRacer(CRacer *r, int reason)
{
    ((CStageBase *)g_session)->mode->OnRaceCarFinished(r, reason);
    r->progress.retiredSlice = r->progress.slice;
    r->progress.retiredSection = ((CCarEntity *)g_slotCars[r->progress.slot].car)->m_streamSection;
    CRaceProgress *p = &r->progress;
    p->finishReason = reason;
    p->state = RACESTATE_FINISHED;
    if (g_game.IsCrashMode() && !g_snapshotReplaying)
        ProgressReplayHook(p);
    if (g_game.IsCrashMode()) {
        if (g_snapshotReplaying)
            return;
        int score = p->crashTotal;
        int bronze = (int)g_currentEvent->bronzeTarget;
        int silver = (int)g_currentEvent->silverTarget;
        int gold = (int)g_currentEvent->goldTarget;
        if (score >= gold)
            p->crashMedal = MEDAL_GOLD;
        else if (score >= silver)
            p->crashMedal = MEDAL_SILVER;
        else
            p->crashMedal = score >= bronze ? MEDAL_BRONZE : MEDAL_NONE;
    }
    if (!g_snapshotReplaying)
        memcpy(&r->progress.finalScore, p, sizeof(CB3FinishedScore));
}

// FUNCTION: 0x00024400 ?UpdatePlayingState@CB3Offline2PRoadRageLogic@@UAEXXZ
// Slot 67: the rules of 0x3A99A8, then: when a player's car is wrecked, the other player has won. When a player has
// made the number of takedowns at 0x463C60, that player has won and the other has lost.
// `takedowns` must stay an array like the other three.
void CB3Offline2PRoadRageLogic::UpdatePlayingState()
{
    bool anyReached = false;
    bool anyAbsent = false;
    int missing = 0;
    CB3OfflineRoadRageLogic::UpdatePlayingState();
    CRacer *racers[2];
    bool reached[2];
    bool absent[2];
    int takedowns[2];
    int i;
    for (i = 0; i < 2; i++) {
        CRacer *r = &g_raceState.racerPool[i];
        racers[i] = r;
        takedowns[i] = r->progress.takedowns;
        reached[i] = takedowns[i] >= g_takedownTarget;
        if (reached[i])
            anyReached = true;
        absent[i] = r->progress.livesLeft == 0;
        if (absent[i]) {
            anyAbsent = true;
            missing++;
        }
    }
    if (anyAbsent) {
        for (i = 0; i < 2; i++) {
            if (!absent[i] && racers[i]->progress.finishReason == FINISH_NONE && missing == g_raceState.numLocal - 1)
                FinishLocalRacer(racers[i], FINISH_WON);
        }
    } else if (anyReached) {
        for (i = 0; i < 2; i++) {
            if (racers[i]->progress.finishReason == FINISH_NONE) {
                if (reached[i])
                    FinishLocalRacer(racers[i], FINISH_WON);
                else
                    FinishLocalRacer(racers[i], FINISH_LOST);
            }
        }
    }
}
