// The on-screen keyboard screen C_vt_003ABE54 (config/tu_split.csv tu 253, 0x98050-0x98E80,
// .CRT$XCU segment 241: headers H1 H2 H3 H5 H4 H6 H7).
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
#include "core/consts/oldnames.h"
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

// The file's own constants, in the game's order (row 254 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
extern const int kInviteChoiceTextIds[4] = { 0x3C0, 0x3C1, 0x3C2, 0x3C3 };   // 0x00393524
const float krHelpTextHeight = 26.0f;

const CVec2 kHelpPosition(320.0f, 352.0f);                              // 0x00405170
const CVec2 kHelpPivot(0.5f, 0.5f);                                     // 0x00405178
const CVec2 kHelpPanelAnchor(64.0f, 304.0f);                            // 0x00405180
const CVec2 kHelpPanelSize(512.0f, 96.0f);                              // 0x00405188

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants254(float r) { return r * krPopupWidth; }

extern float g_fe_572104[];             // 0x00572104 the scale per item type

// A menu body's fields in the order InitAction (0x7A4B0) stores a COption's (the same helper as
// screens_013's: Activate's four bodies are written in exactly this store order).
static inline void SetMenuBody(SMenuBody *body, const unsigned short *title, void *items, unsigned char style,
                               unsigned char kind)
{
    body->title = title;
    body->items = items;
    body->style = style;
    body->kind = kind;
    body->m_0e = 0;
    body->m_10 = 0;
    body->m_04 = 0;
}

// A list body over a [min, max] pair of shorts: its style is the span, read back through the stored
// items pointer (the game loads min/max only after the items store).
static inline void SetMenuRange(SMenuBody *body, const unsigned short *title, unsigned short *range, unsigned char kind)
{
    body->title = title;
    body->items = range;
    unsigned short *r = (unsigned short *)body->items;
    body->style = (unsigned char)(r[1] - r[0]);
    body->kind = kind;
    body->m_0e = 0;
    body->m_10 = 0;
    body->m_04 = 0;
}

// FUNCTION: 0x00098050 ?Activate@COnlineScreen3ABE54@@
// Makes the keyboard screen current: text buffers, title widgets, then the four menu pages (name,
// password, two lists) filled from the values the caller left in the screen (m_04, m_08, m_0c, m_20).
bool COnlineScreen3ABE54::Activate()
{
    if (g_feFade.m_screen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFade.m_19fd = false;
    }
    g_feFade.m_screen = this;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = 2;
    {
        unsigned short *text = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 0x20;
        m_98 = text;
    }
    {
        unsigned short *text = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 0x11;
        m_9c = text;
    }
    {
        unsigned short *text = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 0x20;
        m_a0 = text;
    }
    {
        unsigned short *text = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 0x11;
        m_a4 = text;
    }
    {
        unsigned short *text = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 0x11;
        m_9c = text;
    }
    {
        unsigned short *text = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 0x80;
        m_a8 = text;
    }
    g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x417]);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x111, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    g_widgetMgr.m_w0F40.Func_CD7F0();
    m_e4 = m_20 & 0xFF;
    m_94 = 2;
    m_96 = 8;
    m_e0 = 0;
    m_e8 = m_0c;
    if (m_04 == 0) {
        strncpy(m_ac, 0x9704 + (const char *) & g_netSession, 0x20);
    } else {
        strncpy(m_ac, m_04, 0x20);
    }
    if (m_08) {
        strncpy(m_cc, m_08, 0x11);
    } else {
        m_cc[0] = 0;
    }
    Utf8ToUnicode(m_ac, m_98, 0x20);
    Utf8ToUnicode(m_cc, m_9c, 0x11);
    SMenuHeader *header = (SMenuHeader *) & m_40;
    header->count = 0;
    header->columns = 4;
    SetMenuBody(&m_44[0], g_textBank->strings[0x3B9], m_98, 1, 2);
    m_44[0].m_04 = (int) m_a0;
    SetMenuBody(&m_44[1], g_textBank->strings[0x3BA], m_9c, 1, 2);
    m_44[1].m_04 = (int) m_a4;
    SetMenuBody(&m_44[2], g_textBank->strings[0x3BB], (void *)kInviteChoiceTextIds, 4, 4);   // q10x: was the bare address 0x393524
    SetMenuRange(&m_44[3], g_textBank->strings[0x3BC], &m_94, 5);
    g_widgetMgr.m_w0B9C.Func_EF170(header, 240.0f, &m_44[0]);
    unsigned char type = g_widgetMgr.m_w0B9C.Items()[2].type;
    if (type != 0) {
        if (type != 6) {
            g_widgetMgr.m_w0B9C.SetItem(2, m_e4, g_fe_572104[type]);
        }
    }
    type = g_widgetMgr.m_w0B9C.Items()[3].type;
    if (type != 0) {
        if (type != 6) {
            g_widgetMgr.m_w0B9C.SetItem(3, m_e8, g_fe_572104[type]);
        }
    }
    Func_98BC0();
    return true;
}

// FUNCTION: 0x00098370 ?Slot0@COnlineScreen3ABE54@@
// Each state has its own call (the compiler merges the twins); shared case labels left `this` in ECX.
void COnlineScreen3ABE54::Slot0()
{
    if (g_feFade.m_phase == 5) {
        switch (m_e0) {
        case 0:
            Func_983E0();
            break;
        case 1:
            Func_98680();
            break;
        case 2:
            Func_98680();
            break;
        case 3:
            Func_988D0();
            break;
        case 4:
            Func_988D0();
            break;
        case 5:
            PollConfirm();
            break;
        }
    }
}

// esc79: the game reads `bits` before the byte store that could overwrite it (an inlined helper's argument).
static __forceinline void ClearLowByteThenOr(int *dst, int bits)
{
    *(char *)dst = 0;
    *dst |= bits;
}

// FUNCTION: 0x000983e0 ?Func_983E0@COnlineScreen3ABE54@@
// Accept stores written m_04, m_08, m_0c then the m_20 helper (the scheduler moves m_0c first);
// MenuDown compares `m_40 + 1 < m_42` with no page local (a local swapped ECX/EDX).
// State 0 of Slot0: accept opens the screen result, back leaves, up/down move the keyboard page,
// left/right (or anything else) open the keyboard widget on the name or password page.
void COnlineScreen3ABE54::Func_983E0()
{
    CB3OnScreenKeyboardComponent &w = g_widgetMgr.m_w0F40;
    if (g_game.input.MenuAccept(0)) {
        m_04 = m_ac;
        m_08 = m_cc;
        m_0c = m_e8;
        ClearLowByteThenOr(&m_20, m_e4);
        g_feFade.m_pad = g_game.input.m_b38;
        g_feFade.m_result = 1;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 3;
        if (!g_sfx.m_started) {
            g_sfx.m_started = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
        }
        return;
    }
    if (g_game.input.MenuBack(0)) {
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
    if (g_game.input.MenuUp(0)) {
        unsigned short page = m_40;
        if (page != 0) {
            m_40 = page - 1;
            return;
        }
    }
    if (g_game.input.MenuDown(0)) {
        if (m_40 + 1 < m_42) {
            m_40++;
            return;
        }
    }
    if (g_game.input.MenuLeft(0) || g_game.input.MenuRight(0)) {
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

// FUNCTION: 0x00098680 ?Func_98680@COnlineScreen3ABE54@@
// The keyboard widget's navigation by the pads and the menu buttons (states 1 and 2 of Slot0).
// MATCH: one if / else-if chain with the Play call written in each arm (no returns in the arms, no goto).
// Tried and worse: goto play/closed/right labels (155, 79), a bool closed flag (171).
void COnlineScreen3ABE54::Func_98680()
{
    CONV_STACK_THIS();
    CB3OnScreenKeyboardComponent &w = g_widgetMgr.m_w0F40;
    CPad *pads[kNumPads];
    g_game.input.GetPads(pads, 0);
    for (char i = 0; i < kNumPads; i++) {
        CPad *p = pads[i];
        if (p && p->menu.rep[6].pressed) {
            w.Func_CDDD0(false, 0);
            m_e0 = 0;
            return;
        }
    }
    if (g_game.input.MenuLeft(0)) {
        w.Func_CE080();
        g_sfx.Play(g_sfx.m_channelB, 0x880224A458A40000ui64, 0.3f, 1.0f, false, 0.0f);
    } else if (g_game.input.MenuRight(0)) {
        w.Func_CE140();
        g_sfx.Play(g_sfx.m_channelB, 0x880224A458A40000ui64, 0.3f, 1.0f, false, 0.0f);
    } else if (g_game.input.MenuUp(0)) {
        w.Func_CE200();
        g_sfx.PlayKbMove();
    } else if (g_game.input.MenuDown(0)) {
        w.Func_CE250();
        g_sfx.PlayKbMove();
    } else if (g_game.input.MenuPressed12(0)) {
        w.Func_CDF80();
        g_sfx.PlayKbSelect();
    } else if (g_game.input.MenuPressed13(0)) {
        w.SelectPage2();
        g_sfx.PlayKbSelect();
    } else {
        g_game.input.GetPads(pads, 0);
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
        g_game.input.GetPads(pads, 0);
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
        if (g_game.input.MenuAccept(0)) {
            w.Func_CF2E0(w.m_page);
            g_sfx.PlayKbSelect();
        }
    }
}

// FUNCTION: 0x000988d0 ?Func_988D0@COnlineScreen3ABE54@@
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
    if (g_game.input.MenuLeft(0)) {
        if (!g_sfx.m_verticalStarted) {
            g_sfx.m_verticalStarted = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(g_sfx.m_channelA, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_channelB, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, false, 0.0f);
        }
        if (--*cursor < lo)
            *cursor = hi - 1;
    } else if (g_game.input.MenuRight(0)) {
        g_sfx.Func_141400();
        if (++*cursor >= hi)
            *cursor = lo;
    }
    if (*cursor != old) {
        unsigned char type = g_widgetMgr.m_w0B9C.Items()[m_40].type;
        if (type != 0 && type != 6)
            g_widgetMgr.m_w0B9C.SetItem(m_40, *cursor, g_fe_572104[type]);
        Func_98BC0();
    }
}

// The keyboard widget's typed text (m_w0F40 + 0x30D4 = 0x553F44). The game re-reads it at every use
// (esc177): a `name` local took EDI and pushed `this` to the stack.
#define KBD_TEXT (g_widgetMgr.m_w0F40.Raw<const UTF16 *>(0x30D4))

// esc177: this=EDI once the typed text is re-read at every use; the EBX zero register (and the frame's
// spare dword) comes from five zero stores before tail merging (m_e0 = 0 on each of the three paths);
// the item's type is read straight off the item array (no item pointer); FeSetPrompt for the prompt.
// FUNCTION: 0x000989f0 ?Func_989F0@COnlineScreen3ABE54@@QAEXXZ
// Takes what was typed in the keyboard widget: page 0 is the name (copied as UTF-16 and UTF-8), page 1
// the password (4..17 characters, else a prompt asks again). Then refreshes the page's menu item.
void COnlineScreen3ABE54::Func_989F0()
{
    char utf8[0x20];
    g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
    int length = 0;
    while (KBD_TEXT[length] != 0)
        length++;
    if (m_40 == 0) {
        UnicodeToUtf8(KBD_TEXT, utf8, 0x20);
        if (length != 0) {
            WStrNCpy(m_98, KBD_TEXT, 0x20);
            strncpy(m_ac, utf8, 0x20);
        }
        m_e0 = 0;
    } else if (m_40 == 1) {
        UnicodeToUtf8(KBD_TEXT, utf8, 0x11);
        if ((length < 4 || length > 0x11) && length != 0) {
            FeSetPrompt(2, g_textBank->strings[0x3C5], 0, false);
            m_e0 = 5;
        } else {
            if (length != 0) {
                WStrNCpy(m_9c, KBD_TEXT, 0x11);
                strncpy(m_cc, utf8, 0x11);
                m_e0 = 0;
            } else {
                m_cc[0] = 0;
                *m_9c = 0;
                m_e0 = 0;
            }
        }
    }
    unsigned char type = g_widgetMgr.m_w0B9C.Items()[m_40].type;
    if (type != 0 && type != 6)
        g_widgetMgr.m_w0B9C.SetItem(m_40, 0, g_fe_572104[type]);
}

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

extern CVec2 g_fe_4A2F50;               // 0x004A2F50 (0, 0)

// FUNCTION: 0x00098bc0 ?Func_98BC0@COnlineScreen3ABE54@@
// (esc151: MATCH from BuildText calling SetupTextBox through the member (frontend/textpanel.h; the sprite then
// takes ESI and text/texture EDI/EBX, no EBX zero) and the panel anchor/size statics the right way round:
// anchor 0x405180 (64,304) in ESI, size 0x405188 (512,96) in ECX, height = size.x - 16)
// Rebuilds the help text and replaces the text box and its panel.
void COnlineScreen3ABE54::Func_98BC0()
{
    BuildHelpText();
    if (g_widgetMgr.m_w4A30.m_active)
        g_widgetMgr.m_w4A30.ReleaseInline();
    g_widgetMgr.m_w4A30.ShowTextPanel(3, &kHelpPosition, &kHelpPivot, &kHelpPanelAnchor, &g_fe_4A2F50, &kHelpPanelSize,
                                      (int)m_a8, krHelpTextHeight, true, kHelpPanelSize.x - 16.0f, 3, 0);
}

// FUNCTION: 0x00098d20 ?BuildHelpText@COnlineScreen3ABE54@@
// Joins the key-hint strings, each followed by ", ", into the help text buffer.
__declspec(noinline) void COnlineScreen3ABE54::BuildHelpText()
{
    *m_a8 = 0;
    unsigned short sep[3];
    sep[0] = ',';
    sep[1] = ' ';
    sep[2] = 0;
    WStrNCat(m_a8, 0x80, g_textBank->strings[0x3C6]);
    if (m_e8 <= 6) {
        WStrNCat(m_a8, 0x80, g_textBank->strings[0x2C5]);
        WStrNCat(m_a8, 0x80, sep);
        WStrNCat(m_a8, 0x80, g_textBank->strings[0x2C8]);
        WStrNCat(m_a8, 0x80, sep);
        if (m_e8 == 2) {
            WStrNCat(m_a8, 0x80, g_textBank->strings[0x2CA]);
            WStrNCat(m_a8, 0x80, sep);
            WStrNCat(m_a8, 0x80, g_textBank->strings[0x2C6]);
            WStrNCat(m_a8, 0x80, sep);
        }
    }
    WStrNCat(m_a8, 0x80, g_textBank->strings[0x2C9]);
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
CVec2 g_fe_4A2F50(0.0f, 0.0f);                           // 0x004A2F50
// ==== end of data ====
