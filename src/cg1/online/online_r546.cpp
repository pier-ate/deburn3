// online_r546: the game's source file of row 546 of config/xcu/header_profiles.csv. Part of online_009.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
#include "core/consts/barrier.h"
#include "core/consts/moremaths.h"
#include "core/consts/unitscale.h"
#include "core/consts/oldnames.h"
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

// FUNCTION: 0x001be970
int CBuddyList::IsJoinable(const char *name, bool *joinable)
{
    BuddyT *buddy = BuddyApiFind(m_buddyApi, name);
    if (buddy == 0)
        return BUDDY_ERR_NOT_FOUND;
    *joinable = BuddyRosterIsJoinable(buddy) != 0;
    return 0;
}
