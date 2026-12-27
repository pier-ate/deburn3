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

// Raw field access for CRacer / CPlayerCar offsets that have no name yet.
template <class T>
static inline T &RawField(void *base, int off)
{
    return *(T *)((char *)base + off);
}

#define g_64B30C IN_OBJECT(g_world, 0x3c90c, bool *)  // 0x0064B30C
void ProgressReplayHook(CRaceProgress *p);      // 0x198390

#define g_takedownTarget IN_OBJECT(g_eventRequest, 0x170, unsigned char *)  // 0x00463C60

// The racer `r` is done for the local player: tell the mode, remember its position/car, mark its
// progress as finished (state 3) and, outside replays, copy the progress block to +0x16D0.
static __forceinline void FinishLocalRacer(CRacer *r, int kind)
{
    ((CB3StageLogic *)*(void **)((char *)g_session + 0x1B8))->OnRaceCarFinished(r, kind);
    RawField<int>(r, 0x18F0) = RawField<int>(r, 0x18D0);
    RawField<int>(r, 0x18F4) = RawField<signed char>(g_slotCars[r->progress.slot].car, 0x216);
    CRaceProgress *p = &r->progress;
    RawField<int>(p, 8) = kind;
    RawField<int>(p, 0x27C) = 3;
    if (g_game.IsCrashMode() && !g_64B30C)
        ProgressReplayHook(p);
    if (g_game.IsCrashMode()) {
        if (g_64B30C)
            return;
        int v = RawField<int>(p, 0x98);
        int t0 = (int)RawField<float>(g_currentEvent, 0x3A8);
        int t1 = (int)RawField<float>(g_currentEvent, 0x3A4);
        int t2 = (int)RawField<float>(g_currentEvent, 0x3A0);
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

// FUNCTION: 0x00024400 ?UpdatePlayingState@CB3Offline2PRoadRageLogic@@UAEXXZ
// Slot 67: the rules of 0x3A99A8, then: when a player's car is wrecked, the other player has won (result 5). When a player has
// reached the count at 0x463C60 (racer +0x1138, `laps` here), that player has won and the other has lost (4).
// `laps` must stay an array like the other three.
void CB3Offline2PRoadRageLogic::UpdatePlayingState()
{
    bool anyReached = false;
    bool anyAbsent = false;
    int missing = 0;
    CB3OfflineRoadRageLogic::UpdatePlayingState();
    CRacer *racers[2];
    bool reached[2];
    bool absent[2];
    int laps[2];
    int i;
    for (i = 0; i < 2; i++) {
        CRacer *r = &g_raceState.racerPool[i];
        racers[i] = r;
        laps[i] = RawField<int>(r, 0x1138);
        reached[i] = laps[i] >= g_takedownTarget;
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
