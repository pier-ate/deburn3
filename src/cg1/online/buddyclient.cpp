// EA buddy client: creation and login, buddy requests, messages and the roster sort. See include/cg1/buddyclient.h.
// The `event` of a callback is the number that BuddyApiEventCode (src/eaonline/buddyapi.cpp) makes of the reply's tag: 2 'addu' (a user
// was put on a list), 3 'delu' (taken off), 6 'user' (looked up), 7 'send' (a message was sent). 4 is tested below, but no tag gives it.
#include <stdio.h>
#include <string.h>
#include "cg1/buddyclient.h"

// The file's own constants, in the game's order.
extern const char kBuddyResource[] = "/XBL/BURNOUT-CONSOLE-2005";       // 0x003A78D4
extern const char *const g_buddyLocales[12] = {          // 0x003A78F0
    "en", "en", "ja", "de", "fr", "es", "it", "ko", "en", "pt", "nl", "sv",
};

// Must not be `static`: the linker places them by name.
void BuddyMsgCallback(BuddyApiRefT *ref, BuddyMsgT *msg, void *user);
void BuddyAdminMessage(BuddyMsgT *msg);
void BuddyStateCallback(BuddyApiRefT *ref, int unused, int event, void *user);
void BuddyEventCallback(BuddyApiRefT *ref, int a, int b, void *user);

// FUNCTION: 0x001bd9d0
bool CBuddyClient::Reset()
{
    m_statusSameGame[0]  = 0;
    m_statusOtherGame[0] = 0;
    m_statusLanguage[0]  = 0;
    m_changed = false;
    m_busy   = false;
    m_findToMutePairs[0] = 0;
    m_findToMutePairs[1] = 0;
    m_findToMutePairs[2] = 0;
    m_findToMutePairs[3] = 0;
    m_findToMutePairs[4] = 0;
    m_findToMutePairs[5] = 0;
    m_unusedPair[0] = 0;
    m_unusedPair[1] = 0;
    m_sendPair[0] = 0;
    m_sendPair[1] = 0;
    m_state = BUDDYSTATE_OFFLINE;
    m_error = 0;
    return true;
}

// FUNCTION: 0x001bda40
void CBuddyClient::SetStatusTexts(const char *sameGame, const char *otherGame, const char *locale)
{
    strncpy(m_statusSameGame, sameGame, sizeof(m_statusSameGame));
    strncpy(m_statusOtherGame, otherGame, sizeof(m_statusOtherGame));
    strncpy(m_statusLanguage, locale, sizeof(m_statusLanguage));
}

// FUNCTION: 0x001bda80
bool CBuddyClient::Create(const char *sameGame, const char *otherGame, const char *locale, int language)
{
    if (m_created == true)
        return true;

    Reset();
    m_connected = false;
    m_created   = true;
    m_language  = language;
    strncpy(m_statusSameGame, sameGame, sizeof(m_statusSameGame));
    strncpy(m_statusOtherGame, otherGame, sizeof(m_statusOtherGame));
    strncpy(m_statusLanguage, locale, sizeof(m_statusLanguage));

    m_ref = BuddyApiCreate("Burnout3", "1.0");
    BuddyApiSetDebug(m_ref, 0, NullFunction);
    BuddyApiSetStateCallback(m_ref, BuddyStateCallback, this);
    BuddyApiSetMsgCallback(m_ref, BuddyMsgCallback, this);
    BuddyApiSetEventCallback(m_ref, BuddyEventCallback, this);
    BuddyApiSetRosterCallback(m_ref, NullFunction, this);
    BuddyApiSetSort(m_ref, BuddyCompareEntries);
    return true;
}

// FUNCTION: 0x001bdb70
void CBuddyClient::Destroy()
{
    if (m_created) {
        if (m_connected) {
            BuddyApiDisconnect(m_ref);
            BuddyApiFlush(m_ref);
        }
        BuddyApiRefT *ref = m_ref;
        m_created   = false;
        m_busy      = false;
        m_connected = false;
        BuddyApiDestroy(ref);
        m_ref = 0;
    }
}

// FUNCTION: 0x001bdbd0
int CBuddyClient::Connect(const char *account, const char *persona, int addr, int port)
{
    char name[0x80];

    if (m_connected)
        return 0;
    if (persona[0] == 0)
        _snprintf(name, sizeof(name), "%s", account);
    else
        _snprintf(name, sizeof(name), "%s:%s", account, persona);

    m_busy = true;
    BuddyApiSetProduct(m_ref, "BURNOUT3", 'brn5', g_buddyLocales[m_language]);
    return BuddyTranslateError(BuddyApiConnect(m_ref, addr, port, name, kBuddyResource));
}

// FUNCTION: 0x001bdc90
int CBuddyClient::GetBuddyName(int index, char *out)
{
    BuddyRosterT *entry = BuddyApiGetRoster(m_ref, index);
    if (entry == 0)
        return ONLINEERROR_NOT_FOUND;
    strncpy(out, BuddyRosterName(entry), 0x10);
    return 0;
}

// FUNCTION: 0x001bdcd0
int CBuddyClient::GetBuddyState(const char *name, int *out)
{
    BuddyRosterT *entry = BuddyApiFind(m_ref, name);
    if (entry != 0) {
        switch (BuddyRosterState(entry)) {
        case BUDDYSTATE_OFFLINE:        *out = BUDDYSTATE_OFFLINE;        return ONLINEERROR_NONE;
        case BUDDYSTATE_ONLINE:         *out = BUDDYSTATE_ONLINE;         return ONLINEERROR_NONE;
        case BUDDYSTATE_AWAY:           *out = BUDDYSTATE_AWAY;           return ONLINEERROR_NONE;
        case BUDDYSTATE_EXTENDED_AWAY:  *out = BUDDYSTATE_EXTENDED_AWAY;  return ONLINEERROR_NONE;
        case BUDDYSTATE_DO_NOT_DISTURB: *out = BUDDYSTATE_DO_NOT_DISTURB; return ONLINEERROR_NONE;
        case BUDDYSTATE_IN_RACE:        *out = BUDDYSTATE_IN_RACE;        return ONLINEERROR_NONE;
        }
    }
    return ONLINEERROR_NOT_FOUND;
}

// What a friend is doing, as a text. Returns 0 = text set, 0x11 = empty text, 5 = no such friend, or the error of
// GetBuddyState, then with the text "Offline". The linker expands it into its only caller, the friends' list (0xBBB90);
// the text's place in the game (0x3B1654) and the PS2 version's file say that it stands here.
extern inline int CBuddyClient::GetPresenceText(const char *name, char *text)
{
    BuddyRosterT *entry = BuddyApiFind(m_ref, name);
    if (entry == 0)
        return ONLINEERROR_NOT_FOUND;
    BuddyRosterStatusText(entry, text);
    int state;
    int err = GetBuddyState(name, &state);
    if (err != 0) {
        strncpy(text, "Offline", 0x64);
        return err;
    }
    return text[0] ? 0 : 0x11;
}

// FUNCTION: 0x001bdd50
int CBuddyClient::IsMuted(const char *name, bool *out)
{
    BuddyRosterT *entry = BuddyApiFind(m_ref, name);
    if (entry == 0) {
        *out = false;
        return ONLINEERROR_NOT_FOUND;
    }
    *out = BuddyRosterIsMuted(entry) == 1;
    return 0;
}

// FUNCTION: 0x001bdd90
void BuddyMsgCallback(BuddyApiRefT *ref, BuddyMsgT *msg, void *user)
{
    if (msg->m_type == 'admn')
        BuddyAdminMessage(msg);
}

// FUNCTION: 0x001bddb0
// Administrator messages: the fields are read, but nothing is done with them in the retail build.
void BuddyAdminMessage(BuddyMsgT *msg)
{
    char type[0x80];
    TagFieldGetNumber(TagFieldFind(msg->m_text, "SECS"), -1);
    TagFieldGetString(TagFieldFind(msg->m_text, "TYPE"), type, sizeof(type), "");
}

// FUNCTION: 0x001bde00
void BuddyStateCallback(BuddyApiRefT *ref, int unused, int event, void *user)
{
    CBuddyClient *client = (CBuddyClient *)user;
    int error;

    switch (event) {
    case BUDDYCONN_OFFLINE:        error = 0x10; break;
    // These two have codes of their own: the table leads past the default's two tests (0x1BDE2D, 0x1BDE60).
    case BUDDYCONN_CONNECTING:     error = ONLINEERROR_NONE; break;
    case BUDDYCONN_ONLINE:         error = ONLINEERROR_NONE; break;
    case BUDDYCONN_NOT_AUTHORISED: error = ONLINEERROR_NOT_AUTHORISED; break;
    case BUDDYCONN_USER_NAME:      error = ONLINEERROR_USER_NAME; break;
    case BUDDYCONN_NETWORK:        error = 0x0B; break;
    case BUDDYCONN_ERROR:          error = 0x09; break;
    case BUDDYCONN_TIMEOUT:        error = ONLINEERROR_TIMEOUT; break;
    default:                       error = ONLINEERROR_UNKNOWN; break;
    }
    if (event == BUDDYCONN_CONNECTING)
        return;
    if (event == BUDDYCONN_ONLINE) {
        if (client->m_state != BUDDYSTATE_HIDDEN) {
            client->m_state = BUDDYSTATE_ONLINE;
            BuddyApiPresenceDiff(client->m_ref, client->m_statusOtherGame, client->m_statusLanguage);
            BuddyApiPresence(client->m_ref, BUDDYSTATE_ONLINE, client->m_hasHeadset, client, 0);
        }
        client->m_connected = true;
        client->m_busy      = false;
        client->m_error     = ONLINEERROR_NONE;
        return;
    }
    client->m_connected = false;
    client->m_busy      = false;
    client->m_error     = error;
}

// FUNCTION: 0x001bdef0
void BuddyEventCallback(BuddyApiRefT *ref, int a, int b, void *user)
{
    ((CBuddyClient *)user)->m_changed = true;
}
// ---- end of it ----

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
