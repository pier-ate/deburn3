// EA buddy client: creation, login and the API callbacks (config/tu_split.csv tu 539).
// 0x1BD970 (a list search on the lobby client, this=EDI, list at +0x3F0) belongs to the lobby
// client TUs before this one; this TU starts at 0x1BD9D0.
#include <stdio.h>
#include <string.h>
#include "cg1/buddyclient.h"

// External linkage (not static) so that the final link's /ORDER can place them (LNK4037); same code either way.
void BuddyMsgCallback(BuddyApiRefT *ref, BuddyMsgT *msg, void *user);
void BuddyAdminMessage(BuddyMsgT *msg);
void BuddyStateCallback(BuddyApiRefT *ref, int unused, int event, void *user);
void BuddyKickCallback(BuddyApiRefT *ref, int a, int b, void *user);
extern const char *const g_buddyLocales[12] = {          // 0x003A78F0
    "en", "en", "ja", "de", "fr", "es", "it", "ko", "en", "pt", "nl", "sv",
};


// FUNCTION: 0x001bd9d0
bool CBuddyClient::Reset()
{
    m_user[0]     = 0;
    m_password[0] = 0;
    m_locale[0]   = 0;
    m_kicked      = false;
    m_busy        = false;
    m_E0[0] = 0;
    m_E0[1] = 0;
    m_E0[2] = 0;
    m_E0[3] = 0;
    m_E0[4] = 0;
    m_E0[5] = 0;
    m_100[0] = 0;
    m_100[1] = 0;
    m_110[0] = 0;
    m_110[1] = 0;
    m_state = BUDDYSTATE_OFFLINE;
    m_error = 0;
    return true;
}

// FUNCTION: 0x001bda40
void CBuddyClient::SetLogin(const char *user, const char *password, const char *locale)
{
    strncpy(m_user, user, sizeof(m_user));
    strncpy(m_password, password, sizeof(m_password));
    strncpy(m_locale, locale, sizeof(m_locale));
}

// FUNCTION: 0x001bda80
bool CBuddyClient::Create(const char *user, const char *password, const char *locale, int language)
{
    if (m_created == true)
        return true;

    Reset();
    m_connected = false;
    m_created   = true;
    m_language  = language;
    strncpy(m_user, user, sizeof(m_user));
    strncpy(m_password, password, sizeof(m_password));
    strncpy(m_locale, locale, sizeof(m_locale));

    m_ref = BuddyApiCreate("Burnout3", "1.0");
    BuddyApiSetDebug(m_ref, 0, NullFunction);
    BuddyApiSetStateCallback(m_ref, BuddyStateCallback, this);
    BuddyApiSetMsgCallback(m_ref, BuddyMsgCallback, this);
    BuddyApiSetEventCallback(m_ref, BuddyKickCallback, this);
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

extern const char kBuddyResource[] = "/XBL/BURNOUT-CONSOLE-2005";   // 0x003A78D4 (p5x: a constant array in the game)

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
        return 5;
    strncpy(out, BuddyRosterName(entry), 0x10);
    return 0;
}

// FUNCTION: 0x001bdcd0
int CBuddyClient::GetBuddyState(const char *name, int *out)
{
    BuddyRosterT *entry = BuddyApiFind(m_ref, name);
    if (entry != 0) {
        switch (BuddyRosterState(entry)) {
        case 0: *out = 0; return 0;
        case 1: *out = 1; return 0;
        case 2: *out = 2; return 0;
        case 3: *out = 3; return 0;
        case 4: *out = 4; return 0;
        case 5: *out = 5; return 0;
        }
    }
    return 5;
}

// FUNCTION: 0x001bdd50
int CBuddyClient::IsMuted(const char *name, bool *out)
{
    BuddyRosterT *entry = BuddyApiFind(m_ref, name);
    if (entry == 0) {
        *out = false;
        return 5;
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
    case 0: error = 0x10; break;
    case 3: error = 0x0C; break;
    case 4: error = 0x02; break;
    case 5: error = 0x0B; break;
    case 6: error = 0x09; break;
    case 7: error = 0x0D; break;
    default:
        // switchcheck.py CASES 1, 2 (same behaviour): the game's table sends 1 and 2 straight to the return /
        // login arms (0x1BDE2D, 0x1BDE60) while ours sends them here; tried `case 1: case 2:` labels on this
        // arm (no change) and a second switch(event) for 1/2 (score 56)
        error = 0x11;
        if (event == 1)
            return;
        if (event == 2) {
            if (client->m_state != BUDDYSTATE_6) {
                client->m_state = BUDDYSTATE_ONLINE;
                BuddyApiLogin(client->m_ref, client->m_password, client->m_locale);
                BuddyApiPresence(client->m_ref, 1, client->m_presence, client, 0);
            }
            client->m_connected = true;
            client->m_busy      = false;
            client->m_error     = 0;
            return;
        }
        break;
    }
    client->m_connected = false;
    client->m_busy      = false;
    client->m_error     = error;
}

// FUNCTION: 0x001bdef0
void BuddyKickCallback(BuddyApiRefT *ref, int a, int b, void *user)
{
    ((CBuddyClient *)user)->m_kicked = true;
}
