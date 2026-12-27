// The Xbox Live sign-in / account screen C_vt_003ABE34 (config/tu_split.csv tu 274,
// 0xB2FA0-0xB4650 (the first 0x10 bytes are the tail of 0xB2E50), .CRT$XCU segment 259: headers
// H1 H2 H3 H5 H4 H6 H7).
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
#include "frontend/online/screens_C_vt_003ABE34.h"
#include "net/netsession_min.h"
#include "audio/musicplayerdata.h"
#include "frontend/online/screens_C_vt_003ABF04.h"
#include "frontend/widgetmgr.h"
#include "core/textbank.h"
#include "cg1/wstring.h"
#include "core/conv.h"
#include "audio/sfxplayer.h"
#include "cg1/netconn.h"
#include "frontend/online/screens_C_vt_003ABF34.h"     // g_onlinePlayers
#include "frontend/fecommon.h"
#include "game/raceobj.h"                // g_race.input
#include "cg1/xnetlink.h"
#include "frontend/felist.h"           // CFeListPos
#include "frontend/screenmgr.h"         // CMenuItem
#include "cg1/unicode.h"
#include "frontend/feheap.h"
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order (row 272 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krErrorTextHeight   = 32.0f;
const float krMessageTextHeight = 32.0f;

const CVec2 kErrorPosition(krMenuTotalWidth * 0.5f, 168.0f);            // 0x00405E90 320
const CVec2 kErrorPivot(0.5f, 0.5f);                                    // 0x00405E98 (q38x: in the order of the addresses)
const CVec2 kErrorPanelAnchor(64.0f, 112.0f);                           // 0x00405EA0
const CVec2 kErrorPanelSize(513.0f, 225.0f);                            // 0x00405EA8
const CVec2 kMessagePosition(krMenuTotalWidth * 0.5f, 168.0f);          // 0x00405EB0 320
const float krMessageBoxPixelWidth = 512.0f - krTilePixels;             // 0x0056F598 496
const CVec2 kMessagePivot(0.5f, 0.5f);                                  // 0x00405EB8
const CVec2 kPanelAnchor(64.0f, 112.0f);                                // 0x00405EC0
const CVec2 kPanelSize(513.0f, 113.0f);                                 // 0x00405EC8

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants272(float r) { return r * krPopupWidth; }

// Link-only escape (p572, esc229 linkctx.py kind 2): the online/front-end harnesses escape these (fe_standins.h,
// online_globals.h drivers); the game reloads them after pointer stores. /OPT:REF drops the array.
// Not g_feFadeDuration: escaping it cost 8 front-end functions (its load scheduled later: finallink_esc229).
__declspec(selectany) void *volatile g_linkEscapeOnlineFe[] = { &g_feFade.m_startFlag, &g_feFade.m_result };
#include "frontend/feicons.h"
#include "frontend/online/onlinefe.h"
#include "frontend/online/screens_C_vt_003AC0C0.h"    // g_feTextBoxParams
#include "net/fesprites.h"
#include "frontend/online/screens_xblserver.h"    // g_xnetLink
#include <string.h>
#include <xtl.h>                        // XLaunchNewImageA, LAUNCH_DATA (Xbox-specific)

// 0x31AAD1 (XONLINE library): shuts the online session down; 0x210CC0: the game's session helper.
extern "C" int __stdcall XOnlineTitleUpdate(int arg);
extern void SessionHelper_210CC0(int seq, int arg);

extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_fe_46889C IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C

// The fields of the screen Activate fills (COnlineScreen3ABE34 keeps them as padding).
struct CSignInScreenView
{
    void           *m_vptr;             // +0x00
    bool            m_04;               // +0x04
    char            m_pad05[0x36 - 0x05];
    bool            m_36;               // +0x36
    char            m_pad37[0x114 - 0x37];
    int             m_114;              // +0x114
    char            m_pad118[0x2d0 - 0x118];
    unsigned short *m_texts[0x28];      // +0x2D0 forty text buffers of 0x20 bytes
    unsigned short *m_370;              // +0x370 the 0x400-byte text buffer
    int             m_374;
    int             m_378;              // +0x378
};

// The sign-in list's fields (0xB34F0). Members rather than `(char *)this + N` pointers: the game addresses
// the items as [this+0x17C] and only forms the pointer for the Setup call.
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

// FUNCTION: 0x000b3020 ?Activate@COnlineScreen3ABE34@@
// esc143: the help text read into a local first (esc141 help-bar form); the harness calls this unaligned
// with the this=EAX/help=EBX SetHelp stand-in (SS_CA090_HELPEBX).
// Makes this the current screen: text buffers, the title widgets and help line, then either
// continues the connection (a session message is pending) or shows the sign-in text, and plays the
// front-end cue once.
bool COnlineScreen3ABE34::Activate()
{
    CSignInScreenView *view = (CSignInScreenView *)this;
    if (g_feFade.m_screen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFade.m_19fd = false;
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
    view->m_370 = buffer;
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x105, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    const unsigned short *help = g_textBank->strings[0xA5];
    g_fe_46889C.list.pos = 0;
    g_fe_46889C.text = help;
    g_fe_46889C.list.count = 1;
    g_widgetMgr.m_w0D08.SetHelp(&g_fe_46889C, krPopupTop, &g_fe_46889C.list, 1);
    view->m_114 = -1;
    view->m_04 = false;
    view->m_36 = false;
    m_390 = 0;
    m_380 = 3;
    if (*((char *)&g_netSession + 0x92e8)) {
        Func_B3340();
        m_110 = 1;
    } else {
        m_110 = 0;
        if (g_widgetMgr.m_w0A98.m_active)
            g_widgetMgr.m_w0A98.Release();
        g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x76]);
    }
    view->m_378 = 0;
    if (!g_sfx.m_verticalStarted) {
        g_sfx.m_verticalStarted = true;
        if (g_sfx.m_enabled)
            g_sfx.Play(g_sfx.m_channelA, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, true, 0.0f);
        else
            g_sfx.Play(g_sfx.m_channelB, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, false, 0.0f);
    }
    return true;
}

// FUNCTION: 0x000b31d0 ?Slot0@COnlineScreen3ABE34@@UAEXXZ
void COnlineScreen3ABE34::Slot0()
{
    if (g_feFade.m_phase != 5)
        return;
    switch (m_110) {
    case 0:
        Func_B44D0();
        return;
    case 1:
        Func_B34F0();
        return;
    case 2:
        m_390++;
        if (m_390 > 720) {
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
        int r = g_widgetMgr.m_w0E70.Poll(0, true);
        if (r == 0 || r == 4)
            Func_B3340();
        return;
    }
    case 5:
        Func_B3C40();
        return;
    case 3:
        Func_B4350();
        return;
    case 6:
        PollExitPrompt();
        return;
    }
}

// FUNCTION: 0x000b3340 ?Func_B3340@COnlineScreen3ABE34@@
// i1o 148 -> MATCH: real members instead of byte-offset locals, the list pointer set in each arm after the count. (History: w56b: named walking pointers `t++, it++` in the user loop (the game's loop adds 4 / 8 to esi / edi) 148 -> 162 (121 insns vs the game's 116), reverted; structure/callees/order right; register homes differ: the game keeps this=ESI (reloaded once from the stack), users count via EBX, EBP=1 hoisted at entry and shared by m_110 and list->count, and walks texts/items by pointer (esi/edi) in the user loop with the item[0]/[1] stores after the branch; ours this=EBX/users=EBP and index loops; tried: one build only, structure from the disassembly; esc404 (ours now this=EBP, the game ESI with the constant 1 hoisted into EBP for m_110 and the else arm's list->count): `int n = users->m_count` + list pointer assigned per arm + texts[i] read at both uses + text-then-enabled item stores (157), item[0]/[1] stores in game order text/enabled/text/enabled alone (151); kept the original (148))
// Starts the sign-in list: closes the open widgets, makes sure the Live user is in state 2 (not 3),
// fetches the signed-in users into +0x6C and builds the menu (two fixed entries then one per user,
// texts at +0x2D0, items at +0x17C, the list position at +0x2CC) before showing it.
void COnlineScreen3ABE34::Func_B3340()
{
    if (g_widgetMgr.m_w0A98.m_active) {
        g_widgetMgr.m_w0A98.Release();
    }
    g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x76]);
    m_110 = 1;
    if (g_widgetMgr.m_w0C8C.m_active) {
        g_widgetMgr.m_w0C8C.Func_E3980();
    }
    if (g_widgetMgr.m_w0B9C.m_active) {
        g_widgetMgr.m_w0B9C.Release();
    }
    if (g_widgetMgr.m_w0E70.m_active) {
        g_widgetMgr.m_w0E70.Func_CCC90();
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
    g_widgetMgr.m_w0C8C.Setup(list, items);
    g_widgetMgr.m_w0D08.SetText(g_textBank->strings[0x76], false, false, 80.0f);
}

// 0xB4100: polls the pads for a typed character (0 when none); 0xB3840: continues once the passcode is sent.
int  OnlineReadPadChar();
void OnlineEnterWait();

// FUNCTION: 0x000b34f0 ?Func_B34F0@COnlineScreen3ABE34@@
// Matches through CSignInListView members (names read this-relative, the count through `users`), items by
// reference, the request flags read before the stores, and g_textBank escaped in the harness driver.
// The sign-in list's state (this on the stack): rebuilds the list from the signed-in users while
// they change, then up/down move the cursor, accept picks the entry (a user: starts selecting
// that user; the first two: the exit prompt) and back leaves the screen.
void COnlineScreen3ABE34::Func_B34F0()
{
    CSignInListView *v = (CSignInListView *)this;
    SXlUserList *users = &v->m_users;
    if (!g_xnetLink.UpdateUsers(users)) {
        g_widgetMgr.m_w0C8C.Func_E3980();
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
        g_widgetMgr.m_w0C8C.Setup(&v->m_list, v->m_items);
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
            m_380 = list->pos != 0;
            OnlineShowBackPrompt();
            m_110 = 6;
            m_37c = 3;
        } else {
            char *req = (char *)&g_screenMgr.m_s4BFC + 4;
            memset(req, 0, 0x3C);
            unsigned flags = *(unsigned *)(req + 0x18);
            *(int *)(req + 8) = 6;
            *(unsigned char *)(req + 0x1F) = 3;
            *(unsigned *)(req + 0x18) = (flags & 0xFF01FFFF) | 0x10000;
            strcpy((char *)this + 4, v->m_users.m_names[list->pos - 2]);
            g_xnetLink.Func_1B6640((const char *)this + 4);
            *(int *)((char *)this + 0x374) = list->pos - 2;
            m_110 = 2;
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

extern CVec2 g_fe_4A30F8;               // 0x004A30F8 (0, 0)
extern CVec2 g_fe_4A30F0;               // 0x004A30F0 (0, 0)

// esc602: the CVec2 temporary in a call-free inline helper (as ClearTextBoxOffset below, R11). Written in
// OnlineEnterWait's body it made OnlineEnterWait an aligned-class caller of Func_D4700, and AddHint 0xD3F30 /
// Func_D45E0 0xD45E0 lost their EBX `this` for the whole program (keep-ddmin + stub search: this object, this
// function; sublink with the helper: both EBX = game).
static __forceinline void WaitTextBoxOffset()
{
    g_feTextBoxParams.offset = CVec2(0.0f, 0.0f);
}

// FUNCTION: 0x000b3840 ?OnlineEnterWait@@YAXXZ
// (esc151: MATCH with SetupTextBox called through the member m_30 (as BuildText in frontend/textpanel.h) and
// the harness g_widgetMgr storage covering m_w7634 (online_standins.h: it overlapped g_fe_56F598))
// Leaves the open prompts and the passcode widget for the waiting state: replaces the help text
// box and its panel, and shows the wait text (0x12) with the title bar (0x76).
void OnlineEnterWait()
{
    if (g_widgetMgr.m_w0E70.m_active)
        g_widgetMgr.m_w0E70.Func_CCC90();
    if (g_widgetMgr.m_w4A30.m_active) {
        g_widgetMgr.m_w4A30.m_active = false;
        g_feFade.m_texDict.Free(g_widgetMgr.m_w4A30.m_layer + 1, g_widgetMgr.m_w4A30.Raw<void *>(0x30));
        if (g_widgetMgr.m_w4A30.Raw<void *>(0x34)) {
            g_feFade.m_texDict.Free(g_widgetMgr.m_w4A30.m_layer, g_widgetMgr.m_w4A30.Raw<void *>(0x34));
            g_widgetMgr.m_w4A30.Raw<void *>(0x34) = 0;
        }
        g_widgetMgr.m_w4A30.Raw<void *>(0x30) = 0;
    }
    // esc121: ShowTextPanel (frontend/textpanel.h) written out: the panel's texture read, then BuildText's
    // own read (`root`) and its store order.
    const unsigned short *text = g_textBank->strings[0x12];
    int texture = g_feFade.m_texDict.m_textureId;
    g_widgetMgr.m_w4A30.m_active = true;
    g_widgetMgr.m_w4A30.m_0B = false;
    int root = g_feFade.m_texDict.m_textureId;
    WaitTextBoxOffset();
    g_feTextBoxParams.scale = 1.0f;
    g_feTextBoxParams.font = g_graphicsManager.m_font;
    g_feTextBoxParams.size = krMessageTextHeight;
    g_feTextBoxParams.a = -1;
    g_feTextBoxParams.b = -1;
    // esc151: the sprite stays the member (store, then call through the member), as in BuildText.
    g_widgetMgr.m_w4A30.Raw<CFeSpriteDef *>(0x30) = g_feFade.m_texDict.Alloc(root, g_widgetMgr.m_w4A30.m_layer + 1);
    g_widgetMgr.m_w4A30.Raw<CFeSpriteDef *>(0x30)->SetupTextBox(krMessageBoxPixelWidth, &kMessagePosition, &kMessagePivot, &g_feFade,
                                                                 text, &g_feTextBoxParams, 3, 0);
    g_widgetMgr.m_w4A30.Raw<void *>(0x34) = 0;
    CFeSpriteSetup *panel = (CFeSpriteSetup *)g_feFade.m_texDict.Alloc(texture, g_widgetMgr.m_w4A30.m_layer);
    g_widgetMgr.m_w4A30.Raw<void *>(0x34) = panel;
    panel->SetupPanelEx(&kPanelAnchor, &g_fe_4A30F8, &kPanelSize, 0x1b, 0);
    g_widgetMgr.m_w0D08.SetText(g_textBank->strings[0x12], false, false, 80.0f);
    if (g_widgetMgr.m_w0A98.m_active)
        g_widgetMgr.m_w0A98.Release();
    g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x76]);
    if (g_widgetMgr.m_w0C8C.m_active)
        g_widgetMgr.m_w0C8C.Func_E3980();
    if (g_widgetMgr.m_w7634.m_active) {
        g_feFade.m_texDict.Free(g_widgetMgr.m_w7634.m_layer, g_widgetMgr.m_w7634.m_panel);
        g_widgetMgr.m_w7634.m_panel = 0;
        g_feFade.m_texDict.Free(g_widgetMgr.m_w7634.m_layer + 1, g_widgetMgr.m_w7634.m_textSprite);
        g_widgetMgr.m_w7634.m_active = false;
    }
    if (g_widgetMgr.m_w0D80.m_active) {
        CFeWidget *w = &g_widgetMgr.m_w0D80;
        w->Release();
    }
    g_widgetMgr.m_w0D80.Func_D4700(0, 0);
}

// Per message group: the text id and the prompt kind (0x003EB0D0, 8 bytes each).
struct SOnlineMessage { int textId; int prompt; };
extern SOnlineMessage g_onlineMessages[];   // 0x003EB0D0

// FUNCTION: 0x000b3a80 ?PollUserState@COnlineScreen3ABE34@@
// esc126: MATCH with the OnlineScreenAccept() helper (source order 557A68, 55927F, 557A6C); the game emits the
// 557A6C store first anyway, so the emitted store order is not the source order (hand-inlined 6C-first: 23).
// Polls the Live user: when signed in (state 5) it leaves for the screen phase and plays the cue,
// on an error it shows that error's message prompt (this=EBX).
void COnlineScreen3ABE34::PollUserState()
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
            Func_B3E70();
            break;
        }
        return;
    case 3: {
        int kind = XlUserFn_210C40(ref, XlUserFn_210BB0(ref, state));
        int group = OnlineMessageGroup(kind);
        m_114 = group;
        if (group == 6) {
            m_378++;
            if (m_378 >= 3)
                m_114 = 7;
        }
        const unsigned short *text = g_textBank->strings[g_onlineMessages[m_114].textId];
        if (g_widgetMgr.m_w0E70.m_active)
            g_widgetMgr.m_w0E70.Func_CCC90();
        int prompt = g_onlineMessages[m_114].prompt;
        if (prompt == 9)
            g_widgetMgr.m_w0E70.SetPromptTexts(prompt, text, g_textBank->strings[0x8B],
                                               g_textBank->strings[0x13E], 0xE, false);
        else
            g_widgetMgr.m_w0E70.SetPrompt(prompt, text, 0xF, false);
        m_110 = 5;
        return;
    }
    }
}

// FUNCTION: 0x000b3c40 ?Func_B3C40@COnlineScreen3ABE34@@
// The message prompt's result (this=ESI), by the message group at +0x114: confirming or backing out
// leaves with the stored result and the exit action for the group, retrying (4/1/5) selects the
// Live user again, and the back result of the other groups plays the back sound.
void COnlineScreen3ABE34::Func_B3C40()
{
    int r = g_widgetMgr.m_w0E70.Poll(0, true);
    switch (m_114) {
    case 0:
    case 3:
    case 5:
        if (r == 0 || r == 4 || r == 13) {
            OnlineShowBackPrompt();
            m_37c = 3;
            m_380 = 3;
            m_110 = 6;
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
            m_37c = 1;
            m_380 = 3;
            m_110 = 6;
        } else if (r == 1 || r == 5) {
            g_xnetLink.Func_1B6640((const char *)this + 4);
            m_110 = 2;
            OnlineEnterWait();
        }
        return;
    case 6:
        if (r == 0)
            Func_B3E70();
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
            m_37c = 3;
            m_380 = 2;
            m_110 = 6;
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

// The aligned CVec2 lives in a helper that calls nothing, so it doesn't limit the callees below Func_B3E70 (R11).
static __forceinline void ClearTextBoxOffset()
{
    CVec2 offset(0.0f, 0.0f);
    g_feTextBoxParams.offset = offset;
}

// FUNCTION: 0x000b3e70 ?Func_B3E70@COnlineScreen3ABE34@@
// Matched by permuter_tier2_1104, tidied by tools1104b (which restored size = 32.0f: the permuter's -1 matched only
// because the harness masks the float pool address; the game stores .rdata 0x3B17C8 = 32.0). What the permuter
// changed from the score-89 version (esc157-170: a function-wide EBX zero): no bool locals for the m_active tests,
// no `int root` copy (the text-box Alloc reads m_textureId itself), `a = b = -1` written separately is the same.
// Kept from before: the struct local { empty[0x1E]; name } (esc155: the name spill to [ebp-0x18]), the call-free
// ClearTextBoxOffset helper (R11), noinline + CONV_STACK_THIS (the two callers keep calling it, ret 4).
// Shows the passcode entry for the chosen account: formats the prompt text with the account's name, puts
// it in the text box with its panel (like OnlineEnterWait), resets the passcode to "0000" and enters state 3.
__declspec(noinline) void COnlineScreen3ABE34::Func_B3E70()
{
    CONV_STACK_THIS();
    CSignInScreenView *view = (CSignInScreenView *)this;
    const unsigned short *format = g_textBank->strings[12];
    const unsigned short *title = g_textBank->strings[13];
    unsigned short *buffer = view->m_370;
    struct { unsigned short empty[0x1E]; const unsigned short *name; } s;   // [ebp-0x54], name [ebp-0x18]
    s.empty[0] = 0;
    s.name = view->m_texts[view->m_374];
    WStrFormat(buffer, format, s.name ? s.name : s.empty, 0, 0, 0);
    if (g_widgetMgr.m_w0E70.m_active)
        g_widgetMgr.m_w0E70.Func_CCC90();
    if (g_widgetMgr.m_w0A98.m_active)
        g_widgetMgr.m_w0A98.Release();
    g_widgetMgr.m_w0A98.SetText(0xE, title);
    if (g_widgetMgr.m_w4A30.m_active) {
        g_widgetMgr.m_w4A30.m_active = false;
        g_feFade.m_texDict.Free(g_widgetMgr.m_w4A30.m_layer + 1, g_widgetMgr.m_w4A30.Raw<void *>(0x30));
        if (g_widgetMgr.m_w4A30.Raw<void *>(0x34)) {
            g_feFade.m_texDict.Free(g_widgetMgr.m_w4A30.m_layer, g_widgetMgr.m_w4A30.Raw<void *>(0x34));
            g_widgetMgr.m_w4A30.Raw<void *>(0x34) = 0;
        }
        g_widgetMgr.m_w4A30.Raw<void *>(0x30) = 0;
    }
    const unsigned short *text = view->m_370;
    int texture = g_feFade.m_texDict.m_textureId;
    g_widgetMgr.m_w4A30.m_active = true;
    g_widgetMgr.m_w4A30.m_0B = false;
    ClearTextBoxOffset();
    g_feTextBoxParams.scale = 1.0f;
    g_feTextBoxParams.font = g_graphicsManager.m_font;
    g_feTextBoxParams.size = krErrorTextHeight;
    g_feTextBoxParams.a = -1;
    g_feTextBoxParams.b = -1;
    g_widgetMgr.m_w4A30.Raw<CFeSpriteDef *>(0x30) = g_feFade.m_texDict.Alloc(g_feFade.m_texDict.m_textureId,
                                                                       g_widgetMgr.m_w4A30.m_layer + 1);
    g_widgetMgr.m_w4A30.Raw<CFeSpriteDef *>(0x30)->SetupTextBox(krMessageBoxPixelWidth, &kErrorPosition, &kErrorPivot, &g_feFade,
                                                                 text, &g_feTextBoxParams, 3, 0);
    g_widgetMgr.m_w4A30.Raw<void *>(0x34) = 0;
    CFeSpriteSetup *panel = (CFeSpriteSetup *)g_feFade.m_texDict.Alloc(texture, g_widgetMgr.m_w4A30.m_layer);
    g_widgetMgr.m_w4A30.Raw<void *>(0x34) = panel;
    panel->SetupPanelEx(&kErrorPanelAnchor, &g_fe_4A30F0, &kErrorPanelSize, 0x1b, 0);
    if (g_widgetMgr.m_w7634.m_active) {
        g_feFade.m_texDict.Free(g_widgetMgr.m_w7634.m_layer, g_widgetMgr.m_w7634.m_panel);
        g_widgetMgr.m_w7634.m_panel = 0;
        g_feFade.m_texDict.Free(g_widgetMgr.m_w7634.m_layer + 1, g_widgetMgr.m_w7634.m_textSprite);
        g_widgetMgr.m_w7634.m_active = false;
    }
    g_widgetMgr.m_w7634.Init();
    if (g_widgetMgr.m_w0D80.m_active)
        g_widgetMgr.m_w0D80.Release();
    g_widgetMgr.m_w0D80.Func_D4700(1, 0);
    g_widgetMgr.m_w0D08.SetText(title, true, false, 80.0f);
    strcpy(m_passcode, "0000");
    m_38c = 0;
    m_110 = 3;
}

// 0xB4100's pad scan, expanded eight times: the pad list of every pad (CInput::GetPads with
// player -1, inlined) and whether any of them has the menu repeat slot pressed.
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

// FUNCTION: 0x000b4350 ?Func_B4350@COnlineScreen3ABE34@@
// (esc84: MATCH once the 0xD5AD0 Release stand-in is a leaf that reads `this` as a shift count: the game
// pushes ECX after the call because the real leaf never writes ECX.)
// Passcode entry (state 3): appends the typed pad character (shown as `*`), accepts the four-character
// code with A (sends it, state 2), and removes the last character / leaves with B.
void COnlineScreen3ABE34::Func_B4350()
{
    int c = OnlineReadPadChar();
    int &count = *(int *)((char *)this + 0x38C);
    if (count < 4 && c != 0) {
        ((char *)this + 0x384)[count] = (char)c;
        count++;
        if (g_widgetMgr.m_w7634.m_1C < 4) {
            g_widgetMgr.m_w7634.m_text.c[g_widgetMgr.m_w7634.m_1C] = '*';
            g_widgetMgr.m_w7634.m_1C++;
        }
        if (count != 4)
            goto back;
        g_widgetMgr.m_w0D80.Release();
        g_widgetMgr.m_w0D80.Func_D4700(0x4001, 0);
    }
    if (count == 4 && g_game.input.MenuAccept(0)) {
        g_xnetLink.Func_1B6750((char *)this + 0x384);
        m_110 = 2;
        OnlineEnterWait();
        return;
    }
back:
    if (g_game.input.MenuBack(0)) {
        if (count > 0) {
            if (count == 4) {
                g_widgetMgr.m_w0D80.Release();
                g_widgetMgr.m_w0D80.Func_D4700(1, 0);
            }
            count--;
            ((char *)this + 0x384)[count] = 0;
            if (g_widgetMgr.m_w7634.m_1C > 0) {
                g_widgetMgr.m_w7634.m_1C--;
                g_widgetMgr.m_w7634.m_text.c[g_widgetMgr.m_w7634.m_1C] = ' ';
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

// FUNCTION: 0x000b44d0 ?Func_B44D0@COnlineScreen3ABE34@@
// Starts the lobby connection once the session is up, then continues the sign-in (this ESI).
void COnlineScreen3ABE34::Func_B44D0()
{
    if (g_netSession.Func_FC5D0(1) == 1) {
        m_110 = 1;
        g_netSession.m_lobby.Func_1B9480(0x4D2, NetSessionLobbyCallbackA, &g_netSession,
                                         NetSessionLobbyCallbackB, &g_netSession, g_language);
        Func_B3340();
    }
}

// FUNCTION: 0x000b4520 ?OnlineShowBackPrompt@@
// Pads (`push ecx`) because it calls SetPromptTexts (W) directly: the written-out prompt form (esc97).
void OnlineShowBackPrompt()
{
    if (g_widgetMgr.m_w0E70.m_active)
        g_widgetMgr.m_w0E70.Func_CCC90();
    FE_SET_PROMPT_DIRECT(7, g_textBank->strings[0x86], 5, false);
}

// FUNCTION: 0x000b4590 ?PollExitPrompt@COnlineScreen3ABE34@@
// (m31: matched by shaping the 0x63B00 stand-in like the real body (fade fields stored, result<3 test) and calling PollExitPrompt from the unaligned HarnessEntry, not from the aligned helper (R11 sent the byte flag to the stack))
// Polls the exit prompt: confirming (4) runs the screen's exit action (reboot into the dashboard
// or log off), 5 leaves the screen with the stored result.
void COnlineScreen3ABE34::PollExitPrompt()
{
    int r = g_widgetMgr.m_w0E70.Poll(0, true);
    if (r == 4) {
        switch (m_380) {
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
        FeStartScreenBack(&g_feFade, m_37c, false);
    }
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
SOnlineMessage g_onlineMessages[10] = {                  // 0x003EB0D0
    { 138, 9 }, { 4, 4 }, { 5, 2 }, { 6, 4 }, { 7, 7 }, { 8, 4 }, { 9, 2 }, { 142, 2 }, { 10, 2 }, { 11, 2 },
};
CVec2 g_fe_4A30F0(0.0f, 0.0f);                           // 0x004A30F0
CVec2 g_fe_4A30F8(0.0f, 0.0f);                           // 0x004A30F8
// ==== end of data ====
