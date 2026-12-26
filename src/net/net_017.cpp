// Session-wide player queries and the "recently met players" list.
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
#include "core/consts/oldnames.h"
#include <string.h>
#include "net/netsession_min.h"

// Per-player race state reached through CNetPlayer +0x6F0.
struct CNetRaceState
{
    char pad[0x16d8];
    int  finished;              // +0x16D8
};

// True once every connected player has finished. Called from the race and results code
// (0x6A921, 0x88247, 0xE4E46, ...).
// FUNCTION: 0x000FEEE0
bool NetAllPlayersFinished()
{
    for (int i = 0; i < g_netSession.m_numPlayers; i++) {
        CNetPlayer *p = g_netSession.m_players[i];
        if (p && !p->m_dropped && !p->m_race->finished)
            return false;
    }
    return true;
}

// Most-recent-first list of player names met online (session +0x9970), 10 entries.
struct CRecentPlayers
{
    enum { MAX = 10, NAME_LEN = 16 };

    char          names[MAX][NAME_LEN];     // +0x00
    unsigned char count;                    // +0xA0

    void Add(const char *name);
};

// FUNCTION: 0x000FEF30
void CRecentPlayers::Add(const char *name)
{
    unsigned char i;
    for (i = 0; i < count; i++) {
        if (_stricmp(names[i], name) == 0)
            return;
    }
    if (count == MAX) {
        for (i = 0; i < count - 1; i++)
            strncpy(names[i], names[i + 1], NAME_LEN);
        count--;
    }
    strncpy(names[count], name, NAME_LEN);
    if (count < MAX)
        count++;
}
