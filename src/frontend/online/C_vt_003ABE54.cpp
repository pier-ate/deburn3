// The on-screen keyboard screen C_vt_003ABE54 (config/tu_split.csv tu 253, 0x98050-0x98E80,
// .CRT$XCU segment 241: headers H1 H2 H3 H5 H4 H6 H7).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/online/screens_C_vt_003ABE54.h"
#include "frontend/widgetmgr.h"
#include "frontend/textpanel.h"
#include "audio/sfxplayer.h"
#include "game/raceobj.h"
#include "cg1/wstring.h"
#include "core/textbank.h"
#include "frontend/feheap.h"
#include "frontend/feicons.h"
#include "frontend/screenmgr.h"
#include "frontend/online/onlinefe.h"
#include "frontend/online/screens_C_vt_003AC0C0.h"
#include "frontend/online/screens_C_vt_003ABF04.h"
#include "net/fesprites.h"
#include "core/conv.h"

extern float g_fe_572104[];             // 0x00572104 the scale per item type

// FUNCTION: 0x00098b70 ?ClearResult@COnlineScreen3ABE54@@
void COnlineScreen3ABE54::ClearResult()
{
    m_e0 = 0;
    g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
}

// FUNCTION: 0x00098b90 ?PollConfirm@COnlineScreen3ABE54@@
void COnlineScreen3ABE54::PollConfirm()
{
    if (g_widgetMgr.m_w0E70.Poll(0, true) == 0) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        m_e0 = 0;
    }
}

// FUNCTION: 0x000983e0 ?Func_983E0@COnlineScreen3ABE54@@ NONMATCHING
// NONMATCHING accept arm schedule only: game stores 0xC,4,8 then the byte 0 at +0x20 after loading m_e4 and
// stores g_fe_557A6C before the sfx test; ours hoists the byte store, sinks the 557A6C store, scratch regs rotate.
// Tried: char* local for the byte store, m_20 = (char)0 (folds to a dword store); 3 attempts.
// State 0 of Slot0: accept opens the screen result, back leaves, up/down move the keyboard page,
// left/right (or anything else) open the keyboard widget on the name or password page.
void COnlineScreen3ABE54::Func_983E0()
{
    C_vt_003AB5A8 &w = g_widgetMgr.m_w0F40;
    if (g_race.input.MenuAccept(0)) {
        m_0c = m_e8;
        m_04 = m_ac;
        m_08 = m_cc;
        char *low = (char *)&m_20;
        *low = 0;
        m_20 |= m_e4;
        g_fe_557A6C = g_race.input.m_b38;
        g_fe_557A68 = 1;
        g_feFlag_55927F = false;
        g_feScreenTimer = g_fe_557838;
        g_feScreenPhase = 3;
        if (!g_sfx.m_started) {
            g_sfx.m_started = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
        }
        return;
    }
    if (g_race.input.MenuBack(0)) {
        g_fe_557A68 = 3;
        g_feFlag_55927F = false;
        g_feScreenTimer = g_fe_557838;
        g_feScreenPhase = 4;
        if (!g_sfx.m_backStarted) {
            g_sfx.m_backStarted = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(g_sfx.m_channelA, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_channelB, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
        }
        return;
    }
    if (g_race.input.MenuUp(0)) {
        unsigned short page = m_40;
        if (page != 0) {
            m_40 = page - 1;
            return;
        }
    }
    if (g_race.input.MenuDown(0)) {
        unsigned short page = m_40;
        if ((int)page + 1 < (int)m_42) {
            m_40 = page + 1;
            return;
        }
    }
    if (g_race.input.MenuLeft(0) || g_race.input.MenuRight(0)) {
        switch (m_40) {
        case 0:
            m_e0 = 1;
            w.Func_CDDD0(true, 0);
            w.Func_D0120(0x282);
            *(int *)&w.m_320C[0] = 0x20;
            w.SetTextUtf8(m_ac, true);
            break;
        case 1:
            m_e0 = 2;
            w.Func_CDDD0(true, 0);
            w.Func_D0120(0xC43);
            *(int *)&w.m_320C[0] = 0x11;
            w.SetTextUtf8(m_cc, false);
            break;
        default:
            Func_988D0();
            break;
        }
    }
}

// FUNCTION: 0x00098370 ?Slot0@COnlineScreen3ABE54@@ (NONMATCHING game keeps push ebp/and esp,-8 with this in EBX and 988D0 this=EBX; our build has neither the frame nor EBX (988D0 stand-in homes this in EDI/ECX/stack); tried: aligned frames in callees, CScreen* call, dead CVec2 local, asm clobbers of ESI/EDI, 3-4 live locals); tried: aligned frames in HarnessEntry/callees, dead CVec2 local, asm xor esi/edi clobber, 3-4 live locals)
void COnlineScreen3ABE54::Slot0()
{
    if (g_feScreenPhase == 5) {
        switch (m_e0) {
        case 0:
            Func_983E0();
            break;
        case 1:
        case 2:
            Func_98680();
            break;
        case 3:
        case 4:
            Func_988D0();
            break;
        case 5:
            PollConfirm();
            break;
        }
    }
}

// FUNCTION: 0x00098680 ?Func_98680@COnlineScreen3ABE54@@ (NONMATCHING block layout only, same as COnlineScreen3ABF94::PollPageInput: the game lays out Left arm + Play tail, then the pad-hit arm (CDDD0), then the Right arm jumping back to the Play tail; we put the hit arm after the Left test jump and the Play tail last; tried: early-return hit arm, goto into a block after the Left arm, Play written in both arms, goto playBack)
// The keyboard widget's navigation by the pads and the menu buttons (states 1 and 2 of Slot0).
void COnlineScreen3ABE54::Func_98680()
{
    CONV_STACK_THIS();
    C_vt_003AB5A8 &w = g_widgetMgr.m_w0F40;
    CPad *pads[kNumPads];
    g_race.input.GetPads(pads, 0);
    for (char i = 0; i < kNumPads; i++) {
        CPad *p = pads[i];
        if (p && p->menu.rep[6].pressed)
            goto closed;
    }
    if (g_race.input.MenuLeft(0)) {
        w.Func_CE080();
        g_sfx.Play(g_sfx.m_channelB, 0x880224A458A40000ui64, 0.3f, 1.0f, false, 0.0f);
        return;
    closed:
        w.Func_CDDD0(false, 0);
        m_e0 = 0;
        return;
    }
    if (g_race.input.MenuRight(0)) {
        w.Func_CE140();
        g_sfx.Play(g_sfx.m_channelB, 0x880224A458A40000ui64, 0.3f, 1.0f, false, 0.0f);
        return;
    }
    if (g_race.input.MenuUp(0)) {
        w.Func_CE200();
        g_sfx.PlayKbMove();
        return;
    }
    if (g_race.input.MenuDown(0)) {
        w.Func_CE250();
        g_sfx.PlayKbMove();
        return;
    }
    if (g_race.input.MenuPressed12(0)) {
        w.Func_CDF80();
        g_sfx.PlayKbSelect();
        return;
    }
    if (g_race.input.MenuPressed13(0)) {
        w.SelectPage2();
        g_sfx.PlayKbSelect();
        return;
    }
    g_race.input.GetPads(pads, 0);
    for (char i = 0; i < kNumPads; i++) {
        CPad *p = pads[i];
        bool pressed = false;
        if (p)
            pressed = p->menu.rep[14].pressed != 0;
        if (pressed) {
            w.SelectPage3();
            g_sfx.PlayKbSelect();
            return;
        }
    }
    g_race.input.GetPads(pads, 0);
    for (char i = 0; i < kNumPads; i++) {
        CPad *p = pads[i];
        bool pressed = false;
        if (p)
            pressed = p->menu.rep[15].pressed != 0;
        if (pressed) {
            g_sfx.PlayKbSelect();
            w.SelectPage4();
            return;
        }
    }
    if (g_race.input.MenuAccept(0)) {
        w.Func_CF2E0(w.m_page.type, w.m_page.index);
        g_sfx.PlayKbSelect();
    }
}

// FUNCTION: 0x000989f0 ?Func_989F0@COnlineScreen3ABE54@@QAEXXZ (NONMATCHING body/branch shape written from the disassembly; convention differs: game this=EDI direct, plain ret, name pointer kept in EAX for UnicodeToUtf8; here this arrives on the stack (ret 4) and the name pointer lives in EDI (mov eax,edi before each call); tried: unsigned short page local, dead early this-read, call from a non-aligned noinline helper, name/length computed later)
// Takes what was typed in the keyboard widget: page 0 is the name (copied as UTF-16 and UTF-8), page 1
// the password (4..17 characters, else a prompt asks again). Then refreshes the page's menu item.
void COnlineScreen3ABE54::Func_989F0()
{
    char utf8[0x20];
    g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
    const UTF16 *name = g_widgetMgr.m_w0F40.Raw<const UTF16 *>(0x30D4);
    int length = 0;
    while (name[length] != 0)
        length++;
    if (m_40 == 0) {
        UnicodeToUtf8(name, utf8, 0x20);
        if (length != 0) {
            WStrNCpy(m_98, name, 0x20);
            strncpy(m_ac, utf8, 0x20);
        }
        m_e0 = 0;
    } else if (m_40 == 1) {
        UnicodeToUtf8(name, utf8, 0x11);
        if ((length >= 4 && length <= 0x11) || length == 0) {
            if (length != 0) {
                WStrNCpy(m_9c, name, 0x11);
                strncpy(m_cc, utf8, 0x11);
            } else {
                m_cc[0] = 0;
                *m_9c = 0;
            }
            m_e0 = 0;
        } else {
            const UTF16 *text = g_textBank->strings[0x3C5];
            const UTF16 *button1 = 0;
            const UTF16 *button2 = 0;
            if (g_promptButtons[2].first <= 9)
                button1 = g_textBank->strings[g_buttonTextIds[g_promptButtons[2].first]];
            if (g_promptButtons[2].second <= 9)
                button2 = g_textBank->strings[g_buttonTextIds[g_promptButtons[2].second]];
            g_widgetMgr.m_w0E70.SetPromptTexts(2, text, button1, button2, 0, false);
            m_e0 = 5;
        }
    }
    CItem4C8 *item = &g_widgetMgr.m_w0B9C.Items()[m_40];
    if (item->type != 0 && item->type != 6)
        g_widgetMgr.m_w0B9C.SetItem(m_40, 0, g_fe_572104[item->type]);
}

// FUNCTION: 0x000988d0 ?Func_988D0@COnlineScreen3ABE54@@ (NONMATCHING extra lea ecx,[edx+ecx*4] for the item pointer, `push ecx` instead of `sub esp,8`, mov eax,ebx before the tail jmp placed after pops; registers and branch layout otherwise match; tried: if/switch on m_40, case-3 statement orders, float scale local, direct Items()[m_40] expressions, tail-callee this=EAX stand-in)
// Left/right on the keyboard's list pages (state 3: page 2 list, 4: page 3 list): moves the cursor
// with wrap-around, plays the vertical-move cue and refreshes the item.
void COnlineScreen3ABE54::Func_988D0()
{
    int *cursor;
    int lo, hi;
    switch (m_40) {
    case 2:
        cursor = &m_e4;
        lo = 0;
        hi = 4;
        break;
    case 3:
        cursor = &m_e8;
        lo = m_94;
        hi = m_96 + 1;
        break;
    default:
        return;
    }
    int old = *cursor;
    if (g_race.input.MenuLeft(0)) {
        if (!g_sfx.m_verticalStarted) {
            g_sfx.m_verticalStarted = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(g_sfx.m_channelA, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_channelB, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, false, 0.0f);
        }
        if (--*cursor < lo)
            *cursor = hi - 1;
    } else if (g_race.input.MenuRight(0)) {
        g_sfx.Func_141400();
        if (++*cursor >= hi)
            *cursor = lo;
    }
    if (*cursor != old) {
        CItem4C8 *item = &g_widgetMgr.m_w0B9C.Items()[m_40];
        if (item->type != 0 && item->type != 6)
            g_widgetMgr.m_w0B9C.SetItem(m_40, *cursor, g_fe_572104[item->type]);
    }
    Func_98BC0();
}

extern CVec2 g_fe_4A2F50;               // 0x004A2F50 (0, 0)
static CVec2 s_helpPos    = CVec2(320.0f, 352.0f);      // 0x405170 text box position
static CVec2 s_helpPivot  = CVec2(0.5f, 0.5f);          // 0x405178
static CVec2 s_helpSize   = CVec2(64.0f, 304.0f);       // 0x405180 panel size
static CVec2 s_helpAnchor = CVec2(512.0f, 96.0f);       // 0x405188 panel anchor

// FUNCTION: 0x00098d20 ?BuildHelpText@COnlineScreen3ABE54@@ (NONMATCHING sep[] stores come before the first text-bank load in ours, after the first push 0x80 in the game, and the m_a8 clear is ordered after the bank load; body otherwise identical; tried: sep decl first/after clear/inside the if/element stores)
// Joins the key-hint strings, each followed by ", ", into the help text buffer.
__declspec(noinline) void COnlineScreen3ABE54::BuildHelpText()
{
    *m_a8 = 0;
    unsigned short sep[3];
    sep[0] = ',';
    sep[1] = ' ';
    sep[2] = 0;
    WStrNCat(m_a8, g_textBank->strings[0x3C6], 0x80);
    if (m_e8 <= 6) {
        WStrNCat(m_a8, g_textBank->strings[0x2C5], 0x80);
        WStrNCat(m_a8, sep, 0x80);
        WStrNCat(m_a8, g_textBank->strings[0x2C8], 0x80);
        WStrNCat(m_a8, sep, 0x80);
        if (m_e8 == 2) {
            WStrNCat(m_a8, g_textBank->strings[0x2CA], 0x80);
            WStrNCat(m_a8, sep, 0x80);
            WStrNCat(m_a8, g_textBank->strings[0x2C6], 0x80);
            WStrNCat(m_a8, sep, 0x80);
        }
    }
    WStrNCat(m_a8, g_textBank->strings[0x2C9], 0x80);
}

// FUNCTION: 0x00098bc0 ?Func_98BC0@COnlineScreen3ABE54@@ (NONMATCHING match_m26: with Alloc (parent, layer), the ReleaseInline + ShowTextPanel twins (frontend/textpanel.h) and a SetupTextBox stand-in taking this=ESI, the store schedule, the height and every call set-up match; left: callee-saved homes only: game text=EDI, texture=EBX and every zero an immediate (xor edi,edi only inside the release block), ours text=ESI, texture=EDI and a zero hoisted into EBX (34 lines); tried: text local, widget pointer local, height local; earlier: text/texture/height locals before the stores, Alloc stand-in leaf / real body / clobbering)
// Rebuilds the help text and replaces the text box and its panel.
void COnlineScreen3ABE54::Func_98BC0()
{
    BuildHelpText();
    if (g_widgetMgr.m_w4A30.m_active)
        g_widgetMgr.m_w4A30.ReleaseInline();
    g_widgetMgr.m_w4A30.ShowTextPanel(3, &s_helpPos, &s_helpPivot, &s_helpAnchor, &g_fe_4A2F50, &s_helpSize,
                                      (int)m_a8, 26.0f, true, s_helpAnchor.x - 16.0f, 3, 0);
}

// FUNCTION: 0x00098050 ?Activate@COnlineScreen3ABE54@@ (NONMATCHING prologue, heap stores, strncpy/Utf8ToUnicode calls and the tail match; the four menu-body stores differ: the game keeps `mov word [0x42],4` immediate and loads `mov al,4` only at body 2, ours hoists 4 into a register early and orders title/items loads differently; tried: temp-pointer heap allocs, escaped g_fe globals, local range pointer for m_94, items-before-title, body pointer vs direct member stores)
// Makes the keyboard screen current: text buffers, title widgets, then the four menu pages (name,
// password, two lists) filled from the values the caller left in the screen (m_04, m_08, m_0c, m_20).
bool COnlineScreen3ABE54::Activate()
{
    if (g_feCurrentScreen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFlag_55927D = false;
    }
    g_feCurrentScreen = this;
    g_feFlag_55927F = false;
    g_feScreenTimer = 0.0f;
    g_feScreenPhase = 2;
    {
        unsigned short *text = g_feTextHeap;
        g_feTextHeap += 0x20;
        m_98 = text;
    }
    {
        unsigned short *text = g_feTextHeap;
        g_feTextHeap += 0x11;
        m_9c = text;
    }
    {
        unsigned short *text = g_feTextHeap;
        g_feTextHeap += 0x20;
        m_a0 = text;
    }
    {
        unsigned short *text = g_feTextHeap;
        g_feTextHeap += 0x11;
        m_a4 = text;
    }
    {
        unsigned short *text = g_feTextHeap;
        g_feTextHeap += 0x11;
        m_9c = text;
    }
    {
        unsigned short *text = g_feTextHeap;
        g_feTextHeap += 0x80;
        m_a8 = text;
    }
    g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x417]);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x111, 0, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    g_widgetMgr.m_w0F40.Func_CD7F0();
    m_e4 = m_20 & 0xFF;
    m_94 = 2;
    m_96 = 8;
    m_e0 = 0;
    m_e8 = m_0c;
    if (m_04 == 0)
        strncpy(m_ac, (const char *)&g_netSession + 0x9704, 0x20);
    else
        strncpy(m_ac, m_04, 0x20);
    if (m_08 != 0)
        strncpy(m_cc, m_08, 0x11);
    else
        m_cc[0] = 0;
    Utf8ToUnicode(m_ac, m_98, 0x20);
    Utf8ToUnicode(m_cc, m_9c, 0x11);
    SMenuHeader *header = (SMenuHeader *)&m_40;
    header->count = 0;
    header->columns = 4;
    m_44[0].title = g_textBank->strings[0x3B9];
    m_44[0].items = m_98;
    m_44[0].style = 1;
    m_44[0].kind = 2;
    m_44[0].m_0e = 0;
    m_44[0].m_10 = 0;
    m_44[0].m_04 = 0;
    m_44[0].m_04 = (int)m_a0;
    m_44[1].title = g_textBank->strings[0x3BA];
    m_44[1].items = m_9c;
    m_44[1].style = 1;
    m_44[1].kind = 2;
    m_44[1].m_0e = 0;
    m_44[1].m_10 = 0;
    m_44[1].m_04 = 0;
    m_44[1].m_04 = (int)m_a4;
    m_44[2].title = g_textBank->strings[0x3BB];
    m_44[2].items = (void *)0x393524;
    m_44[2].style = 4;
    m_44[2].kind = 4;
    m_44[2].m_0e = 0;
    m_44[2].m_10 = 0;
    m_44[2].m_04 = 0;
    m_44[3].title = g_textBank->strings[0x3BC];
    m_44[3].items = &m_94;
    m_44[3].style = (unsigned char)(m_96 - m_94);
    m_44[3].kind = 5;
    m_44[3].m_0e = 0;
    m_44[3].m_10 = 0;
    m_44[3].m_04 = 0;
    g_widgetMgr.m_w0B9C.Func_EF170(header, 240.0f, &m_44[0]);
    unsigned char type = g_widgetMgr.m_w0B9C.Items()[2].type;
    if (type != 0 && type != 6)
        g_widgetMgr.m_w0B9C.SetItem(2, m_e4, g_fe_572104[type]);
    type = g_widgetMgr.m_w0B9C.Items()[3].type;
    if (type != 0 && type != 6)
        g_widgetMgr.m_w0B9C.SetItem(3, m_e8, g_fe_572104[type]);
    Func_98BC0();
    return true;
}
