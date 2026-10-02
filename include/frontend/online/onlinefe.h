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

#endif
