// The three stats of a vehicle's model (0x18C280), and a network player's car C_vt_003B11C8 (0x18C2C0-0x18C3D0): reset,
// steps, and getting an engine sound.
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
#include "vehicle/vehiclemodelset.h"
#include "core/inobject.h"
#include <new>
#include "core/conv.h"
#include "core/basis.h"                 // LookBasisCall (0xBFB50)
#include "ai/aidriver.h"
#include "camera/cartables.h"
#include "game/racers.h"
#include "gamemodes/modec.h"
#include "hud/hudplayer_min.h"
#include "race/playerflow.h"
#include "cg1/statemachine.h"
#include "ai/airoad.h"
#include "game/input.h"
#include "vehicle/vehiclemodel.h"
#include "audio/sound3d.h"
#include "audio/vehicleaudiomgr.h"
#include "vehicle/netsnapshot.h"
#include "vehicle/playercar.h"
#include "world/worldstream.h"
#include "game/eventrequest.h"
#include "app/feloader.h"
#include "camera/cameratuning.h"
#include "vehicle/crashprops.h"
#include "vehicle/vtcar.h"
#include "render/water.h"
#include "core/matrix.h"
#include "gamemodes/modes007.h"
#include "game/raceobj.h"
#include "world/worldenv.h"
#include <stddef.h>
#include <string.h>
#include "game/locks.h"
#include "app/feloadtask.h"
#include "app/racetask.h"
#include "cg1/audioengine.h"
#include "gamemodes/statustable_aae48.h"
#include "debug/entitymgr.h"
#include "core/loadqueue.h"
#include "frontend/screenload.h"
#include "gamemodes/carparts.h"
#include "physics/corona.h"
#include "cg1/viewcamera.h"
#include "render/graphicsmgr.h"
#include "assets/idlist.h"

// FUNCTION: 0x0018c260 ?GetAltValue@CVehicleModelSet@@
// Defined in the header; UpdateLights (vehicle_009.cpp) expands it.
HEADER_INLINE(int CVehicleModelSet::GetAltValue() const)

// FUNCTION: 0x0018c280
void CVehicleModelSet::GetStats(int *a, int *b, int *c) const
{
    *a = (int)m_data->m_stat[2];
    *b = (int)m_data->m_stat[1];
    *c = (int)m_data->m_stat[0];
}

// The in-use flag at +0xC5 of an AI engine voice (vehicleaudiomgr.h pads it).
struct CAIVoiceView
{
    char pad00[0xC5];
    bool m_c5;
    char pad_c6[0x168 - 0xC6];
};
// What 0x18C2C0 resets of the model object: the input record at +0x19C0 (CPlayerInput's layout).
struct CModelInputView
{
    char          pad0000[0x19C0];
    CVec4         m_19c0, m_19d0, m_19e0, m_19f0;   // +0x19C0 basis and position
    CVec4         m_1a00, m_1a10;                   // +0x1A00
    unsigned char m_throttle : 5, m_hi : 3;         // +0x1A20
    signed char   m_steer;                          // +0x1A21
    unsigned char m_gear : 3, m_f8 : 1, m_f10 : 1, m_top : 3; // +0x1A22
    bool          m_1a23, m_1a24, m_1a25, m_1a26;   // +0x1A23
    int           m_1a28;                           // +0x1A28
    char          pad1A2C[4];
    CVec4         m_1a30;                           // +0x1A30
    bool          m_1a40;                           // +0x1A40
    char          pad1A41[0x1A50 - 0x1A41];
    CVec4         m_1a50, m_1a60, m_1a70, m_1a80;   // +0x1A50
    int           m_1a90;                           // +0x1A90
    bool          m_1a94, m_1a95;                   // +0x1A94
    char          pad1A96[0x1AA0 - 0x1A96];
    bool          m_1aa0;                           // +0x1AA0
};

// FUNCTION: 0x0018c2c0
// Resets the car: no state from the network yet, controls released, placed at the origin.
bool C_vt_003B11C8::Slot0()
{
    CModelInputView *v = (CModelInputView *)this;
    v->m_1a94 = v->m_1a23 = false;
    v->m_1a95 = false;
    v->m_19c0 = g_vecX;
    v->m_19d0 = g_vecY;
    v->m_19e0 = g_vecZ;
    v->m_19f0 = g_vecOrigin;
    v->m_1a00 = CVec4(_mm_setzero_ps());
    v->m_1a10 = CVec4(_mm_setzero_ps());
    // Clears m_gear, m_f8 and m_f10 but keeps m_top. Must be done through a byte pointer, read before the +0x1A20 and
    // +0x1A21 stores and written after them.
    unsigned char *flags = (unsigned char *)&v->m_steer + 1;
    unsigned char keep = *flags;
    v->m_throttle = 0;
    v->m_hi = 0;
    v->m_steer = 0;
    *flags = keep & 0xE0;
    v->m_1a24 = false;
    v->m_1a25 = false;
    v->m_1a26 = false;
    v->m_1a28 = 0;
    v->m_1a30 = CVec4(_mm_setzero_ps());
    v->m_1a40 = false;
    v->m_1a50 = g_vecX;
    v->m_1a60 = g_vecY;
    v->m_1a70 = g_vecZ;
    v->m_1a80 = g_vecOrigin;
    v->m_1a90 = 0;
    v->m_1aa0 = true;
    return CModelBase::Slot0();
}

// FUNCTION: 0x0018c3b0 ?Slot1@C_vt_003B11C8@@UAEXXZ
void C_vt_003B11C8::Slot1() { CModelBase::Slot1(); }

// FUNCTION: 0x0018c3c0 ?Slot2@C_vt_003B11C8@@UAEXXZ
void C_vt_003B11C8::Slot2() { ((CB3AICar *)this)->Func_18DD20(); }

// FUNCTION: 0x0018c3d0
// Takes the first free of the five AI engine voices (not in the two sessions named below) and sets it up for this car.
bool C_vt_003B11C8::Slot7()
{
    if (m_voice == 0) {
        // The voice must be taken inside the loop, i must be unsigned, and `set` must be a local.
        CVehicleAudioAI *found;
        if (g_session != (CSnapSession *)&g_tracker && g_session != (CSnapSession *)&g_frontEnd) {
            CVehicleAudioSet *set = &g_vehicleAudioMgr.m_set;
            for (unsigned i = 0; i < 5; i++) {
                if (!((CAIVoiceView *)&set->m_ai[i])->m_c5) {
                    ((CAIVoiceView *)&set->m_ai[i])->m_c5 = true;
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
        CgsID id = *(CgsID *)&m_1970;
        return v->Init(id, m_slot);
    }
    return true;
}
