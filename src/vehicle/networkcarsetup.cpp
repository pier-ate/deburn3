// The money for the three medals of a crash event (0x18C280), and a network player's car CB3NetworkCar (0x18C2C0-0x18C3D0): reset,
// update, release, and getting an engine sound. Its other functions are in vehiclemodel.cpp, its physics in networkcarphysics.cpp.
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
#include "core/defs.h"
#include "world/eventmarkers.h"
#include "core/inobject.h"
#include <new>
#include "core/conv.h"
#include "core/basis.h"                 // LookBasisCall (0xBFB50)
#include "ai/b3aicar.h"
#include "camera/cartables.h"
#include "game/racers.h"
#include "gamemodes/onlinemodeglobals.h"
#include "hud/hudplayer_min.h"
#include "race/playerflow.h"
#include "cg1/statemachine.h"
#include "ai/airoad.h"
#include "game/input.h"
#include "vehicle/vehiclemodel.h"
#include "audio/sound3d.h"
#include "audio/vehicleaudiomgr.h"
#include "vehicle/snapshotbuffer.h"
#include "vehicle/playercar.h"
#include "world/worldstream.h"
#include "game/eventrequest.h"
#include "app/feloader.h"
#include "camera/cameratuning.h"
#include "vehicle/crashdirector.h"
#include "vehicle/collidingbody.h"
#include "render/viewrender.h"
#include "core/matrix.h"
#include "gamemodes/offlinemodes.h"
#include "game/b3game.h"
#include "world/eventdata.h"
#include <stddef.h>
#include <string.h>
#include "game/memoryblock.h"
#include "app/feloadtask.h"
#include "app/racetask.h"
#include "cg1/audioengine.h"
#include "gamemodes/memorymanagerxbox.h"
#include "world/entitymgr.h"
#include "core/loadqueue.h"
#include "frontend/screenload.h"
#include "gamemodes/carparts.h"
#include "fx/effectsmanager.h"
#include "cg1/viewcamera.h"
#include "render/graphicsmgr.h"
#include "assets/idlist.h"

// FUNCTION: 0x0018c260 ?NumSplitMarkers@CEventMarkers@@
// Defined in the header; DrawMarkers (eventmarkers.cpp) expands it.
HEADER_INLINE(int CEventMarkers::NumSplitMarkers() const)

// The money for each medal; the event file holds them with gold first.
// FUNCTION: 0x0018c280
void CEventMarkers::GetMedalLimits(int *bronze, int *silver, int *gold) const
{
    *bronze = (int)m_header->m_medalLimits[2];
    *silver = (int)m_header->m_medalLimits[1];
    *gold = (int)m_header->m_medalLimits[0];
}

// FUNCTION: 0x0018c2c0
// Resets what the network sends about the car (CPlayerInput, a second view of this object): no state has arrived, the received
// controls are released and the received place is the origin. Then loads the car like any racer's.
bool CB3NetworkCar::Prepare()
{
    CPlayerInput *v = (CPlayerInput *)this;
    v->m_predictUpdate = v->m_timedUpdate = false;
    v->m_hasUpdate = false;
    v->m_netMatrix.row[0] = g_vecX;
    v->m_netMatrix.row[1] = g_vecY;
    v->m_netMatrix.row[2] = g_vecZ;
    v->m_netMatrix.row[3] = g_vecOrigin;
    v->m_netVelocity = CVec4(_mm_setzero_ps());
    v->m_netSpin = CVec4(_mm_setzero_ps());
    // Clears the gear and the two flags but keeps the top three bits. Must be done through a byte pointer,
    // read before the two stores and written after them.
    unsigned char *buttons = &v->m_netButtons;
    unsigned char keep = *buttons;
    v->m_netPedals = 0;
    v->m_netSteer = 0;
    *buttons = keep & 0xE0;
    v->m_netCrashed = false;
    v->m_netGoodStart = false;
    v->m_netBoostStart = false;
    v->m_netPowerslide = 0;
    v->m_posStep = CVec4(_mm_setzero_ps());
    v->m_smoothCorrection = false;
    v->m_rotStep.row[0] = g_vecX;
    v->m_rotStep.row[1] = g_vecY;
    v->m_rotStep.row[2] = g_vecZ;
    v->m_rotStep.row[3] = g_vecOrigin;
    v->m_correctionSteps = 0;
    v->m_localPhysics = true;
    return CB3RaceCar::Prepare();
}

// FUNCTION: 0x0018c3b0 ?Update@CB3NetworkCar@@UAEXXZ
void CB3NetworkCar::Update() { CB3RaceCar::Update(); }

// FUNCTION: 0x0018c3c0 ?Release@CB3NetworkCar@@UAEXXZ
void CB3NetworkCar::Release() { ((CB3AICar *)this)->ReleaseBase(); }

// FUNCTION: 0x0018c3d0
// Takes the first free of the five AI engine voices (not in the two sessions named below) and sets it up for this car.
bool CB3NetworkCar::PrepareSound()
{
    if (m_voice == 0) {
        // The voice must be taken inside the loop, i must be unsigned, and `set` must be a local.
        CVehicleAudioAI *found;
        if (g_session != &g_carViewer && g_session != &g_frontEnd) {
            CVehicleAudioSet *set = &g_vehicleAudioMgr.m_set;
            for (unsigned i = 0; i < 5; i++) {
                if (!set->m_ai[i].m_inUse) {
                    set->m_ai[i].m_inUse = true;
                    found = &set->m_ai[i];
                    goto have;
                }
            }
        }
        found = 0;
    have:
        m_voice = found;
    }
    CVehicleAudioAI *v = m_voice;
    if (v) {
        CgsID id = *(CgsID *)&m_carIdLo;
        return v->Init(id, m_slot);
    }
    return true;
}
