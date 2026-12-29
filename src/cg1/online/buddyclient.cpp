// EA buddy client: buddy requests, messages and the roster sort. See include/cg1/buddyclient.h; its creation and login are in lobbyclient.cpp.
// The `event` of a callback is the number that BuddyApiEventCode (src/eaonline/buddyapi.cpp) makes of the reply's tag: 2 'addu' (a user
// was put on a list), 3 'delu' (taken off), 6 'user' (looked up), 7 'send' (a message was sent). 4 is tested below, but no tag gives it.
#include <stdio.h>
#include <string.h>
#include "cg1/buddyclient.h"

// FUNCTION: 0x001bdf00
void BuddySendCallback(BuddyApiRefT *ref, int event, int error, void *user)
{
    if (event == 7) {
        CBuddyClient *client = (CBuddyClient *)user;
        if (client->m_sendDone) {
            client->m_sendDone(error == 0, 0, BuddyTranslateError(error), client->m_sendUser);
            client->m_sendDone = NULL;
            client->m_sendUser = NULL;
        }
    }
}

// FUNCTION: 0x001bdf50
int CBuddyClient::FindUser(const char *name, BuddyDoneT done, void *user)
{
    m_findDone = done;
    m_findUser = user;
    return BuddyTranslateError(BuddyApiFindUser(m_ref, name, BuddyFindCallback, this));
}

// FUNCTION: 0x001bdf80
void BuddyFindCallback(BuddyApiRefT *ref, int event, int error, void *user)
{
    if (event == 6) {
        CBuddyClient *client = (CBuddyClient *)user;
        if (client->m_findDone) {
            client->m_findDone(error == 0, client->m_findUser);
            client->m_findDone = NULL;
            client->m_findUser = NULL;
        }
    }
}

// FUNCTION: 0x001bdfd0
void BuddyMuteCallback(BuddyApiRefT *ref, int event, int error, void *user)
{
    if (event == 2 || event == 4) {
        CBuddyClient *client = (CBuddyClient *)user;
        if (client->m_muteDone) {
            client->m_muteDone(error == 0, client->m_muteUser);
            client->m_muteDone = NULL;
            client->m_muteUser = NULL;
        }
    }
}

// FUNCTION: 0x001be020
void BuddyUnmuteCallback(BuddyApiRefT *ref, int event, int error, void *user)
{
    if (event == 3 || event == 4) {
        CBuddyClient *client = (CBuddyClient *)user;
        BuddyDoneT done = client->m_unmuteDone;
        if (done) {
            done(error == 0, (void *)done);
            client->m_unmuteDone = NULL;
        }
    }
}

// FUNCTION: 0x001be060
// Takes a player off the list of friends, unless he is muted or only in the roster (`temporary`).
int CBuddyClient::RemoveFriend(const char *name, BuddyDoneT done, void *user)
{
    m_removeDone = done;
    m_removeUser = user;
    bool muted;
    BuddyRosterT *entry = BuddyApiFind(m_ref, name);
    if (entry == NULL)
        muted = false;
    else
        muted = BuddyRosterIsMuted(entry) == 1;
    bool temporary;
    entry = BuddyApiFind(m_ref, name);
    if (entry == NULL)
        temporary = false;
    else
        temporary = BuddyRosterIsTemp(entry) == 1;
    if (!muted && !temporary)
        return BuddyTranslateError(BuddyApiRemoveFriend(m_ref, name, BuddyRemoveCallback, this));
    return ONLINEERROR_NOT_FOUND;
}

// Takes a player out of the roster who is only in the roster (`temporary`), not a friend.
// FUNCTION: 0x001be0f0
int CBuddyClient::RemoveBuddy(const char *name, BuddyDoneT done, void *user)
{
    m_removeDone = done;
    m_removeUser = user;
    bool temporary;
    BuddyRosterT *entry = BuddyApiFind(m_ref, name);
    if (entry) {
        bool *out = &temporary;        // IsTemp's body, inlined (the flag goes through memory)
        *out = BuddyRosterIsTemp(entry) == 1;
        if (temporary) {
            BuddyApiClearMarks(m_ref, name, 2);
            int result = BuddyTranslateError(BuddyApiRemove(m_ref, name));
            if (m_removeDone) {
                m_removeDone(result == 0, m_removeUser);
                m_removeDone = NULL;
                m_removeUser = NULL;
            }
            return result;
        }
    }
    return ONLINEERROR_NOT_FOUND;
}

// FUNCTION: 0x001be190
int CBuddyClient::Unmute(const char *name, BuddyDoneT done, void *user)
{
    m_removeDone = done;
    m_removeUser = user;
    bool muted;
    BuddyRosterT *entry = BuddyApiFind(m_ref, name);
    if (entry) {
        bool *out = &muted;         // IsMuted's body, inlined (the flag goes through memory)
        *out = BuddyRosterIsMuted(entry) == 1;
        if (muted)
            return BuddyTranslateError(BuddyApiUnmute(m_ref, name, BuddyRemoveCallback, this));
    }
    return ONLINEERROR_NOT_FOUND;
}

// FUNCTION: 0x001be1f0
void BuddyRemoveCallback(BuddyApiRefT *ref, int event, int error, void *user)
{
    if (event == 3) {
        CBuddyClient *client = (CBuddyClient *)user;
        if (client->m_removeDone) {
            client->m_removeDone(error == 0, client->m_removeUser);
            client->m_removeDone = NULL;
            client->m_removeUser = NULL;
        }
    }
}

// FUNCTION: 0x001be240
// A buddy's message: its body text and its date as "dd/mm/yyyy".
int CBuddyClient::GetMessage(const char *name, int index, char *text, char *date)
{
    BuddyRosterT *entry = BuddyApiFind(m_ref, name);
    if (entry == NULL)
        return ONLINEERROR_NOT_FOUND;
    BuddyRosterMsgT *msg = BuddyRosterGetMsg(entry, index, 1);
    if (msg == NULL)
        return ONLINEERROR_NOT_FOUND;
    int year, month, day, hour, minute, second;
    TagFieldGetDate(TagFieldFind(msg->m_text, "TIME"), &year, &month, &day, &hour, &minute,
                    &second, NetTimeZoneOffset());
    _snprintf(date, 11, "%02d/%02d/%04d", day, month, year);
    TagFieldGetString(TagFieldFind(msg->m_text, "BODY"), text, 200, "Not Present");
    BuddyRosterFreeMsg(entry, index);
    return 0;
}

// FUNCTION: 0x001be320
int CBuddyClient::IsTemp(const char *name, bool *out)
{
    BuddyRosterT *entry = BuddyApiFind(m_ref, name);
    if (entry == NULL) {
        *out = false;
        return ONLINEERROR_NOT_FOUND;
    }
    *out = BuddyRosterIsTemp(entry) == 1;
    return 0;
}

// FUNCTION: 0x001be360
int CBuddyClient::IsFriend(const char *name, bool *out)
{
    BuddyRosterT *entry = BuddyApiFind(m_ref, name);
    if (entry == NULL) {
        *out = false;
        return ONLINEERROR_NOT_FOUND;
    }
    *out = BuddyRosterIsFriend(entry) == 1;
    return 0;
}

// FUNCTION: 0x001be3a0
// EA buddy API error codes to the game's online error numbers.
int BuddyTranslateError(int code)
{
    switch (code) {
    case BUDDYMSG_NO_ERROR: return ONLINEERROR_NONE;
    case -1:    return 1;
    case -2:    return ONLINEERROR_USER_NAME;
    case -3:    return ONLINEERROR_PARAMETER;
    case -4:    return ONLINEERROR_NOT_CONNECTED;
    case -8:    return ONLINEERROR_NOT_FOUND;
    case -5:    return ONLINEERROR_NO_SLOTS;
    case -101:  return ONLINEERROR_PASSWORD;
    case -102:  return 8;
    case -103:  return 9;
    case -104:  return 10;
    case -105:  return 11;
    case -106:  return ONLINEERROR_NOT_AUTHORISED;
    case -107:  return ONLINEERROR_TIMEOUT;
    case -108:  return ONLINEERROR_CANCELLED;
    case -109:  return 15;
    case -110:  return ONLINEERROR_CANNOT_JOIN;
    default:    return ONLINEERROR_UNKNOWN;
    }
}

// FUNCTION: 0x001be4e0
// Any buddy with messages waiting (GetMessage removes the one it reads).
bool CBuddyClient::HasMessages()
{
    if (!m_connected)
        return false;
    int i = 0;
    for (BuddyRosterT *entry = BuddyApiGetRoster(m_ref, i); entry;
         entry = BuddyApiGetRoster(m_ref, ++i)) {
        if (BuddyRosterMsgCount(entry) > 0)
            return true;
    }
    return false;
}

// FUNCTION: 0x001be530
bool CBuddyClient::HasFriendRequests()
{
    if (!m_connected)
        return false;
    int i = 0;
    for (BuddyRosterT *entry = BuddyApiGetRoster(m_ref, i); entry;
         entry = BuddyApiGetRoster(m_ref, ++i)) {
        if (BuddyRosterAskedUs(entry) == 1)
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
    for (BuddyRosterT *entry = BuddyApiGetRoster(m_ref, i); entry;
         entry = BuddyApiGetRoster(m_ref, ++i)) {
        unsigned flags = BuddyRosterGetFlags(entry);
        if ((flags & 0x400000) && !(flags & 8))         // received (BUDDY_GAME_RECEIVED) and not accepted yet (_ACCEPTED)
            return true;
    }
    return false;
}

// FUNCTION: 0x001be5e0
int CBuddyClient::AskFriend(const char *name, BuddyDoneT done, void *user)
{
    m_askDone = done;
    m_askUser = user;
    return BuddyTranslateError(BuddyApiAskFriend(m_ref, name, BuddyAskFriendCallback, this));
}

// FUNCTION: 0x001be610
void BuddyAskFriendCallback(BuddyApiRefT *ref, int event, int error, void *user)
{
    CBuddyClient *client = (CBuddyClient *)user;
    if (client->m_askDone) {
        client->m_askDone(error == 0, client->m_askUser);
        client->m_askDone = NULL;
        client->m_askUser = NULL;
    }
}

// FUNCTION: 0x001be650
int CBuddyClient::InviteToGame(const char *name, BuddyDoneT done, void *user)
{
    m_respondDone = done;
    m_respondUser = user;
    return BuddyTranslateError(BuddyApiInviteToGame(m_ref, name, BuddyRespondCallback, this));
}

// Accepts a friend's invitation to a game; when he plays another title, joins him there (BuddyRosterJoinGame).
// FUNCTION: 0x001be680
int CBuddyClient::Accept(const char *name, BuddyDoneT done, void *user)
{
    BuddyRosterT *entry = BuddyApiFind(m_ref, name);
    if (entry == NULL)
        return ONLINEERROR_NOT_FOUND;
    m_respondDone = done;
    m_respondUser = user;
    BuddyApiRespond(m_ref, name, BUDDYANSWER_ACCEPT, BuddyRespondCallback, this);
    return BuddyTranslateError(BuddyRosterJoinGame(entry, 0, 0));
}

// FUNCTION: 0x001be6e0
int CBuddyClient::Decline(const char *name, BuddyDoneT done, void *user)
{
    m_respondDone = done;
    m_respondUser = user;
    return BuddyTranslateError(BuddyApiRespond(m_ref, name, BUDDYANSWER_REJECT, BuddyRespondCallback, this));
}

// FUNCTION: 0x001be710
int CBuddyClient::CancelInvite(const char *name, BuddyDoneT done, void *user)
{
    m_respondDone = done;
    m_respondUser = user;
    return BuddyTranslateError(BuddyApiRespond(m_ref, name, BUDDYANSWER_TAKE_BACK, BuddyRespondCallback, this));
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
