// CB3PlayerCameraStateEditor, a state of a player's camera (vtable 0x003A94F8): steps the camera key track while g_cameraEditorMode is 2 or 3.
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
#include "render/graphicsmgr.h"         // g_graphicsManager.SetView 0x2F380 (StartAftermathCamera)
#include "gamemodes/memorymanagerxbox.h"

#include "camera/cameratuning.h"        // g_cameraEditorMode

#include "race/flowstates.h"

// Keeps the camera on its track of keys. It answers no camera event, so only the release of the cameras (playerflow.cpp) leads out of
// it, and m_prevId has no reader: both were for the developers' camera editor, of which only this and a few members are left
// (camera/cameratuning.h). Nothing found sends CAMEVENT_EDITOR, which enters the state, or sets g_cameraEditorMode to 2 or 3.

// FUNCTION: 0x00168260
void CB3PlayerCameraStateEditor::OnMessage(int msg, int context, int a, int b)
{
    switch (msg) {
    case STATEMSG_LEAVE:
        return;
    case STATEMSG_UPDATE:
        if (g_cameraEditorMode == 2 || g_cameraEditorMode == 3)
            ((CB3PlayerCameraManager *)context)->m_camera.Update();
        return;
    case STATEMSG_ENTER:
        m_prevId = ((CState *)a)->m_id;
        return;
    }
}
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
