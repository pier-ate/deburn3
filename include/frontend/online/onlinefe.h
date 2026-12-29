// Engine-side declarations the online front-end screens share (src/frontend/online/).
#ifndef FRONTEND_ONLINE_ONLINEFE_H
#define FRONTEND_ONLINE_ONLINEFE_H

#include "core/inobject.h"
#include <string.h>
#include "frontend/fecommon.h"
#include "frontend/widgetmgr.h"
#include "net/netsession.h"             // g_netSession (its lobby client at +0x937C, 0x57BCFC)

// CB3MessageBoxComponent::SetPrompt (0xCBDE0, widgets/messagebox.cpp) as the game inlines it into the online
// screens (0x99130, 0xA6490, ...): shows a message box. `prompt` = its kind, MSGBOX_; `answer` = the answer under the cursor, ANSWER_;
// with `keepHints` the button hints at the bottom of the screen stay.
__forceinline void FeSetPrompt(int prompt, const unsigned short *text, int answer, bool keepHints)
{
    const unsigned short *button1 = 0;
    const unsigned short *button2 = 0;
    if (g_promptButtons[prompt].first <= 9)
        button1 = g_textBank->strings[g_buttonTextIds[g_promptButtons[prompt].first]];
    if (g_promptButtons[prompt].second <= 9)
        button2 = g_textBank->strings[g_buttonTextIds[g_promptButtons[prompt].second]];
    g_widgetMgr.m_messageBox.SetPromptTexts(prompt, text, button1, button2, answer, keepHints);
}

// The same, written out at the call site. Must be used where the game's function calls SetPromptTexts itself and pads
// its stack for it (OnlineAskLeaveForDashboard 0xB4520); through FeSetPrompt the compiler does not add that padding.
#define FE_SET_PROMPT_DIRECT(prompt, text, answer, keepHints)                                              \
    do {                                                                                                  \
        const unsigned short *fe_text_ = (text);                                                          \
        const unsigned short *fe_button1_ = 0;                                                            \
        const unsigned short *fe_button2_ = 0;                                                            \
        if (g_promptButtons[prompt].first <= 9)                                                           \
            fe_button1_ = g_textBank->strings[g_buttonTextIds[g_promptButtons[prompt].first]];            \
        if (g_promptButtons[prompt].second <= 9)                                                          \
            fe_button2_ = g_textBank->strings[g_buttonTextIds[g_promptButtons[prompt].second]];           \
        g_widgetMgr.m_messageBox.SetPromptTexts(prompt, fe_text_, fe_button1_, fe_button2_, answer, keepHints); \
    } while (0)

#define g_onlineMenus IN_OBJECT(g_netSession, 0x30dda, bool *)  // 0x005A375A in the online menus; false during an online event and offline
// 0x00567820 / 0x00567822 are g_menuFlow.m_onlineLoginToLobby.m_gamertagCopied / m_returnToLobby (frontend/menuflow.h).
#include "frontend/menuflow.h"


// The buddy client (cg1/buddyclient.h) is part of g_netSession (+0x984C).
#include "cg1/buddyclient.h"
#define g_buddyClient IN_OBJECT(g_netSession, 0x984c, CBuddyClient *)  // 0x0057C1CC

// The answers of BuddyApiAnswerFriend to a request to be a friend.
enum
{
    FRIENDANSWER_ACCEPT = 0,
    FRIENDANSWER_REJECT = 1,
    FRIENDANSWER_REVOKE = 2,            // takes the player's own request back
    FRIENDANSWER_BLOCK  = 3             // rejects it, and all later ones of that player
};

// CBuddyClient::SetStatusTexts (0x1BDA40) as the game inlines it into 0xA6140 (0x99360 calls it).
__forceinline void FeBuddySetStatusTexts(CBuddyClient *buddy, const char *sameGame, const char *otherGame,
                                         const char *locale)
{
    strncpy(buddy->m_statusSameGame, sameGame, sizeof(buddy->m_statusSameGame));
    strncpy(buddy->m_statusOtherGame, otherGame, sizeof(buddy->m_statusOtherGame));
    strncpy(buddy->m_statusLanguage, locale, sizeof(buddy->m_statusLanguage));
}

// Tells the buddy server that the player is online, with the status texts (inlined at 0xA6333 and 0x99336).
__forceinline void FeBuddySendPresence(CBuddyClient *buddy)
{
    if (buddy->m_state != BUDDYSTATE_HIDDEN) {
        buddy->m_state = BUDDYSTATE_ONLINE;
        BuddyApiPresenceDiff(buddy->m_ref, buddy->m_statusOtherGame, buddy->m_statusLanguage);
        BuddyApiPresence(buddy->m_ref, BUDDYSTATE_ONLINE, buddy->m_hasHeadset, buddy->m_statusSameGame, 0);
    }
}

// Locale codes by language (0x3A69E8, indexed by g_language).
extern const char *const g_onlineLocales[];     // 0x003A69E8
extern int g_language;                          // 0x0045B9BC

// Session fields without names in net/netsession.h.
#define g_inLobbyGame IN_OBJECT(g_netSession, 0x939c, bool *)  // 0x0057BD1C lobby client +0x20: in a game
#define g_numRecentPlayers IN_OBJECT(g_netSession, 0x9a10, unsigned char *)  // 0x0057C390 CRecentPlayers::count: the players met last




// The request to join a game, for CLobbyClient::Join (0x1BAD70; `this` in ECX, the request on the stack).
struct SLobbyRequest                    // 0x28 bytes
{
    int         gameId;                 // +0x00 the game; -1: the one this player has made and is in, only the car is sent
    const char *name;                   // +0x04 the game's name and
    const char *password;               // +0x08 its password; neither is read with gameId -1
    int         carIdLow;                      // +0x0C the first two of the player's three numbers in the game: the id of his car,
    int         carIdHigh;                      // +0x10 low and high half
    int         flagsAndColour;                      // +0x14 the third number (PARAM_ flags, the car's colour in the top byte); always 0 here
    void      (*playersCallback)(void *user); // +0x18
    void       *userA;                  // +0x1C
    void      (*eventCallback)(void *user); // +0x20
    void       *userB;                  // +0x24
};
#define g_onlineCarId IN_OBJECT(g_eventRequest, 0x80, int *)  // 0x00463B70 the id of the player's car, low half
#define g_onlineCarIdHi IN_OBJECT(g_eventRequest, 0x84, int *)  // 0x00463B74
// The session's callbacks for that request: second names of PlayerListChangedCallback and LeftGameCallback (0xFD710, 0xFD720; netsession.cpp, which
// ties them together with a linker alias). These second names must stay: with the real ones the compiler sees a circle of calls and passes the
// parameters of many session functions differently.
void NetSessionLobbyCallbackA(void *session);
void NetSessionLobbyCallbackB(void *session);


#include "gamemodes/modetext.h"
// A UTF-8 name built in the argument list of FormatWithText (0x2C080): the temporary's pointer is
// stored after its address is taken.
struct COnlineName : CUtf8Text
{
    COnlineName(const char *t) { text = t; }
};



#include "cg1/wstring.h"
// An optional wide-string argument: a null pointer reads as "" (the same shape as formattext.cpp's
// CTextArg, which lives in a .cpp).
struct COnlineTextArg
{
    UTF16        empty[30];
    const UTF16 *text;

    COnlineTextArg(const UTF16 *s) { empty[0] = 0; text = s; }
    const UTF16 *Get() { return text ? text : empty; }
};

#endif
