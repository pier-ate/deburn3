// What a buddy is doing and whether he plays this game.
#include "core/consts/barrier.h"
#include "core/consts/moremaths.h"
#include "core/consts/unitscale.h"
#include <string.h>
#include "cg1/buddyclient.h"
#include "core/conv.h"

// FUNCTION: 0x001be940
int CBuddyClient::GetPresence(const char *name, const char **presence)
{
    BuddyRosterT *buddy = BuddyApiFind(m_ref, name);
    if (buddy == 0)
        return ONLINEERROR_NOT_FOUND;
    *presence = BuddyGetPresence(buddy);
    return 0;
}

// `joinable` says that the friend plays this title, not that his game can be joined.
// FUNCTION: 0x001be970
int CBuddyClient::PlaysSameGame(const char *name, bool *joinable)
{
    BuddyRosterT *buddy = BuddyApiFind(m_ref, name);
    if (buddy == 0)
        return ONLINEERROR_NOT_FOUND;
    *joinable = BuddyRosterIsSameProduct(buddy) != 0;
    return 0;
}
