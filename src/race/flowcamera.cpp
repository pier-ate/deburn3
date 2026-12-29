// CFlowCamera: steps through a list of camera keys (0x166F80, 0x167040), by time or by how far the player has come in the
// race, and gives the player's camera flow each key it reaches.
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
#include "race/playerflow.h"
#include "game/racers.h"
#include "core/rdataconst.h"
#include "vehicle/entitytable.h"
#include "race/flowrecord.h"
#include "core/conv.h"
#include "app/racetask.h"
#include "render/graphicsmgr.h"         // g_graphicsManager.SetView 0x2F380 (StartAftermathCamera)
#include "gamemodes/memorymanagerxbox.h"

// The file's own constants, in the original's order.
const float krFlowCameraValue500 = 500.0f;                              // the six: no reader found, the meaning is not known
const float krFlowCameraValue60  = 60.0f;
const float krFlowCameraValue20  = 20.0f;
const float krFlowCameraValue15  = 15.0f;
const float krFlowCameraValue20B = 20.0f;
const float krFlowCameraValue10  = 10.0f;

// The original file has these constants too, but where it reads them is not known. This function only keeps them.
inline float UnplacedConstants451(float r) { return r * krFlowCameraValue500 + r * krFlowCameraValue60 + r * krFlowCameraValue20 + r * krFlowCameraValue15 + r * krFlowCameraValue20B + r * krFlowCameraValue10; }

// Members of CB3Game (include/game/b3game.h).
#define g_raceFrameTime IN_OBJECT(g_game, 0x2e210, float *)  // 0x004D53B0
#define g_stopWorldRequest IN_OBJECT(g_game, 0x2e21d, bool *)  // 0x004D53BD CB3Game::stopWorldRequest
#define g_runWorldRequest IN_OBJECT(g_game, 0x2e21e, bool *)  // 0x004D53BE CB3Game::runWorldRequest
#include "game/memoryblock.h"
#include "camera/cameratuning.h"
#include "audio/musicstream.h"  // g_memoryManager.mode
#include "core/vec4.h"
#include <string.h>
#include "camera/flowblend.h"           // CB3BehaviourEffect::Start 0x15B690
#include "game/b3game.h"        // g_gameRunning (0x4A4B90)
#include "game/input.h"         // g_timeStep (0x4AE1FC)
#include "camera/cameratuning.h"    // AcquireSlot 0x160690
#include "camera/flyaroundcamera.h" // CB3BehaviourFlyAround::Init 0x15BFF0
#include "cg1/viewcamera.h"         // CViewCamera::m_target

// FUNCTION: 0x00166f80
// Starts the track at the last key that the race (or the clock) has already passed; one that is not `active` starts at its first key
// and counts the frame time from there. CAMTRACK_AFTERMATH has no keys: it shows the aftermath camera at its fixed place.
void CFlowCamera::Start()
{
    CFlowCameraTrack *self = (CFlowCameraTrack *)this;
    if (mode == CAMTRACK_AFTERMATH) {
        if (self->flow->m_flags & PLAYERFLOW_AFTERMATH)
            self->flow->LeaveSubState(CAMVIEW_AFTERMATH);
        self->flow->m_aftermathFixed = true;
        self->flow->SetActiveBehaviour(CAMVIEW_AFTERMATH);
        return;
    }
    if (active) {
        if (mode == CAMTRACK_BY_PROGRESS)
            self->now = self->flow->ProgressDistance();
        else
            self->now = self->flow->m_time;
        int i = 0;
        if (0 < numKeys) {
            CCamKey *k = self->Keys();
            for (; i < numKeys; i++, k++) {
                if ((k->flags & 0x80000000) != 0x80000000 || k->time >= self->now)
                    break;
            }
        }
        self->index = i - 1;
        self->pending = true;
    } else {
        self->index = -1;
        self->now = self->Keys()[0].time;
        self->pending = true;
    }
}

// FUNCTION: 0x00167040
// Steps the track: advances the time and enters the next key once it is reached. The bits of a key's flags are explained at CCamKey:
// a key without a move type (0xF0) is a cut, so the next one is switched to; from the others Advance glides there. On a track that is
// `active` a key may also stop the world or let it run again.
void CFlowCamera::Update()
{
    CFlowCameraTrack *track = (CFlowCameraTrack *)this;
    if (mode == CAMTRACK_AFTERMATH)
        return;
    int cur = track->index;
    int nxt = cur + 1;
    if (!active)
        track->now += g_raceFrameTime;
    else if (mode == CAMTRACK_BY_PROGRESS)
        track->now = track->flow->ProgressDistance();
    else
        track->now = track->flow->m_time;
    CCamKey *keys = track->Keys();
    if ((keys[nxt].flags & 0x80000000) == 0x80000000 && track->now >= keys[nxt].time) {
        if (track->pending || (keys[cur].flags & 0xF0) == 0) {
            track->flow->m_curKey = &keys[nxt];
            track->flow->SetActiveBehaviour(CAMVIEW_KEY);
            track->pending = false;
        }
        track->index++;
        if (active) {
            // The flags must be stored through a char pointer, so that the index is read again after them.
            unsigned int keyEvent = (track->Keys()[track->index].flags >> 8) & 3;
            if (keyEvent == 1)
                *(char *)&g_stopWorldRequest = 1;
            else if (keyEvent == 2)
                *(char *)&g_runWorldRequest = 1;
        }
        if (mode == CAMTRACK_BY_TIME && (track->Keys()[track->index].flags & 0xC00) == 0x800)
            track->flow->m_introRunning = false;
        track->Advance();
    }
}
