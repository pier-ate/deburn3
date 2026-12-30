// Stand-ins for championshipchallenge.cpp's callees and globals in other TUs.
#include "core/inobject.h"
#include <string.h>
#include "assets/idlist.h"
#include "frontend/menuflow.h"
#include "game/b3game.h"
#include "game/racers.h"
#include "track/series.h"
#include "common/conv.h"

static void (*volatile g_fp)();
static volatile int g_s;

CB3Game      g_game;
#define g_replayRunning IN_OBJECT(g_world, 0x144332, bool *)  // 0x00752D32
const char   *g_gameDataFile = "Gamedata.bgd";
extern const int g_seriesPointTab[6] = { 6, 4, 3, 2, 1, 0 };
CStateMachine *g_flowPtr;

// g_menuFlow (0x567170): only the CStateMachine part is used here; plain storage under the
// CB3MenuFlowFSM symbol (its constructor and screens live in the front end).
__declspec(align(16)) char g_menuFlowStorage[0x4000];
#pragma comment(linker, "/ALTERNATENAME:?g_menuFlow@@3VCB3MenuFlowFSM@@A=?g_menuFlowStorage@@3PADA")

void CStateMachine::Update() { g_fp(); }        // 0x15570

// 0x18E050: this=EAX, reason on the stack, ret 4.
void CRacer::Retire(int reason)
{
    CONV_STACK(reason);
    g_s = (int)this;
    g_fp();
    g_s = reason;
}

// An instance of the single-race task for its vtable.
#include "track/racetasks.h"
CB3SingleChallenge g_singleRace;

// Address-taken in the game (docs/RULES.md "Aliasing and escape"): stores through unknown pointers may change them.
CChallengeInfo **volatile g_seriesInfoAddr = &g_seriesInfo;
bool *volatile g_752D32Addr = &g_replayRunning;
