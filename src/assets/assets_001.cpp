// The program entry point (config/tu_split.csv tu 418, 0x156400-0x156510). Not asset code: 0x156400
// is main(), called by the XAPI start-up code at 0x1D27EF with three zero arguments.
// TODO(split): the file is probably main.cpp.
#include <float.h>
#include "game/raceobj.h"
#include "audio/soundmgr.h"
#include "core/vec2.h"
#include "core/conv.h"

// TODO(merge): these belong in the owners' headers (game/raceobj.h, net/netsession_min.h,
// render/, score/, input/). Declared here to keep main() self-contained.
struct CGameObjStartup
{
    void Init();                        // 0x00015A60 (this on the stack, ret 4; gameobj.cpp)
    bool LoadStep();                    // 0x00015F10 (this on the stack, ret 4): true when loaded
    void Update();                      // 0x000165F0 (this on the stack, ret 4): one frame
    void Shutdown();                    // 0x00016D00 (this=EDI)
};

struct CNetSessionShutdown
{
    void Shutdown();                    // 0x000FC9F0 (this=EDI)
};

void __stdcall RenderLoadingFrame(float t);         // 0x0002F650 (radialblur.cpp; ret 4)
extern "C" int RwCameraShowRaster(void *camera, void *dev, unsigned int flags); // 0x001D9420
void UnregisterScoreTuning();           // 0x00192320 (score.cpp)
void UnregisterBoostBarTuning();        // 0x0017A320
void UnregisterRumbleTuning();          // 0x000201A0

extern int   g_heapSize360A00;          // 0x00360A00
extern int   g_heapSize3609FC;          // 0x003609FC
extern bool  g_loadingFrameDrawn;       // 0x004D6B30
extern void *g_rwCamera;              // 0x004D64D8 (RwCamera *)
extern int   g_3F9CD4;                  // 0x003F9CD4
extern CNetSessionShutdown g_netSessionShutdown; // 0x00572980 (g_netSession)

// The race object fields main() touches. TODO(merge): CRaceObj members (game/raceobj.h).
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
// deleted CVec2 plus aligned-frame callees (the driver's Init/LoadStep/Update/RenderLoadingFrame stand-ins).
int main()
{
    CONV_ALIGN_OBJ();
    _controlfp(_PC_24, _MCW_PC);
    _controlfp(_DN_FLUSH, _MCW_DN);
    g_heapSize360A00 = 0x200000;
    g_heapSize3609FC = 0x80000;

    CGameObjStartup *game = (CGameObjStartup *)&g_race;
    CRaceObjMainView *race = (CRaceObjMainView *)&g_race;
    game->Init();
    while (!game->LoadStep()) {
        RenderLoadingFrame(-1.0f);
        g_loadingFrameDrawn = false;
        RwCameraShowRaster(g_rwCamera, 0, 1);
    }
    while (!race->quit)
        game->Update();

    UnregisterScoreTuning();
    UnregisterBoostBarTuning();
    UnregisterRumbleTuning();
    g_netSessionShutdown.Shutdown();
    g_soundMgr.Shutdown();
    g_3F9CD4 = 2;
    race->m_2E1FC = 0;
    race->m_2E200 = 0;
    race->mode = 2;
    race->state = 2;
    ((CGameObjStartup *)&g_race)->Shutdown();
    return 0;
}
