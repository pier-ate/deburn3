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
#include "core/conv.h"
#include <string.h>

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
void FillCrashScore(CRaceProgress *p);      // 0x198390

#define g_takedownTarget IN_OBJECT(g_eventRequest, 0x170, unsigned char *)  // 0x00463C60

// Ends the race of the racer `r` for `reason` (CRacer::Retire written out): tells the mode, remembers where the car was, marks the
// progress as finished and, outside replays, copies the score to finalScore. The parts for crash events never run in a road rage.
static __forceinline void FinishLocalRacer(CRacer *r, int reason)
{
    g_session->mode->OnRaceCarFinished(r, reason);
    r->progress.retiredSlice = r->progress.slice;
    r->progress.retiredSection = ((CCarEntity *)g_slotCars[r->progress.slot].car)->m_streamSection;
    CRaceProgress *p = &r->progress;
    p->finishReason = reason;
    p->state = RACESTATE_FINISHED;
    if (g_game.IsCrashMode() && !g_snapshotReplaying)
        FillCrashScore(p);
    if (g_game.IsCrashMode()) {
        if (g_snapshotReplaying)
            return;
        int score = p->crashTotal;
        int bronze = (int)g_currentEvent->m_medalLimits[CEventHeader::LIMIT_BRONZE];
        int silver = (int)g_currentEvent->m_medalLimits[CEventHeader::LIMIT_SILVER];
        int gold = (int)g_currentEvent->m_medalLimits[CEventHeader::LIMIT_GOLD];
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
// Slot 67: the rivals as in the road rage for one player, then: when a player's car is wrecked, the other player has won. When a
// player has made g_takedownTarget takedowns, that player has won and the other has lost, unless both got there in this frame.
// `takedowns` must stay an array like the other three.
void CB3Offline2PRoadRageLogic::UpdatePlayingState()
{
    bool anyReached = false;
    bool anyWrecked = false;
    int numWrecked = 0;
    CB3OfflineRoadRageLogic::UpdatePlayingState();
    CRacer *racers[2];
    bool reached[2];
    bool wrecked[2];
    int takedowns[2];
    int i;
    for (i = 0; i < 2; i++) {
        CRacer *r = &g_raceState.racerPool[i];
        racers[i] = r;
        takedowns[i] = r->progress.takedowns;
        reached[i] = takedowns[i] >= g_takedownTarget;
        if (reached[i])
            anyReached = true;
        wrecked[i] = r->progress.livesLeft == 0;
        if (wrecked[i]) {
            anyWrecked = true;
            numWrecked++;
        }
    }
    if (anyWrecked) {
        for (i = 0; i < 2; i++) {
            if (!wrecked[i] && racers[i]->progress.finishReason == FINISH_NONE && numWrecked == g_raceState.numLocal - 1)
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
