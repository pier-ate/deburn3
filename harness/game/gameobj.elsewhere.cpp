// (q33x) Globals that gameobj.cpp sets and other files define: they stood in gameobj.cpp until q33x, so its harness needs them here.
#include "game/raceobj.h"
#include "game/eventrequest.h"
#include "core/valuedb.h"
#include "render/eatrax.h"
#include "cg1/raceclock.h"
#include "input/options.h"

int g_language;
bool g_pal50Hz;
extern char g_eaTraxMem[];
char g_eaTraxMem[240];
CB3EATraxDisplay g_eaTraxDisplay;
CCarSlots g_carSlots;
int g_frameInterval;
float g_frameStep;
int g_netClock;
CValueDB *g_valueDB;
int g_frameCount;
int g_frameCountNext;
