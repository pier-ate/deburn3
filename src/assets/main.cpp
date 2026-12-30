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
#include "game/b3game.h"
#include "audio/soundmgr.h"
#include "core/vec2.h"
#include "core/conv.h"
#include "net/netsession.h"             // g_netSession, CNetSession::Release (session shutdown)
#include "render/graphicsmgr.h"
#include "gamemodes/memorymanagerxbox.h"

// main() sets the game object up (CB3Game::Init 0x15A60), loads what is always in memory while the screen shows a loading
// frame (LoadStep 0x15F10), and then runs Update (0x165F0) once per frame until something sets `quit`. All of these are in
// game/gameobj.cpp. Only three menu states set `quit` (frontend/flow/connect.cpp, signin.cpp and yesno.cpp); normally the
// player just switches the console off.

void __stdcall RenderLoadingFrame(float t);         // 0x0002F650 (render/viewsetup.cpp)
extern "C" int RwCameraShowRaster(void *camera, void *dev, unsigned int flags); // 0x001D9420
void UnregisterScoreTuning();           // 0x00192320 (score.cpp)
void UnregisterBoostBarTuning();        // 0x0017A320
void UnregisterRumbleTuning();          // 0x000201A0

#define g_rwCamera IN_OBJECT(g_graphicsManager.m_fullView.camera, 0, void **)  // 0x004D64D8 (RwCamera *)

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
    game->Init();
    while (!game->LoadStep()) {
        RenderLoadingFrame(-1.0f);
        g_graphicsManager.m_feClearedFlag = false;
        RwCameraShowRaster(g_rwCamera, 0, 1);
    }
    while (!game->quit)
        game->Update();

    UnregisterScoreTuning();
    UnregisterBoostBarTuning();
    UnregisterRumbleTuning();
    g_netSession.Release();
    g_soundMgr.Shutdown();
    g_memoryManager.m_globalText.busy = 2;
    game->textBankBuf = 0;
    game->headBankBuf = 0;
    game->mode = 2;                     // the end of the program, not one of GAMESTATE_: no Update comes any more to read them
    game->state = 2;
    g_game.ShutDownGame();
    return 0;
}

// The event ids of the race types outside a series, a forward and a reversed one each; the online ones are the single race's for all six
// types. game/eventrecords.cpp only reads the forward ones, and online only the first. They stand here because of their
// address only; which of the files between the audio and vehiclelist.cpp had them is not known.
extern char g_offlineEvents[14][9], g_onlineEvents[12][9];
char g_offlineEvents[14][9] = {         // 0x003EC978
    "OffSgRcF", "OffSgRcR", "OffLpElF", "OffLpElR", "OffBtRcF", "OffBtRcR", "OffRRgeF", "OffRRgeR", "OffBrLpF", "OffBrLpR",
    "OffSrvlF", "OffSrvlR", "OffCrshF", "OffCrshR",
};
char g_onlineEvents[12][9] = {          // 0x003EC9F8
    "OnSgRcF", "OnSgRcR", "OnSgRcF", "OnSgRcR", "OnSgRcF", "OnSgRcR", "OnSgRcF", "OnSgRcR", "OnSgRcF", "OnSgRcR", "OnSgRcF", "OnSgRcR",
};
