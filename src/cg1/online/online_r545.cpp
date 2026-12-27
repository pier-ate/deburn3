// online_r545: the game's source file of row 545 of config/xcu/header_profiles.csv. Part of online_008.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
// (q37x) All code reads this file's copy of the header's 25 (0x003A795C): its name for the other files.
#define krTwentyFive g_k3A795C
extern const float g_k3A795C;
#include "core/consts/barrier.h"

const float krTickRange = 4294967300.0f;                                // 2^32: the high half of a 64-bit number as a float

#include "core/consts/moremaths.h"
#include "core/consts/unitscale.h"

extern const float g_k3A7950 = 20.0f;                    // 0x003A7950
const float krLinkMinimum = 1.0f;                                       // no reader found
const float krLinkTries   = 3.0f;                                       // no reader found

#include "core/consts/twentyfive.h"

// The file's own constants, in the game's order (row 545 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krLinkWait    = 3.0f;                                       // no reader found

extern const float g_k3A7964 = 30.0f;                    // 0x003A7964
// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants545(float r) { return r * krTickRange + r * krLinkMinimum + r * krLinkTries + r * krLinkWait; }

#include <stdio.h>
#include <string.h>
#include "cg1/buddyclient.h"


// FUNCTION: 0x001be780
// Roster order: online buddies first, then pending, blocked, those with a state, the rest, and
// invited/in-game ones last; ties by name.
int BuddyCompareEntries(BuddyApiRefT *ref, void *user, const char *a, const char *b)
{
    const char *a_0 = a;
    BuddyRosterT *ea;
    BuddyApiRefT *ref_0 = ref;
    ea = BuddyApiFind(ref_0, a_0);
    BuddyRosterT *eb = BuddyApiFind(ref, b);
    if (ea == NULL)
        return -1;
    if (eb == NULL)
        return 1;
    bool aOnline = BuddyRosterIsMuted(ea) == 1;
    bool aOffline = BuddyRosterState(ea) == 0;
    bool aInvited = BuddyRosterAskedUs(ea) == 1;
    bool aBlocked = BuddyRosterIsAsked(ea) == 1;
    bool aInGame = BuddyRosterIsTemp(ea) == 1;
    bool bOnline = BuddyRosterIsMuted(eb) == 1;
    bool bOffline = BuddyRosterState(eb) == 0;
    bool bInvited = BuddyRosterAskedUs(eb) == 1;
    bool bBlocked = BuddyRosterIsAsked(eb) == 1;
    bool bInGame = BuddyRosterIsTemp(eb) == 1;
    int rankA;
    if (aOnline)
        rankA = 1;
    else if (aInvited || aInGame)
        rankA = 5;
    else if (aBlocked)
        rankA = 2;
    else
        rankA = aOffline ? 3 : 4;
    int rankB;
    if (bOnline)
        rankB = 1;
    else if (bInvited || bInGame)
        rankB = 5;
    else if (bBlocked)
        rankB = 2;
    else
        rankB = bOffline ? 3 : 4;
    if (rankA == rankB) {
        if (!aOnline) {
            if (!aOffline) {
                if (bOffline)
                    return -1;
            } else if (!bOffline) {
                return 1;
            }
        }
        return _stricmp(a, b);
    }
    return rankB - rankA;
}
