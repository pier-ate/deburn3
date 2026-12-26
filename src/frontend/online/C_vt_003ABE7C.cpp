// Online friends list C_vt_003ABE7C (config/tu_split.csv tu 257, 0x9C330-0x9EA20, .CRT$XCU segment
// 244: headers H1 H2 H3 H5 H4 H6).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"

const float krArrowIconWidth  = 11.0f;
const float krArrowIconHeight = 14.0f;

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
#include "core/inobject.h"
#include "core/conv.h"
#include <stdio.h>
#include "frontend/online/screens_C_vt_003ABE7C.h"
#include "cg1/wstring.h"
#include "frontend/online/onlinefe.h"
#include "cg1/xnetlink.h"
#include "frontend/loadscreen.h"          // FormatWithText (0x62B00)
#include "core/textbank.h"
#include "cg1/lobbyclient.h"
#include "camera/tracktables.h"
#include "frontend/online/screens_C_vt_003ABF04.h"      // g_feFade.m_strings.m_next, RawAt
#include "frontend/online/screens_C_vt_003AC0C0.h"      // g_feTextBoxParams
#include "frontend/C_vt_003AB4C0.h"
#include "frontend/feicons.h"
#include "frontend/fecommon.h"
#include "frontend/felist.h"
#include "net/fesprites.h"
#include "frontend/menuflow.h"
#include "game/raceobj.h"                               // g_race.input (CInput menu queries)
#include "frontend/screenmgr.h"                         // g_feFade.m_phase, g_feFade
#include "frontend/widgetmgr.h"
#include "frontend/textpanel.h"
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order (row 257 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krFirstColumnLeft   = 0.0f;
const float krHeadingIndent     = 0.0f;
const float krColumnGap         = 1.0f;
const float krTableTextHeight   = 24.0f;
const float krMessageTextHeight = 32.0f;

const float krListX = krTilePixels * 3.0f;                              // 0x0056EAB4 48
const float krGameListAnchorYInPixels = krTilePixels * 7.0f;            // 0x0056EB0C 112
const float krTablePixelWidth = krTilePixels * 34.0f;                   // 0x0056EA80 544
const float krTableFullHeight = krTilePixels * 16.0f;                   // 0x0056EA4C 256
const CVec2 kMessagePosition(krMenuTotalWidth * 0.5f, 168.0f);          // 0x004053B0 320
const float krTextSpan = 512.0f - krTilePixels;                         // 0x0056EA84 496
const CVec2 kScrollBarOriginPixels(krTablePixelWidth + krListX + 8.0f, krGameListAnchorYInPixels); // 0x0056EA90 600 112
const float krSessionScrollTrackFullHeight = krTableFullHeight;         // 0x0056EACC 256
const CVec2 kMessagePivot(0.5f, 0.5f);                                  // 0x004053B8
extern const CVec2 kPanelAnchor(64.0f, 112.0f);                         // 0x004053C0
const CVec2 kPanelSize(513.0f, 113.0f);                                 // 0x004053C8
const CVec2 kScrollBarPivot(0.5f, 0.0f);                                // 0x004053D0

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants257(float r) { return r * krHeadingIndent + r * krPopupHeight + r * krPopupWidth; }
extern const char g_lobbyRequestData[];        // 0x003830E0 ""
#include "frontend/fesprite.h"                          // g_feFade.m_text

#define g_fe_559F8C IN_OBJECT(g_screenMgr, 0xbfc, char (*)[])  // 0x00559F8C
extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_fe_46889C IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C the single help entry
#include "core/vec2init.h"
extern CVec2 g_feJoinPivot;                     // 0x004A2FB0

// Requests the next page of the game list. Func_9C360 and UpdateList hold aligned CVec2/CVec4 objects of their own;
// a call written in an inline helper carries no aligned context (esc500), so ListGamesRange's LobbyParseInts
// 0x1B8EF0 keeps its EBX parameter in the whole-program link (esc570).
static __forceinline void BrowseListGames(int first, void *screen)
{
    g_netSession.m_lobby.ListGamesRange(first, 9, 0x3C, (LobbyGameListCb)OnlineListGameCb, screen);
}
#include "frontend/fetextures.h"        // g_feTexture46469C

// m4p (10): AssignRef on the clears 10-26, hand-written copy loops 21-103; 17 forms.
// m14l (10): the second entry or its name in a local at five places 10; destinations in locals 41, the clear path first 311.
// m10l (10): equal arms / references on the copied names, loop heads, volatile page stores 10-126; 18 forms.
// FUNCTION: 0x0009c360 ?Func_9C360@COnlineScreen3ABE7C@@ (m17s 10 -> 0: the name copies written out with a renamed walker, and a.m_3C stored
// through b, the base of the stores in front (55 forms). Older: esc252 140 -> 10 (ddc's form): the title length as an index loop `while (title[len] != 0) len++;` before `text = g_feFade.m_strings.m_next; g_feFade.m_strings.m_next += len + 0x20;` (the heap load now follows the loop), strcpy to `(char *)this + off`, and the two tables as one list (b = list[n + 9], a = list[n] declared after b's stores); left: the strcpy intrinsic's address operand order ([eax+esi] vs [esi+eax]) and one push placement before the 0x243215 call (ddc 10 too; esc278: strcpy to &RawAt<char> or to a named dst local, `a` declared next to `b`, a named b.name local: all 10); esc153 181 -> 173 from the by-reference ShowTextPanel height; esc177 173 -> 141: the two name copies are the strcpy intrinsic (`sub ecx,eax; lea esi,[ecx+0x15C4]` pointer-difference loop), and the SelectRoom stand-in now uses this. Left: the text-heap pointer is loaded before the title WStrLen loop (game: after it, EAX; moving the load after the loop, as a statement or via an inline allocator, strength-reduces the loop to a pointer walk, 169); Func_9E160 gets this in ECX (game EAX; that callee is unmatched); the tail reloads this into EAX not EDI. Earlier: the game keeps this in ESI and a zero in EBX for the whole body; tried: do-while pointer walk (rolled the loop), CONV_STACK_THIS; best score 141)
// m13l (10, unchanged): other strcpy forms, equal arms, title loops 10-126.
// Opens the friends list (the "join friend" screen): allocates the screen's text blocks, shows the
// title, the help bar and the text box with its panel; remembers the host and room names of a game
// being joined and asks the lobby to move to its room, or else clears both tables and asks the
// lobby for the list of games.
// f38u (all 10): the second sprintf's `push edx` stays below the b-entry stores with both entry clears as inline
// helpers, either one alone, the b tail stores as an inline, `a` declared first, a name-pointer local, and the
// b tail stores + `a.m_3C = 0` as one inline or one comma statement.
// esc326 class: SIB base/index order of the strcpy copy loop (esc316 skip class; the game's other three strcpy
// loops at 0x6CD06/0x14B6C0/0x1D2B5B have ours' order) + one push scheduled late; a hand-written `*d++ = *s++`
// loop compiles to the same 10, an explicit `s[diff]` / `*(char *)(diff + (int)s)` difference loop 22.
bool COnlineScreen3ABE7C::Func_9C360(const char *hostName, int roomId, const char *roomName, int value)
{
    CONV_STACK_THIS();
    if (g_feFade.m_screen == (void *)g_fe_559F8C) {
        g_feFade.Reset();
        g_feFade.m_19fd = false;
    }
    unsigned short *text = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x20;
    g_feFade.m_screen = this;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = 2;
    RawAt<unsigned short *>(this, 0x1270) = text;
    unsigned short **slots = &RawAt<unsigned short *>(this, 0x1224);
    int left = 9;
    do {
        text = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 0x20;
        slots[10] = text;
        text = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 6;
        slots[0] = text;
        slots++;
    } while (--left);
    const unsigned short *title = g_textBank->strings[0x1C8 / 4];
    int len = 0;
    while (title[len] != 0)
        len++;
    text = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += len + 0x20;
    RawAt<unsigned short *>(this, 0x1274) = text;
    g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0xE28 / 4]);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x41, 0);
    g_widgetMgr.m_w0A7C.Refresh();
    g_widgetMgr.m_w0F40.Func_CD7F0();
    Func_9E160();

    const unsigned short *help = g_textBank->strings[0x1BC / 4];
    g_fe_46889C.list.pos = 0;
    g_fe_46889C.text = help;
    g_fe_46889C.list.count = 1;
    g_widgetMgr.m_w0D08.SetHelp(&g_fe_46889C, krPopupTop, &g_fe_46889C.list, 1);

    // esc121: the header-inline ShowTextPanel (frontend/textpanel.h).
    g_widgetMgr.m_w4A30.ShowTextPanel(3, &kMessagePosition, &kMessagePivot, &kPanelAnchor, &g_feJoinPivot,
                                      &kPanelSize, (int)g_textBank->strings[0x1BC / 4], krMessageTextHeight, true,
                                      krTextSpan, 0x67, 0);

    RawAt<char>(&g_netSession, 0x9A56) = 0;
    if (hostName) {
        RawAt<int>(this, 0x1B10) = value;
        RawAt<char>(this, 0x1B15) = 3;
#if defined(_M_IX86) && _MSC_VER < 1400
        // matching (m17s): the two copies written out; the walker under a second name (equal arms) is numbered behind the
        // distance, which gives the game's `[s + off]`. The equal arms on `diff` keep the game's sub / lea pair apart.
        {
            const char *s = hostName;
            int diff = (char *)this - s;
            int off = diff ? diff + 0x15C4 : diff + 0x15C4;
            char c;
            do {
                const char *at = s ? s : s;
                c = *s;
                ((char *)at)[off] = c;
                s++;
            } while (c);
        }
        {
            const char *s = roomName;
            int off = (char *)this + 0x15A4 - s;
            char c;
            do {
                const char *at = s ? s : s;
                c = *s;
                ((char *)at)[off] = c;
                s++;
            } while (c);
        }
#else
        strcpy((char *)this + 0x15C4, hostName);
        strcpy((char *)this + 0x15A4, roomName);
#endif
        const unsigned short *const *strings = g_textBank->strings;
        const unsigned short *prompt = strings[0xA8 / 4];
        const unsigned short *button1 = 0;
        const unsigned short *button2 = 0;
        if (g_promptButtons[0].first <= 9)
            button1 = strings[g_buttonTextIds[g_promptButtons[0].first]];
        if (g_promptButtons[0].second <= 9)
            button2 = strings[g_buttonTextIds[g_promptButtons[0].second]];
        g_widgetMgr.m_w0E70.SetPromptTexts(0, prompt, button1, button2, 0xF, false);
        g_netSession.m_lobby.SelectRoom(roomId);
        RawAt<int>(&g_menuFlow, 0x6AC) = roomId;
        return true;
    }
    RawAt<int>(this, 0x1B00) = 0;
    RawAt<int>(this, 0x1B04) = 0;
    RawAt<char>(this, 0x1B14) = 0;
    RawAt<short>(this, 0x1AF8) = 0;
    RawAt<short>(this, 0x1AFA) = 1;
    RawAt<char>(this, 0x15C4) = 0;
    RawAt<char>(this, 0x15A4) = 0;
    RawAt<int>(this, 0x1B10) = -1;
    m_count = 0;
    RawAt<int>(this, 0x1B0C) = 0;
    // The two tables are contiguous: nine entries of the game list (+0x15E8), then nine of the second (+0x1870).
    SOnlineListEntry1 *list = (SOnlineListEntry1 *)((char *)this + 0x15E8);
    for (int n = 0; n < 9; n++) {
        SOnlineListEntry1 &b = list[n + 9];
        b.m_3C = 0;
        sprintf(b.name, g_lobbyRequestData);
        b.id = 0;
        b.m_08 = 0;
        b.m_0C = 0;
        b.m_34 = 0;
        b.m_38 = 0;
        b.m_44 = 0;
        b.m_40 = -1;
        SOnlineListEntry1 &a = list[n];
        (&b - 9)->m_3C = 0;         // a.m_3C (m17s: reached from b, like the stores in front; the push then moves up as in the game)
        sprintf(a.name, g_lobbyRequestData);
        a.m_34 = -1;
        a.m_38 = -1;
        a.m_40 = -1;
        a.id = 0;
        a.m_08 = 0;
        a.m_0C = 0;
        a.m_44 = 0;
        a.m_30 = 5;
    }
    int first = RawAt<int>(this, 0x1B04);
    RawAt<char>(this, 0x15A4) = 0;
    BrowseListGames(first, this);
    m_state = 0;
    return true;
}

// FUNCTION: 0x0009c790 ?ShowLobbyError@COnlineScreen3ABE7C@@
// Closes the list's widgets and shows the lobby error `code` as a prompt (-0x26: the "full" text).
void COnlineScreen3ABE7C::ShowLobbyError(int code)
{
    m_state = 4;
    if (g_widgetMgr.m_w49D0.m_active)
        g_widgetMgr.m_w49D0.Func_ED140();
    if (g_widgetMgr.m_w4A10.m_active) {
        g_widgetMgr.m_w4A10.m_active = false;
        if (g_widgetMgr.m_w4A10.Raw<void *>(0x14)) {
            g_feFade.m_texDict.Free(g_widgetMgr.m_w4A10.m_layer, g_widgetMgr.m_w4A10.Raw<void *>(0x14));
            g_widgetMgr.m_w4A10.Raw<void *>(0x14) = 0;
        }
    }
    if (g_widgetMgr.m_w4A30.m_active) {
        g_widgetMgr.m_w4A30.m_active = false;
        g_feFade.m_texDict.Free(g_widgetMgr.m_w4A30.m_layer + 1, g_widgetMgr.m_w4A30.Raw<void *>(0x30));
        if (g_widgetMgr.m_w4A30.Raw<void *>(0x34)) {
            g_feFade.m_texDict.Free(g_widgetMgr.m_w4A30.m_layer, g_widgetMgr.m_w4A30.Raw<void *>(0x34));
            g_widgetMgr.m_w4A30.Raw<void *>(0x34) = 0;
        }
        g_widgetMgr.m_w4A30.Raw<void *>(0x30) = 0;
    }
    if (g_widgetMgr.m_w0E70.m_active)
        g_widgetMgr.m_w0E70.Func_CCC90();
    if (g_widgetMgr.m_w6078.m_active)
        g_widgetMgr.m_w6078.Release();
    if (code == -0x26)
        FeSetPrompt(2, g_textBank->strings[0xC9D], 0, false);
    else
        FeSetPrompt(2, g_textBank->strings[g_netSession.ErrorTextId(code)], 0, false);
}

// FUNCTION: 0x0009c910
// m14s 16 -> MATCH: m12l's form (pair as one 8-byte copy, `k = m_count * 9` as index) lacked only the `lea` of the store's
// address. The address in a local that the store uses in two arms, with the address itself in the condition, keeps it; no `?:`
// in its initialiser, which brings the `add esp,0xC` in front of it. Earlier notes: docs/research/batches/m9l.md, m12l.md.
// Lobby game-list callback (cdecl; `screen` = the user pointer): for a game of kind 4 (the low three
// bits of `kind`) on a known track, appends an entry to the screen's first table. The entry is usable
// (valid) unless its value is too far from the lobby's "fles" value for the difficulty class (g & 0xFF:
// 1, 2, 3 = 1000, 2000, 5000).
bool OnlineListGameCb(const char *name, int id, int idLo, int value, int c, int players, int d, int e,
                      unsigned char kind, unsigned int g, int idHi, int i, int j, int flags,
                      COnlineScreen3ABE7C *screen)
{
    if ((kind & 7) != 4)
        return true;
    if (kind & 0x10)
        flags |= 0x10;
    else
        flags |= 0x20;
    union { CgsID q; struct { int lo, hi; } d; } track;
    track.d.lo = idLo;
    track.d.hi = idHi;
    if (FindTrackIndex(track.q) == -1)
        return true;
    unsigned int cls = g & 0xFF;
    int *info = (int *)LobbyApiGetInfo(g_netSession.m_lobby.m_lobby, 0x73656C66);
    int fles = info[9];
    if (fles > value)
        value = fles - value;
    else
        value = value - fles;
    SOnlineListEntry1 *list = (SOnlineListEntry1 *)((char *)screen + 0x15E8);
    list[screen->m_count].valid = 1;
    switch (cls) {
    case 1:
        if (value > 1000 || fles == 0)
            list[screen->m_count].valid = 0;
        break;
    case 2:
        if (value > 2000 || fles == 0)
            list[screen->m_count].valid = 0;
        break;
    case 3:
        if (value > 5000 || fles == 0)
            list[screen->m_count].valid = 0;
        break;
    default:
        list[screen->m_count].valid = 1;
        break;
    }
    list[screen->m_count].m_3C = id;
    strncpy(list[screen->m_count].name, name, 0x20);
    list[screen->m_count].id = track.q;
#if defined(_M_IX86) && defined(_MSC_VER) && _MSC_VER < 1400
    // m14s, only for the match; the #else says what it does. i and j are neighbouring stack parameters here.
    struct SPair { int a, b; };
    struct SRow { SPair pair; char pad[0x40]; };
    int pl = *(MATCH_VOLATILE int *)&players;                       // loads players in front of the pair
    ((SRow *)screen)[screen->m_count + 0x4E].pair = *(SPair *)&i;   // both words pass through EAX
    int k = screen->m_count * 9;                                    // one index for load and address (EAX)
    int old = *(int *)((char *)screen + k * 8 + 0x161C);
    int *mx = (int *)((char *)screen + k * 8 + 0x161C);
    BLOCK_BORDER(listMax)                                           // keeps the address in front of the compare
    if ((int)mx > pl) {                                             // equal arms: the address stays in a register
        if (pl >= old)
            *mx = pl;
    } else {
        if (pl >= old)
            *mx = pl;
    }
#else
    list[screen->m_count].m_08 = i;
    list[screen->m_count].m_0C = j;
    if (players >= list[screen->m_count].m_34)
        list[screen->m_count].m_34 = players;
#endif
    list[screen->m_count].m_44 = (unsigned char)flags;
    list[screen->m_count].m_38 = d;
    list[screen->m_count].m_30 = c;
    list[screen->m_count].m_40 = (g >> 8) & 0xFF;
    screen->m_count++;
    *((char *)screen + 0x1B14) = 1;
    return true;
}

// FUNCTION: 0x0009cb10 ?IsEntryJoinable@COnlineScreen3ABE7C@@
// An entry can be joined if it has room, is not blocked or full-flagged, is valid, and matches the
// region flag the entry's 0x10 / 0x20 bits ask for.
int COnlineScreen3ABE7C::IsEntryJoinable(int index)
{
    if (m_listB[index].cur < m_listB[index].max && (m_listB[index].flags & 5) == 0 && m_listB[index].valid) {
        if ((m_listB[index].flags & 0x10) && g_graphicsManager.m_pal50)
            return 1;
        if ((m_listB[index].flags & 0x20) && !g_graphicsManager.m_pal50)
            return 1;
    }
    return 0;
}

// Owners unknown (placeholders): the join screen's layout constants (floats and vectors in .data).

// The pair the scroll markers read (+0x1AFC): the selection's place in the whole result list, and the list's length.
struct SJoinScroll
{
    short pos, count;
    void Set(short p, short c) { pos = p; count = c; }
};
struct SOnlineLabelRow { SOnlineLabel c[5]; };              // 0x190 bytes

// The join screen's tables and counters as UpdateList (0x9CB60) uses them. Typed members, not RawAt<T>: VC then knows
// that a store into one table does not change another one and moves loads across it, as the game does (i8o).
struct SJoinView
{
    char              m_pad00[0x1F0];
    SOnlineLabelRow   label[8];         // +0x01F0 the rows' texts (row 0, the captions, is at +0x60)
    char              m_padE70[0xFE0 - 0xE70];
    SOnlineBar        bar[9];           // +0x0FE0
    char              m_pad1220[0x134C - 0x1220];
    SOnlineCell       cell[10][5];      // +0x134C row 0 = the captions
    char              m_pad15a4[0x15E8 - 0x15A4];
    SOnlineListEntry1 listA[9];         // +0x15E8 filled by the lobby callback
    SOnlineListEntry1 listB[9];         // +0x1870 the entries shown
    char              m_pad1af8[0x1B00 - 0x1AF8];
    int               ticks;            // +0x1B00 frames since the lobby was asked
};
typedef char CheckOffset_SJoinView[offsetof(SJoinView, ticks) == 0x1B00 ? 1 : -1];
#define JOIN_VIEW ((SJoinView *)this)

// IsEntryJoinable's test (0x9CB10) expanded in UpdateList. Every field goes through the full table path: an entry
// reference kept its address in a register (i6o).
static __forceinline int EntryJoinable(const COnlineScreen3ABE7C *s, int index)
{
    if (s->m_listB[index].cur < s->m_listB[index].max && (s->m_listB[index].flags & 5) == 0 && s->m_listB[index].valid) {
        if (((s->m_listB[index].flags & 0x10) && g_graphicsManager.m_pal50) || ((s->m_listB[index].flags & 0x20) && !g_graphicsManager.m_pal50))
            return 1;
    }
    return 0;
}

// The number of games the lobby request found.
static __forceinline int LobbyTotalGames()
{
    if (!g_netSession.m_lobby.m_request)
        return 0;
    return LobbyRequestGetId(g_netSession.m_lobby.m_request);
}

// SetRowLabel (0x9E740) through a wrapper without aligned objects (esc43/esc44): called from UpdateList's
// aligned frame it would otherwise take `this` on the stack and lose its match.
static __forceinline void UpdateListSetRowLabel(COnlineScreen3ABE7C *s, int row, int textIndex)
{
    s->SetRowLabel(row, textIndex);
}

// esc602: UpdateList and Slot0 (both realign16 in both binaries) call Func_D4700 / Func_D5DA0 through inline
// candidates. Written directly, the calls took AddHint 0xD3F30 / Func_D45E0 0xD45E0's EBX `this` away for the
// whole program (keep-ddmin round 3 named this object; no single stubbed function fixed it, the two wraps together
// did). esc568's rule; the twin screen C_vt_003ABE74 needed it in ShowResults.
static __forceinline void ListPrompt(unsigned __int64 flags, int c)
{
    g_widgetMgr.m_w0D80.Func_D4700(flags, c);
}
static __forceinline void ListPromptRe(unsigned __int64 flags, int c)
{
    g_widgetMgr.m_w0D80.Func_D5DA0(flags, c);
}

// The caption arm of ShowTextPanel (frontend/textpanel.h: BuildText with SetupStyledTextB 0x1C4EE0 inside) as UpdateList
// expands it; the copy is only here for the equal arms below.
static __forceinline void ListCaptionText(CFeSpriteDef *sprite, float height, int style, const unsigned short *text,
                                          const CVec2 &scale, const CVec2 *anchor, const CVec2 *pivot,
                                          const CVec4 *colour, CFont *font)
{
    // m3p: the equal arms leave no instruction. The test is one more use of `sprite`, which then gets EDI for the whole
    // block; without it the constant 0 keeps EDI and the sprite is spilled (score 106).
    sprite->SetupFontText(height, sprite ? font : font, anchor, pivot, colour, text, g_2dTextDrawB[style]);
    CVec2 ts(scale.x / sprite->size.x, scale.y / sprite->size.y);
    sprite->textScale = *(CFeTextScale *)&ts;
}
// The widget's sprites are at +0x30 / +0x34.
static __forceinline void ListCaption(C_vt_003AB550 *w, const CVec2 *textPos, const CVec2 *textPivot,
                                      const unsigned short *text, float height)
{
    w->m_active = true;
    w->m_0B = false;
    int root = g_feFade.m_texDict.m_textureId;
    *(CFeSpriteDef **)((char *)w + 0x30) = g_feFade.m_texDict.Alloc(root, w->m_layer + 1);
    ListCaptionText(*(CFeSpriteDef **)((char *)w + 0x30), height, 1, text, CVec2(2.0f, 2.0f), textPos, textPivot,
                    &g_feFade.colour, g_graphicsManager.m_font);
    *(void **)((char *)w + 0x34) = 0;
}
static __forceinline void ListCaptionPanel(C_vt_003AB550 *w, int flags, const CVec2 *textPos, const CVec2 *textPivot,
                                           const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size,
                                           const unsigned short *text, float height)
{
    int root = g_feFade.m_texDict.m_textureId;
    ListCaption(w, textPos, textPivot, text, height);
    CFeSpriteSetup *panel = (CFeSpriteSetup *)g_feFade.m_texDict.Alloc(root, w->m_layer);
    *(CFeSpriteSetup **)((char *)w + 0x34) = panel;
    panel->SetupPanelEx(anchor, pivot, size, flags | 0x18, 0);
}

// FUNCTION: 0x0009cb60 ?UpdateList@COnlineScreen3ABE7C@@QAE_NXZ
// (m3p 55 -> MATCH: the "no games" text is ShowTextPanel's caption arm, with one equal-arm argument in ListCaptionText)
// Per-frame refresh of the game list: once the lobby request has delivered its entries (the
// callback 0x9C910 filled the first table), copies them to the second table, rebuilds the rows,
// colours them by whether they can be joined, moves the selection highlight and the scroll
// markers and shows the help text. After 60 frames without entries it asks the lobby again.
bool COnlineScreen3ABE7C::UpdateList()
{
    if (++JOIN_VIEW->ticks > 0x3C) {
        if (m_count == 0) {
            m_state = 2;
            if (g_widgetMgr.m_w4A30.m_active)
                g_widgetMgr.m_w4A30.Release();
            if (g_widgetMgr.m_w49D0.m_active)
                g_widgetMgr.m_w49D0.Func_ED140();
            if (g_widgetMgr.m_w4A10.m_active) {
                g_widgetMgr.m_w4A10.m_active = false;
                if (g_widgetMgr.m_w4A10.Raw<void *>(0x14)) {
                    g_feFade.m_texDict.Free(g_widgetMgr.m_w4A10.m_layer, g_widgetMgr.m_w4A10.Raw<void *>(0x14));
                    g_widgetMgr.m_w4A10.Raw<void *>(0x14) = 0;
                }
            }
            if (g_widgetMgr.m_w6078.m_active)
                g_widgetMgr.m_w6078.Release();
            ListCaptionPanel(&g_widgetMgr.m_w4A30, 3, &kMessagePosition, &kMessagePivot, &kPanelAnchor, &g_feJoinPivot,
                             &kPanelSize, g_textBank->strings[0x1D0 / 4], krMessageTextHeight);
            if (g_widgetMgr.m_w0D80.m_active) {
                CFeWidget *w = &g_widgetMgr.m_w0D80;
                w->Release();
            }
            ListPrompt(0x41, 0);
        }
        SOnlineListEntry1 *listA = (SOnlineListEntry1 *)((char *)this + 0x15E8);
        for (int n = 0; n < 9; n++) {
            SOnlineListEntry1 &a = listA[n];
            a.m_3C = 0;
            sprintf(a.name, "0");
            a.id = 0;
            a.m_08 = 0;
            a.m_0C = 0;
            a.m_34 = 0;
            a.m_38 = 0;
            a.m_44 = 0;
            a.m_30 = 5;
            a.m_40 = -1;
        }
        RawAt<int>(this, 0x1B00) = 0;
        m_count = 0;
        RawAt<char>(this, 0x1B14) = 1;
        BrowseListGames(RawAt<int>(this, 0x1B04), this);
        return false;
    }
    if (m_count == 0)
        return false;
    if (!RawAt<char>(this, 0x1B14))
        return false;
    RawAt<char>(this, 0x1B15) = 0;
    RawAt<char>(this, 0x1B14) = 0;
    if (g_widgetMgr.m_w4A30.m_active) {
        g_widgetMgr.m_w4A30.Release();
        CVec2 size(krTablePixelWidth, krTableFullHeight);
        CVec2 pivot(0.0f, 0.0f);
        CVec2 anchor(krListX, krGameListAnchorYInPixels);
        g_widgetMgr.m_w49D0.Func_ED090(true, &anchor, &pivot, &size, (char *)this + 0x1278, false);
        g_widgetMgr.m_w4A10.m_active = true;
        *((char *)&g_widgetMgr.m_w4A10 + 0xB) = 0;
        *(int *)((char *)&g_widgetMgr.m_w4A10 + 0xC) = (int)((char *)this + 0x1AF8);
        *(int *)((char *)&g_widgetMgr.m_w4A10 + 0x18) = -1;
        *(int *)((char *)&g_widgetMgr.m_w4A10 + 0x1C) = 1;
        *(void **)((char *)&g_widgetMgr.m_w4A10 + 0x10) = *(void **)((char *)&g_widgetMgr.m_w49D0 + 0xC);
        g_widgetMgr.m_w49D0.Func_ED6C0();
        g_widgetMgr.m_w6078.Init(&kScrollBarOriginPixels, &kScrollBarPivot, (CFeListPos *)((char *)this + 0x1AFC), krSessionScrollTrackFullHeight);
    }
    RawAt<int>(this, 0x1B0C) = m_count;
    int i = 0;
    for (; i < m_count; i++) {
        JOIN_VIEW->listB[i] = JOIN_VIEW->listA[i];
        SetRowIcon((JOIN_VIEW->listB[i].m_44 & 2) == 2, i);
        Utf8ToUnicode(JOIN_VIEW->listB[i].name, RawAt<unsigned short *>(this, 0x124C + i * 4), 0x20);
        if ((char)IsEntryJoinable(i))
            JOIN_VIEW->label[i].c[1].colour = g_feFade.colour;
        else
            JOIN_VIEW->label[i].c[1].colour = g_feFade.m_highlight;
        SetRowHeader(i, JOIN_VIEW->listB[i].m_30);
        UpdateListSetRowLabel(this, i, JOIN_VIEW->listB[i].m_40);
        SetRowCount(JOIN_VIEW->listB[i].m_34, i, JOIN_VIEW->listB[i].m_38);
    }
    for (; i < 9; i++) {
        JOIN_VIEW->cell[i + 1][0].draw = 0;
        JOIN_VIEW->cell[i + 1][0].drawText = 0;
        if (EntryJoinable(this, i))
            JOIN_VIEW->bar[i].colour = g_feFade.colour;
        else
            JOIN_VIEW->bar[i].colour = g_feFade.m_highlight;
        Utf8ToUnicode(g_lobbyRequestData, RawAt<unsigned short *>(this, 0x124C + i * 4), 0x20);
        if (EntryJoinable(this, i))
            JOIN_VIEW->label[i].c[1].colour = g_feFade.colour;
        else
            JOIN_VIEW->label[i].c[1].colour = g_feFade.m_highlight;
        JOIN_VIEW->label[i].c[2].text = 0;
        JOIN_VIEW->cell[i + 1][2].draw = 0;
        JOIN_VIEW->cell[i + 1][2].drawText = 0;
        if (EntryJoinable(this, i))
            JOIN_VIEW->label[i].c[2].colour = g_feFade.colour;
        else
            JOIN_VIEW->label[i].c[2].colour = g_feFade.m_highlight;
        JOIN_VIEW->cell[i + 1][3].drawText = 0;
        JOIN_VIEW->cell[i + 1][3].draw = 0;
        JOIN_VIEW->cell[i + 1][4].drawText = 0;
        JOIN_VIEW->cell[i + 1][4].draw = 0;
    }
    g_widgetMgr.m_w49D0.Func_ED6C0();
    int count = m_count;
    unsigned short pos = RawAt<unsigned short>(this, 0x1AF8);
    int oldPos = pos;
    RawAt<short>(this, 0x1AFA) = (short)count;
    if (oldPos >= count)
        pos = count - 1;
    RawAt<unsigned short>(this, 0x1AF8) = pos;
    if (RawAt<unsigned short>(this, 0x1AF8) + RawAt<int>(this, 0x1B04) >= LobbyTotalGames())
        RawAt<SJoinScroll>(this, 0x1AFC).Set(LobbyTotalGames() - 1, LobbyTotalGames());
    else
        RawAt<SJoinScroll>(this, 0x1AFC).Set(RawAt<unsigned short>(this, 0x1AF8) + RawAt<int>(this, 0x1B04), LobbyTotalGames());
    if (oldPos != -1) {
        int k = 0;
        do {                            // a `for` over five labels is unrolled
            if (EntryJoinable(this, oldPos))
                JOIN_VIEW->label[oldPos].c[k].colour = g_feFade.colour;
            else
                JOIN_VIEW->label[oldPos].c[k].colour = g_feFade.m_highlight;
        } while (++k < 5);
        if (EntryJoinable(this, oldPos))
            JOIN_VIEW->bar[oldPos].colour = g_feFade.colour;
        else
            JOIN_VIEW->bar[oldPos].colour = g_feFade.m_highlight;
    }
    if (EntryJoinable(this, RawAt<unsigned short>(this, 0x1AF8))) {
        int k = 0;
        do {
            JOIN_VIEW->label[RawAt<unsigned short>(this, 0x1AF8)].c[k].colour = g_feFade.m_selected;
        } while (++k < 5);
        JOIN_VIEW->bar[RawAt<unsigned short>(this, 0x1AF8)].colour = g_feFade.m_selected;
    }
    if (EntryJoinable(this, RawAt<unsigned short>(this, 0x1AF8))) {
        if (g_widgetMgr.m_w0D80.m_active) {
            CFeWidget *w = &g_widgetMgr.m_w0D80;
            w->Release();
        }
        ListPrompt(0x145, 3);
    } else {
        if (g_widgetMgr.m_w0D80.m_active) {
            CFeWidget *w = &g_widgetMgr.m_w0D80;
            w->Release();
        }
        ListPrompt(0x141, 3);
    }
    unsigned char flags = m_listB[RawAt<unsigned short>(this, 0x1AF8)].flags;
    if (((flags & 0x10) && g_graphicsManager.m_pal50) || ((flags & 0x20) && !g_graphicsManager.m_pal50))
        g_widgetMgr.m_w0D08.SetText(g_textBank->strings[0x1BC / 4], false, true, 80.0f);
    else
        g_widgetMgr.m_w0D08.SetText(g_textBank->strings[0x3E24 / 4], false, true, 80.0f);
    return true;
}

// FUNCTION: 0x0009d490
// Joins the lobby game shown in list entry `index` (the table at +0x1870, 0x48-byte entries; m_listB is
// the same table from +0x1880): copies the entry's ids and name into the screen, resets the session
// and sends the lobby the request (new game slot, name, password).
// Entry fields: +0x1870 id, +0x1874, +0x1880 name, +0x18A0, +0x18AC the lobby slot.
bool COnlineScreen3ABE7C::JoinEntry(int index)
{
    if (index >= m_count)
        return false;
    char *e = (char *)this + index * 0x48;
    int *self = (int *)this;
    self[2] = *(int *)(e + 0x1870);
    self[3] = *(int *)(e + 0x1874);
    self[0x30 / 4] = *(int *)(e + 0x18AC);
    self[0x34 / 4] = *(int *)(e + 0x18A0);
    const char *src = e + 0x1880;
    char *dst = (char *)this + 0x10;
    char c;
    do {
        c = *src;
        *dst++ = c;
        src++;
    } while (c);
    g_netSession.Func_1B7CC0();
    SLobbyRequest request;
    request.slot = *(int *)(e + 0x18AC);
    g_netSession.Func_1B7AB0(self[0x30 / 4]);
    request.a = g_fe_463B70;
    request.b = g_fe_463B74;
    request.c = 0;
    request.name = e + 0x1880;
    request.password = (const char *)this + 0x15A4;
    request.callbackA = NetSessionLobbyCallbackA;
    request.userA = &g_netSession;
    request.callbackB = NetSessionLobbyCallbackB;
    request.userB = &g_netSession;
    g_netSession.Func_1B81B0();
    g_titleKeySet = false;
    g_netSession.Func_FDAC0();
    g_netSession.m_lobby.Join(&request);
    return true;
}

// Expands the "joining" text (string 0x72) with the game's name (0x9E880, 0x9D580).
static __forceinline void JoinFormat(UTF16 *dst, const UTF16 *fmt, const UTF16 *text)
{
    FormatWithText(dst, fmt, text);
}

// esc66 (esc44 wrapper): called straight from Slot0's aligned body, FormatWithText 0x62B00's callee WStrFormat
// 0x1B2FF0 lost EBX in the final link (tools/ebxhunt.py).
// esc575: Slot0 is an aligned holder (the by-value CVec4 copy temporaries of its colour stores, esc570), so every
// sound call written directly in it carried the aligned context down to FindSound 0x1C9E50, which lost its EBX param
// in the whole-program link (ltcgfull sublink audioengine + C_vt_003AD188 + C_vt_003ABE7C). The g_sfx calls go through
// these forceinline helpers (esc500/esc568: a call written in an inline candidate carries none). Moving the colour
// copies into a helper instead also fixed FindSound but shrank Slot0's frame by 0x10 (harness 109 -> 230).
static __forceinline void BrowseSfxPlay(int ch, CgsID id, float vol, float pitch, bool loop, float fade)
{
    g_sfx.Play(ch, id, vol, pitch, loop, fade);
}
static __forceinline void BrowseSfxKbMove() { g_sfx.PlayKbMove(); }
static __forceinline void BrowseSfxKbSelect() { g_sfx.PlayKbSelect(); }
static __forceinline void BrowseSfx141400() { g_sfx.Func_141400(); }
static __forceinline void BrowseSfx141440() { g_sfx.Func_141440(); }
static __forceinline void BrowseSfx141480() { g_sfx.Func_141480(); }
static __forceinline void BrowseSfxJoined() { g_sfx.PlayJoinedGame(); }

// The CVec2 temporary of Slot0's written-out ShowTextPanel, out of Slot0's body as in C_vt_003ABE74 (esc570).
static __forceinline void BrowseTextBoxParams()
{
    g_feTextBoxParams.offset = CVec2(0.0f, 0.0f);
    g_feTextBoxParams.scale = 1.0f;
    g_feTextBoxParams.font = g_graphicsManager.m_font;
    g_feTextBoxParams.size = krMessageTextHeight;
    g_feTextBoxParams.a = -1;
    g_feTextBoxParams.b = -1;
}

// FUNCTION: 0x0009d580 ?Slot0@COnlineScreen3ABE7C@@ (MATCH k2o, also in the link: 0x62B00 takes (dst, fmt, text), 2 -> 0. History: i8a / i8o 109 -> 8: `fmt` as `X ? X : 0`; best score 109 (95 with the old opaque 0x1B81B0 stand-in); esc151: the text box in the join-result arm calls SetupTextBox through m_30 as BuildText does, 144 -> 140)
// k2o 8 -> 2: the harness's Join stand-in reads the request instead of keeping it.
// esc410 (140 -> 109): the GetPads loops as `bool pressed = false; if (p) pressed = .. != 0; if (pressed)` (the
// game's setne/test, as C_vt_003ABE14), 140 -> 97; the help text as one SetText call per arm (the game's three
// arms load into EAX/ECX/EDX and share the push tail), 97 -> 95; 0x1B81B0's stand-in a pinned (this=ECX) leaf that
// keeps ECX (the game's `mov edi,ecx` after the call) plus JoinEntry's request store order a,b,c,name,password.
// Left: the FormatWithText load order (as 0x9E880, its +2 bytes shift every jump), `oldPos` in EAX vs EDX, and the
// request.b store one slot early. Tried here: ternary SetText argument (same), cursor declared before oldPos (same),
// store orders a,b,password,c,name (117) and the original a,password,b,c,name (121 with the pinned stand-in).
// Per-frame update of the online game list screen (vtable slot 0). Only runs in front-end phase 5.
// m_state: 0 browsing the list, 1 waiting for the join result, 2 closing (after "back"),
// 3 starts the join (password entered), 4 the search text box, 5 the password dialog.
// Shared tails: the lobby error (cases 1 and 3) and the two ways out of the screen (state 0's
// "back" and state 2's) are goto labels.
// NONMATCHING: frame, convention, case order and every call sequence agree (295 of 798 diff lines left,
// most of them displacement-only after the first real difference). What differs: (1) the FormatWithText
// argument load order (same as 0x9E880); (2) the text-box parameter block stores in case 4 (game: offset.y,
// a, b, offset.x, scale, font, size; ours another order) and texture/box homes (game EBX/ESI, ours ESI/EDI);
// (3) case 3 loads g_fe_463B74 early (ECX) and the stand-in of 0x1B81B0 keeps ECX in the game
// (`mov edi,ecx`); (4) scheduling of the m_b38 / m_started loads in case 1; (5) padding before the GetPads
// hk2_20 (score 140, no change): the game's GetPads loops test `p->menu.rep[14].pressed` as setne al/test al
// (a bool from `pressed != 0`, as in C_vt_003ABE14.cpp:216), ours cmp/jne; the join arm loads fmt before this+0x1274
// in the game (ours loads dst first). Untried: `bool hit = p->menu.rep[14].pressed != 0` inside the null test.
// loops (`lea esp,[esp]` vs `mov edi,edi`).
// tried: bool IsEntryJoinable (loses its own match, `mov al,1`), (char) casts at the call sites (kept);
// function-scope request/name locals (frame 0x84 -> 0x94, kept); text select as nested ifs vs the
// IsEntryJoinable-style condition (the latter kept); Up/Down as separate returns vs one shared highlight tail
// (shared kept); do/while colour loop; request store orders.
void COnlineScreen3ABE7C::Slot0()
{
    SLobbyRequest request;
    UTF16 name[0x20];
    if (g_feFade.m_phase != 5)
        return;
    switch (m_state) {
    case 0: {
        UpdateList();
        CLobbyClient *lobby = &g_netSession.m_lobby;
        switch (lobby->GetRequestStatus()) {
        case 0:
            return;
        case 2:
            if (RawAt<int>(this, 0x1B0C) > 0 && g_game.input.MenuAccept(0)) {
                unsigned short idx = RawAt<unsigned short>(this, 0x1AF8);
                if ((char)IsEntryJoinable(idx)) {
                    RawAt<char>(this, 0x15A4) = 0;
                    if (m_listB[idx].flags & 2) {
                        m_state = 5;
                        g_widgetMgr.m_w0F40.Func_CDDD0(true, 0);
                        g_widgetMgr.m_w0F40.Func_D0120(0xC43);
                        *(int *)&g_widgetMgr.m_w0F40.m_320C[0] = 0x11;
                        g_widgetMgr.m_w0F40.SetText(g_textBank->strings[0x26A8 / 4], true);
                    } else if (JoinEntry(idx)) {
                        m_state = 1;
                        BrowseSfx141440();
                        if (g_widgetMgr.m_w49D0.m_active)
                            g_widgetMgr.m_w49D0.Func_ED140();
                        if (g_widgetMgr.m_w4A10.m_active)
                            g_widgetMgr.m_w4A10.Release();
                        if (g_widgetMgr.m_w4A30.m_active)
                            g_widgetMgr.m_w4A30.Release();
                        if (g_widgetMgr.m_w6078.m_active)
                            g_widgetMgr.m_w6078.Release();
                        Utf8ToUnicode((char *)this + 0x10, name, 0x20);
                        JoinFormat(RawAt<UTF16 *>(this, 0x1274), g_textBank->strings[0x72], name);
                        g_widgetMgr.m_w0D08.SetText(RawAt<UTF16 *>(this, 0x1274), false, false, 80.0f);
                        g_widgetMgr.m_w4A30.Func_EDA80(3, &kMessagePosition, &kMessagePivot, &kPanelAnchor,
                                                       &g_feJoinPivot, &kPanelSize,
                                                       RawAt<int>(this, 0x1274), krMessageTextHeight, true,
                                                       krTextSpan, 0x67, 0);
                    }
                }
            }
            break;
        case 1: {
            int code = g_netSession.m_lobby.m_resultCount;
            g_netSession.m_lobby.m_failed = false;
            g_netSession.m_lobby.m_busy = false;
            g_netSession.m_lobby.m_aborted = true;
            ShowLobbyError(code);
            break;
        }
        }
        // The cursor, leaving the screen and the highlight of the selected game.
        unsigned oldPos = RawAt<unsigned short>(this, 0x1AF8);
        CFeListPos *cursor = (CFeListPos *)&RawAt<unsigned short>(this, 0x1AF8);
        if (g_game.input.MenuBack(0)) {
            g_feFade.m_result = 3;
            goto leaveBack;
        }
        if (g_game.input.MenuPressed10(0)) {
            g_feFade.m_result = 0x24;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 4;
            if (!g_sfx.m_backStarted) {
                g_sfx.m_backStarted = true;
                if (g_sfx.m_enabled)
                    BrowseSfxPlay(g_sfx.m_channelA, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
                else
                    BrowseSfxPlay(g_sfx.m_channelB, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
            }
            return;
        }
        if (g_game.input.MenuUp(0)) {
            if (!cursor->Prev()) {
                int first = RawAt<int>(this, 0x1B04);
                if (first <= 0)
                    return;
                first--;
                RawAt<int>(this, 0x1B04) = first;
                RawAt<int>(this, 0x1B00) = 0x3D;
                UpdateList();
                return;
            }
        } else {
            if (!g_game.input.MenuDown(0))
                return;
            if (!cursor->Next()) {
                int first = RawAt<int>(this, 0x1B04);
                if ((int)RawAt<unsigned short>(this, 0x1AF8) >= g_netSession.m_lobby.CancelRequest() - first - 1)
                    return;
                first++;
                RawAt<int>(this, 0x1B04) = first;
                RawAt<int>(this, 0x1B00) = 0x3D;
                UpdateList();
                return;
            }
        }
        BrowseSfx141400();
        {
            unsigned char flags = RawAt<unsigned char>(this, 0x162C + cursor->pos * 0x48);     // m_listA[pos].flags
            if (((flags & 0x10) && g_graphicsManager.m_pal50) || ((flags & 0x20) && !g_graphicsManager.m_pal50))
                g_widgetMgr.m_w0D08.SetText(g_textBank->strings[0x1BC / 4], false, true, 80.0f);
            else if (g_graphicsManager.m_pal50)
                g_widgetMgr.m_w0D08.SetText(g_textBank->strings[0x2C9C / 4], false, true, 80.0f);
            else
                g_widgetMgr.m_w0D08.SetText(g_textBank->strings[0x2CA0 / 4], false, true, 80.0f);
        }
        {
            int pos = RawAt<unsigned short>(this, 0x1AF8);
            if (RawAt<int>(this, 0x1B04) + pos >= g_netSession.m_lobby.CancelRequest()) {
                int total = g_netSession.m_lobby.CancelRequest();
                RawAt<short>(this, 0x1AFC) = (short)(g_netSession.m_lobby.CancelRequest() - 1);
                RawAt<short>(this, 0x1AFE) = (short)total;
            } else {
                short total = (short)g_netSession.m_lobby.CancelRequest();
                RawAt<short>(this, 0x1AFC) = (short)(RawAt<int>(this, 0x1B04) + pos);
                RawAt<short>(this, 0x1AFE) = total;
            }
        }
        if ((char)IsEntryJoinable(RawAt<unsigned short>(this, 0x1AF8)))
            ListPromptRe(0x145, 3);
        else
            ListPromptRe(0x141, 3);
        {
            int k = 0;
            CVec4 *lab = (CVec4 *)((char *)this + 0x1F0 + oldPos * 0x190);
            do {
                if ((char)IsEntryJoinable(oldPos))
                    *lab = g_feFade.colour;
                else
                    *lab = g_feFade.m_highlight;
                unsigned cur = RawAt<unsigned short>(this, 0x1AF8);
                if ((char)IsEntryJoinable(cur))
                    RawAt<CVec4>(this, 0x1F0 + (k + cur * 5) * 0x50) = g_feFade.m_selected;
                k++;
                lab = (CVec4 *)((char *)lab + 0x50);
            } while (k < 5);
        }
        {
            if ((char)IsEntryJoinable(oldPos))
                RawAt<CVec4>(this, 0xFE0 + oldPos * 0x40) = g_feFade.colour;
            else
                RawAt<CVec4>(this, 0xFE0 + oldPos * 0x40) = g_feFade.m_highlight;
            unsigned cur = RawAt<unsigned short>(this, 0x1AF8);
            if ((char)IsEntryJoinable(cur))
                RawAt<CVec4>(this, 0xFE0 + cur * 0x40) = g_feFade.m_selected;
        }
        return;
    }
    case 1: {
        CLobbyClient *lobby = &g_netSession.m_lobby;
        switch (lobby->GetRequestStatus()) {
        case 0:
            return;
        case 1:
            goto lobbyError;
        case 2:
            if (RawAt<char>(&g_netSession, 5) && g_netSession.FindFreeSlot() > -1) {
                g_feFade.m_pad = g_game.input.m_b38;
                g_feFade.m_result = 1;
                g_feFade.m_startFlag = false;
                g_feFade.m_timer = g_feFadeDuration;
                g_feFade.m_phase = 3;
                if (!g_sfx.m_started) {
                    g_sfx.m_started = true;
                    if (g_sfx.m_enabled)
                        BrowseSfxPlay(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);
                    else
                        BrowseSfxPlay(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
                }
                BrowseSfxJoined();
            }
            return;
        }
        return;
    }
    case 3: {
        CLobbyClient *lobby = &g_netSession.m_lobby;
        switch (lobby->GetRequestStatus()) {
        case 1:
            goto lobbyError;
        case 2: {
            int id = RawAt<int>(this, 0x1B10);
            request.slot = id;
            g_netSession.Func_1B7AB0(id);
            request.a = g_fe_463B70;
            request.b = g_fe_463B74;
            request.c = 0;
            request.name = (const char *)this + 0x15C4;
            request.password = (const char *)this + 0x15A4;
            request.callbackA = NetSessionLobbyCallbackA;
            request.userA = &g_netSession;
            request.callbackB = NetSessionLobbyCallbackB;
            request.userB = &g_netSession;
            g_netSession.Func_1B81B0();
            g_titleKeySet = false;
            g_netSession.Func_FDAC0();
            g_netSession.m_lobby.Join(&request);
            m_state = 1;
            return;
        }
        }
        return;
    }
    lobbyError: {
        int code = g_netSession.m_lobby.m_resultCount;
        g_netSession.m_lobby.m_failed = false;
        g_netSession.m_lobby.m_busy = false;
        g_netSession.m_lobby.m_aborted = true;
        ShowLobbyError(code);
        return;
    }
    case 2:
        UpdateList();
        if (g_game.input.MenuBack(0))
            goto closing;
        if (!g_game.input.MenuPressed10(0))
            return;
        g_feFade.m_result = 0x24;
    leaveBack:
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 4;
        if (!g_sfx.m_backStarted) {
            g_sfx.m_backStarted = true;
            if (g_sfx.m_enabled)
                BrowseSfxPlay(g_sfx.m_channelA, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
            else
                BrowseSfxPlay(g_sfx.m_channelB, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
        }
        return;
    case 4:
        if (g_widgetMgr.m_w0E70.Poll(0, true))
            return;
        if (g_widgetMgr.m_w0E70.m_active) {
            g_widgetMgr.m_w0E70.Func_CCC90();
            BrowseSfx141440();
        }
        if (RawAt<char>(this, 0x15C4)) {
        closing:
            g_feFade.m_result = 0x18;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 3;
            if (!g_sfx.m_started) {
                g_sfx.m_started = true;
                if (g_sfx.m_enabled)
                    BrowseSfxPlay(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);
                else
                    BrowseSfxPlay(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
            }
            return;
        }
        m_state = 0;
        if (g_widgetMgr.m_w4A30.m_active)
            g_widgetMgr.m_w4A30.Release();
        {
            g_widgetMgr.m_w0D08.SetText(g_textBank->strings[0x1BC / 4], false, false, 80.0f);
            // esc121: ShowTextPanel (frontend/textpanel.h) written out: the panel's texture read, then
            // BuildText's own read (`root`) and its store order.
            // (the header inline itself is declined in this large function: a call, 326)
            const UTF16 *boxText = g_textBank->strings[0x1BC / 4];
            int texture = g_feFade.m_texDict.m_textureId;
            g_widgetMgr.m_w4A30.m_active = true;
            g_widgetMgr.m_w4A30.m_0B = false;
            int root = g_feFade.m_texDict.m_textureId;
            BrowseTextBoxParams();
            // esc151: through the member, as in BuildText.
            g_widgetMgr.m_w4A30.Raw<CFeSpriteDef *>(0x30) = g_feFade.m_texDict.Alloc(root, g_widgetMgr.m_w4A30.m_layer + 1);
            g_widgetMgr.m_w4A30.Raw<CFeSpriteDef *>(0x30)->SetupTextBox(krTextSpan, &kMessagePosition,
                                                                         &kMessagePivot, &g_feFade, boxText,
                                                                         &g_feTextBoxParams, 0x67, 0);
            g_widgetMgr.m_w4A30.Raw<void *>(0x34) = 0;
            CFeSpriteSetup *panel = (CFeSpriteSetup *)g_feFade.m_texDict.Alloc(texture, g_widgetMgr.m_w4A30.m_layer);
            g_widgetMgr.m_w4A30.Raw<void *>(0x34) = panel;
            panel->SetupPanelEx(&kPanelAnchor, &g_feJoinPivot, &kPanelSize, 0x1B, 0);
            BrowseSfx141440();
        }
        return;
    case 5: {
        if (g_game.input.MenuBack(0)) {
            BrowseSfx141480();
            HideDialog();
            m_state = 0;
            return;
        }
        CB3OnScreenKeyboardComponent &dlg = g_widgetMgr.m_w0F40;
        if (g_game.input.MenuLeft(0)) {
            dlg.Func_CE080();
            BrowseSfxKbMove();
            return;
        }
        if (g_game.input.MenuRight(0)) {
            dlg.Func_CE140();
            BrowseSfxKbMove();
            return;
        }
        if (g_game.input.MenuUp(0)) {
            dlg.Func_CE200();
            BrowseSfxKbMove();
            return;
        }
        if (g_game.input.MenuDown(0)) {
            dlg.Func_CE250();
            BrowseSfxKbMove();
            return;
        }
        if (g_game.input.MenuPressed12(0)) {
            dlg.Func_CDF80();
            BrowseSfxKbSelect();
            return;
        }
        if (g_game.input.MenuPressed13(0)) {
            dlg.SelectPage2();
            BrowseSfxKbSelect();
            return;
        }
        CPad *pads[kNumPads];
        g_game.input.GetPads(pads, 0);
        for (char i = 0; i < kNumPads; i++) {
            CPad *p = pads[i];
            bool pressed = false;
            if (p)
                pressed = p->menu.rep[14].pressed != 0;
            if (pressed) {
                dlg.SelectPage3();
                BrowseSfxKbSelect();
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
                BrowseSfxKbSelect();
                dlg.SelectPage4();
                return;
            }
        }
        if (g_game.input.MenuAccept(0)) {
            dlg.Func_CF2E0(dlg.m_page);
            BrowseSfxKbSelect();
        }
        return;
    }
    }
}

// The list's layout block at +0x1270 (0xDC bytes), set up by 0x9E160: ten column and five row
// descriptors and the pointer to the cell table (Cell(0) at +0x134C).
struct SOnlineGridCol { float x, w; bool flag; };           // 0xC bytes
struct SOnlineGridRow { float x, w; bool flag; };           // 0xC bytes
struct SOnlineGrid
{
    unsigned short *text;               // +0x00
    unsigned short *title;              // +0x04
    float           origin[2];          // +0x08 (a CVec2 written as a unit)
    int             cols;               // +0x10
    int             rows;               // +0x14
    SOnlineGridCol *colTable;           // +0x18
    SOnlineGridRow *rowTable;           // +0x1C
    void           *cells;              // +0x20
    unsigned short *text2;              // +0x24
    SOnlineGridCol  colData[10];        // +0x28
    SOnlineGridRow  rowData[5];         // +0xA0
};
typedef char CheckSize_SOnlineGrid[sizeof(SOnlineGrid) == 0x134C - 0x1270 ? 1 : -1];
extern int g_fe_557740[4];              // 0x00557740 four words copied into every bar
struct SBarWords2 { int w[2]; };

// FUNCTION: 0x0009e160
// esc273: matched by writing the j==2/3 arm's Label.text = 0 first (moves the zero's xor ahead of the
// cell index lea); the header row reads g_onlineColCaptions (0x3938F0), not g_onlineRowTexts2.
// Earlier fixes: entry block in ddc's sequential store order, cell index `i * 5 + j` at every use,
// Bar(i - 1) per statement, g_fe_557740 as two 8-byte integer struct copies, rowData[2].x/.w = 10/105.
// Lays the five-column table out: the column and row tables, then for each of the ten rows the
// cells, labels and bars (row 0 is the caption row; column 0 holds the row's highlight bar).
void COnlineScreen3ABE7C::Func_9E160()
{
    SOnlineGrid *grid = (SOnlineGrid *)((char *)this + 0x1270);
    grid->cols = 10;
    grid->rows = 5;
    grid->colTable = grid->colData;
    grid->rowTable = grid->rowData;
    grid->cells = (char *)this + 0x134C;
    grid->text2 = grid->text;
    *(CVec2 *)grid->origin = CVec2(-1.0f, -1.0f);
    grid->rowData[0].x = 7.0f;
    grid->rowData[0].w = krArrowIconWidth;
    grid->rowData[0].flag = false;
    grid->rowData[1].x = 5.0f;
    grid->rowData[1].w = 238.0f;
    grid->rowData[1].flag = false;
    grid->rowData[2].x = 10.0f;
    grid->rowData[2].w = 105.0f;
    grid->rowData[2].flag = false;
    grid->rowData[3].x = 5.0f;
    grid->rowData[3].w = 78.0f;
    grid->rowData[3].flag = false;
    grid->rowData[4].x = 5.0f;
    grid->rowData[4].w = 70.0f;
    grid->rowData[4].flag = false;
    grid->colData[0].x = 5.0f;
    grid->colData[0].w = krTableTextHeight;
    grid->colData[0].flag = false;
    grid->colData[1].x = krFirstColumnLeft;
    grid->colData[1].w = krTableTextHeight;
    grid->colData[1].flag = false;
    for (int k = 2; k < 10; k++) {
        grid->colData[k].x = krColumnGap;
        grid->colData[k].w = krTableTextHeight;
        grid->colData[k].flag = false;
    }
    for (int i = 0; i < 10; i++) {
        for (int j = 0; j < 5; j++) {
            if (j == 0) {
                if (i > 0) {
                    RawAt<CVec2>(&Bar(i - 1), 0x10) = CVec2(krArrowIconWidth, krArrowIconHeight);
                    Bar(i - 1).colour = g_feFade.colour;
                    RawAt<int>(&Bar(i - 1), 0x30) = (int)g_feTexture46469C;
                    RawAt<SBarWords2>(&Bar(i - 1), 0x20) = *(const SBarWords2 *)&g_fe_557740[0];
                    RawAt<SBarWords2>(&Bar(i - 1), 0x28) = *(const SBarWords2 *)&g_fe_557740[2];
                    RawAt<CVec2>(&Bar(i - 1), 0x18) = CVec2(0.5f, 0.5f);
                    Cell(i * 5 + j).data = &Bar(i - 1);
                }
                Cell(i * 5 + j).draw = 0;
                Cell(i * 5 + j).drawText = 0;
                continue;
            }
            if (i == 0) {
                Label(i * 5 + j).colour = g_feFade.m_text;
                Label(i * 5 + j).text = g_textBank->strings[g_onlineColCaptions[j]];
                Cell(i * 5 + j).draw = (void (*)())DrawFeCellFitB;
                Cell(i * 5 + j).drawText = (void (*)())FeDrawCellText;
            } else {
                Label(i * 5 + j).colour = g_feFade.colour;
                if (j == 1) {
                    Label(i * 5 + j).text = RawAt<unsigned short *>(this, 0x1248 + i * 4);
                    Cell(i * 5 + j).draw = (void (*)())DrawFeCellFitB;
                    Cell(i * 5 + j).drawText = (void (*)())FeDrawCellText;
                } else if (j == 4) {
                    Label(i * 5 + j).text = m_rowText[i - 1];
                    Cell(i * 5 + j).draw = (void (*)())DrawFeCellFitB;
                    Cell(i * 5 + j).drawText = (void (*)())FeDrawCellText;
                } else {
                    Label(i * 5 + j).text = 0;      // esc273: first in source (the game still stores Cell.draw first)
                    Cell(i * 5 + j).draw = 0;
                    Cell(i * 5 + j).drawText = 0;
                }
            }
            if (j == 4)
                RawAt<CVec2>(&Label(i * 5 + j), 0x10) = CVec2(0.5f, 0.0f);
            else
                RawAt<CVec2>(&Label(i * 5 + j), 0x10) = CVec2(0.0f, 0.0f);
            RawAt<float>(&Label(i * 5 + j), 0x20) = krTableTextHeight;
            RawAt<CFont *>(&Label(i * 5 + j), 0x24) = g_graphicsManager.m_fontSmall;
            RawAt<int>(&Label(i * 5 + j), 0x2C) = 0;
            Cell(i * 5 + j).data = (char *)&Label(i * 5 + j) - 0x20;
        }
    }
}

// FUNCTION: 0x0009e590 ?SetRowIcon@COnlineScreen3ABE7C@@
// Shows or hides the icon of column 0 of a table row and tints the row's bar by whether the entry
// can be joined.
void COnlineScreen3ABE7C::SetRowIcon(bool on, int row)
{
    if (on) {
        Cell(row * 5 + 5).drawText = (void (*)())FeDrawIconTextAt;
        Cell(row * 5 + 5).draw = (void (*)())DrawFeIcon;
    } else {
        Cell(row * 5 + 5).draw = 0;
        Cell(row * 5 + 5).drawText = 0;
    }
    char ok = IsEntryJoinable(row);     // the callee returns a full int, the callers test AL
    if (ok)
        Bar(row).colour = g_feFade.colour;
    else
        Bar(row).colour = g_feFade.m_highlight;
}

// FUNCTION: 0x0009e600 ?SetRowHeader@COnlineScreen3ABE7C@@
// Sets the caption of column 2 of a table row (one of five texts, or nothing) and tints it by
// whether the entry can be joined.
void COnlineScreen3ABE7C::SetRowHeader(int row, int kind)
{
    Cell(row * 5 + 7).drawText = (void (*)())FeDrawCellText;
    Cell(row * 5 + 7).draw = (void (*)())DrawFeCellFitB;
    switch (kind) {
    case 0:
        Label(row * 5 + 7).text = g_textBank->strings[0x2c5];
        break;
    case 1:
        Label(row * 5 + 7).text = g_textBank->strings[0x2c8];
        break;
    case 4:
        Label(row * 5 + 7).text = g_textBank->strings[0x2c9];
        break;
    case 3:
        Label(row * 5 + 7).text = g_textBank->strings[0x2c6];
        break;
    case 2:
        Label(row * 5 + 7).text = g_textBank->strings[0x2ca];
        break;
    case 5:
        Label(row * 5 + 7).text = 0;
        Cell(row * 5 + 7).draw = 0;
        Cell(row * 5 + 7).drawText = 0;
        break;
    default:
        Cell(row * 5 + 7).draw = 0;
        Cell(row * 5 + 7).drawText = 0;
        break;
    }
    char ok = IsEntryJoinable(row);
    if (ok)
        Label(row * 5 + 7).colour = g_feFade.colour;
    else
        Label(row * 5 + 7).colour = g_feFade.m_highlight;
}

// FUNCTION: 0x0009e740 ?SetRowLabel@COnlineScreen3ABE7C@@
void COnlineScreen3ABE7C::SetRowLabel(int row, int textIndex)
{
    if (textIndex == -1) {
        Cell(row * 5 + 8).drawText = 0;
        Cell(row * 5 + 8).draw = 0;
        return;
    }
    Label(row * 5 + 8).text = g_textBank->strings[g_onlineRowTexts2[textIndex]];
    Cell(row * 5 + 8).drawText = (void (*)())FeDrawCellText;
    Cell(row * 5 + 8).draw = (void (*)())DrawFeCellFitB;
    char ok = IsEntryJoinable(row);
    if (ok)
        Label(row * 5 + 8).colour = g_feFade.colour;
    else
        Label(row * 5 + 8).colour = g_feFade.m_highlight;
}

// FUNCTION: 0x0009e7d0 ?SetRowCount@COnlineScreen3ABE7C@@
// Writes "cur/max" into the row's text buffer (or clears the cell for cur = -1) and tints it.
void COnlineScreen3ABE7C::SetRowCount(int cur, int row, int max)
{
    if (cur == -1) {
        Cell(row * 5 + 9).drawText = 0;
        Cell(row * 5 + 9).draw = 0;
        return;
    }
    char text[8];
    _snprintf(text, 6, "%d/%d", cur, max);
    Utf8ToUnicode(text, m_rowText[row], 6);
    Cell(row * 5 + 9).drawText = (void (*)())FeDrawCellText;
    Cell(row * 5 + 9).draw = (void (*)())DrawFeCellFitB;
    char ok = IsEntryJoinable(row);
    if (ok)
        Label(row * 5 + 9).colour = g_feFade.colour;
    else
        Label(row * 5 + 9).colour = g_feFade.m_highlight;
}


// FUNCTION: 0x0009e880 ?Func_9E880@COnlineScreen3ABE7C@@ (MATCH k2o, also in the link: 0x62B00 takes (dst, fmt, text), called through JoinFormat. History: w54b: the text array and name as one local struct (text first 14, name first 18), fmt before the store and dst inline in the call 27; the load of this+0x1274 is still hoisted above the text[0] store (the game keeps it after: an address-taken stack slot store the game's load cannot pass); only the FormatWithText arg load order: the game loads the text bank/fmt chain, stores text[0], then loads this+0x1274 and pushes it after the add esp; ours loads this+0x1274 first; tried: fmt local, dst local, array assigned vs initialised, inline fmt; esc84: fmt local before an assigned array (worse, 18 rows), __forceinline FormatJoinText(screen, fmt, name) helper (same 6 rows); sv51_09: `const UTF16 *t = name; F(&t,..)` and forceinline (name,fmt,dst)/(dst,text,fmt) wrappers all 14; wrapper (dst,text,name,fmt) storing text[0] inside loads the chain first but the store goes after the push (27); suspect: scheduler tie, maybe an accessor/inline on the dst member; best score 14)
// Confirms the typed password (state 5): joins the entry, then swaps the dialog for the "joining"
// message (the typed name formatted into the text, plus a panel behind it).
void COnlineScreen3ABE7C::Func_9E880()
{
    if (m_state == 5) {
        int length = 0;
        while (g_widgetMgr.m_w0F40.Raw<const unsigned short *>(0x30D4)[length] != 0)
            length++;
        if (length > 0) {
            UnicodeToUtf8(g_widgetMgr.m_w0F40.Raw<const unsigned short *>(0x30D4), (char *)this + 0x15A4, 0x20);
            if (JoinEntry(*(unsigned short *)((char *)this + 0x1AF8))) {
                g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
                m_state = 1;
                if (g_widgetMgr.m_w49D0.m_active)
                    g_widgetMgr.m_w49D0.Func_ED140();
                if (g_widgetMgr.m_w4A10.m_active)
                    g_widgetMgr.m_w4A10.Release();
                if (g_widgetMgr.m_w4A30.m_active)
                    g_widgetMgr.m_w4A30.Release();
                if (g_widgetMgr.m_w6078.m_active)
                    g_widgetMgr.m_w6078.Release();
                UTF16 name[0x20];
                Utf8ToUnicode((char *)this + 0x10, name, 0x20);
                JoinFormat(RawAt<UTF16 *>(this, 0x1274), g_textBank->strings[0x72], name);
                g_widgetMgr.m_w0D08.SetText(*(UTF16 **)((char *)this + 0x1274), false, false, 80.0f);
                g_widgetMgr.m_w4A30.Func_EDA80(3, &kMessagePosition, &kMessagePivot, &kPanelAnchor,
                                               &g_feJoinPivot, &kPanelSize,
                                               *(int *)((char *)this + 0x1274), krMessageTextHeight, true,
                                               krTextSpan, 0x67, 0);
                return;
            }
            if (m_state == 5)
                g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
        }
    }
}

// FUNCTION: 0x0009ea00 ?HideDialog@COnlineScreen3ABE7C@@
void COnlineScreen3ABE7C::HideDialog()
{
    if (m_state == 5)
        g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
#include "core/vec2init.h"
extern const int g_onlineRowTexts2[11] = { 914, 913, 350, 351, 352, 353, 354, 355, 356, 357, 358 }; // 0x003938C4
extern const int g_onlineColCaptions[5] = { 3984, 907, 908, 910, 911 }; // 0x003938F0
SVec2Init g_feJoinAnchorData = { 64.0f, 112.0f };        // 0x004053C0   // q6x: until vec2init.h read kPanelAnchor
CVec2 g_feJoinPivot;                                     // 0x004A2FB0
// ==== end of data ====
