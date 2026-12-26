// C_vt_003AA0D8: the game's source file of row 454 of config/xcu/header_profiles.csv. Part of race_003.cpp until q2x (tools/filesplit.py; the evidence is in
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
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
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
#include "game/locks.h"
#include "camera/cameratuning.h"
#include "audio/musicstream.h"  // g_statusTable.mode
#include "core/vec4.h"
#include <string.h>
// ==== end datadefs ====

// A flow state (vtable 0x003AA0D8): remembers the state to return to and answers a few notifications.
class C_vt_003AA0D8 : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);
    CgsID m_prevId;                     // +0x18
};

// FUNCTION: 0x00168170
void C_vt_003AA0D8::OnMessage(int msg, int context, int a, int b)
{
    switch (msg) {
    case STATEMSG_ENTER:
        m_prevId = ((CState *)a)->m_id;
        ((CPlayerFlow *)context)->Func_167CE0(0);
        return;
    case STATEMSG_NOTIFY:
        switch (a) {
        case 7:
            ((CStateMachine *)context)->Notify(13, 0);
            return;
        case 13:
            ((CStateMachine *)context)->SetState(m_prevId, 0);
            return;
        case 15:
            m_prevId = 0xBA38E6DCF8C737FFui64;
            return;
        case 17:
            m_prevId = 0xBA38E6DCA6D42A7Fui64;
            return;
        case 24:
            ((CPlayerFlow *)context)->m_f9 = true;
            ((CPlayerFlow *)context)->m_c8 = 0.0f;
            return;
        }
        return;
    }
}
#include "camera/flowblend.h"           // C_vt_003AA118::Start 0x15B690
#include "game/raceobj.h"       // g_paused (0x4A4B90)
#include "game/input.h"         // g_timeStep (0x4AE1FC)
#include "camera/cameratuning.h"    // AcquireSlot 0x160690
#include "camera/players.h"         // C_vt_003A9514::Init 0x15BFF0
#include "cg1/viewcamera.h"         // CViewCamera::m_target
