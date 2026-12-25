// Engine-side declarations the online front-end screens share (src/frontend/online/).
#ifndef FRONTEND_ONLINE_ONLINEFE_H
#define FRONTEND_ONLINE_ONLINEFE_H

#include "core/inobject.h"
#include <string.h>
#include "frontend/fecommon.h"
#include "frontend/widgetmgr.h"
#include "net/netsession_min.h"         // g_netSession (its lobby client at +0x937C, 0x57BCFC)

// C_vt_003AB5A0::SetPrompt (0xCBDE0, widgets_003.cpp) as the game inlines it into the online
// screens (0x99130, 0xA6490, ...). MERGE ITEM (widgetmgr.h owner): SetPrompt itself should be an
// inline member in the header; its out-of-line copy 0xCBDE0 is then the COMDAT copy.
__forceinline void FeSetPrompt(int prompt, const unsigned short *text, int style, bool flag)
{
    const unsigned short *button1 = 0;
    const unsigned short *button2 = 0;
    if (g_promptButtons[prompt].first <= 9)
        button1 = g_textBank->strings[g_buttonTextIds[g_promptButtons[prompt].first]];
    if (g_promptButtons[prompt].second <= 9)
        button2 = g_textBank->strings[g_buttonTextIds[g_promptButtons[prompt].second]];
    g_widgetMgr.m_w0E70.SetPromptTexts(prompt, text, button1, button2, style, flag);
}

// The same, written out at the call site (esc97). LTCG's stack-alignment NEED test (a caller is NEED when it calls a
// W function directly, depth 1) runs on the call graph before inlining: through FeSetPrompt (inline or
// __forceinline) the caller only calls FeSetPrompt, so SetPromptTexts (W in the game) does not make it NEED. Use
// this form where the game's caller is NEED through SetPromptTexts (OnlineShowBackPrompt 0xB4520 pads for it).
#define FE_SET_PROMPT_DIRECT(prompt, text, style, flag)                                                    \
    do {                                                                                                  \
        const unsigned short *fe_text_ = (text);                                                          \
        const unsigned short *fe_button1_ = 0;                                                            \
        const unsigned short *fe_button2_ = 0;                                                            \
        if (g_promptButtons[prompt].first <= 9)                                                           \
            fe_button1_ = g_textBank->strings[g_buttonTextIds[g_promptButtons[prompt].first]];            \
        if (g_promptButtons[prompt].second <= 9)                                                          \
            fe_button2_ = g_textBank->strings[g_buttonTextIds[g_promptButtons[prompt].second]];           \
        g_widgetMgr.m_w0E70.SetPromptTexts(prompt, fe_text_, fe_button1_, fe_button2_, style, flag);     \
    } while (0)

// Owners unknown (placeholders).
#define g_fe_5A375A IN_OBJECT(g_netSession, 0x30dda, bool *)  // 0x005A375A cleared when leaving the online lobby
// 0x00567820 / 0x00567822 are g_menuFlow.m_state630.m_80 / m_82 (frontend/menuflow.h; esc132).
#include "frontend/menuflow.h"


// The buddy client (cg1/buddyclient.h) is g_netSession+0x984C. MERGE ITEM (net owner): make it a
// CNetSession member (m_buddy) and drop this alias.
#include "cg1/buddyclient.h"
#define g_buddyClient IN_OBJECT(g_netSession, 0x984c, CBuddyClient *)  // 0x0057C1CC

// CBuddyClient::SetLogin (0x1BDA40) as the game inlines it into 0xA6140. MERGE ITEM (cg1 owner):
// SetLogin is really an inline member; 0x1BDA40 is its out-of-line copy (0x99360 calls it).
__forceinline void FeBuddySetLogin(CBuddyClient *buddy, const char *user, const char *password,
                                   const char *locale)
{
    strncpy(buddy->m_user, user, sizeof(buddy->m_user));
    strncpy(buddy->m_password, password, sizeof(buddy->m_password));
    strncpy(buddy->m_locale, locale, sizeof(buddy->m_locale));
}

// Logs the buddy client in and sets its presence (inlined at 0xA6333 and 0x99336).
__forceinline void FeBuddyLogin(CBuddyClient *buddy)
{
    if (buddy->m_state != BUDDYSTATE_6) {
        buddy->m_state = BUDDYSTATE_ONLINE;
        BuddyApiLogin(buddy->m_ref, buddy->m_password, buddy->m_locale);
        BuddyApiPresence(buddy->m_ref, 1, buddy->m_presence, buddy->m_user, 0);
    }
}

// Locale codes by language (0x3A69E8, indexed by g_language).
extern const char *const g_onlineLocales[];     // 0x003A69E8
extern int g_language;                          // 0x0045B9BC

// Session fields without names in net/netsession_min.h yet (placeholders).
#define g_fe_57BD1C IN_OBJECT(g_netSession, 0x939c, bool *)  // 0x0057BD1C lobby client +0x20: in a game
#define g_fe_57C390 IN_OBJECT(g_netSession, 0x9a10, unsigned char *)  // 0x0057C390 g_netSession+0x9A10 (a count)


// Online text-entry state around 0x554968 (placeholders; owners unknown).


// The request the password screen hands the lobby client (0x1BAD70, a lobby vtable slot called
// directly with `this` in ECX and the request on the stack). Placeholder field names.
struct SLobbyRequest                    // 0x28 bytes
{
    int         slot;                   // +0x00 -1: a new game (otherwise an existing slot)
    const char *name;                   // +0x04 (the slot >= 0 form only)
    const char *password;               // +0x08 the game's password
    int         a;                      // +0x0C
    int         b;                      // +0x10
    int         c;                      // +0x14
    void      (*callbackA)(void *user); // +0x18
    void       *userA;                  // +0x1C
    void      (*callbackB)(void *user); // +0x20
    void       *userB;                  // +0x24
};
#define g_fe_463B70 IN_OBJECT(g_eventRequest, 0x80, int *)  // 0x00463B70 (a pair of ints in .data)
#define g_fe_463B74 IN_OBJECT(g_eventRequest, 0x84, int *)  // 0x00463B74
// The session's callbacks for that request: second names of Func_FD710 and NotifyLobbyEvent (0xFD710, 0xFD720; netsession.cpp, which
// ties them together with a linker alias). b4x: with the real names here the whole-program link closes a call cycle through
// xblserver.cpp / C_vt_003ABE7C.cpp and 29 session functions lose their register parameters (NetPlayerAddSlot 0x1B7160).
void NetSessionLobbyCallbackA(void *session);
void NetSessionLobbyCallbackB(void *session);


#include "gamemodes/modetext.h"
// A UTF-8 name built in the argument list of FormatWithText (0x2C080): the temporary's pointer is
// stored after its address is taken.
struct COnlineName : CUtf8Text
{
    COnlineName(const char *t) { text = t; }
};

// Widget state around 0x554900 used by the game-browser screens (W4C: placeholders, in g_widgetMgr).


#include "cg1/wstring.h"
// An optional wide-string argument: a null pointer reads as "" (the same shape as flow_001.cpp's
// CTextArg, which lives in a .cpp).
struct COnlineTextArg
{
    UTF16        empty[30];
    const UTF16 *text;

    COnlineTextArg(const UTF16 *s) { empty[0] = 0; text = s; }
    const UTF16 *Get() { return text ? text : empty; }
};

#endif
