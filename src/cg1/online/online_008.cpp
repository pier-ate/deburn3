// EA buddy client: buddy requests, messages and the roster sort (config/tu_split.csv tu 540,
// 0x1BDF00-0x1BE940). See include/cg1/buddyclient.h; the creation/login half is online_007.
#include <stdio.h>
#include <string.h>
#include "cg1/buddyclient.h"

// FUNCTION: 0x001bdf00
void BuddyErrorCallback(BuddyApiRefT *ref, int event, int error, void *user)
{
    if (event == 7) {
        CBuddyClient *client = (CBuddyClient *)user;
        if (client->m_110Done) {
            client->m_110Done(error == 0, 0, BuddyTranslateError(error), client->m_110User);
            client->m_110Done = NULL;
            client->m_110User = NULL;
        }
    }
}

// FUNCTION: 0x001bdf50
int CBuddyClient::AddBuddy(const char *name, BuddyDoneT done, void *user)
{
    m_addDone = done;
    m_addUser = user;
    return BuddyTranslateError(BuddyApiAdd(m_ref, name, BuddyAddCallback, this));
}

// FUNCTION: 0x001bdf80
void BuddyAddCallback(BuddyApiRefT *ref, int event, int error, void *user)
{
    if (event == 6) {
        CBuddyClient *client = (CBuddyClient *)user;
        if (client->m_addDone) {
            client->m_addDone(error == 0, client->m_addUser);
            client->m_addDone = NULL;
            client->m_addUser = NULL;
        }
    }
}

// FUNCTION: 0x001bdfd0
void BuddyF0Callback(BuddyApiRefT *ref, int event, int error, void *user)
{
    if (event == 2 || event == 4) {
        CBuddyClient *client = (CBuddyClient *)user;
        if (client->m_F0Done) {
            client->m_F0Done(error == 0, client->m_F0User);
            client->m_F0Done = NULL;
            client->m_F0User = NULL;
        }
    }
}

// FUNCTION: 0x001be020
void BuddyF8Callback(BuddyApiRefT *ref, int event, int error, void *user)
{
    if (event == 3 || event == 4) {
        CBuddyClient *client = (CBuddyClient *)user;
        BuddyDoneT done = client->m_F8Done;
        if (done) {
            done(error == 0, (void *)done);
            client->m_F8Done = NULL;
        }
    }
}

// FUNCTION: 0x001be060
// Invites a buddy into the game, unless they are already in one or already invited.
int CBuddyClient::Invite(const char *name, BuddyDoneT done, void *user)
{
    m_inviteDone = done;
    m_inviteUser = user;
    bool online;
    BuddyRosterT *entry = BuddyApiFind(m_ref, (int)name);
    if (entry == NULL)
        online = false;
    else
        online = BuddyRosterFlag(entry) == 1;
    bool inGame;
    entry = BuddyApiFind(m_ref, (int)name);
    if (entry == NULL)
        inGame = false;
    else
        inGame = BuddyRosterIsInGame(entry) == 1;
    if (!online && !inGame)
        return BuddyTranslateError(BuddyApiInvite(m_ref, name, BuddyInviteCallback, this));
    return 5;
}

// FUNCTION: 0x001be0f0
int CBuddyClient::RemoveBuddy(const char *name, BuddyDoneT done, void *user)
{
    m_inviteDone = done;
    m_inviteUser = user;
    bool inGame;
    BuddyRosterT *entry = BuddyApiFind(m_ref, (int)name);
    if (entry) {
        bool *out = &inGame;        // IsInGame's body, inlined (the flag goes through memory)
        *out = BuddyRosterIsInGame(entry) == 1;
        if (inGame) {
            BuddyApiSetFlags(m_ref, name, 2);
            int result = BuddyTranslateError(BuddyApiRemove(m_ref, name));
            if (m_inviteDone) {
                m_inviteDone(result == 0, m_inviteUser);
                m_inviteDone = NULL;
                m_inviteUser = NULL;
            }
            return result;
        }
    }
    return 5;
}

// FUNCTION: 0x001be190
int CBuddyClient::Uninvite(const char *name, BuddyDoneT done, void *user)
{
    m_inviteDone = done;
    m_inviteUser = user;
    bool online;
    BuddyRosterT *entry = BuddyApiFind(m_ref, (int)name);
    if (entry) {
        bool *out = &online;        // GetBuddyFlag's body, inlined (the flag goes through memory)
        *out = BuddyRosterFlag(entry) == 1;
        if (online)
            return BuddyTranslateError(BuddyApiUninvite(m_ref, name, BuddyInviteCallback, this));
    }
    return 5;
}

// FUNCTION: 0x001be1f0
void BuddyInviteCallback(BuddyApiRefT *ref, int event, int error, void *user)
{
    if (event == 3) {
        CBuddyClient *client = (CBuddyClient *)user;
        if (client->m_inviteDone) {
            client->m_inviteDone(error == 0, client->m_inviteUser);
            client->m_inviteDone = NULL;
            client->m_inviteUser = NULL;
        }
    }
}

// FUNCTION: 0x001be240
// A buddy's message: its body text and its date as "dd/mm/yyyy".
int CBuddyClient::GetMessage(const char *name, int index, char *text, char *date)
{
    BuddyRosterT *entry = BuddyApiFind(m_ref, (int)name);
    if (entry == NULL)
        return 5;
    BuddyRosterMsgT *msg = BuddyRosterGetMsg(entry, index, 1);
    if (msg == NULL)
        return 5;
    int year, month, day, hour, minute, second;
    TagFieldGetDate(TagFieldFind(msg->m_text, "TIME"), &year, &month, &day, &hour, &minute,
                    &second, NetTime());
    _snprintf(date, 11, "%02d/%02d/%04d", day, month, year);
    TagFieldGetString(TagFieldFind(msg->m_text, "BODY"), text, 200, "Not Present");
    BuddyRosterFreeMsg(entry, index);
    return 0;
}

// FUNCTION: 0x001be320
int CBuddyClient::IsInGame(const char *name, bool *out)
{
    BuddyRosterT *entry = BuddyApiFind(m_ref, (int)name);
    if (entry == NULL) {
        *out = false;
        return 5;
    }
    *out = BuddyRosterIsInGame(entry) == 1;
    return 0;
}

// FUNCTION: 0x001be360
int CBuddyClient::IsPending(const char *name, bool *out)
{
    BuddyRosterT *entry = BuddyApiFind(m_ref, (int)name);
    if (entry == NULL) {
        *out = false;
        return 5;
    }
    *out = BuddyRosterIsPending(entry) == 1;
    return 0;
}

// FUNCTION: 0x001be3a0
// EA buddy API error codes to the game's online error numbers.
int BuddyTranslateError(int code)
{
    switch (code) {
    case 0:     return 0;
    case -1:    return 1;
    case -2:    return 2;
    case -3:    return 3;
    case -4:    return 4;
    case -8:    return 5;
    case -5:    return 6;
    case -101:  return 7;
    case -102:  return 8;
    case -103:  return 9;
    case -104:  return 10;
    case -105:  return 11;
    case -106:  return 12;
    case -107:  return 13;
    case -108:  return 14;
    case -109:  return 15;
    case -110:  return 18;
    default:    return 17;
    }
}

// FUNCTION: 0x001be4e0
// Any buddy with unread messages.
bool CBuddyClient::HasMessages()
{
    if (!m_connected)
        return false;
    int i = 0;
    for (BuddyRosterT *entry = BuddyApiFindName(m_ref, (const char *)i); entry;
         entry = BuddyApiFindName(m_ref, (const char *)++i)) {
        if (BuddyRosterMsgCount(entry) > 0)
            return true;
    }
    return false;
}

// FUNCTION: 0x001be530
bool CBuddyClient::HasInvites()
{
    if (!m_connected)
        return false;
    int i = 0;
    for (BuddyRosterT *entry = BuddyApiFindName(m_ref, (const char *)i); entry;
         entry = BuddyApiFindName(m_ref, (const char *)++i)) {
        if (BuddyRosterIsInvited(entry) == 1)
            return true;
    }
    return false;
}

// FUNCTION: 0x001be580
bool CBuddyClient::HasGameInvites()
{
    if (!m_connected)
        return false;
    int i = 0;
    for (BuddyRosterT *entry = BuddyApiFindName(m_ref, (const char *)i); entry;
         entry = BuddyApiFindName(m_ref, (const char *)++i)) {
        unsigned flags = BuddyRosterGetFlags(entry);
        if ((flags & 0x400000) && !(flags & 8))
            return true;
    }
    return false;
}

// FUNCTION: 0x001be5e0
int CBuddyClient::Block(const char *name, BuddyDoneT done, void *user)
{
    m_blockDone = done;
    m_blockUser = user;
    return BuddyTranslateError(BuddyApiBlock(m_ref, name, BuddyBlockCallback, this));
}

// FUNCTION: 0x001be610
void BuddyBlockCallback(BuddyApiRefT *ref, int event, int error, void *user)
{
    CBuddyClient *client = (CBuddyClient *)user;
    if (client->m_blockDone) {
        client->m_blockDone(error == 0, client->m_blockUser);
        client->m_blockDone = NULL;
        client->m_blockUser = NULL;
    }
}

// FUNCTION: 0x001be650
int CBuddyClient::SendAction(const char *name, BuddyDoneT done, void *user)
{
    m_respondDone = done;
    m_respondUser = user;
    return BuddyTranslateError(BuddyApiSendAction(m_ref, name, BuddyRespondCallback, this));
}

// FUNCTION: 0x001be680
int CBuddyClient::Accept(const char *name, BuddyDoneT done, void *user)
{
    BuddyRosterT *entry = BuddyApiFind(m_ref, (int)name);
    if (entry == NULL)
        return 5;
    m_respondDone = done;
    m_respondUser = user;
    BuddyApiRespond(m_ref, name, 0, BuddyRespondCallback, this);
    return BuddyTranslateError(BuddyRosterSend(entry, 0, 0));
}

// FUNCTION: 0x001be6e0
int CBuddyClient::Decline(const char *name, BuddyDoneT done, void *user)
{
    m_respondDone = done;
    m_respondUser = user;
    return BuddyTranslateError(BuddyApiRespond(m_ref, name, 1, BuddyRespondCallback, this));
}

// FUNCTION: 0x001be710
int CBuddyClient::Ignore(const char *name, BuddyDoneT done, void *user)
{
    m_respondDone = done;
    m_respondUser = user;
    return BuddyTranslateError(BuddyApiRespond(m_ref, name, 2, BuddyRespondCallback, this));
}

// FUNCTION: 0x001be740
void BuddyRespondCallback(BuddyApiRefT *ref, int event, int error, void *user)
{
    CBuddyClient *client = (CBuddyClient *)user;
    if (client->m_respondDone) {
        client->m_respondDone(error == 0, client->m_respondUser);
        client->m_respondDone = NULL;
        client->m_respondUser = NULL;
    }
}

// FUNCTION: 0x001be780  (NONMATCHING: the game spills aOffline/bOffline into the dead `ref`/`a` argument slots)
// Roster order: online buddies first, then pending, blocked, those with a state, the rest, and
// invited/in-game ones last; ties by name.
int BuddyCompareEntries(BuddyApiRefT *ref, void *user, const char *a, const char *b)
{
    BuddyRosterT *ea = BuddyApiFind(ref, (int)a);
    BuddyRosterT *eb = BuddyApiFind(ref, (int)b);
    if (ea == NULL)
        return -1;
    if (eb == NULL)
        return 1;

    bool aOnline  = BuddyRosterFlag(ea) == 1;
    bool aOffline = BuddyRosterState(ea) == 0;
    bool aInvited = BuddyRosterIsInvited(ea) == 1;
    bool aBlocked = BuddyRosterIsBlocked(ea) == 1;
    bool aInGame  = BuddyRosterIsInGame(ea) == 1;
    bool bOnline  = BuddyRosterFlag(eb) == 1;
    bool bOffline = BuddyRosterState(eb) == 0;
    bool bInvited = BuddyRosterIsInvited(eb) == 1;
    bool bBlocked = BuddyRosterIsBlocked(eb) == 1;
    bool bInGame  = BuddyRosterIsInGame(eb) == 1;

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
