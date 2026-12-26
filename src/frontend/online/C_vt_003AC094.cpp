// Online option-list screen C_vt_003AC094 (config/tu_split.csv tu 269, 0xAE320-0xAF4D0,
// .CRT$XCU segment 254: headers H1 H2 H3 H5 H4 H6).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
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
#include "core/consts/oldnames.h"
#include "core/maths.h"
#include "frontend/online/screens_C_vt_003AC094.h"
#include "core/textbank.h"
#include "cg1/wstring.h"
#include "camera/cartables.h"
#include "frontend/fecommon.h"
#include "frontend/fetext.h"
#include "frontend/C_vt_003ABEE4.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "net/netsession_min.h"
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "audio/sfxplayer.h"
#include "game/raceobj.h"
#include "cg1/cgsid.h"
#include "cg1/fenode.h"
#include "frontend/fedraw.h"
#include "track/texdict.h"
#include "frontend/fesprite.h"
#include "frontend/feicons.h"
#include <string.h>
#include <stdlib.h>
#include "render/graphicsmgr.h"
#include "core/inobject.h"
#include "core/conv.h"
#include "frontend/flow_p15.h"
#include "frontend/felobby.h"
#include "frontend/C_vt_003AB4C0.h"
#include "frontend/online/onlinefe.h"
#include "frontend/online/screens_C_vt_003ABF04.h"      // g_feFade.m_strings.m_next, RawAt
#include "cg1/unicode.h"
#include "cg1/lobbyclient.h"

// The file's own constants, in the game's order (row 267 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krCellTextHeight  = 20.0f;
const float krTitleTextHeight = 20.0f;
extern const wchar_t kNoOptionText[] = L"---";  // 0x00394570 (p5x: a constant array in the game)

const float krRowFade = krFadeLevel * (2.0f / 3.0f);                    // 0x0056F230 0.233333
const float krIconSpan = krTilePixels * 7.0f;                           // 0x0056F208 112
const float krPictureMiddleYB = krIconSpan * 0.5f;                      // 0x0056F1F4 56
const float krValueRise = krTilePixels * 1.5f;                          // 0x0056F228 24

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants267(float r) { return r * krPopupWidth; }

// ---- online_005.cpp until q2x (tools/filemerge.py) ----
#define g_fe_559F8C IN_OBJECT(g_screenMgr, 0xbfc, char (*)[])  // 0x00559F8C
extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_fe_46889C IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C the single help entry

// The part of the lobby list screen that the menu uses.
struct SListMenuView
{
    char       pad[0xC04];
    CFeListPos list;                    // +0xC04
    CMenuItem  items[2];                // +0xC08
};
typedef char CheckSize_SListMenuView[sizeof(SListMenuView) == 0xC18 ? 1 : -1];

// FUNCTION: 0x000adfe0 ?OnlineListOpenOn@@YG_NPAXPBD@Z
// esc141: the help text read into a local before the pos store (84 -> 52). esc143: the tracker tail tests
// the request status itself (`int status = 1; ... status = GetRequestStatus(); if (status == 1)`): one
// shared epilogue after the state=3 block as the game; a bool `started` gave a second epilogue (52) or a
// setcc (30).
// Opens the menu of the lobby list screen `screen` ("Searching" panel, one menu item, help bar and
// prompt buttons) for the lobby name `name`, then asks the lobby tracker to start; the prompt
// changes once the request is accepted.
bool __stdcall OnlineListOpenOn(void *screen, const char *name)
{
    if (g_feFade.m_screen == (void *)g_fe_559F8C) {
        g_feFade.Reset();
        g_feFade.m_19fd = false;
    }
    g_feFade.m_screen = screen;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = 2;
    unsigned short **slots = &RawAt<unsigned short *>(screen, 0x5C);
    int left = 6;
    do {
        unsigned short *text = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 0x10;
        *slots = text;
        slots++;
    } while (--left);
    slots = &RawAt<unsigned short *>(screen, 0x860);
    left = 7;
    do {
        unsigned short *text = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 0x18;
        slots[-0x95] = text;
        text = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 0x2C;
        *slots = text;
        slots++;
    } while (--left);
    unsigned short *nameText = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x20;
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
    g_widgetMgr.m_w0AC4.Setup(krMenuIndent, 240.0f, krMenuGapX, krMenuGapY, list, items, false, 156.0f, false);

    g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x338 / 4]);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x105, 3);
    g_widgetMgr.m_w0A7C.Refresh();

    const unsigned short *help = g_textBank->strings[0x360 / 4];
    g_fe_46889C.list.pos = 0;
    g_fe_46889C.text = help;
    g_fe_46889C.list.count = 1;
    g_widgetMgr.m_w0D08.SetHelp(&g_fe_46889C, krPopupTop, &g_fe_46889C.list, 0);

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
    int status = 1;                         // started unless the request is pending
    if (LobbyTrackerGetRows(g_netSession.m_lobby.m_4b0) > 0) {
        if (LobbyTrackerSetColumn(g_netSession.m_lobby.m_4b0, 0, name) == 0) {
            CLobbyClient *lobby = &g_netSession.m_lobby;
            lobby->m_busy = true;
            lobby->m_aborted = false;
            lobby->m_failed = false;
            lobby->m_resultReady = false;
            lobby->m_resultCount = 0;
            lobby->m_4b4 = true;
            status = lobby->GetRequestStatus();
        } else {
            g_netSession.m_lobby.m_4b4 = false;
        }
    }
    if (status == 1) {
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
// ---- end of it ----

// The caption text ids (0x3EB058, initialised data).
static int s_captionIds[15] = { 0x4b0, 0x4b1, 0x4b4, 0x4ba, 0x4bc, 0x4be, 0x4bf, 0x4c5,
                                0x4c6, 0x4c7, 0x4ca, 0x4cc, 0x4cf, 0x4d5, 0x4d7 };

extern const int g_carTextIds[];        // 0x0039FFB8 (.rdata: text id per car)
extern const int g_optionTextIds[];     // 0x0039ED70 (.rdata: 36 text ids)

// esc600: IntToWStr written in an inline candidate. The aligned Func_AE800 called it directly through
// FORMAT_SIGNED, which took IntToWStr's dst out of EAX for the whole program (sublink string_001 + this TU; the
// game keeps EAX). Same rule as worldtime's RaceMsgDigits (esc598); harness scores unchanged.
static __forceinline void StatDigits(UTF16 *p, unsigned n)
{
    IntToWStr(p, n, 1, g_thousandSep);
}

// Formats a signed number with the thousands separator (the game shares this tail between the cases).
// A macro (a helper function was tried too).
#define FORMAT_SIGNED(dst, val)                     do {                                                UTF16 *p_ = (dst);                              int v_ = (val);                                 if (v_ < 0) {                                       v_ = -v_;                                       *p_++ = g_minusSign;                        }                                               StatDigits(p_, v_);        } while (0)

// FUNCTION: 0x000ae320 ?Slot0@COnlineScreen3AC094@@UAEXXZ
// SetupDefault (0xF0E70) is declared (list, items, width): the game sets items=ECX up before list=EDX.
// The list screen's update (this = ECX, virtual slot 0), by the screen state at +0xC1C: 0 reads the
// 16 option values from the lobby tracker (or fails to the prompt), 3 waits for the prompt, 1 asks
// the kick question and 2 browses the list (back / up / down).
void COnlineScreen3AC094::Slot0()
{
    if (g_feFade.m_phase != 5)
        return;
    COnlinePlayerInput *player = &g_onlinePlayers[g_onlineActivePlayer];
    switch (m_c1c) {
    case 0: {
        CLobbyClient *lobby = &g_netSession.m_lobby;
        switch (lobby->GetRequestStatus()) {
        case 0:
            return;
        case 2: {
            memset(&m_04, 0, 0x40);
            int *value = &m_04;
            for (unsigned i = 0; i < 16; i++) {
                char buf[0x20];
                if (!LobbyTrackerGetCell(g_netSession.m_lobby.m_4b0, 0, i, buf, 0x20))
                    goto fail;
                if (lobby->GetRequestStatus() == 1)
                    goto fail;
                *value = atoi(buf);
                value++;
            }
            m_c1c = 1;
            if (g_widgetMgr.m_w0E70.m_active)
                g_widgetMgr.m_w0E70.Func_CCC90();
            if (m_0c < 0 || m_0c > 0x43)
                m_0c = 0;
            if (m_20 < 0 || m_20 > 0x43)
                m_20 = 0;
            if (m_18 < 0 || m_18 > 0x24)
                m_18 = 0;
            Func_AE800();
            return;
        }
        case 1:
        fail: {
            m_c1c = 3;
            if (g_widgetMgr.m_w0E70.m_active)
                g_widgetMgr.m_w0E70.Func_CCC90();
            if (g_widgetMgr.m_w0AC4.m_active)
                g_widgetMgr.m_w0AC4.Release();
            if (g_widgetMgr.m_w49D0.m_active)
                g_widgetMgr.m_w49D0.Func_ED140();
            const unsigned short *text = g_textBank->strings[0x9D2];
            const unsigned short *button2 = 0;
            const unsigned short *button1 = 0;
            if (g_promptButtons[2].first <= 9)
                button1 = g_textBank->strings[g_buttonTextIds[g_promptButtons[2].first]];
            if (g_promptButtons[2].second <= 9)
                button2 = g_textBank->strings[g_buttonTextIds[g_promptButtons[2].second]];
            g_widgetMgr.m_w0E70.SetPromptTexts(2, text, button1, button2, 0, false);
            return;
        }
        }
        return;
    }
    case 3:
        if (g_widgetMgr.m_w0E70.Poll(0, true))
            return;
        g_feFade.m_result = 3;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 4;
        PlayFeBackSound();
        return;
    case 1:
        if (player->m_40) {
            if (m_pos.pos == 0) {
                if (g_widgetMgr.m_w0AC4.m_active)
                    g_widgetMgr.m_w0AC4.Release();
                g_widgetMgr.m_w0D80.Func_D5DA0(0x101, 3);
                Func_AF090();
                return;
            }
            g_feFade.m_result = 1;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 3;
            g_feFade.m_pad = g_game.input.m_b38;
            PlayFeStartSound();
            return;
        }
        if (player->m_58) {
            g_feFade.m_result = 3;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 4;
            PlayFeBackSound();
            return;
        }
        if (player->m_28 && m_pos.Prev())
            return;
        if (player->m_34)
            m_pos.Next();
        return;
    case 2:
        if (g_game.input.MenuBack(0)) {
            if (g_widgetMgr.m_w0AC4.m_active)
                g_widgetMgr.m_w0AC4.Release();
            g_widgetMgr.m_w0D80.Func_D5DA0(0x105, 3);
            g_widgetMgr.m_w0AC4.SetupDefault(&m_pos, (CMenuItem *)m_c08, krMenuTotalWidth);
            Func_AE800();
            return;
        }
        if (g_game.input.MenuUp(0)) {
            if (m_index > 0) {
                g_sfx.Func_141400();
                m_index = m_index - 1;
                UpdateList();
            }
            return;
        }
        if (g_game.input.MenuDown(0)) {
            if (m_index < 14) {
                g_sfx.Func_141400();
                m_index = m_index + 1;
                UpdateList();
            }
        }
        return;
    }
}

struct CFeStyledCell;
struct CFeIconXform; struct CFeStyledCell; struct CFeTextCell;      // cell callback argument types (cg1/fenode.h)
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);   // 0x1C3750
void FeDrawCellText(CVec2 *out, int unused, CFeStyledCell *cell);      // 0x1C4750 (cdecl)
void DrawFeCellTextFit(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeTextCell *cell);               // 0x1C4030 (address only: the title row's draw callback)

// esc682 (esc568 wrapper; tools/hubscan.py depth-2 culprit of WStrFormat 0x1B2FF0's EBX): the aligned Func_AE800
// called FormatTextArgs 0x7CC90 directly.
static __forceinline void StatTotalText(int total, unsigned short *out, const unsigned short *fmt, int rest)
{
    FormatTextArgs(&total, out, fmt, &rest);
}

// FUNCTION: 0x000ae800 ?Func_AE800@COnlineScreen3AC094@@QAEXXZ
// i4o 194 -> MATCH: a block of its own from the title mark to the icon (the name buffer then shares the slots of the CVec2
// temporaries before and after it), the header stores in the original's order, the row records written in full, and
// g_feTextures escaped in the harness (the game loads it only after the icon's stores).
// w55c 274 -> 194 (and Func_AEE30 123 -> 57): the harness FormatMoney / IntToWStr stand-ins were opaque (g_ecClob),
// so g_minusSign / g_thousandSep were reloaded per site; both are now call-free leaves (IntToWStr the real body via
// common/inttowstr_leaf.h INTTOWSTR_REAL_BODY) and the game's SI/DI hoist appears. FORMAT_SIGNED negates before
// the minus-sign store (the game's `neg ecx; mov [eax],si`). StatTotalText takes total/rest by value (the
// game's late `mov [esp+..],0xAD` just before the call).
// (this=EBX) Fills the six caption/value texts of the options screen, builds its six-row list layout
// (the title row shows the selected car's name and icon) and opens the text box over it.
void COnlineScreen3AC094::Func_AE800()
{
    m_c1c = 1;
    m_caption[0] = g_textBank->strings[0x198];
    m_buf[0][0] = 0;
    m_caption[1] = g_textBank->strings[0x199];
    {
        const UTF16 *src = *(const UTF16 *const *)(m_c08 + 0x10);
        UTF16 *dst = m_buf[1];
        *dst = *src;
        while (*src != 0) {
            src++;
            dst++;
            *dst = *src;
        }
    }
    m_caption[2] = g_textBank->strings[0x4B0];
    FORMAT_SIGNED(m_buf[2], m_04);
    m_caption[3] = g_textBank->strings[0x4B1];
    FormatMoney(m_buf[3], m_08);
    m_caption[4] = g_textBank->strings[0x249];
    FORMAT_SIGNED(m_buf[4], m_10);
    m_caption[5] = g_textBank->strings[0x4BE];
    StatTotalText(m_30 + m_2c, m_buf[5], g_textBank->strings[0x3B5], 0xAD);
    m_list6.count = 6;
    m_list6.items = m_list6.itemArr;
    m_list6.footer = &m_list6.footerObj;
    m_list6.mode = 2;
    m_list6.rows = m_list6.rowArr;
    m_list6.m_1c = m_440;
    *(CVec2 *)&m_list6.posX = CVec2(-1.0f, -1.0f);
    m_list6.footerObj.b = 144.0f;
    m_list6.footerObj.a = 40.0f;
    m_list6.footerObj.c = false;
    m_list6.footerObj.d = 8.0f;
    m_list6.footerObj.e = 144.0f;
    m_list6.footerObj.f = false;
    m_list6.itemArr[0].x = 0.0f;
    m_list6.itemArr[0].flag = false;
    m_list6.itemArr[0].y = 80.0f;
    for (int i = 1; i < 6; i++) {
        m_list6.itemArr[i].x = 8.0f;
        m_list6.itemArr[i].y = 32.0f;
        m_list6.itemArr[i].flag = false;
    }
    for (int i = 0; i < 6; i++) {
        for (int j = 0; j < 2; j++) {
            const UTF16 *text;
            if (j == 0) {
                text = m_caption[i];
                m_cells[i * 2 + j].pivot = CVec2(0.0f, 0.5f);
            } else {
                text = m_buf[i];
                m_cells[i * 2 + j].pivot = CVec2(1.0f, 0.5f);
            }
            m_cells[i * 2 + j].colour = g_feFade.colour;
            m_cells[i * 2 + j].text = text;
            m_cells[i * 2 + j].height = krCellTextHeight;
            m_cells[i * 2 + j].font = g_graphicsManager.m_fontSmall;
            m_cells[i * 2 + j].style = 0;
        }
    }
    for (char i = 0; i < 6; i++) {
        m_list6.rowArr[i].draw0 = (void *)DrawFeCellFitB;
        m_list6.rowArr[i].text0 = (void *)FeDrawCellText;
        m_list6.rowArr[i].cell0 = &m_cells[i * 2];
        m_list6.rowArr[i].draw1 = (void *)DrawFeCellFitB;
        m_list6.rowArr[i].text1 = (void *)FeDrawCellText;
        m_list6.rowArr[i].cell1 = &m_cells[i * 2 + 1];
    }
    {
        char name[13];
        m_titleMark.pos = CVec2(0.0f, 0.0f);
        m_titleMark.font = g_graphicsManager.m_font;
        m_titleMark.scale = 1.0f;
        m_titleMark.height = krTitleTextHeight;
        m_titleMark.a = -1;
        m_titleMark.b = -1;
        m_title.colour = g_feFade.colour;
        m_title.pivot = CVec2(0.0f, 0.5f);
        m_title.w = 144.0f;
        m_title.h = 144.0f;
        m_title.text = m_caption[0];
        m_title.m_28 = 1;
        m_title.m_2c = 0;
        m_title.mark = &m_titleMark;
        m_list6.rowArr[0].draw0 = (void *)DrawFeCellTextFit;
        m_list6.rowArr[0].text0 = (void *)FeTextCellSize;
        m_list6.rowArr[0].cell0 = (CListCell *)&m_title;
        CgsID id = 0;
        if (m_0c != -1 && m_0c < NUM_CARS)
            id = g_carIds[m_0c];
        if (id == 0)
            id = 0x5B55839B95EB4000ui64;
        CgsIDToString(id, name);
        for (char *p = name + 11; *p == ' ' && p >= name; p--)
            *p = 0;
        m_icon.colour = g_feFade.m_white;
        m_icon.pivot = CVec2(krIconSpan, krPictureMiddleYB);
        m_icon.m_18 = CVec2(1.0f, 0.5f);
        m_icon.m_20 = CVec2(0.0f, 0.0f);
        m_icon.m_28 = CVec2(1.0f, 1.0f);
        m_iconTex = g_feTextures->Find(name);
        m_list6.rowArr[0].draw1 = (void *)DrawFeIcon;
        m_list6.rowArr[0].text1 = (void *)FeDrawIconTextAt;
        m_list6.rowArr[0].cell1 = (CListCell *)&m_icon;
    }
    if (g_widgetMgr.m_w49D0.m_active)
        g_widgetMgr.m_w49D0.Func_ED140();
    {
        CVec2 size, pivot, anchor;
        size.x = 352.0f;
        size.y = 272.0f;
        pivot.x = 0.0f;
        pivot.y = 0.0f;
        anchor.x = 256.0f;
        anchor.y = 96.0f;
        g_widgetMgr.m_w49D0.Func_ECE60(&m_list6, &anchor, &pivot, &size, m_608, m_sprites6);
    }
}

// esc602: FormatDistanceText/FormatCountText (both reach IntToWStr) called through inline candidates. Together with
// screens_021 (their home) this object took IntToWStr 0x1B2EF0's dst out of EAX (keep-ddmin pair C_vt_003AC094 +
// screens_021); with these wrappers the sublink gives IntToWStr eax ecx (= game). Same rule as StatDigits above.
static __forceinline void OptDistance(UTF16 *d, float m) { FormatDistanceText(d, m); }
static __forceinline void OptCount(UTF16 *d, int v) { FormatCountText(d, v); }
static __forceinline void OptMoney(UTF16 *d, int v) { FormatMoney(d, v); }
static __forceinline void OptBankText(UTF16 *d, int a, int b) { FormatBankText(d, a, b); }

// A signed number with the thousands separator (the function form of FORMAT_SIGNED).
static __forceinline void SignedText(UTF16 *dst, int value)
{
    if (value < 0) {
        value = -value;
        *dst++ = g_minusSign;
    }
    StatDigits(dst, value);
}

// The text id of a track (0x4E9 for an unknown one) and of a car (0x4EA).
static __forceinline int TrackTextId(int track)
{
    return track > -1 ? g_optionTextIds[track] : 0x4E9;
}

static __forceinline int CarTextId(int car)
{
    return car > -1 ? g_carTextIds[car] : 0x4EA;
}

// FUNCTION: 0x000aee30
// j1o 57 -> MATCH: the signed numbers through an inline function, not the macro, with GetCarId's real body in the harness
// (57 -> 23: this = EAX, index = ECX); the text ids of cases 9 and 11 through the inline `x > -1 ? table[x] : unknown`
// of case 7, whose own test folds away (the bank is then loaded first: 1); WStrNCpy's real body in the harness (0).
// (Older, answered by that: i1o 57 unchanged: 14 parameter orders / static forms (57-108), the real GetCarId and WStrNCpy bodies, text locals, an unsigned switch. Older: structure and every case body match except register roles: with IntToWStr's real convention (value=ECX) we get this=ECX/index=EAX (game this=EAX/index=ECX) and the bank/table loads of cases 9, 11 are ordered bank-first; with a value=EDX stand-in the roles matched; tried: macro vs forceinline helper, unsigned value, bank local, inline_depth(0) for the out-of-line WStrCpy; esc351: every copy is the plain WStrCopy (0x1B2DF0; the game cross-jumps the caption copy into case 7's call and all "--" fallbacks into one `mov ecx,L"--"` block, which needs one callee symbol: mixing the header-inline WStrCpy COMDAT and WStrCopy kept them apart) 149 -> 123; left: the this/index role swap and case 6 (m_34) cross-jumped into case 13's sign tail (the game keeps case 6 separate: `mov dx,[minus]; neg ecx; mov [esi],dx` vs case 13 `mov ax,..; mov [esi],ax; neg ecx`); case 6 with neg-before-store is the same code (123))
// Writes the text of option `index` into dst: with flag 0 its caption, otherwise its current value
// (this = EAX, index = ECX under LTCG).
bool COnlineScreen3AC094::Func_AEE30(int index, UTF16 *dst, int flag)
{
    if (flag == 0) {
        const UTF16 *text = g_textBank->strings[s_captionIds[index]];
        if (text) {
            WStrCopy(dst, text);
        } else {
            dst[0] = '?';
            dst[1] = 0;
        }
        return true;
    }
    const UTF16 *text;
    switch (index) {
    case 0:
        SignedText(dst, m_04);
        break;
    case 1:
        OptMoney(dst, m_08);
        break;
    case 2:
        SignedText(dst, m_10);
        break;
    case 3:
        SignedText(dst, m_24);
        break;
    case 4:
        SignedText(dst, m_28);
        break;
    case 5:
        OptBankText(dst, m_30 + m_2c, 0xad);
        break;
    case 6:
        SignedText(dst, m_34);
        break;
    case 7: {
        CgsID id = GetCarId(m_0c);
        if (id == 0)
            id = 0x5B55839B95EB4000ULL;
        int car = FindCarIndex(id);
        text = 0;
        if (car != -1) {
            int textId = CarTextId(car);
            text = g_textBank->strings[textId];
        }
        if (!text)
            text = kNoOptionText;   // esc391 BEHAVIOUR FIX: the game's fallback is "---" (0x394570, mov ecx at 0xAEF3D), was "--"
        WStrCopy(dst, text);
        break;
    }
    case 8:
        if (m_14 > 0) {
            OptDistance(dst, (float)m_14);
            break;
        }
        WStrCopy(dst, kNoOptionText);
        break;
    case 9:
        if (m_14 > 0 && m_18 > -1 && m_18 < 0x24) {
            int textId = TrackTextId(m_18);
            text = g_textBank->strings[textId];
            WStrNCpy(dst, text, 0x18);
            break;
        }
        WStrCopy(dst, kNoOptionText);
        break;
    case 10:
        if (m_1c > 0) {
            OptDistance(dst, (float)m_1c);
            break;
        }
        WStrCopy(dst, kNoOptionText);
        break;
    case 11:
        if (m_1c > 0 && m_20 > -1 && m_20 < 0x43) {
            int textId = CarTextId(m_20);
            text = g_textBank->strings[textId];
            if (text) {
                WStrCopy(dst, text);
                break;
            }
        }
        WStrCopy(dst, kNoOptionText);
        break;
    case 12:
        OptBankText(dst, m_38, 0x14);
        break;
    case 13:
        SignedText(dst, m_3c);
        break;
    case 14:
        OptCount(dst, m_40);
        break;
    }
    return true;
}

struct CFeStyledCell;
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);   // 0x1C3750
void FeDrawCellText(CVec2 *out, int unused, CFeStyledCell *cell);      // 0x1C4750 (cdecl)

// FUNCTION: 0x000af090 ?Func_AF090@COnlineScreen3AC094@@QAE_NXZ
// i4o 42 -> MATCH: the cell pivots are CVec2 temporaries inside the row loop (VC stores the constant pair once in front of
// the loop, which had looked like function-scope locals), the box vectors have a block of their own (all three sets
// share the slots +0x18 / +0x20 / +0x28), and the (-1, -1) pair is built before m_1c is set and copied after it.
// (this=ESI)
// Builds the list layout (seven item records, the footer and the seven rows of two styled cells),
// shows the scrolling text box (g_widgetMgr+0x49D0) over it and fills the rows.
bool COnlineScreen3AC094::Func_AF090()
{
    m_c1c = 2;
    m_list.mode = 2;
    m_list.count = 7;
    m_list.items = m_list.itemArr;
    m_list.rows = m_list.rowArr;
    m_list.footer = &m_list.footerObj;
    CVec2 start(-1.0f, -1.0f);
    m_list.m_1c = m_440;
    *(CVec2 *)&m_list.posX = start;
    m_list.footerObj.a = 48.0f;
    m_list.footerObj.b = 304.0f;
    m_list.footerObj.e = 176.0f;
    m_list.footerObj.c = false;
    m_list.footerObj.d = 0.0f;
    m_list.footerObj.f = false;
    for (int i = 0; i < 7; i++) {
        m_list.itemArr[i].x = 8.0f;
        m_list.itemArr[i].y = 24.0f;
        m_list.itemArr[i].flag = false;
    }
    for (int i = 0; i < 7; i++) {
        CVec4 colour;
        if (i == 3) {
            colour = g_feFade.m_selected;
        } else {
            colour = g_feFade.colour;
            colour.w = 1.0f - AbsInt(i - 3) * krRowFade;
        }
        m_cellA[i].pivot = CVec2(0.0f, 0.5f);
        m_cellA[i].colour = colour;
        m_cellA[i].text = m_text[i];
        m_cellA[i].height = krValueRise;
        m_cellA[i].font = g_graphicsManager.m_fontSmall;
        m_cellA[i].style = 0;
        m_cellB[i].pivot = CVec2(1.0f, 0.5f);
        m_cellB[i].colour = colour;
        m_cellB[i].text = m_other[i];
        m_cellB[i].height = krValueRise;
        m_cellB[i].font = g_graphicsManager.m_fontSmall;
        m_cellB[i].style = 0;
        m_list.rowArr[i].draw0 = (void *)DrawFeCellFitB;
        m_list.rowArr[i].text0 = (void *)FeDrawCellText;
        m_list.rowArr[i].cell0 = &m_cellA[i];
        m_list.rowArr[i].draw1 = (void *)DrawFeCellFitB;
        m_list.rowArr[i].text1 = (void *)FeDrawCellText;
        m_list.rowArr[i].cell1 = &m_cellB[i];
    }
    if (g_widgetMgr.m_w49D0.m_active)
        g_widgetMgr.m_w49D0.Func_ED140();
    {
        CVec2 size, pivot, anchor;
        size.x = 560.0f;
        size.y = 240.0f;
        pivot.x = 0.0f;
        pivot.y = 0.0f;
        anchor.x = 40.0f;
        anchor.y = 128.0f;
        g_widgetMgr.m_w49D0.Func_ECB60(&anchor, &size, 0, &pivot, true, &m_list, m_sprites);
    }
    UpdateList();
    return true;
}

// Writes the caption of option `index`, or "?" when the text is missing (what Func_AEE30 does with flag 0).
static __forceinline void OptionCaption(int index, UTF16 *dst)
{
    const UTF16 *text = g_textBank->strings[s_captionIds[index]];
    if (text) {
        WStrCpy(dst, text);
    } else {
        dst[0] = '?';
        dst[1] = 0;
    }
}

// esc682: stubloop on WStrFormat 0x1B2FF0's EBX named UpdateList -> Func_AEE30. Wrapping that call fixed the
// sublink but cost both functions (123 -> 138, 28 -> 38); wrapping Func_AEE30's FormatMoney / FormatBankText
// calls (OptMoney / OptBankText) fixed it with both scores unchanged.
// FUNCTION: 0x000af380 ?UpdateList@COnlineScreen3AC094@@
// j1o 28 -> MATCH: the caption is an inlined helper (1); `index` is declared before `sp`, which decides base and index of
// the `lea ecx,[eax+edi-3]` (0; ~45 forms of the sum itself did not move it). (Older, answered by that: the game's strength-reduced base pointer is the sprite array (+0xBE4, text at -0x384, other at -0x5D8) and its WStrCpy copy uses the dst-src offset form; ours bases on m_text and walks both; game also reloads `this` from [ebp+8] after the textbank load (ebx reused); tried: baseline, sprite local first, three pointer walks (sp/tp/op), sprite-only walk, sprite pointer per row (&m_sprites[i]), index as i+m_index-3; CONV_STACK_THIS on the baseline and sprite-walk forms (tie / 122); best score 74; esc348: 74 -> 28 with a `dst = m_text[i]` local read before the text test (the game loads it once before `je`; gives the dst-src offset WStrCpy loop) and `*sp` in the clear branch too (the sprite array becomes the strength-reduced base, +0xBE4); left: register roles only, the call to Func_AEE30 (game index=EAX from EBX, ours ECX) follows 0xAEE30's own this/index swap (see its note), so fix 0xAEE30's convention first)
// Fills the seven rows around the selected caption: the text, and a colour that fades with the
// distance from the middle row; rows outside the list are cleared.
void COnlineScreen3AC094::UpdateList()
{
    CONV_STACK_THIS();
    for (int i = 0; i < 7; i++) {
        int index = i + m_index - 3;
        CFeSpriteDef **sp = &m_sprites[i];
        if (index >= 0 && index < 15) {
            OptionCaption(index, m_text[i]);
            Func_AEE30(index, m_other[i], 1);
            CVec4 colour;
            colour.x = 1.0f;
            colour.y = 1.0f;
            colour.z = 1.0f;
            colour.w = 1.0f - AbsInt(i - 3) * krRowFade;
            if (*sp)
                (*sp)->colour = colour;
        } else {
            m_text[i][0] = 0;
            m_other[i][0] = 0;
            if (*sp) {
                CVec4 colour;
                colour.x = 0.0f;
                colour.y = 0.0f;
                colour.z = 0.0f;
                colour.w = 0.0f;
                (*sp)->colour = colour;
            }
        }
    }
}


// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
// ==== end of data ====
