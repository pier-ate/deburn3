// esc685: stand-ins for the callees of CSlotCar::StartRaceCarCrashing 0x10DD20 that src/vehicle/crashprops.cpp's harness
// did not have while the body was an MVP-only draft.
#include "core/conv.h"
#include "game/gameobj.h"
#include "game/raceobj.h"
#include "render/water.h"

static void (*volatile g_e685fp)();
static int g_e685sink;

// 0x15510 CRandomGen::Next (this=EAX, result EAX).
int CRandomGen::Next() { g_e685sink = (int)this; g_e685fp(); return g_e685sink; }
// 0x17390 CB3Game::IsTeamCrashTwoPlayer (this=EAX).
// Real body (src/game/gameobj.cpp): a leaf that only touches EAX, so 0x10DD20 keeps `racer` in ECX over it (h16v).
extern char g_specialModeE685[4];
char g_specialModeE685[4];
bool CB3Game::IsTeamCrashTwoPlayer()
{
    if (current && (void *)current == (void *)g_specialModeE685)
        return true;
    return false;
}
// 0x40AE0 NormaliseLook (m on the stack, ret 4).
void __stdcall NormaliseLook(CMatrix *m) { CONV_STACK(m); g_e685sink = (int)m; g_e685fp(); }

// g_playerFlows 0x4CFB20 (2 x 0xC50; CB3PlayerCameraManager is polymorphic, so raw storage).
extern "C" char g_playerFlowsStorage[0x18A0];
char g_playerFlowsStorage[0x18A0];
#pragma comment(linker, "/alternatename:?g_playerFlows@@3PAUCB3PlayerCameraManager@@A=_g_playerFlowsStorage")
void *volatile harness_escape_esc685[] = { g_playerFlowsStorage };
