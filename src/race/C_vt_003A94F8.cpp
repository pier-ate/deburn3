// C_vt_003A94F8: the game's source file of row 455 of config/xcu/header_profiles.csv. Part of race_003.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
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

extern int g_47A100;                    // 0x0047A100 camera mode (2/3 = the flow camera runs)

// I01 state installed by 0x15900 at owner+0x218 (vtable 0x3A94F8).
class C_vt_003A94F8 : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);
    CgsID m_prevId;                     // +0x18
};

// FUNCTION: 0x00168260
void C_vt_003A94F8::OnMessage(int msg, int context, int a, int b)
{
    switch (msg) {
    case STATEMSG_LEAVE:
        return;
    case STATEMSG_UPDATE:
        if (g_47A100 == 2 || g_47A100 == 3)
            ((CPlayerFlow *)context)->m_camera.Update();
        return;
    case STATEMSG_ENTER:
        m_prevId = ((CState *)a)->m_id;
        return;
    }
}
#include "game/locks.h"
#include "camera/cameratuning.h"
#include "audio/musicstream.h"  // g_statusTable.mode
#include "core/vec4.h"
#include <string.h>
extern int g_47A100;
#include "camera/flowblend.h"           // C_vt_003AA118::Start 0x15B690
#include "game/raceobj.h"       // g_paused (0x4A4B90)
#include "game/input.h"         // g_timeStep (0x4AE1FC)
#include "camera/cameratuning.h"    // AcquireSlot 0x160690
#include "camera/players.h"         // C_vt_003A9514::Init 0x15BFF0
#include "cg1/viewcamera.h"         // CViewCamera::m_target
