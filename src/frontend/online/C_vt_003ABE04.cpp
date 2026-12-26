// The "report player" screen C_vt_003ABE04 (g_screenMgr+0x6BE0) (config/tu_split.csv tu 252,
// 0x977D0-0x98050, .CRT$XCU segment 240: headers H1 H2 H3 H5 H4 H6).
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
#include "core/consts/oldnames.h"
#include "core/inobject.h"
#include "frontend/online/screens_C_vt_003ABE04.h"
#include "cg1/wstring.h"
#include "cg1/lobbyclient.h"
#include "net/netsession_min.h"
#include "core/conv.h"
#include "frontend/C_vt_003AB4C0.h"

#include "frontend/textpanel.h"
#include "frontend/online/screens_C_vt_003ABF04.h"      // g_feFade.m_strings.m_next
#include "cg1/unicode.h"

// The file's own constants, in the game's order (row 253 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krMessageTextHeight = 24.0f;

const CVec2 kMessagePosition(496.0f, 224.0f);                           // 0x004050A0
const CVec2 kMessagePivot(0.5f, 0.5f);                                  // 0x004050A8
const CVec2 kPanelAnchor(496.0f, 224.0f);                               // 0x004050B0
const CVec2 kPanelPivot(0.5f, 0.5f);                                    // 0x004050B8
const CVec2 kPanelSize(225.0f, 257.0f);                                 // 0x004050C0
const float krMessageSizeX = krTitleBarPixels * 2.8f;                   // 0x0056E78C 179.2
const float krMenuSpan = krTitleBarPixels * krTitleBarRows;             // 0x0056E788 256

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants253(float r) { return r * krPopupWidth; }

extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_fe_46889C IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C

// The text id of each report reason ({list text id, help text id} pairs, 0x3EB018).
static int s_reasonIds[8][2] = { { 0x42e, 0x435 }, { 0x42f, 0x436 }, { 0x430, 0x437 }, { 0x431, 0x438 },
                                 { 0x432, 0x439 }, { 0x433, 0x43a }, { 0x434, 0x43b }, { 0xbfd, 0xbfe } };

// The panel and text box of the screen (.data constants at 0x4050A0..0x4050C8).

static __forceinline void SetListPosCount(CFeListPos *list, int pos, int count)
{
    unsigned short *p = (unsigned short *)list;
    p[0] = (unsigned short)pos;
    p[1] = (unsigned short)count;
}
static __forceinline void ShowHelp(const unsigned short *text)
{
    CFeHelpText *h = &g_fe_46889C;
    h->text = text;
    SetListPosCount(&h->list, 0, 1);
    g_widgetMgr.m_w0D08.SetHelp(h, krPopupTop, &h->list, 0);
}
static __forceinline void SetMenuItem(CMenuItem &item, const unsigned short *text, bool enabled, bool highlight)
{
    item.text = text;
    item.enabled = enabled;
    item.highlight = highlight;
}

// FUNCTION: 0x000977d0 ?Activate@COnlineScreen3ABE04@@ (MATCH i8o 56 -> 0: the position / count setter in all three arms and in ShowHelp (the zeroes are then immediates as in the game), and both help texts as `X ? X : 0` (i8a's form; 12 -> 0, one of the two alone changes nothing). History: i4o 93 -> 60: list position setter called per arm, menu items through a helper taking the item by reference (the game's `[esi+9]` loop base). Left: ours holds the zero in ECX where the game writes immediates. Older: esc379 102 -> 93: `short count = 8; if (m_mode == 0) count = 7;` keeps the 7/8 test a branch, so the SetHelp pushes stay per arm (a pointer local for one arm's store: 102); left: ours still holds 0 in EDX for pos/enabled/highlight/push 0 (game immediates), count=1 in EBX vs the game's ECX, m_list.count stored [esi+0x46] vs the game's [edi+2], the 7/8 arms store a register where the game stores immediates per arm. Older note: best score 102 (esc151, from 132: the text box block matches since BuildText calls SetupTextBox through m_30); left: the mode arms, where ours keeps 0 in EDX for pos/enabled/highlight and hoists SetHelp's `push 0; push &list` above the mode test and turns count = 7/8 into setne (game: immediates, pushes per arm, branches); tried esc151: if/else or switch for 7/8, a CFeListPos *list local (107); earlier: structure, callees, conventions, heap/title/caption block and the text-box block follow the disassembly; differs in constant zero: ours hoists a zero register (xor edx,edx at the mode test, xor ebx,ebx before Setup) where the game uses push 0 / byte-0 immediates and only builds xor edi,edi after SetupTextBox, and in the g_feTextBoxParams store interleave (same as xblserver Activate); tried: Utf8ToUnicode stand-in with a stack size (fixed the heap block), per-arm SetHelp)
// Makes this the current screen for `persona` (a UTF-8 name): the title "<caption> - <persona>", the
// list of report reasons (just the one entry in mode 1) with the help text of the first, and the
// text box on its panel.
bool COnlineScreen3ABE04::Activate(const unsigned short *persona, int mode)
{
    CONV_STACK_THIS();
    CONV_STACK(mode);
    if (g_feFade.m_screen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFade.m_19fd = false;
    }
    g_feFade.m_screen = this;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = 2;
    m_mode = mode;
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x105, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    unsigned short *title = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x20;
    m_title = title;
    m_persona = (const char *)persona;
    Utf8ToUnicode((const char *)persona, title, 0x20);
    unsigned short *line = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x40;
    const unsigned short *caption = g_textBank->strings[0x42B];
    OnlineFormatPair(&caption, line, L"%1 - %2", &m_title);
    g_widgetMgr.m_w0A98.SetText(0xE, line);
    if (m_mode == 1) {
        SetListPosCount(&m_list, 0, 1);
        SetMenuItem(m_items[0], g_textBank->strings[0xBFD], false, false);
        ShowHelp(g_textBank->strings[0xBFE] ? g_textBank->strings[0xBFE] : 0);      // both calls in this form (12 -> 0)
    } else {
        if (m_mode == 0)        // the setter per arm keeps the game's branches (two plain member stores became setne)
            SetListPosCount(&m_list, 0, 7);
        else
            SetListPosCount(&m_list, 0, 8);
        ShowHelp(g_textBank->strings[s_reasonIds[0][1]] ? g_textBank->strings[s_reasonIds[0][1]] : 0);
        for (int i = 0; i < 8; i++)
            SetMenuItem(m_items[i], g_textBank->strings[s_reasonIds[i][0]], false, false);
    }
    g_widgetMgr.m_w0AC4.Setup(krMenuIndent, 240.0f, krMenuGapX, krMenuGapY, &m_list, m_items, false, krMenuSpan, false);
    g_widgetMgr.m_w4A30.ShowTextPanel(3, &kMessagePosition, &kMessagePivot, &kPanelAnchor, &kPanelPivot, &kPanelSize,
                                      (int)g_textBank->strings[0x3B8], krMessageTextHeight, true, krMessageSizeX, 3, 0);
    m_state = 0;
    return true;
}

// FUNCTION: 0x00097af0 ?Slot0@COnlineScreen3ABE04@@
// esc79: PollPrompt's this now arrives in ESI as in the game (its record start is the inlined
// TagFieldStartString); esc36: the frame needs CONV_ALIGN_NEED here and in PollPrompt/PollDone.
void COnlineScreen3ABE04::Slot0()
{
    CONV_ALIGN_NEED();
    if (g_feFade.m_phase != 5)
        return;

    switch (m_state) {
    case 0:
        PollList();
        break;
    case 1:
        PollPrompt();
        break;
    case 2:
        PollDone();
        break;
    }
}

// FUNCTION: 0x00097b40 ?PollList@COnlineScreen3ABE04@@
void COnlineScreen3ABE04::PollList()
{
    CONV_STACK_THIS();
    // esc145: Slot0's `and esp,-8` frame needs one stack-`this` Poll callee to need an aligned stack; on
    // PollDone the deleted double changed PollDone's own code, here it changes nothing.
    CONV_ALIGN_NEED();
    CPad *pads[kNumPads];
    g_game.input.GetPads(pads, 0);
    bool up = false;
    for (char i = 0; i < kNumPads; i++) {
        CPad *p = pads[i];
        if (p && p->menu.rep[2].pressed) {
            up = true;
            break;
        }
    }
    if ((up && m_list.pos != 0 && (m_list.pos--, true)) ||
        (g_game.input.MenuDown(0) && m_list.pos + 1 < m_list.count && (m_list.pos++, true))) {
        g_widgetMgr.m_w0D08.Release();
        const unsigned short *help = g_textBank->strings[s_reasonIds[m_list.pos][1]];
        g_fe_46889C.list.pos = 0;
        g_fe_46889C.text = help;
        g_fe_46889C.list.count = 1;
        g_widgetMgr.m_w0D08.SetHelp(&g_fe_46889C, 80.0f, &g_fe_46889C.list, 0);
        return;
    }
    if (g_game.input.MenuAccept(0)) {
        if (m_mode == 1 || m_list.pos >= 2) {
            FeSetPrompt(7, g_textBank->strings[0xD3F], 5, false);
            m_state = 1;
        } else {
            g_netSession.m_lobby.ReportPlayer(m_persona, m_list.pos);
            FeSetPrompt(2, g_textBank->strings[0x3B7], 0xf, false);
            m_state = 2;
        }
        return;
    }
    if (g_game.input.MenuBack(0)) {
        // esc145: each arm does its own screen-exit stores (the online-home exit, then the plain
        // OnlineScreenBack); the compiler merges the common flag/timer stores above the branch
        // and leaves m_mode in EAX. A shared prefix with a mode local kept it in EBP.
        if (m_mode == 1) {
            g_feFade.m_result = 0x25;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 3;
            PlayFeStartSound();
        } else {
            OnlineScreenBack(3);
        }
    }
}

// FUNCTION: 0x00097e30 ?PollDone@COnlineScreen3ABE04@@
// esc145: like PollList's back path, each arm does its own screen exit (the merged common stores come out
// in the game's order); the alignment need this function used to carry moved to PollList.
void COnlineScreen3ABE04::PollDone()
{
    if (g_game.input.MenuAccept(0)) {
        if (m_mode == 1) {
            g_feFade.m_result = 0x25;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 3;
            PlayFeStartSound();
        } else {
            OnlineScreenAccept();
        }
    }
}

// Start a tag record with its first field (inlined: the game reads every argument before clearing the
// buffer, 0x97F07..0x97F1C).
static __forceinline void TagFieldStartString(char *buf, int size, const char *tag, const char *value)
{
    buf[0] = 0;
    TagFieldSetString(buf, size, tag, value);
}

// FUNCTION: 0x00097ee0 ?PollPrompt@COnlineScreen3ABE04@@ (MATCH, i9o 22 -> 0: ReportPlayer takes (persona, feedback). Older: w54b re-tried (all 22): `int pos = m_list.pos;` before ReportPlayer, persona/pos locals in both arms, the record start written as `*rec = 0` + TagFieldSetString; the diff is only arm 1's persona/record register pair and arm 2's persona push before the pos movzx; esc79: registers now right (this=ESI) since the record start is an inlined TagFieldStartString whose args are read before the clear; left: both arms' first push (m_persona) is hoisted above `cmp m_mode,1`, the game loads it in each arm; tried: persona local, SendReportByHand(persona) helper; sv62_02: TagFieldSetString(TagFieldClear(rec),..) 55 and cost 0x977D0, arms swapped `m_mode != 1` 68, plain `g_lobbyRecord[0] = 0;` statement 79/79 insns but this=EBX + cost 0x977D0 MATCH 55; suspect: the hoisted push is IL head-merging the inline form allows; best score 27. esc149: a `char *rec = g_lobbyRecord;` local for the first field only stops the hoist (22; arm heads now differ), left: arm 1 loads rec into EAX and persona into ECX (game the reverse), arm 2 pushes persona before the movzx of m_list.pos (game holds it in ECX), FeSetPrompt's g_textBank load in ECX (game EDX); tried with it: persona local before rec (22), rec for all three uses (40), persona local in arm 2 (22), Func_CCC90 in each arm (30); best score 22. esc177: the record start as an inline member with the record as `this` (`((CTagRec *)g_lobbyRecord)->StartString(size, "PERS", persona)`) gives arm 1 the game's registers (persona EAX, record ECX), but arm 2's persona is then also EAX and the post-RA head merge hoists the common `mov eax,[esi+0x4C]; push eax` again (27); tried as well: inline/forceinline ReportPlayer wrapper, both arms through helpers (45), switch on the result (35), pos/persona locals with the member form; the FeSetPrompt block (g_textBank in ECX, game EDX) is a register symptom, not the helper. Earlier: the padding slot (esc36: CONV_ALIGN_NEED + ONL_ALIGNED_CALLEE, 0x97FF0 still MATCH); tried: local references, branch orders)
// The "send report?" prompt: 4 sends the report (by hand for mode 1), 5 goes back to the list.
void COnlineScreen3ABE04::PollPrompt()
{
    CONV_ALIGN_NEED();
    int result = g_widgetMgr.m_w0E70.Poll(0, true);
    if (result == 4) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        if (m_mode == 1) {
            TagFieldStartString(g_lobbyRecord, LOBBY_RECORD_SIZE, "PERS", m_persona);
            TagFieldSetString(g_lobbyRecord, LOBBY_RECORD_SIZE, "TYPE", "language");
            LobbyApiRequest(g_netSession.m_lobby.m_lobby, LOBBYCMD_REPORT, g_lobbyRecord, 0, 0);
        } else {
            g_netSession.m_lobby.ReportPlayer(m_persona, m_list.pos);
        }
        FeSetPrompt(2, g_textBank->strings[0x3B7], 0xf, false);
        m_state = 2;
    } else if (result == 5) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        m_state = 0;
    }
}

// FUNCTION: 0x00097ff0 ?OnlineFormatPair@@
void OnlineFormatPair(const unsigned short *const *a, unsigned short *dst, const unsigned short *fmt,
                      const unsigned short *const *b)
{
    COnlineTextArg argA(*a);
    COnlineTextArg argB(*b);
    WStrFormat(dst, fmt, argA.Get(), argB.Get(), 0, 0);
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
// ==== end of data ====
