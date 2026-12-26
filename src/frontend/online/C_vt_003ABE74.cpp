// Online game browser C_vt_003ABE74 (config/tu_split.csv tu 265, 0xA9560-0xAB320, .CRT$XCU
// segment 251: headers H1 H2 H3 H5 H4 H6 H7).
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

const float krArrowIconWidth  = 11.0f;
const float krArrowIconHeight = 14.0f;

#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/consts/layout.h"
#include "core/consts/highlightfade.h"
#include "core/consts/oldnames.h"
#include "core/inobject.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "core/conv.h"
#include "frontend/online/screens_C_vt_003ABE74.h"
#include "cg1/wstring.h"
#include "core/textbank.h"
#include "frontend/widgetmgr.h"
#include "frontend/feheap.h"
#include "frontend/feicons.h"
#include "frontend/screenmgr.h"
#include "frontend/online/onlinefe.h"
#include "frontend/online/screens_C_vt_003AC0C0.h"
#include "net/fesprites.h"
#include "frontend/fesprite.h"
#include "assets/idlist.h"
#include "render/graphicsmgr.h"
#include "cg1/lobbyclient.h"
#include "net/netsession_min.h"
#include "frontend/C_vt_003AB4C0.h"
#include "frontend/fescreen.h"
#include "frontend/menuflow.h"
#include "frontend/felist.h"
#include "frontend/textpanel.h"

// The file's own constants, in the game's order (row 264 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krFirstColumnLeft   = 0.0f;
const float krHeadingIndent     = 0.0f;
const float krColumnGap         = 1.0f;
const float krTableTextHeight   = 24.0f;
const float krMessageTextHeight = 32.0f;

const float krListPosX = krTilePixels * 3.0f;                           // 0x0056EFF8 48
const float krGamesY = krTilePixels * 7.0f;                             // 0x0056EFBC 112
const float krGameListExtentX = krTilePixels * 34.0f;                   // 0x0056F050 544
const float krResultGamesExtentY = krTilePixels * 16.0f;                // 0x0056F018 256
const CVec2 kMessagePosition(krMenuTotalWidth * 0.5f, 168.0f);          // 0x00405930 320
extern const float krTextExtentX = 512.0f - krTilePixels;               // 0x0056F024 496
const CVec2 kScrollPosition(krGameListExtentX + krListPosX + 8.0f, krGamesY); // 0x0056EFD8 600 112
const float krSessionScrollHeight = krResultGamesExtentY;               // 0x0056EFF0 256
const CVec2 kMessagePivot(0.5f, 0.5f);                                  // 0x00405938
const CVec2 kPanelAnchor(64.0f, 112.0f);                                // 0x00405940
const CVec2 kPanelSize(513.0f, 113.0f);                                 // 0x00405948
const CVec2 kScrollBarPivot(0.5f, 0.0f);                                // 0x00405950

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants264(float r) { return r * krHeadingIndent + r * krPopupHeight + r * krPopupWidth; }

extern const int g_onlineRowTexts[];            // 0x00394158 text ids of the table's captions
#include "frontend/fetextures.h"                // g_feTexture46469C

// FUNCTION: 0x000a9560 ?IsBelowLimit@COnlineScreen3ABE74@@
// k3o: `extern inline` (a COMDAT): Slot0 0xAA4D0 reloads ECX after the call although the function never writes it.
extern inline __declspec(noinline) bool COnlineScreen3ABE74::IsBelowLimit(int row)
{
    return m_entries[row].players < m_entries[row].maxPlayers;
}

// FUNCTION: 0x000a9590 ?Activate@COnlineScreen3ABE74@@
// (formerly not matching: )
// NONMATCHING score 89 (esc188: 193 -> 187 `this` on the stack (CONV_STACK_THIS; mode/filter follow it),
// -> 99 driver caller with a dead double instead of the ONL_ALIGNED_FRAME CVec2 (it re-homed SetHelp's help=EBX,
// which hides the game's split EBX zero web: `xor ebx,ebx` per arm of the SetCurrentScreen head), -> 89 the
// title read through one `strings` local. Left: mode/filter loaded into ECX/EAX swapped; the ShowTextPanel
// float-pair temporaries at [ebp-8]/[ebp-4] in another order; the entry loop walks &e->m_20 (+0x80) where the
// game walks e (+0x60). Tried: `m_mode == 1` (same), CONV_STACK(mode) / CONV_STACK_ASM(mode) (same or worse).
// esc153 was 201 -> 193 by the by-reference ShowTextPanel height and the real WStrFormat.) Body written from
// the whole disassembly.
// Opens the lobby game list: makes the screen current, allocates the row text buffers, lays out the
// help box, the title text box and its panel, clears the nine entries and starts the game-list query.
extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_fe_46889C IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C
void OnlineInitTable(COnlineScreen3ABE74 *screen);      // 0xAAD00 (defined below)
extern CVec2 g_fe_4A3050;              // 0x004A3050 (0, 0)


// Opens the online "join game" screen: allocates row text buffers from the frontend text heap,
// sets up widgets and help text, clears the game entry list and starts listing lobby games.
__declspec(noinline) bool COnlineScreen3ABE74::Activate(int mode, void *filter)
{
    CONV_STACK_THIS();
    SetCurrentScreen(this);
    *(bool *)((char *)&g_netSession + 0x9A56) = false;
    for (int row = 0; row < 9; row++) {
        unsigned short *nameText = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 0x20;
        m_rowTextB[row] = nameText;
        unsigned short *cellText = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 6;
        m_rowText[row] = cellText;
    }
    unsigned short *scratchText = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x20;
    m_1570 = scratchText;
    const unsigned short *joinCaption = g_textBank->strings[0x72];
    int captionLen = 0;
    while (joinCaption[captionLen] != 0)
        captionLen++;
    unsigned short *statusText = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += captionLen + 0x20;
    m_1574 = statusText;
    m_mode = mode;
    m_filter = filter;
    if (mode == 1)
        g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0xC46]);
    else
        g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0xC45]);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x41, 0);
    g_widgetMgr.m_w0A7C.Refresh();
    g_widgetMgr.m_w0F40.Func_CD7F0();
    OnlineInitTable(this);
    const unsigned short *helpText = g_textBank->strings[0x6F];
    g_fe_46889C.list.pos = 0;
    g_fe_46889C.text = helpText;
    g_fe_46889C.list.count = 1;
    g_widgetMgr.m_w0D08.SetHelp(&g_fe_46889C, krPopupTop, &g_fe_46889C.list, 1);
    g_widgetMgr.m_w4A30.ShowTextPanel(3, &kMessagePosition, &kMessagePivot, &kPanelAnchor, &g_fe_4A3050,
                                      &kPanelSize, (int)g_textBank->strings[0x6F], krMessageTextHeight, true,
                                      krTextExtentX, 0x67, 0);
    m_state = 0;
    m_sel = 0;
    m_selCount = 1;
    m_count = 0;
    SOnlineGameEntry *entry = m_entries;
    for (int i = 0; i < 9; i++, entry++) {
        entry->m_30 = -1;
        sprintf(entry->name, g_lobbyRequestData);
        entry->m_20 = 0;
        entry->m_24 = 0;
        entry->m_28 = 0;
        entry->m_2c = 0;
        entry->players = 0;
        entry->maxPlayers = 0;
        entry->distance = 0x7FFFFFFF;
        entry->m_44 = 0;
        entry->m_48 = -1;
    }
    g_netSession.m_lobby.StartListGames(500, -1, false, (void *)OnlineListGames, (int)this);
    const char *selfInfo = (const char *)LobbyApiGetInfo(g_netSession.m_lobby.m_lobby, 'self');
    m_distance = *(const unsigned *)(selfInfo + 0x24);
    m_1938 = 0;
    m_done = false;
    m_cur = 0;
    m_1934 = -1;
    return true;
}

// FUNCTION: 0x000a98e0 ?ShowLobbyError@COnlineScreen3ABE74@@
// Switches to the error state, closes the screen's open widgets (freeing their textures) and shows
// the lobby error for `errorCode` as a prompt (this in EAX, code on the stack).
void COnlineScreen3ABE74::ShowLobbyError(int errorCode)
{
    m_state = 3;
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
    FE_SET_PROMPT_DIRECT(2, g_textBank->strings[g_netSession.ErrorTextId(errorCode)], 0, false);   // pads for SetPromptTexts (esc97)
}

// FUNCTION: 0x000a99f0 ?OnlineListGames@@YA_NHPAVCOnlineScreen3ABE74@@@Z
// Completion callback of the game-list query: collects the sessions, sorts the new ones.
bool OnlineListGames(int count, COnlineScreen3ABE74 *screen)
{
    if (count > 0) {
        int before = screen->m_count;
        g_netSession.m_lobby.ListGames((void *)(OnlineAddGameFn)OnlineAddGame, screen);
        if (before < screen->m_count)
            qsort(screen->m_entries, screen->m_count, sizeof(SOnlineGameEntry), CompareGameEntries);
    }
    screen->m_done = true;
    return true;
}

// FUNCTION: 0x000a9a50 ?OnlineListAddId@@YA_NHHHHDPAVCOnlineScreen3ABE74@@@Z
// Callback of the second query: remembers up to 20 ids (false once the list is full).
bool OnlineListAddId(int id, int b, int c, int d, char flag, COnlineScreen3ABE74 *screen)
{
    screen->m_flag1941 = flag;
    if (screen->m_idCount == 20) {
        screen->m_flag1941 = 1;
        return false;
    }
    screen->m_ids[screen->m_idCount] = id;
    screen->m_idCount++;
    return true;
}

// The three words of an entry's track reference (entry +0x20: track id low, high, m_28), copied as one record.
struct SOnlineTrackWords
{
    int lo, hi, extra;
};
union SOnlineTrackRef
{
    CgsID             id;
    SOnlineTrackWords w;
};

// FUNCTION: 0x000a9a90 ?OnlineAddGame@@YA_NPBDHHIHHHHHHHHHEPAVCOnlineScreen3ABE74@@@Z MATCH
// MATCH (m1p 16 -> 0): the tenth entry's address behind a ternary with equal arms (16 -> 11), then the replaced entry
// as two full member paths instead of a slot pointer (11 -> 0; without the ternary that form had not helped).
// Before (i5o 217 -> 16): the parameters are the lobby client's fifteen scalars, not a struct by value;
// `(kind >> 24) & 0xFF` on a signed word keeps the format's byte load separate from the group's dword load
// (`kind >> 24` on an unsigned one shares it: 151); track id and m_28 are one 12-byte record copied whole.
// Left: the replaced entry's address, game `lea eax,[edx+ebp]; cmp [eax+0x90],-1; lea edi,[eax+0x60]`, ours
// folds both offsets, and the register rotation in front of it. Tried: 16 entry forms (pointer, reference,
// helper, cast base + 0x50 * n), 5 compare forms; k2o: 31 pairs of a slot form and a compare form, none below 16.
// Callback of the game-list query: filters one found session (video format, distance class, full, flags,
// the filter) and inserts it into the table, keeping the tenth slot as the "worst" for the sort.
// Returns false once the join progress is shown (stop listing), true to continue.
bool OnlineAddGame(const char *name, int id, int trackLo, unsigned value, int level, int players,
                   int maxPlayers, int m_44, int kind, int cls, int trackHi, int m_28, int m_2c,
                   unsigned char flags, COnlineScreen3ABE74 *screen)
{
    if ((signed char)kind != (g_graphicsManager.m_pal50 ? 0x14 : 0x24))
        return true;
    unsigned group = (kind >> 24) & 0xFF;
    unsigned type = cls & 0xFF;
    unsigned distance = screen->m_distance;
    unsigned diff = distance > value ? distance - value : value - distance;
    int ref = (int)screen->m_entries[screen->m_cur].distance;
    unsigned other = (int)distance > ref ? distance - ref : ref - distance;
    if (diff > other)
        return true;
    if (flags & 1)
        return true;
    if (flags & 4)
        return true;
    if (players == maxPlayers)
        return true;
    if (flags & 2)
        return true;
    switch (type) {
    case 1:
        if (diff > 1000 || distance == 0)
            return true;
        break;
    case 2:
        if (diff > 2000 || distance == 0)
            return true;
        break;
    case 3:
        if (diff > 5000 || distance == 0)
            return true;
        break;
    }
    if (screen->m_mode == 0) {
        const SOnlineFilter *f = (const SOnlineFilter *)screen->m_filter;
        switch (f->type) {
        case 1:
            if (diff > 1000)
                return true;
            break;
        case 2:
            if (diff > 2000)
                return true;
            break;
        case 3:
            if (diff > 5000)
                return true;
            break;
        }
        int want = f->level;
        if (want != 5 && want != level)
            return true;
        if (f->group != 0 && (unsigned)f->group != group && (f->group != 1 || group != 0))
            return true;
    }
    SOnlineTrackRef track;
    track.w.lo = trackLo;
    track.w.hi = trackHi;
    track.w.extra = m_28;
    if (g_game.trackList.Find(track.id) < 0)
        return true;
    SOnlineGameEntry e;
    e.m_30 = id;
    strncpy(e.name, name, 0x20);
    e.m_2c = m_2c;
    e.maxPlayers = maxPlayers;
    e.m_38 = level;
    e.players = players;
    *(SOnlineTrackWords *)&e.m_20 = track.w;
    e.distance = diff;
    e.m_44 = m_44;
    e.m_48 = (cls >> 8) & 0xFF;
    // m1p: the ternary decides nothing (equal arms, an address only) and leaves no instruction; it turns the
    // EAX / ECX / EDX rotation to the original's.
    if (screen->m_cur == 9 &&
        CompareGameEntries(&e, screen ? &screen->m_entries[9] : &screen->m_entries[9]) >= 0)
        return true;
    bool free = screen->m_entries[screen->m_cur].m_30 == -1;
    screen->m_entries[screen->m_cur] = e;
    int row = screen->m_cur;
    if (free) {
        screen->m_count++;
        screen->m_cur = row + 1;
    }
    if (screen->m_mode == 1 && screen->ShowJoinProgress(row))
        return false;
    return true;
}


// esc44_parked: ShowResults realigns its frame (CVec4 colour copies); called directly from it, the
// SetRow* callees lost their register `this` (ltcg-matching.md esc43 rule 4). Reached through forceinline
// wrappers holding no aligned object, they keep it.
static __forceinline void ResultsRowHeader(COnlineScreen3ABE74 *s, int row, int kind) { s->SetRowHeader(row, kind); }
static __forceinline void ResultsRowLabel(COnlineScreen3ABE74 *s, int row, int text) { s->SetRowLabel(row, text); }
static __forceinline void ResultsRowCount(COnlineScreen3ABE74 *s, int cur, int max, int row)
{
    s->SetRowCount(cur, max, row);
}
// esc602: ShowResults (realign16 in both binaries) calls Func_D4700 through an inline candidate. Written directly,
// the calls took AddHint 0xD3F30 / Func_D45E0 0xD45E0's EBX `this` away for the whole program (keep-ddmin round 2
// named this object, stubbing named ShowResults; sublink with the wrapper: both EBX = game). esc568's rule.
static __forceinline void ResultsPrompt(unsigned __int64 flags, int c)
{
    g_widgetMgr.m_w0D80.Func_D4700(flags, c);
}

#pragma inline_depth(1)     // the wrappers inline; SetRowHeader/Label/Count stay out of line as in the game
// FUNCTION: 0x000a9d10 ?ShowResults@COnlineScreen3ABE74@@ m17s 3 -> 0: m13l's equal arms on the label address (1), and the same address
// formed once in front of the row's product, which turns the base / index order of the lea. Older: m10l 12 -> 3: the row's offset after k.
// i9o 93 -> 19: the "no games" box is
// ShowTextPanel's caption arm (textpanel.h, the sprite re-read from its member), and the list set-up stand-in 0xE2880
// uses the list first. Left: a scratch-register rotation from the colour loop on; 45 forms, none below 19.
// m4p 19 -> 12: the old row's number in a local before the colour loop; the rotation behind it is gone. Left: the loop's set-up
// is `lea eax,[edi+1]; imul` (game `mov edx,edi; imul`, displacement 0x4f0 for 0x360). 42 forms.
// k2o (19, unchanged): 28 forms of the position clamp (an inline SetCount: 23 at best).
// w55b 374 -> 93: (1) the five-row colour
// loop is a do-while (VC 7.1 fully unrolled the `for (k < 5)` form, the game's loop is rolled: 374 -> 274);
// (2) harness stand-ins in C_vt_003ABE74.results.cpp now have the game's conventions: SetupFontText 0x1C1B20
// this=ESI font=EAX height=XMM2 ret 0x14 (the stub took only the font in EAX, ours had no pushes: 274 -> 244; a
// CVec2-local body cost 0xAA2F0 its MATCH, scalar stores do not) and Func_ED090 0xED090 first=ECX this=EDI (the
// `keep` web must outweigh `this`: 244 -> 114); (3) `int count = m_count;` read once for m_selCount / the clamp, as
// the game loads the dword once (114 -> 93). Left: the game copies the font-text sprite pointer ESI -> EDI before
// the SetupFontText call and reads the size through EDI (so the texture id goes to a stack slot), and
// scratch-register rotations that follow; `Raw<CFeSpriteDef *>(0x30)->` re-read and a named copy gave identical code)
// Called when the game-list query has results to show. With none it shows the "no games" text box and
// state 2; otherwise (unless the screen is in mode 1) it sorts the entries, fills the nine rows,
// opens the list and scroll bar, highlights the selected row and prompts "join" or "full".
bool COnlineScreen3ABE74::ShowResults()
{
    CONV_STACK_THIS();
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
        g_widgetMgr.m_w4A30.ShowTextPanel(3, &kMessagePosition, &kMessagePivot, &kPanelAnchor, &g_fe_4A3050,
                                          &kPanelSize, (int)g_textBank->strings[0x74], krMessageTextHeight, false, 0.0f, 0, 0);
        CFeWidget *prompt = &g_widgetMgr.m_w0D80;
        if (prompt->m_active)
            prompt->Release();
        ResultsPrompt(0x4000000041ULL, 0);
        return true;
    }
    if (m_mode == 1)
        return true;
    m_state = 1;
    if (g_widgetMgr.m_w4A30.m_active) {
        g_widgetMgr.m_w4A30.Release();
        CVec2 size(krGameListExtentX, krResultGamesExtentY);
        CVec2 pivot(0.0f, 0.0f);
        CVec2 anchor(krListPosX, krGamesY);
        g_widgetMgr.m_w49D0.Func_ED090(true, &anchor, &pivot, &size, (char *)this + 0x1578, false);
        g_widgetMgr.m_w4A10.m_active = true;
        g_widgetMgr.m_w4A10.m_0B = false;
        g_widgetMgr.m_w4A10.Raw<CFeListPos *>(0x0C) = (CFeListPos *)&m_sel;
        g_widgetMgr.m_w4A10.Raw<int>(0x18) = -1;
        g_widgetMgr.m_w4A10.Raw<int>(0x1C) = 1;
        g_widgetMgr.m_w4A10.Raw<void *>(0x10) = g_widgetMgr.m_w49D0.m_0c;
        g_widgetMgr.m_w49D0.Func_ED6C0();
        g_widgetMgr.m_w6078.Init(&kScrollPosition, &kScrollBarPivot, (CFeListPos *)&m_sel, krSessionScrollHeight);
    }
    qsort(m_entries, m_count, sizeof(SOnlineGameEntry), CompareGameEntries);
    int i;
    for (i = 0; i < m_count; i++) {
        Utf8ToUnicode(m_entries[i].name, m_rowTextB[i], 0x20);
        ResultsRowHeader(this, i, m_entries[i].m_38);
        ResultsRowLabel(this, i, m_entries[i].m_48);
        ResultsRowCount(this, m_entries[i].players, m_entries[i].maxPlayers, i);
    }
    for (; i < 9; i++) {
        Row(i + 1).cell[0].draw = 0;
        Row(i + 1).cell[0].drawText = 0;
        Utf8ToUnicode(g_lobbyRequestData, m_rowTextB[i], 0x20);
        Label((i + 1) * 5 + 2).text = 0;
        Row(i + 1).cell[2].draw = 0;
        Row(i + 1).cell[2].drawText = 0;
        Row(i + 1).cell[3].drawText = 0;
        Row(i + 1).cell[3].draw = 0;
        Row(i + 1).cell[4].draw = 0;
        Row(i + 1).cell[4].drawText = 0;
    }
    g_widgetMgr.m_w49D0.Func_ED6C0();
    unsigned short s = m_sel;
    int old = s;
    int count = m_count;
    m_selCount = count;
    if (old >= count)
        s = count - 1;
    m_sel = s;
    if (old != -1) {
        int k = 0;
        // matching (m17s): formed twice. The first one, in front of `row`, gives the address its number (`[row + this]`); the
        // second, in two equal arms, keeps `count` in EAX over the row's product, which then takes EDX as in the game.
        char *labels = (char *)this + 0x4F0;    // Label(5).colour, row 1
        int row = old * 0x190;                  // m10l: byte offset of the row's five labels, after k (12 -> 3)
        labels = count ? (char *)this + 0x4F0 : (char *)this + 0x4F0;
        do {
            *(CVec4 *)(labels + row + k * 0x50) = g_feFade.colour;    // Label((old + 1) * 5 + k).colour
            *(CVec4 *)Label((m_sel + 1) * 5 + k).colour = g_feFade.m_selected;
            k++;
        } while (k < 5);
        *(CVec4 *)((char *)this + 0x12E0 + old * 0x40) = g_feFade.colour;
        *(CVec4 *)((char *)this + 0x12E0 + m_sel * 0x40) = g_feFade.m_selected;
    }
    CFeWidget *prompt = &g_widgetMgr.m_w0D80;
    if (m_entries[m_sel].players < m_entries[m_sel].maxPlayers) {
        if (prompt->m_active)
            prompt->Release();
        ResultsPrompt(0x145, 3);
    } else {
        if (prompt->m_active)
            prompt->Release();
        ResultsPrompt(0x141, 3);
    }
    return true;
}
#pragma inline_depth()

// FUNCTION: 0x000aa1f0 ?CompareGameEntries@@YAHPBX0@Z
// qsort order: ascending distance, then descending players and capacity, then by name.
int __cdecl CompareGameEntries(const void *pa, const void *pb)
{
    const SOnlineGameEntry *a = (const SOnlineGameEntry *)pa;
    const SOnlineGameEntry *b = (const SOnlineGameEntry *)pb;
    if ((int)a->distance < (int)b->distance)
        return -1;
    if ((int)a->distance > (int)b->distance)
        return 1;
    if (a->players > b->players)
        return -1;
    if (a->players < b->players)
        return 1;
    if (a->maxPlayers > b->maxPlayers)
        return -1;
    if (a->maxPlayers < b->maxPlayers)
        return 1;
    return _stricmp(a->name, b->name);
}

// FUNCTION: 0x000aa240 ?SelectRow@COnlineScreen3ABE74@@
// Copies row `row`'s session into the join request block (m_08..m_5c) and points the request at
// the net session. False if the row is past the sessions found.
bool COnlineScreen3ABE74::SelectRow(int row)
{
    if (row >= m_count)
        return false;
    m_18c4 = m_entries[row].m_44;
    m_08 = m_entries[row].m_20;
    m_0c = m_entries[row].m_24;
    m_10 = m_entries[row].m_30;
    m_14 = m_entries[row].m_38;
    strncpy(m_name, m_entries[row].name, 0x20);
    m_38 = m_entries[row].m_30;
    g_netSession.Func_1B7AB0(m_10);
    m_serviceId = g_lobbyServiceId;
    m_3c = m_entries[row].name;
    m_54 = &g_netSession;
    m_5c = &g_netSession;
    m_4c = 0;
    m_40 = g_lobbyRequestData;
    m_50 = (void (*)())Func_FD710;
    m_58 = (void (*)())NotifyLobbyEvent;
    return true;
}

// FUNCTION: 0x000aa2f0 ?ShowJoinProgress@COnlineScreen3ABE74@@
// Selects the row's session, closes the front end's text widgets and shows the "joining <name>"
// text box with its panel (state 7).
bool COnlineScreen3ABE74::ShowJoinProgress(int row)
{
    if (!SelectRow(row))
        return false;
    m_state = 7;
    if (g_widgetMgr.m_w49D0.m_active)
        g_widgetMgr.m_w49D0.Func_ED140();
    if (g_widgetMgr.m_w4A10.m_active) {
        g_widgetMgr.m_w4A10.m_active = false;
        if (g_widgetMgr.m_w4A10.Raw<void *>(0x14)) {
            g_feFade.m_texDict.Free(g_widgetMgr.m_w4A10.m_layer, g_widgetMgr.m_w4A10.Raw<void *>(0x14));
            g_widgetMgr.m_w4A10.Raw<void *>(0x14) = 0;
        }
    }
    if (g_widgetMgr.m_w4A30.m_active)
        g_widgetMgr.m_w4A30.Release();
    if (g_widgetMgr.m_w6078.m_active)
        g_widgetMgr.m_w6078.Release();
    // Aggregate whose address escapes: the game keeps its member stores (frame 0x8C).
    struct { UTF16 empty[0x1E]; UTF16 *name; UTF16 buf[0x20]; } nameStr;
    Utf8ToUnicode(m_name, nameStr.buf, 0x20);
    const UTF16 *format = g_textBank->strings[0x72];
    UTF16 *text = JoinText();
    nameStr.empty[0] = 0;
    nameStr.name = nameStr.buf;
    WStrFormat1(text, format, nameStr.name ? nameStr.name : nameStr.empty);
    g_widgetMgr.m_w0D08.SetText(JoinText(), false, false, 80.0f);
    g_widgetMgr.m_w4A30.ShowTextPanel(3, &kMessagePosition, &kMessagePivot, &kPanelAnchor, &g_fe_4A3050,
                                      &kPanelSize, (int)JoinText(), krMessageTextHeight, true, krTextExtentX, 0x67, 0);
    return true;
}

// The room id the lobby flow shows (g_menuFlow+0x6AC = 0x56781C).
static __forceinline unsigned &MenuFlowRoom() { return *(unsigned *)((char *)&g_menuFlow + 0x6AC); }

// esc66 (esc44 wrapper): called straight from Slot0's aligned body, ShowJoinProgress 0xAA2F0's callee
// WStrFormat 0x1B2FF0 lost EBX in the final link (tools/ebxhunt.py).
static __forceinline bool JoinProgress(COnlineScreen3ABE74 *s, int row) { return s->ShowJoinProgress(row); }
static __forceinline bool RowBelowLimit(COnlineScreen3ABE74 *s, int row) { return s->IsBelowLimit(row); }

// Slot0 case 3's text box and panel on m_w4A30: BuildText(mode=true) + the panel of ShowTextPanel, expanded as the
// game does (esc570, esc500: a helper, so that its CVec2 temporary is not an aligned object of Slot0 itself).
static __forceinline void JoinShowTextPanel(const unsigned short *text)
{
    int texture = g_feFade.m_texDict.m_textureId;
    g_widgetMgr.m_w4A30.m_active = true;
    g_widgetMgr.m_w4A30.m_0B = false;
    int root = g_feFade.m_texDict.m_textureId;
    g_feTextBoxParams.offset = CVec2(0.0f, 0.0f);
    g_feTextBoxParams.scale = 1.0f;
    g_feTextBoxParams.font = g_graphicsManager.m_font;
    g_feTextBoxParams.size = krMessageTextHeight;
    g_feTextBoxParams.a = -1;
    g_feTextBoxParams.b = -1;
    g_widgetMgr.m_w4A30.Raw<CFeSpriteDef *>(0x30) = g_feFade.m_texDict.Alloc(root, g_widgetMgr.m_w4A30.m_layer + 1);
    g_widgetMgr.m_w4A30.Raw<CFeSpriteDef *>(0x30)->SetupTextBox(krTextExtentX, &kMessagePosition, &kMessagePivot,
                                                                 &g_feFade, text, &g_feTextBoxParams, 0x67, 0);
    g_widgetMgr.m_w4A30.Raw<void *>(0x34) = 0;
    CFeSpriteSetup *panel = (CFeSpriteSetup *)g_feFade.m_texDict.Alloc(texture, g_widgetMgr.m_w4A30.m_layer);
    g_widgetMgr.m_w4A30.Raw<CFeSpriteSetup *>(0x34) = panel;
    panel->SetupPanelEx(&kPanelAnchor, &g_fe_4A3050, &kPanelSize, 0x1b, 0);
}

// Slot0 aligns its frame (CVec4::operator= returns by value), so its direct calls into the sound code took EBX away
// from CSoundBankList::FindSound 0x1C9E50 and its 12 callers in the whole-program link (esc568's rule). The calls go
// through these wrappers, which hold no aligned object (k1o; relink: 0 lost).
static __forceinline void JoinSfxPlay(int channel, CgsID id, float volume, float pitch, bool loop, float fade)
{
    g_sfx.Play(channel, id, volume, pitch, loop, fade);
}
// PlayFeBackSound (frontend/fescreen.h) through the wrapper.
static __forceinline void JoinPlayBack()
{
    if (!g_sfx.m_backStarted) {
        g_sfx.m_backStarted = true;
        if (g_sfx.m_enabled)
            JoinSfxPlay(g_sfx.m_channelA, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
        else
            JoinSfxPlay(g_sfx.m_channelB, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
    }
}
static __forceinline void JoinSfxMove() { g_sfx.Func_141400(); }
static __forceinline void JoinSfxJoined() { g_sfx.PlayJoinedGame(); }

// FUNCTION: 0x000aa4d0 ?Slot0@COnlineScreen3ABE74@@ (k3o MATCH 186 -> 0: IsBelowLimit a COMDAT, the three back
// tails kept apart / shared as in the game: see case 1 and case 2)
// k1o (327 -> 186): plain `*(CVec4 *)dst = colour` copies in case 1 (the game's out-of-line CVec4::operator= calls,
// frame 0x34) with every direct g_sfx call of Slot0 through a Join* wrapper; without the wrappers the copies cost
// 13 audio MATCHes in the link (FindSound 0x1C9E50 loses EBX, esc568's rule).
// Per-frame update of the game browser (virtual slot 0): runs only in screen phase 5 and dispatches on the
// state: 0 waits for the query, 1 is the table (select, join, back, move), 2 the buddy prompt, 3 the
// "searching" box, 4/6 the room selection replies, 5 the join reply, 7 and 8 the room lookups.
void COnlineScreen3ABE74::Slot0()
{
    if (g_feFade.m_phase != 5)
        return;
    CLobbyClient *lobby = &g_netSession.m_lobby;       // the status query is a virtual call
    switch (m_state) {
    case 0:
        switch (lobby->GetRequestStatus()) {
        case 1: {
            int code = g_netSession.m_lobby.m_resultCount;
            g_netSession.m_lobby.m_failed = false;
            g_netSession.m_lobby.m_busy = false;
            g_netSession.m_lobby.m_aborted = true;
            ShowLobbyError(code);
        }
        }
        if (m_done) {
            ShowResults();
            return;
        }
        return;
    case 1: {
        int prev = m_sel;
        CFeListPos *list = (CFeListPos *)&m_sel;
        if (m_count > 0 && g_game.input.MenuAccept(0)) {
            int row = m_sel;
            if (!IsBelowLimit(row))
                return;
            JoinProgress(this, row);
            return;
        }
        if (g_game.input.MenuBack(0)) {
            g_feFade.m_result = 3;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 4;
            JoinPlayBack();
            return;
        }
        if (g_game.input.MenuPressed10(0)) {
            g_feFade.m_result = 0x24;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 4;
            if (!g_sfx.m_backStarted) {
                g_sfx.m_backStarted = true;
                if (g_sfx.m_enabled) {
                    JoinSfxPlay(g_sfx.m_channelA, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
                    return;             // k3o: the arm's own return lets the compiler share this tail with MenuBack's
                }
                JoinSfxPlay(g_sfx.m_channelB, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
            }
            return;
        }
        if (!((g_game.input.MenuUp(0) && list->Prev()) || (g_game.input.MenuDown(0) && list->Next())))
            return;
        if (IsBelowLimit(m_sel))
            g_widgetMgr.m_w0D80.Func_D5DA0(0x145, 3);
        else
            g_widgetMgr.m_w0D80.Func_D5DA0(0x141, 3);
        for (int k = 0; k < 5; k++) {
            *(CVec4 *)Label((prev + 1) * 5 + k).colour = g_feFade.colour;
            *(CVec4 *)Label((m_sel + 1) * 5 + k).colour = g_feFade.m_selected;
        }
        *(CVec4 *)((char *)this + 0x12E0 + prev * 0x40) = g_feFade.colour;
        *(CVec4 *)((char *)this + 0x12E0 + m_sel * 0x40) = g_feFade.m_selected;
        JoinSfxMove();
        return;
    }
    case 2:
        switch (lobby->GetRequestStatus()) {
        case 1: {
            int code = g_netSession.m_lobby.m_resultCount;
            g_netSession.m_lobby.m_failed = false;
            g_netSession.m_lobby.m_busy = false;
            g_netSession.m_lobby.m_aborted = true;
            ShowLobbyError(code);
        }
        }
        if (g_game.input.MenuBack(0)) {
            g_feFade.m_result = 0x18;
            goto startTail;
        }
        if (g_game.input.MenuPressed10(0)) {
            g_feFade.m_result = 0x24;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 4;
            if (!g_sfx.m_backStarted) {
                g_sfx.m_backStarted = true;
                // k3o: MATCH_VOLATILE keeps these two arms apart from case 1's; read plainly, the compiler merges
                // the equal arms of the two cases (186; about 60 other forms of the arms merge too).
                if (g_sfx.m_enabled)
                    JoinSfxPlay(*(MATCH_VOLATILE int *)&g_sfx.m_channelA, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
                else
                    JoinSfxPlay(*(MATCH_VOLATILE int *)&g_sfx.m_channelB, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
            }
            return;
        }
        if (g_game.input.MenuAccept(0)) {
            m_flag1941 = 0;
            m_idCount = 0;
            g_netSession.m_lobby.ListBuddies((CLobbyClient::BuddyListCb)OnlineListAddId, this);
            m_state = 8;
            return;
        }
        return;
    case 8:
        if (!m_flag1941)
            return;
        m_191c = 0;
        m_18c4 = m_ids[m_191c];
        g_netSession.m_lobby.SelectRoom(m_18c4);
        MenuFlowRoom() = m_18c4;
        m_state = 6;
        return;
    case 3: {
        if (g_widgetMgr.m_w0E70.Poll(0, true))
            return;
        m_state = 1;
        g_widgetMgr.m_w0E70.Func_CCC90();
        g_widgetMgr.m_w0D08.SetText(g_textBank->strings[0x6F], false, false, 80.0f);
        JoinShowTextPanel(g_textBank->strings[0x6F]);
        return;
    }
    case 7:
        if (lobby->GetRequestStatus() != 2)
            return;
        g_netSession.m_lobby.SelectRoom(m_18c4);
        MenuFlowRoom() = m_18c4;
        m_state = 4;
        return;
    case 5:
        switch (lobby->GetRequestStatus()) {
        case 0:
            return;
        case 2:
            // BEHAVIOUR FIX (b2x): the byte at +0x05 (0xAAAA9 reads 0x572985), as in the other online pages; was m_active (+0x04)
            if (!g_netSession.IsOnlineFlag5())
                return;
            if (!(g_netSession.FindFreeSlot() > -1))
                return;
            g_feFade.m_result = 1;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 3;
            g_feFade.m_pad = g_game.input.m_b38;
            PlayFeStartSound();
            JoinSfxJoined();
            return;
        case 1: {
            int code = g_netSession.m_lobby.m_resultCount;
            g_netSession.m_lobby.m_failed = false;
            g_netSession.m_lobby.m_busy = false;
            g_netSession.m_lobby.m_aborted = true;
            ShowLobbyError(code);
            return;
        }
        }
        return;
    case 4:
    case 6:
        switch (lobby->GetRequestStatus()) {
        case 0:
            return;
        case 2:
            if (m_state == 6) {
                g_feFade.m_result = 0x2D;
            startTail:
                g_feFade.m_startFlag = false;
                g_feFade.m_timer = g_feFadeDuration;
                g_feFade.m_phase = 3;
                PlayFeStartSound();
                return;
            }
            g_netSession.Func_1B7CC0();
            g_netSession.Func_1B81B0();
            g_titleKeySet = false;
            g_netSession.Func_FDAC0();
            g_netSession.m_lobby.Join((const SLobbyRequest *)&m_38);
            m_state = 5;
            return;
        case 1: {
            m_191c++;
            if (m_state == 6 && m_idCount > m_191c) {
                m_18c4 = m_ids[m_191c];
                g_netSession.m_lobby.SelectRoom(m_18c4);
                MenuFlowRoom() = m_18c4;
                return;
            }
            int code = g_netSession.m_lobby.m_resultCount;
            g_netSession.m_lobby.m_failed = false;
            g_netSession.m_lobby.m_busy = false;
            g_netSession.m_lobby.m_aborted = true;
            ShowLobbyError(code);
            return;
        }
        }
        return;
    }
}

extern int g_fe_557740[4];                      // 0x00557740 (the second cell colour of the table's rows, copied as four words)
struct SOnlineColumn { float a, b; bool flag; };   // 0xC bytes: the column geometry records at +0x1598 / +0x1610
struct SOnlineWords2 { int w[2]; };     // 8-byte halves of g_fe_557740 (the game copies them as two integer struct copies)
// The highlight bar of table row i (0x40 bytes each from +0x12E0; the rows' cells point at them).
static inline char *TableBar(COnlineScreen3ABE74 *s, int i) { return (char *)s + 0x12E0 + i * 0x40; }

// FUNCTION: 0x000aad00 ?OnlineInitTable@@YAXPAVCOnlineScreen3ABE74@@@Z
// (formerly not matching:  esc197 452 -> 76: only the entry block's schedule (the game loads 238/-1/24/11 into XMM1/0/3/2 and materialises the 0.0f in XMM1 after the 70.0f store; ours loads 238 in XMM0, hoists xorps xmm1 to the top and rotates every single-use constant through XMM0) and the `xor edi,edi` / `lea` order in the k==2/3 arm differ; same as Func_9E160 0x9E160; fixed: column loop with an array index, not a `c` pointer local (that unrolled it), 1.0f not 5.0f, cell index written as `j * 5 + k` at every use (an `r` local before the k branches kept k from folding per arm), bar addressed through TableBar() per statement and g_fe_557740 copied as two 8-byte integer structs; tried (hk4_23, all 76 or worse): entry store order with the neg CVec2 copied early / late / first (80), constants as early 11/24 stores (88), named const float locals (76), float locals for neg split 1578/157C (76); column loop as a rolled do-while (76, same as the counted for); suspect: the game keeps 238/-1/24/11 live in XMM1/XMM0/XMM3/XMM2 across the entry block, ours reloads one constant at a time (regalloc of hoisted constants, esc48-style); best score 76)
// Sets up the table's column geometry and its 10 x 5 grid of labels and cells (this=EAX): row 0 is the
// caption row (text ids from g_onlineRowTexts), the other rows get the item colour, a pointer into the
// row's text slots and the draw callbacks.
void OnlineInitTable(COnlineScreen3ABE74 *screen)
{
    char *base = (char *)screen;
#define OF(off) (*(float *)(base + (off)))
#define OP(off) (*(void **)(base + (off)))
    *(int *)(base + 0x1580) = 10;
    *(int *)(base + 0x1584) = 5;
    OP(0x1588) = base + 0x1598;
    OP(0x158C) = base + 0x1610;
    OP(0x1590) = base + 0x164C;
    OP(0x1594) = OP(0x1570);
    *(CVec2 *)(base + 0x1578) = CVec2(-1.0f, -1.0f);
    OF(0x1610) = 7.0f;
    OF(0x1614) = krArrowIconWidth;
    base[0x1618] = 0;
    OF(0x161C) = 5.0f;
    OF(0x1620) = 238.0f;
    base[0x1624] = 0;
    OF(0x1628) = 10.0f;
    OF(0x162C) = 105.0f;
    base[0x1630] = 0;
    OF(0x1634) = 5.0f;
    OF(0x1638) = 78.0f;
    base[0x163C] = 0;
    OF(0x1640) = 5.0f;
    OF(0x1644) = 70.0f;
    base[0x1648] = 0;
    OF(0x1598) = 5.0f;
    OF(0x159C) = krTableTextHeight;
    base[0x15A0] = 0;
    OF(0x15A4) = 0.0f;
    OF(0x15A8) = krTableTextHeight;
    base[0x15AC] = 0;
    {
        char *column = base + 0x15B4;
        int remaining = 8;
        do {
            *(float *)(column - 4) = krColumnGap;
            *(float *)column = krTableTextHeight;
            *(unsigned char *)(column + 4) = 0;
            column += 12;
        } while (--remaining != 0);
    }
    for (int row = 0; row < 10; row++) {
        for (int col = 0; col < 5; col++) {
            if (col == 0) {
                if (row > 0) {
                    *(CVec2 *)(TableBar(screen, row - 1) + 0x10) = CVec2(krArrowIconWidth, krArrowIconHeight);
                    *(CVec4 *)TableBar(screen, row - 1) = *(CVec4 *)&g_feFade;
                    *(int *)(TableBar(screen, row - 1) + 0x30) = (int)g_feTexture46469C;
                    *(SOnlineWords2 *)(TableBar(screen, row - 1) + 0x20) = *(const SOnlineWords2 *)&g_fe_557740[0];
                    *(SOnlineWords2 *)(TableBar(screen, row - 1) + 0x28) = *(const SOnlineWords2 *)&g_fe_557740[2];
                    *(CVec2 *)(TableBar(screen, row - 1) + 0x18) = CVec2(0.5f, 0.5f);
                    screen->Cell(row * 5 + col).data = TableBar(screen, row - 1);
                }
                screen->Cell(row * 5 + col).draw = 0;
                screen->Cell(row * 5 + col).drawText = 0;
                continue;
            }
            if (row == 0) {
                *(CVec4 *)screen->Label(row * 5 + col).colour = g_feFade.m_text;
                screen->Label(row * 5 + col).text = g_textBank->strings[g_onlineRowTexts[11 + col]];
                screen->Cell(row * 5 + col).draw = (void (*)())DrawFeCellFitB;
                screen->Cell(row * 5 + col).drawText = (void (*)())FeDrawCellText;
            } else {
                *(CVec4 *)screen->Label(row * 5 + col).colour = *(CVec4 *)&g_feFade;
                if (col == 1) {
                    screen->Label(row * 5 + col).text = *(const unsigned short **)(base + 0x1548 + row * 4);
                    screen->Cell(row * 5 + col).draw = (void (*)())DrawFeCellFitB;
                    screen->Cell(row * 5 + col).drawText = (void (*)())FeDrawCellText;
                } else if (col == 4) {
                    screen->Label(row * 5 + col).text = *(const unsigned short **)(base + 0x1520 + row * 4);
                    screen->Cell(row * 5 + col).draw = (void (*)())DrawFeCellFitB;
                    screen->Cell(row * 5 + col).drawText = (void (*)())FeDrawCellText;
                } else {
                    screen->Label(row * 5 + col).text = 0;
                    screen->Cell(row * 5 + col).draw = 0;
                    screen->Cell(row * 5 + col).drawText = 0;
                }
            }
            if (col == 4)
                *(CVec2 *)(screen->Label(row * 5 + col).m_10) = CVec2(0.5f, krFirstColumnLeft);
            else
                *(CVec2 *)(screen->Label(row * 5 + col).m_10) = CVec2(0.0f, 0.0f);
            *(float *)(&screen->Label(row * 5 + col).m_10[0x10]) = krTableTextHeight;
            *(CFont **)(&screen->Label(row * 5 + col).m_10[0x14]) = g_graphicsManager.m_fontSmall;
            *(int *)(&screen->Label(row * 5 + col).m_2c[0]) = 0;
            screen->Cell(row * 5 + col).data = (char *)&screen->Label(row * 5 + col) - 0x20;
        }
    }
#undef OF
#undef OP
}

// FUNCTION: 0x000ab130 ?SetRowHeader@COnlineScreen3ABE74@@
// Sets the caption of the third cell of a table row (this EDX, row EAX, headerKind ECX): one of five
// texts from the text bank, or nothing (kind 5 clears the text and the draw callbacks too).
void COnlineScreen3ABE74::SetRowHeader(int row, int headerKind)
{
    Cell(row * 5 + 7).drawText = (void (*)())FeDrawCellText;
    Cell(row * 5 + 7).draw = (void (*)())DrawFeCellFitB;
    switch (headerKind) {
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
}

// FUNCTION: 0x000ab240 ?SetRowLabel@COnlineScreen3ABE74@@
void COnlineScreen3ABE74::SetRowLabel(int row, int textIndex)
{
    if (textIndex == -1) {
        Cell(row * 5 + 8).drawText = 0;
        Cell(row * 5 + 8).draw = 0;
        return;
    }
    Label(row * 5 + 8).text = g_textBank->strings[g_onlineRowTexts[textIndex]];
    Cell(row * 5 + 8).drawText = (void (*)())FeDrawCellText;
    Cell(row * 5 + 8).draw = (void (*)())DrawFeCellFitB;
}

// FUNCTION: 0x000ab2a0 ?SetRowCount@COnlineScreen3ABE74@@
// Writes "cur/max" into the row's text buffer, or clears the cell for cur = -1.
void COnlineScreen3ABE74::SetRowCount(int cur, int max, int row)
{
    if (cur == -1) {
        Cell(row * 5 + 9).draw = 0;
        Cell(row * 5 + 9).drawText = 0;
        return;
    }
    char text[8];
    _snprintf(text, 6, "%d/%d", cur, max);
    Utf8ToUnicode(text, m_rowText[row], 6);
    Cell(row * 5 + 9).draw = (void (*)())DrawFeCellFitB;
    Cell(row * 5 + 9).drawText = (void (*)())FeDrawCellText;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
extern const int g_onlineRowTexts[16] = {                // 0x00394158 (q3x: 16, not 11: the caption row 0xAAD00 reads [11 + col])
    914, 913, 350, 351, 352, 353, 354, 355, 356, 357, 358, 3984, 907, 908, 910, 911,
};
CVec2 g_fe_4A3050;                                       // 0x004A3050
float g_fe_56F024 = StartValue(496.0f);                  // 0x0056F024   // q6x: until textpanel.h read krTextExtentX
// ==== end of data ====
