// Stand-ins for gamedata.cpp's callees and globals in other TUs.
#include <string.h>
#include "assets/idlist.h"
#include "frontend/menuflow.h"
#include "game/raceobj.h"
#include "game/racers.h"
#include "track/series.h"
#include "common/conv.h"

static void (*volatile g_fp)();
static volatile int g_s;

CRaceObj      g_race;
CFeLoader     g_feLoader;
CRaceState    g_raceState;
CIdList       g_trackList;
bool          g_752D32;
const char   *g_gamedataName = "Gamedata.bgd";
extern const int g_seriesPoints[8] = { 40, 6, 4, 3, 2, 1, 0 };
CSeriesInfo  *g_seriesInfo;
int           g_seriesTable[8];
CStateMachine *g_flowPtr;

// g_menuFlow (0x567170): only the CStateMachine part is used here; plain storage under the
// CMenuFlow symbol (its constructor and screens live in the front end).
__declspec(align(16)) char g_menuFlowStorage[0x4000];
#pragma comment(linker, "/ALTERNATENAME:?g_menuFlow@@3VCMenuFlow@@A=?g_menuFlowStorage@@3PADA")

void CStateMachine::Update() { g_fp(); }        // 0x15570

// 0x18E050: this=EAX, reason on the stack, ret 4.
void CRacer::Retire(int reason)
{
    CONV_STACK(reason);
    g_s = (int)this;
    g_fp();
    g_s = reason;
}

// The single-race task's slot 1 (0x29800) and an instance for its vtable.
class CSingleRace
{
public:
    virtual void Slot0();
    virtual void Slot1();
    virtual void Slot2();
    virtual void Slot3();
    virtual void Slot4();
    virtual void Slot5();
    virtual void Slot6();
    virtual void Slot7();
    int m_04;
};
void CSingleRace::Slot1() { g_fp(); }
CSingleRace g_singleRace;

// Address-taken in the game (see wave2-game-assets.md): stores through unknown pointers may change them.
CSeriesInfo **volatile g_seriesInfoAddr = &g_seriesInfo;
bool *volatile g_752D32Addr = &g_752D32;
