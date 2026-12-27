// Session vote count (provisional; config/tu_split.csv tu 360, 0xFEE80-0xFEEE0, .CRT$XCU segment
// 341; header blocks H1 H2 H3 H5 H4 H6 H7).
// (q37x) All code reads this file's copy of the header's pi/2 (0x0039A25C): its name for the other files.
#define krHalfPi g_k39A25C
extern const float g_k39A25C;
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
#include "core/consts/distances.h"
#include "core/consts/layout.h"
#include "core/consts/highlightfade.h"
#include "net/netsession_min.h"

// The file's own constants, in the game's order (row 355 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krPacketSmall = 5.0f;                                       // no reader found
extern const float g_k39A34C = 10240.0f;                 // 0x0039A34C

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants355(float r) { return r * krPacketSmall; }

static int s_flaggedPlayers;            // 0x0047892C
static int s_players;                   // 0x00478930


// FUNCTION: 0x000fee80
bool CountPlayer(void *ctx, int a, int b, int c, int d, unsigned flags)     // not static: the final link's /ORDER needs the name, LNK4037
{
    if (flags & 2)
        s_flaggedPlayers++;
    s_players++;
    return true;
}

// FUNCTION: 0x000feea0
// True while fewer than half of the players have flag bit 1 set.
bool FewerThanHalfFlagged(void *ctx, int id)
{
    s_flaggedPlayers = 0;
    s_players = 0;
    g_netSession.m_lobby.QueryPlayers(0, id, 0, 100, CountPlayer, ctx);
    if (s_flaggedPlayers < s_players / 2)
        return true;
    return false;
}
