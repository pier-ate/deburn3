// The Xbox Live sign-in screen (CB3OnlineSignInPageStorage): choose an account, type its passcode with the pad, wait for the
// sign-in, and the messages when it fails.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/consts/layout.h"
#include "core/consts/highlightfade.h"
#include "core/inobject.h"
#include "frontend/online/signin.h"
#include "net/netsession_min.h"
#include "audio/musicplayerdata.h"
#include "frontend/online/boardinput.h"
#include "frontend/widgetmgr.h"
#include "core/textbank.h"
#include "cg1/wstring.h"
#include "core/conv.h"
#include "audio/sfxplayer.h"
#include "cg1/netconn.h"
#include "frontend/online/lobbypage.h"                 // g_onlinePlayers
#include "frontend/fecommon.h"
#include "game/raceobj.h"                // g_race.input
#include "cg1/xnetlink.h"
#include "frontend/felist.h"           // CFeListPos
#include "frontend/screenmgr.h"         // CMenuItem
#include "cg1/unicode.h"
#include "frontend/feheap.h"
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory: do not rename.
const float krErrorTextHeight   = 32.0f;
const float krMessageTextHeight = 32.0f;

const CVec2 kErrorPosition(krMenuTotalWidth * 0.5f, 168.0f);            // 0x00405E90 320
const CVec2 kErrorPivot(0.5f, 0.5f);                                    // 0x00405E98
const CVec2 kErrorPanelAnchor(64.0f, 112.0f);                           // 0x00405EA0
const CVec2 kErrorPanelSize(513.0f, 225.0f);                            // 0x00405EA8
const CVec2 kMessagePosition(krMenuTotalWidth * 0.5f, 168.0f);          // 0x00405EB0 320
const float krMessageBoxPixelWidth = 512.0f - krTilePixels;             // 0x0056F598 496
const CVec2 kMessagePivot(0.5f, 0.5f);                                  // 0x00405EB8
const CVec2 kPanelAnchor(64.0f, 112.0f);                                // 0x00405EC0
const CVec2 kPanelSize(513.0f, 113.0f);                                 // 0x00405EC8

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants272(float r) { return r * krPopupWidth; }

// ONLY-MATCHING: these addresses must be taken somewhere, so that the two members are read again after other stores. The
// linker drops the array.
__declspec(selectany) void *volatile g_linkEscapeOnlineFe[] = { &g_feFade.m_startFlag, &g_feFade.m_result };
#include "frontend/feicons.h"
#include "frontend/online/onlinefe.h"
#include "frontend/online/terms.h"                    // g_feTextBoxParams
#include "net/fesprites.h"
#include "frontend/online/screens_xblserver.h"    // g_xnetLink
#include <string.h>
#include <xtl.h>                        // XLaunchNewImageA, LAUNCH_DATA (Xbox-specific)

// 0x31AAD1 (XONLINE library): starts the download of a title update; 0x210CC0: the game's session helper.
extern "C" int __stdcall XOnlineTitleUpdate(int arg);
extern void SessionHelper_210CC0(int seq, int arg);

extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_singleHelp IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C

// The fields of the screen Activate fills (CB3OnlineSignInPage keeps them as padding).
struct CSignInScreenView
{
    void           *m_vptr;             // +0x00
    bool            m_04;               // +0x04
    char            m_pad05[0x36 - 0x05];
    bool            m_36;               // +0x36
    char            m_pad37[0x114 - 0x37];
    int             m_error;              // +0x114
    char            m_pad118[0x2d0 - 0x118];
    unsigned short *m_texts[0x28];      // +0x2D0 forty text buffers of 0x20 bytes
    unsigned short *m_promptText;              // +0x370 the 0x400-byte text buffer
    int             m_account;
    int             m_passcodeFailures;              // +0x378
};

// The sign-in list's fields. UpdateAccountList must reach them as members.
struct CSignInListView
{
    void           *m_vptr;             // +0x00
    char            m_pad04[0x6c - 0x04];
    SXlUserList     m_users;            // +0x6C the signed-in users (count, names)
    const char     *m_moreNames[0x42];  // +0x74 (m_users.m_names runs on into these)
    CMenuItem       m_items[0x2a];      // +0x17C two fixed entries, then one per user
    CFeListPos      m_list;             // +0x2CC
    unsigned short *m_texts[0x28];      // +0x2D0
};

// FUNCTION: 0x000b2fb0 ?OnlineMessageGroup@@
// The message (entry of g_onlineMessages) for a kind of sign-in error.
int OnlineMessageGroup(unsigned kind)
{
    switch (kind) {
    case 0:
        return 0;
    case 1:
        return 1;
    case 3:
        return 3;
    case 4:
        return 4;
    case 5:
        return 5;
    case 6:
        return 6;
    case 7:
        return 8;
    case 8:
        return 9;
    default:
        return 2;
    }
}

// FUNCTION: 0x000b3020 ?Activate@CB3OnlineSignInPage@@
// Makes this the current screen: text buffers, the title widgets and help line, then either
// continues the connection (a session message is pending) or shows the sign-in text, and plays the
// front-end cue once.
bool CB3OnlineSignInPage::Activate()
{
    CSignInScreenView *view = (CSignInScreenView *)this;
    if (g_feFade.m_screen == &g_screenMgr.m_loadingScreen) {
        g_feFade.Reset();
        g_feFade.m_loading = false;
    }
    g_feFade.m_screen = this;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = 2;
    for (int i = 0; i < 0x28; i++) {
        unsigned short *text = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 0x10;
        view->m_texts[i] = text;
    }
    unsigned short *buffer = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x200;
    view->m_promptText = buffer;
    g_widgetMgr.m_background.Open(0);
    g_widgetMgr.m_prompts.Prepare(0x105, 3);
    g_widgetMgr.m_promptBar.Refresh();
    const unsigned short *help = g_textBank->strings[0xA5];
    g_singleHelp.list.pos = 0;
    g_singleHelp.text = help;
    g_singleHelp.list.count = 1;
    g_widgetMgr.m_helpBar.SetHelp(&g_singleHelp, krPopupTop, &g_singleHelp.list, 1);
    view->m_error = -1;
    view->m_04 = false;
    view->m_36 = false;
    m_waitFrames = 0;
    m_exitAction = 3;
    if (*((char *)&g_netSession + 0x92e8)) {
        ShowAccountList();
        m_state = 1;
    } else {
        m_state = 0;
        if (g_widgetMgr.m_heading.m_active)
            g_widgetMgr.m_heading.Release();
        g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[0x76]);
    }
    view->m_passcodeFailures = 0;
    if (!g_sfx.m_verticalStarted) {
        g_sfx.m_verticalStarted = true;
        if (g_sfx.m_enabled)
            g_sfx.Play(g_sfx.m_channelA, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, true, 0.0f);
        else
            g_sfx.Play(g_sfx.m_channelB, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, false, 0.0f);
    }
    return true;
}

// FUNCTION: 0x000b31d0 ?Update@CB3OnlineSignInPage@@UAEXXZ
// The screen's update, by state: 0 session starts, 1 account list, 2 waiting for the sign-in (leaves after 720
// updates), 3 passcode, 4 a prompt that goes back to the list, 5 error message, 6 "really leave?" prompt.
void CB3OnlineSignInPage::Update()
{
    if (g_feFade.m_phase != 5)
        return;
    switch (m_state) {
    case 0:
        UpdateSessionStart();
        return;
    case 1:
        UpdateAccountList();
        return;
    case 2:
        m_waitFrames++;
        if (m_waitFrames > 720) {
            g_feFade.m_result = 3;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 4;
            if (!g_sfx.m_backStarted) {
                g_sfx.m_backStarted = true;
                if (g_sfx.m_enabled)
                    g_sfx.Play(g_sfx.m_channelA, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
                else
                    g_sfx.Play(g_sfx.m_channelB, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
            }
        } else {
            PollUserState();
        }
        return;
    case 4: {
        int r = g_widgetMgr.m_messageBox.Poll(0, true);
        if (r == 0 || r == 4)
            ShowAccountList();
        return;
    }
    case 5:
        PollErrorPrompt();
        return;
    case 3:
        UpdatePasscode();
        return;
    case 6:
        PollExitPrompt();
        return;
    }
}

// FUNCTION: 0x000b3340 ?ShowAccountList@CB3OnlineSignInPage@@
// Starts the sign-in list: closes the open widgets, makes sure the Live user is in state 2 (not 3),
// fetches the accounts into +0x6C and builds the menu (two fixed entries then one per account,
// texts at +0x2D0, items at +0x17C, the list position at +0x2CC) before showing it.
// `list` must be set in each arm.
void CB3OnlineSignInPage::ShowAccountList()
{
    if (g_widgetMgr.m_heading.m_active) {
        g_widgetMgr.m_heading.Release();
    }
    g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[0x76]);
    m_state = 1;
    if (g_widgetMgr.m_scrollVSelect.m_active) {
        g_widgetMgr.m_scrollVSelect.DoRelease();
    }
    if (g_widgetMgr.m_vOptionsSelect.m_active) {
        g_widgetMgr.m_vOptionsSelect.Release();
    }
    if (g_widgetMgr.m_messageBox.m_active) {
        g_widgetMgr.m_messageBox.DoRelease();
    }
    XlUserRefT *ref = (XlUserRefT *) RawAt < void * > (&g_netSession, 0x9344);
    if (XlUserGetState(ref) != 3) {
        XlUserSetState(ref, 2);
    }
    m_userCount = 0;
    g_xnetLink.UpdateUsers((SXlUserList *)&m_userCount);
    CFeListPos *list;
    if (m_userCount > 0) {
        int count = m_userCount + 2;
        list = &m_list;
        list->pos = 2;
        list->count = count;
        for (int i = 0; i < m_userCount; i++) {
            Utf8ToUnicode(m_userNames[i], m_texts[i], 0x32);
            CMenuItem *item = &m_items[i + 2];
            item->text = m_texts[i];
            item->enabled = false;
        }
    } else {
        list = &m_list;
        list->pos = 0;
        list->count = 1;
    }
    CMenuItem *items = m_items;
    items->text = g_textBank->strings[0x57];
    items->enabled = false;
    m_items[1].text = g_textBank->strings[0x8D];
    m_items[1].enabled = false;
    g_widgetMgr.m_scrollVSelect.Setup(list, items);
    g_widgetMgr.m_helpBar.SetText(g_textBank->strings[0x76], false, false, 80.0f);
}

// 0xB4100: polls the pads for a typed character (0 when none); 0xB3840: continues once the passcode is sent.
int  OnlineReadPadChar();
void OnlineEnterWait();

// FUNCTION: 0x000b34f0 ?UpdateAccountList@CB3OnlineSignInPage@@
// The sign-in list's state: rebuilds the list when the
// accounts change, then up/down move the cursor, accept picks the entry (an account: starts signing it
// in; the first two: the prompt before leaving for the dashboard) and back leaves the screen.
// The names must be read through `v`, the count through `users`, and `flags` before the stores.
void CB3OnlineSignInPage::UpdateAccountList()
{
    CSignInListView *v = (CSignInListView *)this;
    SXlUserList *users = &v->m_users;
    if (!g_xnetLink.UpdateUsers(users)) {
        g_widgetMgr.m_scrollVSelect.DoRelease();
        int n = users->m_count;
        if (n > 0) {
            v->m_list.pos = 2;
            v->m_list.count = (unsigned short)(n + 2);
            for (int i = 0; i < users->m_count; i++) {
                Utf8ToUnicode(v->m_users.m_names[i], v->m_texts[i], 0x32);
                CMenuItem &item = v->m_items[2 + i];
                item.text = v->m_texts[i];
                item.enabled = false;
            }
        } else {
            v->m_list.pos = 0;
            v->m_list.count = 1;
        }
        CMenuItem &back = v->m_items[0];
        back.text = g_textBank->strings[0x57];
        back.enabled = false;
        CMenuItem &signOut = v->m_items[1];
        signOut.text = g_textBank->strings[0x8D];
        signOut.enabled = false;
        g_widgetMgr.m_scrollVSelect.Setup(&v->m_list, v->m_items);
    }
    CFeListPos *list = &v->m_list;
    CPad *pads[kNumPads];
    g_game.input.GetPads(pads, 0);
    for (char i = 0; i < kNumPads; i++) {
        CPad *p = pads[i];
        if (p && p->menu.rep[kMenuUp].pressed) {
            if (list->pos != 0) {
                list->pos--;
                return;
            }
            break;
        }
    }
    g_game.input.GetPads(pads, 0);
    for (char i = 0; i < kNumPads; i++) {
        CPad *p = pads[i];
        if (p && p->menu.rep[kMenuDown].pressed) {
            if (list->pos + 1 < list->count) {
                list->pos++;
                return;
            }
            break;
        }
    }
    if (g_game.input.MenuAccept(0)) {
        if (!g_sfx.m_started) {
            g_sfx.m_started = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
        }
        if (list->pos == 0 || list->pos == 1) {
            m_exitAction = list->pos != 0;
            OnlineShowBackPrompt();
            m_state = 6;
            m_exitResult = 3;
        } else {
            char *req = (char *)&g_screenMgr.m_onlineGameCreateOptions + 4;
            memset(req, 0, 0x3C);
            unsigned flags = *(unsigned *)(req + 0x18);
            *(int *)(req + 8) = 6;
            *(unsigned char *)(req + 0x1F) = 3;
            *(unsigned *)(req + 0x18) = (flags & 0xFF01FFFF) | 0x10000;
            strcpy((char *)this + 4, v->m_users.m_names[list->pos - 2]);
            g_xnetLink.SelectUser((const char *)this + 4);
            *(int *)((char *)this + 0x374) = list->pos - 2;
            m_state = 2;
            OnlineEnterWait();
        }
    }
    g_game.input.GetPads(pads, 0);
    for (char i = 0; i < kNumPads; i++) {
        CPad *p = pads[i];
        if (p && p->menu.rep[6].pressed) {
            g_feFade.m_result = 3;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 4;
            if (!g_sfx.m_backStarted) {
                g_sfx.m_backStarted = true;
                if (g_sfx.m_enabled)
                    g_sfx.Play(g_sfx.m_channelA, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
                else
                    g_sfx.Play(g_sfx.m_channelB, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
            }
            break;
        }
    }
}

extern CVec2 g_signInWaitPanelPivot;               // 0x004A30F8 (0, 0)
extern CVec2 g_passcodePanelPivot;               // 0x004A30F0 (0, 0)

// The vector must be made in this helper, not in OnlineEnterWait itself: else functions further down (AddHint 0xD3F30,
// AddFlagBoxHint 0xD45E0) take their parameters in other registers.
static __forceinline void WaitTextBoxOffset()
{
    g_feTextBoxParams.offset = CVec2(0.0f, 0.0f);
}

// FUNCTION: 0x000b3840 ?OnlineEnterWait@@YAXXZ
// Leaves the open prompts and the passcode widget for the waiting state: replaces the help text
// box and its panel, and shows the wait text (0x12) with the title bar (0x76).
void OnlineEnterWait()
{
    if (g_widgetMgr.m_messageBox.m_active)
        g_widgetMgr.m_messageBox.DoRelease();
    if (g_widgetMgr.m_text.m_active) {
        g_widgetMgr.m_text.m_active = false;
        g_feFade.m_texDict.Free(g_widgetMgr.m_text.m_layer + 1, g_widgetMgr.m_text.Raw<void *>(0x30));
        if (g_widgetMgr.m_text.Raw<void *>(0x34)) {
            g_feFade.m_texDict.Free(g_widgetMgr.m_text.m_layer, g_widgetMgr.m_text.Raw<void *>(0x34));
            g_widgetMgr.m_text.Raw<void *>(0x34) = 0;
        }
        g_widgetMgr.m_text.Raw<void *>(0x30) = 0;
    }
    // ShowTextPanel (frontend/textpanel.h) written out; the texture must be read twice (`texture`, `root`).
    const unsigned short *text = g_textBank->strings[0x12];
    int texture = g_feFade.m_texDict.m_textureId;
    g_widgetMgr.m_text.m_active = true;
    g_widgetMgr.m_text.m_0B = false;
    int root = g_feFade.m_texDict.m_textureId;
    WaitTextBoxOffset();
    g_feTextBoxParams.scale = 1.0f;
    g_feTextBoxParams.font = g_graphicsManager.m_font;
    g_feTextBoxParams.size = krMessageTextHeight;
    g_feTextBoxParams.a = -1;
    g_feTextBoxParams.b = -1;
    // Must be stored and then called through the member, no local.
    g_widgetMgr.m_text.Raw<CFeSpriteDef *>(0x30) = g_feFade.m_texDict.Alloc(root, g_widgetMgr.m_text.m_layer + 1);
    g_widgetMgr.m_text.Raw<CFeSpriteDef *>(0x30)->SetupTextBox(krMessageBoxPixelWidth, &kMessagePosition, &kMessagePivot, &g_feFade,
                                                                 text, &g_feTextBoxParams, 3, 0);
    g_widgetMgr.m_text.Raw<void *>(0x34) = 0;
    CFeSpriteSetup *panel = (CFeSpriteSetup *)g_feFade.m_texDict.Alloc(texture, g_widgetMgr.m_text.m_layer);
    g_widgetMgr.m_text.Raw<void *>(0x34) = panel;
    panel->SetupPanelEx(&kPanelAnchor, &g_signInWaitPanelPivot, &kPanelSize, 0x1b, 0);
    g_widgetMgr.m_helpBar.SetText(g_textBank->strings[0x12], false, false, 80.0f);
    if (g_widgetMgr.m_heading.m_active)
        g_widgetMgr.m_heading.Release();
    g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[0x76]);
    if (g_widgetMgr.m_scrollVSelect.m_active)
        g_widgetMgr.m_scrollVSelect.DoRelease();
    if (g_widgetMgr.m_passCode.m_active) {
        g_feFade.m_texDict.Free(g_widgetMgr.m_passCode.m_layer, g_widgetMgr.m_passCode.m_panel);
        g_widgetMgr.m_passCode.m_panel = 0;
        g_feFade.m_texDict.Free(g_widgetMgr.m_passCode.m_layer + 1, g_widgetMgr.m_passCode.m_textSprite);
        g_widgetMgr.m_passCode.m_active = false;
    }
    if (g_widgetMgr.m_prompts.m_active) {
        CFeWidget *w = &g_widgetMgr.m_prompts;
        w->Release();
    }
    g_widgetMgr.m_prompts.Prepare(0, 0);
}

// Per message group: the text id and the prompt kind (0x003EB0D0, 8 bytes each).
struct SOnlineMessage { int textId; int prompt; };
extern SOnlineMessage g_onlineMessages[];   // 0x003EB0D0

// FUNCTION: 0x000b3a80 ?PollUserState@CB3OnlineSignInPage@@
// Polls the Live user: when signed in (state 5) it leaves for the next screen, when a passcode is wanted (state 4) it
// opens that, on an error it shows that error's message (after the third wrong passcode another one).
void CB3OnlineSignInPage::PollUserState()
{
    XlUserRefT *ref = (XlUserRefT *)RawAt<void *>(&g_netSession, 0x9344);
    int state = XlUserGetState(ref);
    switch (XlUserGetError(ref, state)) {
    case 0:
    case 4:
        switch (state) {
        case 5:
            OnlineScreenAccept();
            break;
        case 4:
            ShowPasscode();
            break;
        }
        return;
    case 3: {
        int kind = XlUserEntryIndex(ref, XlUserGetMessage(ref, state));
        int group = OnlineMessageGroup(kind);
        m_error = group;
        if (group == 6) {
            m_passcodeFailures++;
            if (m_passcodeFailures >= 3)
                m_error = 7;
        }
        const unsigned short *text = g_textBank->strings[g_onlineMessages[m_error].textId];
        if (g_widgetMgr.m_messageBox.m_active)
            g_widgetMgr.m_messageBox.DoRelease();
        int prompt = g_onlineMessages[m_error].prompt;
        if (prompt == 9)
            g_widgetMgr.m_messageBox.SetPromptTexts(prompt, text, g_textBank->strings[0x8B],
                                               g_textBank->strings[0x13E], 0xE, false);
        else
            g_widgetMgr.m_messageBox.SetPrompt(prompt, text, 0xF, false);
        m_state = 5;
        return;
    }
    }
}

// FUNCTION: 0x000b3c40 ?PollErrorPrompt@CB3OnlineSignInPage@@
// The error message was answered, by the message at +0x114: accept asks whether to leave for the group's exit
// action, or signs in again, or types the passcode again; back leaves the screen.
void CB3OnlineSignInPage::PollErrorPrompt()
{
    int r = g_widgetMgr.m_messageBox.Poll(0, true);
    switch (m_error) {
    case 0:
    case 3:
    case 5:
        if (r == 0 || r == 4 || r == 13) {
            OnlineShowBackPrompt();
            m_exitResult = 3;
            m_exitAction = 3;
            m_state = 6;
        } else if (r == 1 || r == 5 || r == 14) {
            g_feFade.m_result = 3;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 4;
            if (!g_sfx.m_backStarted) {
                g_sfx.m_backStarted = true;
                if (g_sfx.m_enabled)
                    g_sfx.Play(g_sfx.m_channelA, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
                else
                    g_sfx.Play(g_sfx.m_channelB, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
            }
        }
        return;
    case 4:
        if (r == 0 || r == 4) {
            OnlineShowBackPrompt();
            m_exitResult = 1;
            m_exitAction = 3;
            m_state = 6;
        } else if (r == 1 || r == 5) {
            g_xnetLink.SelectUser((const char *)this + 4);
            m_state = 2;
            OnlineEnterWait();
        }
        return;
    case 6:
        if (r == 0)
            ShowPasscode();
        return;
    case 2:
    case 7:
    case 8:
    case 9:
        if (r == 0 || r == 4)
            goto backSound;
        return;
    case 1:
        if (r == 0 || r == 4) {
            OnlineShowBackPrompt();
            m_exitResult = 3;
            m_exitAction = 2;
            m_state = 6;
            return;
        }
        if (r != 1 && r != 5)
            return;
    backSound:
        g_feFade.m_result = 3;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 4;
        if (!g_sfx.m_backStarted) {
            g_sfx.m_backStarted = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(g_sfx.m_channelA, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_channelB, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
        }
        return;
    }
}

// The same for ShowPasscode.
static __forceinline void ClearTextBoxOffset()
{
    CVec2 offset(0.0f, 0.0f);
    g_feTextBoxParams.offset = offset;
}

// FUNCTION: 0x000b3e70 ?ShowPasscode@CB3OnlineSignInPage@@
// Shows the passcode entry for the chosen account: formats the prompt text with the account's name, puts
// it in the text box with its panel (like OnlineEnterWait), resets the passcode to "0000" and enters state 3.
__declspec(noinline) void CB3OnlineSignInPage::ShowPasscode()
{
    CONV_STACK_THIS();
    CSignInScreenView *view = (CSignInScreenView *)this;
    const unsigned short *format = g_textBank->strings[12];
    const unsigned short *title = g_textBank->strings[13];
    unsigned short *buffer = view->m_promptText;
    struct { unsigned short empty[0x1E]; const unsigned short *name; } s;   // must be one struct
    s.empty[0] = 0;
    s.name = view->m_texts[view->m_account];
    WStrFormat(buffer, format, s.name ? s.name : s.empty, 0, 0, 0);
    if (g_widgetMgr.m_messageBox.m_active)
        g_widgetMgr.m_messageBox.DoRelease();
    if (g_widgetMgr.m_heading.m_active)
        g_widgetMgr.m_heading.Release();
    g_widgetMgr.m_heading.SetText(0xE, title);
    if (g_widgetMgr.m_text.m_active) {
        g_widgetMgr.m_text.m_active = false;
        g_feFade.m_texDict.Free(g_widgetMgr.m_text.m_layer + 1, g_widgetMgr.m_text.Raw<void *>(0x30));
        if (g_widgetMgr.m_text.Raw<void *>(0x34)) {
            g_feFade.m_texDict.Free(g_widgetMgr.m_text.m_layer, g_widgetMgr.m_text.Raw<void *>(0x34));
            g_widgetMgr.m_text.Raw<void *>(0x34) = 0;
        }
        g_widgetMgr.m_text.Raw<void *>(0x30) = 0;
    }
    const unsigned short *text = view->m_promptText;
    int texture = g_feFade.m_texDict.m_textureId;
    g_widgetMgr.m_text.m_active = true;
    g_widgetMgr.m_text.m_0B = false;
    ClearTextBoxOffset();
    g_feTextBoxParams.scale = 1.0f;
    g_feTextBoxParams.font = g_graphicsManager.m_font;
    g_feTextBoxParams.size = krErrorTextHeight;
    g_feTextBoxParams.a = -1;
    g_feTextBoxParams.b = -1;
    g_widgetMgr.m_text.Raw<CFeSpriteDef *>(0x30) = g_feFade.m_texDict.Alloc(g_feFade.m_texDict.m_textureId,
                                                                       g_widgetMgr.m_text.m_layer + 1);
    g_widgetMgr.m_text.Raw<CFeSpriteDef *>(0x30)->SetupTextBox(krMessageBoxPixelWidth, &kErrorPosition, &kErrorPivot, &g_feFade,
                                                                 text, &g_feTextBoxParams, 3, 0);
    g_widgetMgr.m_text.Raw<void *>(0x34) = 0;
    CFeSpriteSetup *panel = (CFeSpriteSetup *)g_feFade.m_texDict.Alloc(texture, g_widgetMgr.m_text.m_layer);
    g_widgetMgr.m_text.Raw<void *>(0x34) = panel;
    panel->SetupPanelEx(&kErrorPanelAnchor, &g_passcodePanelPivot, &kErrorPanelSize, 0x1b, 0);
    if (g_widgetMgr.m_passCode.m_active) {
        g_feFade.m_texDict.Free(g_widgetMgr.m_passCode.m_layer, g_widgetMgr.m_passCode.m_panel);
        g_widgetMgr.m_passCode.m_panel = 0;
        g_feFade.m_texDict.Free(g_widgetMgr.m_passCode.m_layer + 1, g_widgetMgr.m_passCode.m_textSprite);
        g_widgetMgr.m_passCode.m_active = false;
    }
    g_widgetMgr.m_passCode.Init();
    if (g_widgetMgr.m_prompts.m_active)
        g_widgetMgr.m_prompts.Release();
    g_widgetMgr.m_prompts.Prepare(1, 0);
    g_widgetMgr.m_helpBar.SetText(title, true, false, 80.0f);
    strcpy(m_passcode, "0000");
    m_passcodeLength = 0;
    m_state = 3;
}

// True when any pad has the menu repeat slot `slot` pressed (0xB4100 uses it eight times).
static __forceinline bool AnyPadPressed(int slot)
{
    CPad *list[kNumPads];
    for (char i = 0; i < kNumPads; i++)
        list[i] = &g_game.input.pads[i];
    for (char i = 0; i < kNumPads; i++) {
        CPad *p = list[i];
        bool pressed = false;
        if (p)
            pressed = p->menu.rep[slot].pressed != 0;
        if (pressed)
            return true;
    }
    return false;
}

// FUNCTION: 0x000b4100 ?OnlineReadPadChar@@YAHXZ
// The character the pads type on the passcode screen (the menu slots 23-30 of any pad), 0 for none.
int OnlineReadPadChar()
{
    if (AnyPadPressed(23))
        return 1;
    if (AnyPadPressed(24))
        return 2;
    if (AnyPadPressed(25))
        return 3;
    if (AnyPadPressed(26))
        return 4;
    if (AnyPadPressed(27))
        return 9;
    if (AnyPadPressed(28))
        return 10;
    if (AnyPadPressed(29))
        return 5;
    if (AnyPadPressed(30))
        return 6;
    return 0;
}

// FUNCTION: 0x000b4350 ?UpdatePasscode@CB3OnlineSignInPage@@
// Passcode entry (state 3): appends the typed pad character (shown as `*`), accepts the four-character
// code with A (sends it, state 2), and removes the last character / leaves with B.
void CB3OnlineSignInPage::UpdatePasscode()
{
    int c = OnlineReadPadChar();
    int &count = *(int *)((char *)this + 0x38C);
    if (count < 4 && c != 0) {
        ((char *)this + 0x384)[count] = (char)c;
        count++;
        if (g_widgetMgr.m_passCode.m_1C < 4) {
            g_widgetMgr.m_passCode.m_text.c[g_widgetMgr.m_passCode.m_1C] = '*';
            g_widgetMgr.m_passCode.m_1C++;
        }
        if (count != 4)
            goto back;
        g_widgetMgr.m_prompts.Release();
        g_widgetMgr.m_prompts.Prepare(0x4001, 0);
    }
    if (count == 4 && g_game.input.MenuAccept(0)) {
        g_xnetLink.SendPassCode((char *)this + 0x384);
        m_state = 2;
        OnlineEnterWait();
        return;
    }
back:
    if (g_game.input.MenuBack(0)) {
        if (count > 0) {
            if (count == 4) {
                g_widgetMgr.m_prompts.Release();
                g_widgetMgr.m_prompts.Prepare(1, 0);
            }
            count--;
            ((char *)this + 0x384)[count] = 0;
            if (g_widgetMgr.m_passCode.m_1C > 0) {
                g_widgetMgr.m_passCode.m_1C--;
                g_widgetMgr.m_passCode.m_text.c[g_widgetMgr.m_passCode.m_1C] = ' ';
                return;
            }
        } else {
            g_feFade.m_result = 3;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 4;
            if (!g_sfx.m_backStarted) {
                g_sfx.m_backStarted = true;
                if (g_sfx.m_enabled)
                    g_sfx.Play(g_sfx.m_channelA, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
                else
                    g_sfx.Play(g_sfx.m_channelB, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
            }
        }
    }
}

// FUNCTION: 0x000b44d0 ?UpdateSessionStart@CB3OnlineSignInPage@@
// Starts the lobby connection once the session is up, then opens the sign-in list.
void CB3OnlineSignInPage::UpdateSessionStart()
{
    if (g_netSession.Prepare(1) == 1) {
        m_state = 1;
        g_netSession.m_lobby.Prepare(0x4D2, NetSessionLobbyCallbackA, &g_netSession,
                                         NetSessionLobbyCallbackB, &g_netSession, g_language);
        ShowAccountList();
    }
}

// FUNCTION: 0x000b4520 ?OnlineShowBackPrompt@@
// Shows the prompt before leaving (accept / back), see PollExitPrompt. Must use FE_SET_PROMPT_DIRECT, not FeSetPrompt.
void OnlineShowBackPrompt()
{
    if (g_widgetMgr.m_messageBox.m_active)
        g_widgetMgr.m_messageBox.DoRelease();
    FE_SET_PROMPT_DIRECT(7, g_textBank->strings[0x86], 5, false);
}

// FUNCTION: 0x000b4590 ?PollExitPrompt@CB3OnlineSignInPage@@
// Polls the exit prompt: confirming (4) runs the screen's exit action (restart into one of two pages of the
// dashboard, or fetch the title update ...), 5 leaves the screen with the stored result.
void CB3OnlineSignInPage::PollExitPrompt()
{
    int r = g_widgetMgr.m_messageBox.Poll(0, true);
    if (r == 4) {
        switch (m_exitAction) {
        case 0: {
            LAUNCH_DATA data;
            memset(&data, 0, sizeof(data));
            *(DWORD *)&data = 7;
            XLaunchNewImageA(NULL, &data);
            break;
        }
        case 1: {
            LAUNCH_DATA data;
            memset(&data, 0, sizeof(data));
            *(DWORD *)&data = 9;
            XLaunchNewImageA(NULL, &data);
            break;
        }
        case 2:
            XOnlineTitleUpdate(0);
            break;
        default:
            SessionHelper_210CC0(*(int *)((char *)&g_netSession + 0x9344), 0);
            break;
        }
    } else if (r == 5) {
        FeStartScreenBack(&g_feFade, m_exitResult, false);
    }
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
SOnlineMessage g_onlineMessages[10] = {                  // 0x003EB0D0
    { 138, 9 }, { 4, 4 }, { 5, 2 }, { 6, 4 }, { 7, 7 }, { 8, 4 }, { 9, 2 }, { 142, 2 }, { 10, 2 }, { 11, 2 },
};
CVec2 g_passcodePanelPivot(0.0f, 0.0f);                           // 0x004A30F0
CVec2 g_signInWaitPanelPivot(0.0f, 0.0f);                           // 0x004A30F8
// ==== end of data ====
