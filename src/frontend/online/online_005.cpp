// Online front-end: opening the lobby list screen's menu (config/tu_split.csv 0xADFE0-0xAE320, no
// XCU segment).
#include "core/conv.h"
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/flow_p15.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/felobby.h"
#include "frontend/C_vt_003AB4C0.h"
#include "frontend/online/onlinefe.h"
#include "frontend/online/screens_C_vt_003ABF04.h"      // g_feTextHeap, RawAt
#include "core/textbank.h"
#include "cg1/unicode.h"
#include "cg1/lobbyclient.h"
#include "net/netsession_min.h"

extern char g_fe_559F8C[];                      // 0x00559F8C
extern CFeHelpText g_fe_46889C;                 // 0x0046889C the single help entry

// The part of the lobby list screen that the menu uses.
struct SListMenuView
{
    char       pad[0xC04];
    CFeListPos list;                    // +0xC04
    CMenuItem  items[2];                // +0xC08
};
typedef char CheckSize_SListMenuView[sizeof(SListMenuView) == 0xC18 ? 1 : -1];

// FUNCTION: 0x000adfe0 ?OnlineListOpenOn@@YG_NPAXPBD@Z (NONMATCHING first 100 instructions equal incl. frame/convention; differs in (a) the help-bar text load/store schedule (game loads strings[0x360/4] into EAX before the pos store, text store after it), (b) the prompt text block register order (game: textbank in EDX, strings in EAX, button index in ESI), (c) layout of the lobby-tracker tail: the game falls through to the state=3 block and shares one `mov al,1; ret 8` epilogue placed after it, with the m_4b4=false arm at the end; ours inlines a second epilogue; tried: pointer locals vs typed view of the screen, per-block strings locals, started-flag in two polarities, early return)
// Opens the menu of the lobby list screen `screen` ("Searching" panel, one menu item, help bar and
// prompt buttons) for the lobby name `name`, then asks the lobby tracker to start; the prompt
// changes once the request is accepted.
bool __stdcall OnlineListOpenOn(void *screen, const char *name)
{
    if (g_feCurrentScreen == (void *)g_fe_559F8C) {
        g_feFade.Reset();
        g_feFlag_55927D = false;
    }
    g_feCurrentScreen = screen;
    g_feFlag_55927F = false;
    g_feScreenTimer = 0.0f;
    g_feScreenPhase = 2;
    unsigned short **slots = &RawAt<unsigned short *>(screen, 0x5C);
    int left = 6;
    do {
        unsigned short *text = g_feTextHeap;
        g_feTextHeap += 0x10;
        *slots = text;
        slots++;
    } while (--left);
    slots = &RawAt<unsigned short *>(screen, 0x860);
    left = 7;
    do {
        unsigned short *text = g_feTextHeap;
        g_feTextHeap += 0x18;
        slots[-0x95] = text;
        text = g_feTextHeap;
        g_feTextHeap += 0x2C;
        *slots = text;
        slots++;
    } while (--left);
    unsigned short *nameText = g_feTextHeap;
    g_feTextHeap += 0x20;
    RawAt<unsigned short *>(screen, 0xC18) = nameText;
    Utf8ToUnicode(name, nameText, 0x20);

    SListMenuView *view = (SListMenuView *)screen;
    CFeListPos *list = &view->list;
    CMenuItem *items = view->items;
    list->pos = 0;
    list->count = 2;
    items[0].text = g_textBank->strings[0x6D4 / 4];
    items[0].enabled = false;
    items[0].highlight = false;
    view->items[1].text = g_textBank->strings[0x140 / 4];
    view->items[1].enabled = false;
    view->items[1].highlight = false;
    g_widgetMgr.m_w0AC4.Setup(84.0f, 240.0f, 30.0f, 40.0f, list, items, false, 156.0f, false);

    g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x338 / 4]);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x105, 3);
    g_widgetMgr.m_w0A7C.Refresh();

    g_fe_46889C.list.pos = 0;
    g_fe_46889C.text = g_textBank->strings[0x360 / 4];
    g_fe_46889C.list.count = 1;
    g_widgetMgr.m_w0D08.SetHelp(&g_fe_46889C, 80.0f, &g_fe_46889C.list, 0);

    const unsigned short *const *strings = g_textBank->strings;
    const unsigned short *prompt = g_textBank->strings[0x2624 / 4];
    const unsigned short *button1 = 0;
    const unsigned short *button2 = 0;
    if (g_promptButtons[0].first <= 9)
        button1 = strings[g_buttonTextIds[g_promptButtons[0].first]];
    if (g_promptButtons[0].second <= 9)
        button2 = strings[g_buttonTextIds[g_promptButtons[0].second]];
    g_widgetMgr.m_w0E70.SetPromptTexts(0, prompt, button1, button2, 0xF, false);

    RawAt<char>(screen, 0xC1C) = 0;
    bool started = true;
    if (LobbyTrackerReady(g_netSession.m_lobby.m_4b0) > 0) {
        if (LobbyTrackerRequest(g_netSession.m_lobby.m_4b0, 0, name) == 0) {
            CLobbyClient *lobby = &g_netSession.m_lobby;
            lobby->m_busy = true;
            lobby->m_aborted = false;
            lobby->m_failed = false;
            lobby->m_resultReady = false;
            lobby->m_resultCount = 0;
            lobby->m_4b4 = true;
            if (lobby->GetRequestStatus() != 1)
                started = false;
        } else {
            g_netSession.m_lobby.m_4b4 = false;
        }
    }
    if (started) {
        RawAt<char>(screen, 0xC1C) = 3;
        if (g_widgetMgr.m_w0E70.m_active)
            g_widgetMgr.m_w0E70.Func_CCC90();
        if (g_widgetMgr.m_w0AC4.m_active)
            g_widgetMgr.m_w0AC4.Release();
        if (g_widgetMgr.m_w49D0.m_active)
            g_widgetMgr.m_w49D0.Func_ED140();
        const unsigned short *const *strings2 = g_textBank->strings;
        prompt = strings2[0x2748 / 4];
        button1 = 0;
        button2 = 0;
        if (g_promptButtons[2].first <= 9)
            button1 = strings2[g_buttonTextIds[g_promptButtons[2].first]];
        if (g_promptButtons[2].second <= 9)
            button2 = strings2[g_buttonTextIds[g_promptButtons[2].second]];
        g_widgetMgr.m_w0E70.SetPromptTexts(2, prompt, button1, button2, 0, false);
    }
    return true;
}
