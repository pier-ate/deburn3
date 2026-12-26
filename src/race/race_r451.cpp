// race_r451. Part of race_003.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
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
#include "core/consts/oldnames.h"
#include "core/inobject.h"
#include "race/playerflow.h"
#include "game/racers.h"
#include "core/rdataconst.h"
#include "vehicle/entitytable.h"
#include "race/flowrecord.h"
#include "core/conv.h"
#include "app/racetask.h"
#include "render/graphicsmgr.h"         // g_graphicsManager.SetView 0x2F380 (NotifyLeader)
#include "gamemodes/statustable_aae48.h"

// The file's own constants, in the game's order (row 451 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krFlowCameraValue500 = 500.0f;                              // the six: no reader found, the meaning is not known
const float krFlowCameraValue60  = 60.0f;
const float krFlowCameraValue20  = 20.0f;
const float krFlowCameraValue15  = 15.0f;
const float krFlowCameraValue20B = 20.0f;
const float krFlowCameraValue10  = 10.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants451(float r) { return r * krFlowCameraValue500 + r * krFlowCameraValue60 + r * krFlowCameraValue20 + r * krFlowCameraValue15 + r * krFlowCameraValue20B + r * krFlowCameraValue10; }

// TODO(merge): CB3Game +0x2E210 (include/game/raceobj.h).
#define g_raceFrameTime IN_OBJECT(g_game, 0x2e210, float *)  // 0x004D53B0
#define g_camFlag1 IN_OBJECT(g_game, 0x2e21d, bool *)  // 0x004D53BD
#define g_camFlag2 IN_OBJECT(g_game, 0x2e21e, bool *)  // 0x004D53BE
#include "game/locks.h"
#include "camera/cameratuning.h"
#include "audio/musicstream.h"  // g_statusTable.mode
#include "core/vec4.h"
#include <string.h>
#include "camera/flowblend.h"           // C_vt_003AA118::Start 0x15B690
#include "game/raceobj.h"       // g_paused (0x4A4B90)
#include "game/input.h"         // g_timeStep (0x4AE1FC)
#include "camera/cameratuning.h"    // AcquireSlot 0x160690
#include "camera/players.h"         // C_vt_003A9514::Init 0x15BFF0
#include "cg1/viewcamera.h"         // CViewCamera::m_target

// FUNCTION: 0x00166f80
// Starts the track: positions it at the key for the current progress (this=EBX).
void CFlowCamera::Start()
{
    CFlowCameraTrack *self = (CFlowCameraTrack *)this;
    if (mode == 3) {
        if (self->flow->m_flags & PLAYERFLOW_FLAG_2000)
            self->flow->LeaveSubState(0xD);
        self->flow->m_c19 = true;
        self->flow->Func_167CE0(0xD);
        return;
    }
    if (active) {
        if (mode == 0)
            self->now = self->flow->ProgressPercent();
        else
            self->now = self->flow->m_c28;
        int i = 0;
        if (0 < time) {
            CCamKey *k = self->Keys();
            for (; i < time; i++, k++) {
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
// Steps the track: advances the time and enters the next key once it is reached (this=EAX).
void CFlowCamera::Update()
{
    CFlowCameraTrack *track = (CFlowCameraTrack *)this;
    if (mode == 3)
        return;
    int cur = track->index;
    int nxt = cur + 1;
    if (!active)
        track->now += g_raceFrameTime;
    else if (mode == 0)
        track->now = track->flow->ProgressPercent();
    else
        track->now = track->flow->m_c28;
    CCamKey *keys = track->Keys();
    if ((keys[nxt].flags & 0x80000000) == 0x80000000 && track->now >= keys[nxt].time) {
        if (track->pending || (keys[cur].flags & 0xF0) == 0) {
            track->flow->m_ab8 = &keys[nxt];
            track->flow->Func_167CE0(0xB);
            track->pending = false;
        }
        track->index++;
        if (active) {
            // Stores through a char pointer: the game reloads the index after them (a plain `= true`
            // store is known not to alias *track and scores 40; esc245).
            unsigned int keyEvent = (track->Keys()[track->index].flags >> 8) & 3;
            if (keyEvent == 1)
                *(char *)&g_camFlag1 = 1;
            else if (keyEvent == 2)
                *(char *)&g_camFlag2 = 1;
        }
        if (mode == 1 && (track->Keys()[track->index].flags & 0xC00) == 0x800)
            track->flow->m_c47 = false;
        track->Advance();
    }
}
