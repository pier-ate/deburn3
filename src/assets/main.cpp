// The game's main() (0x156400), called by the start-up code at 0x1D27EF. The original file was probably main.cpp.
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
#include "net/netsession_min.h"         // g_netSession, CNetSession::Release (session shutdown)
#include "render/graphicsmgr.h"
#include "gamemodes/memorytable.h"

// main() sets the game object up (CB3Game::Init 0x15A60), loads what is always in memory while the screen shows a loading
// frame (LoadStep 0x15F10), and then runs Update (0x165F0) once per frame until something sets `quit`. All of these are in
// game/gameobj.cpp.

void __stdcall RenderLoadingFrame(float t);         // 0x0002F650 (radialblur.cpp)
extern "C" int RwCameraShowRaster(void *camera, void *dev, unsigned int flags); // 0x001D9420
void UnregisterScoreTuning();           // 0x00192320 (score.cpp)
void UnregisterBoostBarTuning();        // 0x0017A320
void UnregisterRumbleTuning();          // 0x000201A0

#define g_rwCamera IN_OBJECT(g_graphicsManager.m_fullView.camera, 0, void **)  // 0x004D64D8 (RwCamera *)

// The members of CB3Game (game/raceobj.h) that main() touches.
struct CRaceObjMainView
{
    char pad0[0x2E1D8];
    bool quit;                          // +0x2E1D8 (0x4D5378)
    char pad2E1D9[0x2E1FC - 0x2E1D9];
    int  textBankBuf;                       // +0x2E1FC (0x4D539C)
    int  headBankBuf;                       // +0x2E200 (0x4D53A0)
    char pad2E204[0x2E214 - 0x2E204];
    int  state;                         // +0x2E214 (0x4D53B4)
    int  mode;                          // +0x2E218 (0x4D53B8)
};

// FUNCTION: 0x00156400 _main
// ONLY-MATCHING: CONV_ALIGN_NEED() must stay, and must not become CONV_ALIGN_OBJ: that changes how many functions called from
// here get their arguments (0x1CA220, 0x1CE100, 0x1596B0, ...).
int main()
{
    CONV_ALIGN_NEED();
    _controlfp(_PC_24, _MCW_PC);
    _controlfp(_DN_FLUSH, _MCW_DN);
    // Direct3D's command buffer: 2 MB, handed to the graphics chip in pieces of 512 KB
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
    g_netSession.Release();
    g_soundMgr.Shutdown();
    g_memoryManager.m_globalText.busy = 2;
    race->textBankBuf = 0;
    race->headBankBuf = 0;
    race->mode = 2;
    race->state = 2;
    g_game.ShutdownRace();
    return 0;
}

// The event ids of the race types outside a series, a forward and a reversed one each; game/eventrecords.cpp reads them. They
// stand here because of their address only; which of the files between the audio and vehiclelist.cpp had them is not known.
extern char g_offlineEvents[14][9], g_onlineEvents[12][9];
char g_offlineEvents[14][9] = {         // 0x003EC978
    "OffSgRcF", "OffSgRcR", "OffLpElF", "OffLpElR", "OffBtRcF", "OffBtRcR", "OffRRgeF", "OffRRgeR", "OffBrLpF", "OffBrLpR",
    "OffSrvlF", "OffSrvlR", "OffCrshF", "OffCrshR",
};
char g_onlineEvents[12][9] = {          // 0x003EC9F8
    "OnSgRcF", "OnSgRcR", "OnSgRcF", "OnSgRcR", "OnSgRcF", "OnSgRcR", "OnSgRcF", "OnSgRcR", "OnSgRcF", "OnSgRcR", "OnSgRcF", "OnSgRcR",
};
