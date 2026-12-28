// What a buddy is doing and whether he plays this game.
#include "core/consts/barrier.h"
#include "core/consts/moremaths.h"
#include "core/consts/unitscale.h"
#include <string.h>
#include "cg1/peerjoin.h"
#include "core/conv.h"

// FUNCTION: 0x001be940
int CBuddyList::GetPresence(const char *name, const char **presence)
{
    BuddyT *buddy = BuddyApiFind(m_buddyApi, name);
    if (buddy == 0)
        return BUDDY_ERR_NOT_FOUND;
    *presence = BuddyGetPresence(buddy);
    return 0;
}

// Despite its name: `joinable` says that he plays this title, not that his game can be joined.
// FUNCTION: 0x001be970
int CBuddyList::IsJoinable(const char *name, bool *joinable)
{
    BuddyT *buddy = BuddyApiFind(m_buddyApi, name);
    if (buddy == 0)
        return BUDDY_ERR_NOT_FOUND;
    *joinable = BuddyRosterIsSameProduct(buddy) != 0;
    return 0;
}
