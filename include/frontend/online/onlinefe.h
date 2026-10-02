// Engine-side declarations the online front-end screens share (src/frontend/online/).
#ifndef FRONTEND_ONLINE_ONLINEFE_H
#define FRONTEND_ONLINE_ONLINEFE_H

#include <string.h>
#include "frontend/fecommon.h"
// WORKAROUND (merge item for the cg1/twod.h owner): twod.h declares D3DDevice_SetPalette as
// `extern "C" long __stdcall`, which clashes with XDK D3D8.h's declaration, and the online screens
// need both widgetmgr.h (-> feicons.h -> twod.h) and net/netsession_min.h (-> xtl.h). Rename
// twod.h's copy while it is parsed; remove this once twod.h includes <xtl.h> instead.
#define D3DDevice_SetPalette D3DDevice_SetPalette_twod
#include "frontend/widgetmgr.h"
#undef D3DDevice_SetPalette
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

// Owners unknown (placeholders).
extern bool g_fe_5A375A;                // 0x005A375A cleared when leaving the online lobby
extern bool g_fe_567820;                // 0x00567820
extern bool g_fe_567822;                // 0x00567822


// The buddy client (cg1/buddyclient.h) is g_netSession+0x984C. MERGE ITEM (net owner): make it a
// CNetSession member (m_buddy) and drop this alias.
#include "cg1/buddyclient.h"
extern CBuddyClient g_buddyClient;      // 0x0057C1CC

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
extern bool g_fe_57BD1C;                // 0x0057BD1C lobby client +0x20: in a game
extern unsigned char g_fe_57C390;       // 0x0057C390 g_netSession+0x9A10 (a count)


// Online text-entry state around 0x554968 (placeholders; owners unknown).
extern short  g_fe_554968;              // 0x00554968 heap layer of the entry widget
extern bool   g_fe_55496A;              // 0x0055496A
extern void  *g_fe_554990;              // 0x00554990 block freed when the entry closes
extern void  *g_fe_554994;              // 0x00554994 second block (freed on layer + 0)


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
extern int g_fe_463B70;                 // 0x00463B70 (a pair of ints in .data)
extern int g_fe_463B74;                 // 0x00463B74
// The session's callbacks for that request (0xFD710, 0xFD720; netsession.cpp).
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
extern bool   g_fe_55490A;              // 0x0055490A g_widgetMgr.m_w49D0.m_active
extern short  g_fe_554948;              // 0x00554948 layer of the widget at 0x554940
extern bool   g_fe_55494A;              // 0x0055494A its m_active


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
