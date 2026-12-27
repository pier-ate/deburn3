// The program entry point (config/tu_split.csv tu 418, 0x156400-0x156510). Not asset code: 0x156400
// is main(), called by the XAPI start-up code at 0x1D27EF with three zero arguments.
// TODO(split): the file is probably main.cpp.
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
#include <float.h>
#include <xtl.h>                        // Direct3D_SetPushBufferSize
#include "game/raceobj.h"
#include "audio/soundmgr.h"
#include "core/vec2.h"
#include "core/conv.h"
#include "net/netsession_min.h"         // g_netSession, CNetSession::Func_FC9F0 (session shutdown)
#include "render/graphicsmgr.h"
#include "gamemodes/statustable_aae48.h"

// TODO(merge): these belong in the owners' headers (render/, score/, input/).
// main() drives g_game through CB3Game::Init (0x15A60), LoadStep (0x15F10), Update (0x165F0)
// and ShutdownRace (0x16D00); esc54 replaced the CGameObjStartup/CNetSessionShutdown views.

void __stdcall RenderLoadingFrame(float t);         // 0x0002F650 (radialblur.cpp; ret 4)
extern "C" int RwCameraShowRaster(void *camera, void *dev, unsigned int flags); // 0x001D9420
void UnregisterScoreTuning();           // 0x00192320 (score.cpp)
void UnregisterBoostBarTuning();        // 0x0017A320
void UnregisterRumbleTuning();          // 0x000201A0

#define g_rwCamera IN_OBJECT(g_graphicsManager.m_rwCamera, 0, void **)  // 0x004D64D8 (RwCamera *)

// The race object fields main() touches. TODO(merge): CB3Game members (game/raceobj.h).
struct CRaceObjMainView
{
    char pad0[0x2E1D8];
    bool quit;                          // +0x2E1D8 (0x4D5378)
    char pad2E1D9[0x2E1FC - 0x2E1D9];
    int  m_2E1FC;                       // +0x2E1FC (0x4D539C)
    int  m_2E200;                       // +0x2E200 (0x4D53A0)
    char pad2E204[0x2E214 - 0x2E204];
    int  state;                         // +0x2E214 (0x4D53B4)
    int  mode;                          // +0x2E218 (0x4D53B8)
};

// FUNCTION: 0x00156400 _main
// The `push ebp; and esp,-8` frame with no local: main is a stack-alignment provider (esc34, R7b): its own
// deleted double plus aligned-frame callees (the driver's Init/LoadStep/Update/RenderLoadingFrame stand-ins).
// Not CONV_ALIGN_OBJ (a deleted CVec2): an 8-aligned object here takes EBX away as a parameter register from
// every function below main (esc57: 0x1CA220, 0x1CE100, 0x1596B0, ... got their EBX param on the stack).
int main()
{
    CONV_ALIGN_NEED();
    _controlfp(_PC_24, _MCW_PC);
    _controlfp(_DN_FLUSH, _MCW_DN);
    // (b4x) d3d8ltcg's body expands here: CDevice::m_PushBufferSize 0x360A00 and m_PushSegmentSize 0x3609FC
    Direct3D_SetPushBufferSize(0x200000, 0x80000);

    CB3Game *game = &g_game;
    CRaceObjMainView *race = (CRaceObjMainView *)&g_game;
    game->Init();
    while (!game->LoadStep()) {
        RenderLoadingFrame(-1.0f);
        g_graphicsManager.m_feClearedFlag = false;
        RwCameraShowRaster(g_rwCamera, 0, 1);
    }
    while (!race->quit)
        game->Update();

    UnregisterScoreTuning();
    UnregisterBoostBarTuning();
    UnregisterRumbleTuning();
    g_netSession.Func_FC9F0();
    g_soundMgr.Shutdown();
    g_statusTable.m_rec014.busy = 2;
    race->m_2E1FC = 0;
    race->m_2E200 = 0;
    race->mode = 2;
    race->state = 2;
    g_game.ShutdownRace();
    return 0;
}

// The event ids of the race types outside a series, a forward and a reversed one each; game/eventrecords.cpp reads them. dp1: here by their address only,
// which says that they belong to a file of rows 411-415: between the audio of row 410 and the first path of the navigation screen, which LTCG lays out
// in front of everything vehiclelist.cpp (row 416, whose table holds its address) defines.
extern char g_offlineEvents[14][9], g_onlineEvents[12][9];
char g_offlineEvents[14][9] = {         // 0x003EC978
    "OffSgRcF", "OffSgRcR", "OffLpElF", "OffLpElR", "OffBtRcF", "OffBtRcR", "OffRRgeF", "OffRRgeR", "OffBrLpF", "OffBrLpR",
    "OffSrvlF", "OffSrvlR", "OffCrshF", "OffCrshR",
};
char g_onlineEvents[12][9] = {          // 0x003EC9F8
    "OnSgRcF", "OnSgRcR", "OnSgRcF", "OnSgRcR", "OnSgRcF", "OnSgRcR", "OnSgRcF", "OnSgRcR", "OnSgRcF", "OnSgRcR", "OnSgRcF", "OnSgRcR",
};
