// Online screen C_vt_003AC0F0 (config/tu_split.csv tu 267, 0xAB850-0xADFE0, .CRT$XCU segment 253:
// headers H1 H2 H3 H5 H4 H6).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"

const float krArrowIconWidth  = 21.0f;
const float krArrowIconHeight = 14.0f;
const float krTableTextHeight = 24.0f;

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
#include "core/inobject.h"
#include "audio/sfxplayer.h"
#include "frontend/online/screens_C_vt_003AC0F0.h"
#include "frontend/online/screens_online_004.h"     // CloseEntryWidgets
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "net/netsession_min.h"
#include "core/textbank.h"
#include "frontend/online/screens_C_vt_003ABF04.h"     // g_feFade.m_strings.m_next
#include "cg1/unicode.h"
#include "cg1/buddyclient.h"
#include "frontend/online/onlinefe.h"
#include "frontend/online/screens_C_vt_003ABE14.h"     // OnlineShowPrompt
#include "frontend/online/screens_C_vt_003ABF34.h"     // OnlineIsController
#include "frontend/online/screens_C_vt_003ABF94.h"     // LobbyPromptCb0
#include "net/fesprites.h"
#include "frontend/feheap.h"
#include "game/raceobj.h"
#include "game/input.h"
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order (row 266 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krMenuTextHeight    = 26.0f;
const float krMenuRowHeight     = 34.0f;
const float krColumnGap         = 1.0f;
const float krHeadingTextHeight = 24.0f;

extern const CVec2 kClosePanelAnchor(48.0f, 112.0f);                    // 0x00405AA0
extern const CVec2 kClosePanelSize(544.0f, 288.0f);                     // 0x00405AA8
const float krActionsXInPixels = krMenuPageCentreX;                     // 0x0056F1AC 320
const float krRoomActionMenuMiddleY = krTilePixels * 16.0f;             // 0x0056F140 256
const CVec2 kPanelAnchor(48.0f, 112.0f);                                // 0x00405AB0
const CVec2 kPanelSize(544.0f, 288.0f);                                 // 0x00405AB8

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants266(float r) { return r * krColumnGap + r * krHeadingTextHeight + r * krPopupWidth; }

// The fields OnlineFriendsActivate fills (COnlineScreen3AC0F0 keeps them as padding).
struct CFriendsScreenView
{
    char     m_pad00[0xcf4];
    UTF16   *m_names[10];               // +0xCF4 the persona names, 0x10 characters each
    UTF16   *m_extra[10];               // +0xD1C
    UTF16   *m_d44;                     // +0xD44 0x10 characters
    UTF16   *m_d48;                     // +0xD48 0x20 characters
};
// The list record's position and count, as ints (the inline setter of the other online screens).
static __forceinline void SetListPos(CFeListPos *list, int pos, int count)
{
    list->pos = pos;
    list->count = count;
}
#include "core/vec2init.h"
#define g_fe_464618 IN_OBJECT(g_carSlots, 0x600, int *)  // 0x00464618 (= g_carSlots+0x600; TODO(merge): a member of g_carSlots)
#include "frontend/fetextures.h"        // g_feTexture46469C

// (Func_ACB90's notes while it differed: 711 (w34a, was 1463; skeleton 564 -> 131: the table's records as named fields of a view struct SOnlineTable3AC0F0 over the screen instead of RawAt offsets and a rows/cols pointer (the game stores [esi+disp], never a base register); the four UV dwords copied per CVec2 member (a CFeUVRect assignment made a `lea ecx` copy); the cell grid indexed [row][col] per use with the col 0/1 Find+test inside their arms and drawText stored first for rows >= 1 (the game's grid loop now agrees structurally); the driver escapes &g_graphicsManager.m_fontSmall (the game reloads [0x4D6188] for every label: 1203 -> 711). Left: store order of the prologue (game: cell/ext pointers interleaved with the column extents 7/10/10/464 first), stack slots (game frame 0x38, five CVec2 temp pairs; ours 0x28), the bool the game stores to [esp+0x17] after `BuddyRosterIsAsked(e) == 1` (dec/neg/sbb/inc, then jne), xmm register homes). Earlier: the game loads the constants (24, 1, 21, 7, 10, 464) into xmm0-xmm6 up front, writes the row/column extents and every label/icon in one interleaved run; tried: rolled vs unrolled row extents, title position written twice)
#include <stddef.h>

// FUNCTION: 0x000ab850?OnlineFriendsActivate@@YA_NPAX@Z (MATCH i9o, 8 -> 0: SetListPos, position first, the count an int
// parameter. Older: f38u (all 8 or worse): the count read through a bit-field view (signed 8, unsigned 18), an enum cast, a bool view, a wchar_t cast, `& 0xFFFF`, pos + count as one dword store 11; w54b:`list` at the top / first local 8, count direct on self + list for pos 8 (the 16-bit `movzx cx` stays), pos and count both direct 16 (`mov eax,esi` moves above the count store, so the count takes ECX), pos direct + list late 14; the g_textBank load rotation (game ECX/EDX/EAX, ours EDX/EAX/ECX) follows the count's register; only the count load/store register (game movzx eax,byte + mov [..+0xca6],ax; ours movzx cx,byte + cx) and the g_textBank load registers after CloseWidgets (game ecx/edx/eax, ours edx/eax/ecx); tried: a CFeListPos* local (fixed the mov eax,esi placement, 16->8), int/unsigned int/unsigned short count locals, pos-first order (worse), an int-param forceinline ResetListPos helper (same), a non-constant return in the Func_CD7F0 stand-in (same); esc274: an int-returning count getter (same), &g_textBank escaped (same), g_fe_57C390 unescaped (62); in both spots ours avoids the register the next call pins (EAX for CloseWidgets' this, EAX/ECX for SetText) and the game does not; suspect: register preference, maybe a SetText stand-in convention detail; esc324: a second driver call site like the game's tail jump 0x6EA28 (callsiteaudit: game 2 sites, ours 1) = same 8; the game's own SetText call sites rotate the textbank load registers (edx/eax/ecx, ecx/edx/eax, eax/ecx/edx) by context, so class: regalloc tie; esc576: `& 0xFF`, `(unsigned int)` / `(short)` casts, an int local (all 8: every form gives a 16-bit `movzx cx` where the game has a 32-bit `movzx eax`), a ternary (23), permuter 500 s mix (8); best score 8)
// Makes the friends screen the current one: text buffers for the persona list, the title widgets
// and the first screen state (this=EAX, no stack arguments).
bool OnlineFriendsActivate(void *screen)
{
    COnlineScreen3AC0F0 *self = (COnlineScreen3AC0F0 *)screen;
    CFriendsScreenView *view = (CFriendsScreenView *)screen;
    if (g_feFade.m_screen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFade.m_19fd = false;
    }
    g_feFade.m_screen = screen;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = 2;
    int n = 0;
    do {
        UTF16 *text = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 0x10;
        view->m_names[n] = text;
        text = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 0x10;
        view->m_extra[n] = text;
        n++;
    } while (n < 10);
    UTF16 *text = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x10;
    view->m_d44 = text;
    text = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x20;
    view->m_d48 = text;
    for (int i = 0; i < g_fe_57C390; i++)
        Utf8ToUnicode((const char *)&g_netSession + 0x9970 + (unsigned char)i * 16, view->m_names[i], 0x10);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0A7C.Refresh();
    g_widgetMgr.m_w0D80.Func_D4700(0x145, 3);
    self->Func_ACB90();
    g_widgetMgr.m_w0F40.Func_CD7F0();
    SetListPos(&self->m_nameList, 0, g_fe_57C390);
    self->m_state = COnlineScreen3AC0F0::STATE_0;
    self->CloseWidgets();
    g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x2AF]);
    return true;
}

// FUNCTION: 0x000ab9c0 ?Slot0@COnlineScreen3AC0F0@@UAEXXZ
// The per-frame state machine; only runs while the front end is in phase 5.
void COnlineScreen3AC0F0::Slot0()
{
    if (g_feFade.m_phase != 5)
        return;
    if (m_state == STATE_LEAVE) {
        if (g_widgetMgr.m_w0E70.Poll(0, g_netSession.IsGameOwner() ? false : true) == 0) {
            g_feFade.m_startFlag = false;
            g_feFade.m_result = 3;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 4;
            PlayFeBackSound();
        }
        return;
    }
    switch (m_state) {
    case STATE_0:
        Func_AC170();
        break;
    case STATE_MENU:
        Func_AC440();
        break;
    case STATE_2:
        PollTab2();
        break;
    case 3:
        Func_ABB90();
        break;
    case STATE_5:
        Func_AC9A0();
        break;
    case STATE_7:
        Func_AC760();
        break;
    case STATE_4:
        PollPrompt4();
        break;
    }
}

// FUNCTION: 0x000abb20 ?PollPrompt4@COnlineScreen3AC0F0@@
// State 4 (a prompt is up): accepting it rebuilds the menu.
void COnlineScreen3AC0F0::PollPrompt4()
{
    if (g_widgetMgr.m_w0E70.Poll(0, true) == 0) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        BuildMenu();
        PlayFeStartSound();
    }
}

// The button flags of a player's input record that the page menu reads (shorts; placeholders).
struct COnlineMenuKeys
{
    char  m_pad00[0x10];
    short m_10;                         // +0x10 left
    char  m_pad12[0x1C - 0x12];
    short m_1C;                         // +0x1C right
    char  m_pad1E[0x28 - 0x1E];
    short m_28;                         // +0x28 up
    char  m_pad2A[0x34 - 0x2A];
    short m_34;                         // +0x34 down
    char  m_pad36[0x40 - 0x36];
    short m_40;                         // +0x40 accept
    char  m_pad42[0x58 - 0x42];
    short m_58;                         // +0x58 back
    char  m_pad5A[0xA0 - 0x5A];
    short m_A0;                         // +0xA0 page 1
    char  m_padA2[0xAC - 0xA2];
    short m_AC;                         // +0xAC page 2
    char  m_padAE[0xB8 - 0xAE];
    short m_B8;                         // +0xB8 page 3
};

// FUNCTION: 0x000abb90 ?Func_ABB90@COnlineScreen3AC0F0@@QAEXXZ
// State 3 (the page menu): back returns to the menu (state 1), the d-pad moves the page cursor,
// accept selects, and the page buttons of the active player (or of any pad, page 4) switch pages.
// One if/else-if chain with no returns (esc108): the CE080 and CE140 arms' identical cue tails then
// merge at the CE080 copy, as in the game (early returns put the shared tail after the CE140 arm).
void COnlineScreen3AC0F0::Func_ABB90()
{
    COnlineMenuKeys *in = (COnlineMenuKeys *)&g_onlinePlayers[g_onlineActivePlayer];
    if (in->m_58) {
        g_sfx.Play(g_sfx.m_channelB, 0x87F985B778000000ui64, 0.3f, 1.0f, false, 0.0f);
        if (m_state == STATE_3) {
            m_state = STATE_MENU;
            g_widgetMgr.m_w0F40.Func_CDDD0(false, 1);
        }
    } else if (in->m_10) {
        g_widgetMgr.m_w0F40.Func_CE080();
        g_sfx.Play(g_sfx.m_channelB, 0x880224A458A40000ui64, 0.3f, 1.0f, false, 0.0f);
    } else if (in->m_1C) {
        g_widgetMgr.m_w0F40.Func_CE140();
        g_sfx.Play(g_sfx.m_channelB, 0x880224A458A40000ui64, 0.3f, 1.0f, false, 0.0f);
    } else if (in->m_28) {
        g_widgetMgr.m_w0F40.Func_CE200();
        g_sfx.PlayKbMove();
    } else if (in->m_34) {
        g_widgetMgr.m_w0F40.Func_CE250();
        g_sfx.PlayKbMove();
    } else if (in->m_40) {
        CB3OnScreenKeyboardComponent &w = g_widgetMgr.m_w0F40;
        w.Func_CF2E0(w.m_page);
        g_sfx.PlayKbSelect();
    } else if (in->m_A0) {
        g_widgetMgr.m_w0F40.Func_CDF80();
        g_sfx.PlayKbSelect();
    } else if (in->m_AC) {
        g_widgetMgr.m_w0F40.SelectPage2();
        g_sfx.PlayKbSelect();
    } else {
        bool page3 = false;
        if (in)
            page3 = in->m_B8 != 0;
        if (page3) {
            g_widgetMgr.m_w0F40.SelectPage3();
            g_sfx.PlayKbSelect();
        } else {
            CPad *pads[kNumPads];
            g_game.input.GetPads(pads, 0);
            for (char i = 0; i < kNumPads; i++) {
                CPad *p = pads[i];
                bool hit = false;
                if (p)
                    hit = p->menu.rep[15].pressed != 0;
                if (hit) {
                    g_sfx.PlayKbSelect();
                    g_widgetMgr.m_w0F40.SelectPage4();
                    return;
                }
            }
        }
    }
}

// FUNCTION: 0x000abd70 ?CloseWidgets@COnlineScreen3AC0F0@@
// Back to state 0: closes the widgets and shows the persona list again.
void COnlineScreen3AC0F0::CloseWidgets()
{
    m_state = STATE_0;
    if (g_widgetMgr.m_w0AC4.m_active)
        g_widgetMgr.m_w0AC4.Release();
    if (g_widgetMgr.m_w49D0.m_active)
        g_widgetMgr.m_w49D0.Func_ED140();
    if (g_widgetMgr.m_w4A10.m_active) {
        g_widgetMgr.m_w4A10.m_active = false;
        if (g_widgetMgr.m_w4A10.Raw<void *>(0x14)) {
            g_feFade.m_texDict.Free(g_widgetMgr.m_w4A10.m_layer, g_widgetMgr.m_w4A10.Raw<void *>(0x14));
            g_widgetMgr.m_w4A10.Raw<void *>(0x14) = 0;
        }
    }
    if (g_widgetMgr.m_w0E70.m_active)
        g_widgetMgr.m_w0E70.Func_CCC90();
    g_widgetMgr.m_w49D0.Func_ECA20(&kClosePanelAnchor, &g_feTextBoxSize,&kClosePanelSize, m_18);
    g_widgetMgr.m_w49D0.Func_ED6C0();
}

// The online player's navigation flags (g_onlinePlayers[g_onlineActivePlayer], stride 0x188):
// only the ones the persona list reads.
struct COnlineNavView
{
    char  m_pad00[0x28];
    short m_up;                         // +0x28
    char  m_pad2a[0x34 - 0x2a];
    short m_down;                       // +0x34
    char  m_pad36[0x40 - 0x36];
    short m_accept;                     // +0x40
    char  m_pad42[0x58 - 0x42];
    short m_back;                       // +0x58
    char  m_pad5a[0x88 - 0x5a];
    short m_home;                       // +0x88
};

extern CVec2 g_fe_4A3088;               // 0x004A3088 panel pivot

// One buddy-roster flag of the persona (the game inlines the lookup + test at every use).
template <int (*Test)(BuddyRosterT *)>
static __forceinline bool RosterFlag(const char *name)
{
    BuddyRosterT *e = BuddyApiFind(g_buddyClient.m_ref, name);
    if (!e)
        return false;
    return Test(e) == 1;
}

// COnlineScreen3AC0F0::AddItem inlined (the game calls it out of line only for the first entry).
static __forceinline void AddItemInline(COnlineScreen3AC0F0 *s, int value, bool enabled, int textId)
{
    CMenuItem *item = &s->m_items[s->m_numItems];
    item->text = g_textBank->strings[textId];
    item->enabled = enabled;
    item->highlight = false;
    s->m_values[s->m_numItems] = value;
    s->m_numItems++;
}

// The same for an entry whose flag is the negated argument. The negation belongs in here: written at the call,
// next to the test of the same flag, the compiler folds it to a constant; the game computes it (0xABFDE).
static __forceinline void AddItemWhenOffline(COnlineScreen3AC0F0 *s, int value, bool online, int textId)
{
    CMenuItem *item = &s->m_items[s->m_numItems];
    item->text = g_textBank->strings[textId];
    item->enabled = !online;
    item->highlight = false;
    s->m_values[s->m_numItems] = value;
    s->m_numItems++;
}

// The menu widget's backing panel, made on first use (the layer is read before the test, so it is an argument).
static __forceinline CFeSpriteSetup *MenuBackPanel(int layer)
{
    if (!g_widgetMgr.m_w0AC4.Raw<CFeSpriteSetup *>(0x60))
        g_widgetMgr.m_w0AC4.Raw<CFeSpriteSetup *>(0x60) = (CFeSpriteSetup *)g_feFade.m_texDict.Alloc(g_widgetMgr.m_w0AC4.Raw<int>(0xa8), layer);
    return g_widgetMgr.m_w0AC4.Raw<CFeSpriteSetup *>(0x60);
}

// FUNCTION: 0x000abe10 ?BuildMenu@COnlineScreen3AC0F0@@
// (k2o 22 -> MATCH: item 2's flag is negated inside the inlined helper, and its test reads the global itself, not a local)
// Closes the widgets and builds the persona menu from what the buddy list reports (pending, invited,
// blocked, flagged), then lays it out with the vertical menu widget and a backing panel.
void COnlineScreen3AC0F0::BuildMenu()
{
    m_state = STATE_MENU;
    if (g_widgetMgr.m_w0AC4.m_active)
        g_widgetMgr.m_w0AC4.Release();
    if (g_widgetMgr.m_w49D0.m_active)
        g_widgetMgr.m_w49D0.Func_ED140();
    if (g_widgetMgr.m_w4A10.m_active) {
        g_widgetMgr.m_w4A10.m_active = false;
        if (g_widgetMgr.m_w4A10.Raw<void *>(0x14)) {
            g_feFade.m_texDict.Free(g_widgetMgr.m_w4A10.m_layer, g_widgetMgr.m_w4A10.Raw<void *>(0x14));
            g_widgetMgr.m_w4A10.Raw<void *>(0x14) = 0;
        }
    }
    if (g_widgetMgr.m_w0E70.m_active)
        g_widgetMgr.m_w0E70.Func_CCC90();
    bool pending = RosterFlag<BuddyRosterIsFriend>(m_name);
    bool flagged = RosterFlag<BuddyRosterIsMuted>(m_name);
    bool invited = RosterFlag<BuddyRosterAskedUs>(m_name);
    bool blocked = RosterFlag<BuddyRosterIsAsked>(m_name);
    m_numItems = 0;
    if (!invited && !blocked) {
        if (!pending && g_buddyClient.m_connected)
            AddItem(0, false, 0x4e);
    } else if (blocked && g_buddyClient.m_connected) {
        AddItemInline(this, 1, false, 0x25);
    }
    if (g_buddyClient.m_connected && pending)
        AddItemWhenOffline(this, 2, g_buddyClient.m_connected, 0x1c);   // always disabled here
    AddItemInline(this, 3, false, 0x4f);
    if (!flagged && g_buddyClient.m_connected)
        AddItemInline(this, 4, false, 0x1f);
    AddItemInline(this, 5, false, 0x42b);
    CFeListPos *list = &m_menuList;
    list->count = m_numItems;
    list->pos = 0;
    g_widgetMgr.m_w0AC4.Setup(krActionsXInPixels, krRoomActionMenuMiddleY, krMenuTextHeight, krMenuRowHeight, &m_menuList, m_items, true,
                              krMenuTotalWidth, false);
    MenuBackPanel(g_widgetMgr.m_w0AC4.m_layer)->SetupPanelEx(&kPanelAnchor, &g_fe_4A3088, &kPanelSize, 0x1f, 0);
}

// FUNCTION: 0x000ac170 ?Func_AC170@COnlineScreen3AC0F0@@
// State 0: the persona list. Up/down move the cursor (CSfxPlayer's vertical cue is expanded at
// both sites), accept copies the persona's name and builds the menu, back/home leave the screen.
void COnlineScreen3AC0F0::Func_AC170()
{
    COnlineNavView *nav = (COnlineNavView *)&g_onlinePlayers[g_onlineActivePlayer];
    C_vt_003AB590 &bar = g_widgetMgr.m_w4A10;
    if (!bar.m_active) {
        bar.m_active = true;
        bar.m_0B = false;
        bar.Raw<CFeListPos *>(0x0C) = &m_nameList;
        bar.Raw<int>(0x18) = -1;
        bar.Raw<int>(0x1C) = 1;
        bar.Raw<void *>(0x10) = g_widgetMgr.m_w49D0.m_0c;
    }
    bool kicked = g_buddyClient.m_kicked;
    g_buddyClient.m_kicked = false;
    if (kicked)
        Func_ACB90();
    if (nav->m_up && m_nameList.pos) {
        m_nameList.pos--;
        if (!g_sfx.m_verticalStarted) {
            g_sfx.m_verticalStarted = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(g_sfx.m_channelA, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_channelB, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, false, 0.0f);
        }
    }
    if (nav->m_down && m_nameList.pos + 1 < m_nameList.count) {
        m_nameList.pos++;
        if (!g_sfx.m_verticalStarted) {
            g_sfx.m_verticalStarted = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(g_sfx.m_channelA, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_channelB, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, false, 0.0f);
        }
    } else if (nav->m_accept) {
        PlayFeStartSound();
        strncpy(m_name, (const char *)&g_netSession + 0x9970 + (unsigned char)m_nameList.pos * 16, 0x10);
        BuildMenu();
    }
    if (nav->m_back)
        OnlineScreenBack(3);
    else if (nav->m_home) {
        g_feFade.m_result = 0x24;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 3;
        PlayFeStartSound();
    }
}

// FUNCTION: 0x000ac440 ?Func_AC440@COnlineScreen3AC0F0@@
// State 1: the persona's menu. Up/down move the cursor; accept runs the entry's action (block /
// text / report prompts, or leaves with a result code); back returns to the persona list.
void COnlineScreen3AC0F0::Func_AC440()
{
    COnlineNavView *nav = (COnlineNavView *)&g_onlinePlayers[g_onlineActivePlayer];
    if (!m_name[0]) {
        CloseWidgets();
        return;
    }
    if (nav->m_up && m_menuList.pos) {
        m_menuList.pos--;
        return;
    }
    if (nav->m_down && m_menuList.pos + 1 < m_menuList.count) {
        m_menuList.pos++;
        return;
    }
    if (nav->m_accept && !m_items[m_menuList.pos].enabled) {
        g_sfx.Func_141440();
        switch (m_values[m_menuList.pos]) {
        case 0:
            m_state = STATE_2;
            if (g_buddyClient.AskFriend(m_name, (BuddyDoneT)PromptCallbackA, this) == 0)
                FeSetPrompt(0, g_textBank->strings[0x51], 0xF, false);
            else
                FeSetPrompt(2, g_textBank->strings[0x53], 0, false);
            return;
        case 1:
            m_state = STATE_7;
            FeSetPrompt(7, g_textBank->strings[0x43], 5, false);
            return;
        case 2:
            m_state = STATE_3;
            g_widgetMgr.m_w0F40.Func_CDDD0(true, 1);
            g_widgetMgr.m_w0F40.Func_D0120(0x27E);
            return;
        case 3:
            g_feFade.m_result = 0x2C;
            break;
        case 4:
            m_state = STATE_5;
            FeSetPrompt(7, g_textBank->strings[0x47], 5, false);
            return;
        case 5:
            g_feFade.m_result = 0x2A;
            break;
        default:
            return;
        }
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 3;
        PlayFeStartSound();
    } else if (nav->m_back) {
        CloseWidgets();
    } else if (nav->m_home) {
        g_feFade.m_result = 0x24;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 3;
        PlayFeStartSound();
    }
}

// FUNCTION: 0x000ac720 ?PollTab2@COnlineScreen3AC0F0@@
void COnlineScreen3AC0F0::PollTab2()
{
    if (PromptState() == 2) {
        if (g_game.input.MenuAccept(0)) {
            BuildMenu();
            g_sfx.Func_141440();
        }
    }
}
void PromptCallbackB(char flag, void *user);

// FUNCTION: 0x000ac760 ?Func_AC760@COnlineScreen3AC0F0@@
// Both prompts are written again inside the blocked arm with their own return (as 0x94860); the
// outer failure prompt then becomes the game's `mov ecx; jmp` stub.
// State 7 (a lobby prompt is up): accepting it tries to block the buddy, back/other keys return to
// the menu. The start-cue helper of CSfxPlayer is expanded here (0x141440's body).
void COnlineScreen3AC0F0::Func_AC760()
{
    int result = g_widgetMgr.m_w0E70.Poll(0, true);
    if (result == 4) {
        if (!g_sfx.m_started) {
            g_sfx.m_started = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
        }
        BuddyRosterT *entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
        int error = 1;
        bool blocked = false;
        if (entry) {
            blocked = BuddyRosterIsAsked(entry) == 1;
            if (blocked) {
                g_buddyClient.m_blockDone = (BuddyDoneT)PromptCallbackB;
                g_buddyClient.m_blockUser = this;
                error = BuddyTranslateError(
                    BuddyApiAnswerFriend(g_buddyClient.m_ref, m_name, 2, BuddyBlockCallback, &g_buddyClient));
                if (error == 0 && blocked) {
                    g_widgetMgr.m_w0E70.Func_CCC90();
                    const unsigned short *const *strings = g_textBank->strings;
                    const unsigned short *text = strings[0x44];
                    const unsigned short *button1 = 0;
                    const unsigned short *button2 = 0;
                    if (g_promptButtons[0].first <= 9)
                        button1 = strings[g_buttonTextIds[g_promptButtons[0].first]];
                    if (g_promptButtons[0].second <= 9)
                        button2 = strings[g_buttonTextIds[g_promptButtons[0].second]];
                    g_widgetMgr.m_w0E70.SetPromptTexts(0, text, button1, button2, 0xF, false);
                    return;
                }
                g_widgetMgr.m_w0E70.Func_CCC90();
                const unsigned short *const *strings = g_textBank->strings;
                const unsigned short *text = strings[0x46];
                const unsigned short *button1 = 0;
                const unsigned short *button2 = 0;
                if (g_promptButtons[2].first <= 9)
                    button1 = strings[g_buttonTextIds[g_promptButtons[2].first]];
                if (g_promptButtons[2].second <= 9)
                    button2 = strings[g_buttonTextIds[g_promptButtons[2].second]];
                g_widgetMgr.m_w0E70.SetPromptTexts(2, text, button1, button2, 0, false);
                return;
            }
        }
        g_widgetMgr.m_w0E70.Func_CCC90();
        const unsigned short *const *strings = g_textBank->strings;
        const unsigned short *text = strings[0x46];
        const unsigned short *button1 = 0;
        const unsigned short *button2 = 0;
        if (g_promptButtons[2].first <= 9)
            button1 = strings[g_buttonTextIds[g_promptButtons[2].first]];
        if (g_promptButtons[2].second <= 9)
            button2 = strings[g_buttonTextIds[g_promptButtons[2].second]];
        g_widgetMgr.m_w0E70.SetPromptTexts(2, text, button1, button2, 0, false);
    } else {
        if (result == 5)
            g_sfx.Func_141480();
        else if (result == 0)
            g_sfx.Func_141440();
        else
            return;
        m_state = STATE_MENU;
        BuildMenu();
    }
}

// FUNCTION: 0x000ac920 ?PromptCallbackB@@YAXDPAX@Z
void PromptCallbackB(char flag, void *user)
{
    if (flag) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0x45], 0, false);
    } else {
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0x46], 0, false);
    }
}

// FUNCTION: 0x000ac9a0 ?Func_AC9A0@COnlineScreen3AC0F0@@
// State 5 (a request prompt is up): accepting it sends the request for the persona (the result
// prompt is shown by the buddy callback), back/other keys return to the menu. The start-cue helper
// of CSfxPlayer is expanded in the accept arm.
void COnlineScreen3AC0F0::Func_AC9A0()
{
    int result = g_widgetMgr.m_w0E70.Poll(0, !OnlineIsController());
    if (result == 4) {
        if (!g_sfx.m_started) {
            g_sfx.m_started = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
        }
        g_buddyClient.m_F0Done = (BuddyDoneT)LobbyPromptCb0;
        g_buddyClient.m_F0User = this;
        int error = BuddyTranslateError(
            BuddyApiMute(g_buddyClient.m_ref, m_name, BuddyF0Callback, &g_buddyClient));
        if (error == 0) {
            BuddyRosterT *entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
            if (entry)
                BuddyRosterSetMark(entry, error);
            g_widgetMgr.m_w0E70.Func_CCC90();
            const unsigned short *const *strings = g_textBank->strings;
            const unsigned short *text = strings[0x48];
            const unsigned short *button1 = 0;
            const unsigned short *button2 = 0;
            if (g_promptButtons[0].first <= 9)
                button1 = strings[g_buttonTextIds[g_promptButtons[0].first]];
            if (g_promptButtons[0].second <= 9)
                button2 = strings[g_buttonTextIds[g_promptButtons[0].second]];
            g_widgetMgr.m_w0E70.SetPromptTexts(0, text, button1, button2, 0xF, false);
        } else {
            g_widgetMgr.m_w0E70.Func_CCC90();
            const unsigned short *const *strings = g_textBank->strings;
            const unsigned short *text = strings[0x4A];
            const unsigned short *button1 = 0;
            const unsigned short *button2 = 0;
            if (g_promptButtons[2].first <= 9)
                button1 = strings[g_buttonTextIds[g_promptButtons[2].first]];
            if (g_promptButtons[2].second <= 9)
                button2 = strings[g_buttonTextIds[g_promptButtons[2].second]];
            g_widgetMgr.m_w0E70.SetPromptTexts(2, text, button1, button2, 0, false);
        }
    } else if (result == 0) {
        g_sfx.Func_141440();
        BuildMenu();
    } else if (result == 5) {
        BuildMenu();
        g_sfx.Func_141480();
    }
}

// The cell callbacks DrawFeCellFitB (0x001C3750) and FeDrawCellText (0x001C4750): cg1/fenode.h.
extern "C" int BuddyRosterHasMessage(BuddyRosterT *entry);     // 0x211460 (placeholder name; non-LTCG, caller-pop)
struct CFont;
#define g_fe_57C2F0 IN_OBJECT(g_netSession, 0x9970, char (*)[])  // 0x0057C2F0 the friends' names, 16 bytes each (g_buddyClient+0x124)

// One axis entry of the table (a row or a column): the two extents and a flag (0xC bytes).
struct SOnlineAxis3AC0F0
{
    float a, b;
    bool  flag;
};
// One cell: the two draw callbacks and their context (0xC bytes; a row is four of them).
struct SOnlineCell3AC0F0
{
    void (*draw)();
    void (*drawText)();
    void *data;
};
// The table's records, laid over the screen (COnlineScreen3AC0F0 keeps them as padding in m_18).
struct SOnlineCellRow3AC0F0             // a row of the grid: four cells (0x30 bytes)
{
    SOnlineCell3AC0F0 m_col[4];
    SOnlineCell3AC0F0 &operator[](int i) { return m_col[i]; }
};
struct SOnlineTextRec3AC0F0             // 0x50 bytes: the label's sprite record
{
    char        m_00[0x20];
    CVec4       colour;                 // +0x20
    CVec2       pivot;                  // +0x30
    char        m_38[8];
    float       height;                 // +0x40
    CFont      *font;                   // +0x44
    const UTF16 *text;                  // +0x48
    int         m_4c;                   // +0x4C
};
struct SOnlineIconRec3AC0F0             // 0x40 bytes: an icon's sprite record
{
    CVec4       colour;                 // +0x00
    CVec2       size;                   // +0x10
    CVec2       pivot;                  // +0x18
    CFeUVRect   uv;                     // +0x20
    int         texture;                // +0x30
    char        m_34[0xC];
};
struct SOnlineTable3AC0F0               // the screen up to +0xD48 (16-aligned for the CVec4 colours)
{
    char        m_00[0x18];
    CVec2       m_extent;               // +0x18
    int         m_rowCount;             // +0x20
    int         m_colCount;             // +0x24
    SOnlineAxis3AC0F0 *m_rowAxis;       // +0x28
    SOnlineAxis3AC0F0 *m_colAxis;       // +0x2C
    SOnlineCell3AC0F0 *m_cellTable;     // +0x30
    UTF16      *m_textBuffer;           // +0x34 (the 0xD44 buffer)
    SOnlineAxis3AC0F0 m_rows[11];       // +0x38
    SOnlineAxis3AC0F0 m_cols[4];        // +0xBC
    SOnlineCellRow3AC0F0 m_cells[11];   // +0xEC
    SOnlineTextRec3AC0F0 m_labelA[10];  // +0x300 the persona names
    SOnlineTextRec3AC0F0 m_title;       // +0x620
    SOnlineTextRec3AC0F0 m_labelB[10];  // +0x670 the second column of text
    SOnlineTextRec3AC0F0 m_caption;     // +0x990
    SOnlineIconRec3AC0F0 m_icons[10];   // +0x9E0
    SOnlineIconRec3AC0F0 m_arrow;       // +0xC60
    char        m_ca0[0xCF4 - 0xCA0];
    UTF16      *m_names[10];            // +0xCF4
    UTF16      *m_extra[10];            // +0xD1C
    UTF16      *m_d44;                  // +0xD44
};
typedef char CheckOffset_SOnlineTable3AC0F0_cells[offsetof(SOnlineTable3AC0F0, m_cells) == 0xEC ? 1 : -1];
typedef char CheckOffset_SOnlineTable3AC0F0_labelA[offsetof(SOnlineTable3AC0F0, m_labelA) == 0x300 ? 1 : -1];
typedef char CheckOffset_SOnlineTable3AC0F0_names[offsetof(SOnlineTable3AC0F0, m_names) == 0xCF4 ? 1 : -1];
typedef char CheckOffset_SOnlineTable3AC0F0_d44[offsetof(SOnlineTable3AC0F0, m_d44) == 0xD44 ? 1 : -1];
// Whether the named friend has blocked us (0 = the flag is set, 5 = no such friend; the same shape as
// CBuddyClient::IsMuted 0x1BDD50).
static __forceinline int FriendIsBlocked3AC0F0(const char *name, bool *out)
{
    BuddyRosterT *entry = BuddyApiFind(g_buddyClient.m_ref, name);
    if (entry == 0) {
        *out = false;
        return 5;
    }
    *out = BuddyRosterIsAsked(entry) == 1;
    return 0;
}
// FUNCTION: 0x000acb90 ?Func_ACB90@COnlineScreen3AC0F0@@QAEXXZ
// i7o 666 -> MATCH: the view struct starts at `this`; the header stores in the order found by an order search on the head
// alone; m_4c before text; each cell through m_cells[row].m_col[col] with draw before drawText and the data store AFTER the
// if (VC copies it into both arms); row 0 as `row == 0 && col == n` tests in one else-if chain; the blocked flag through an
// out pointer (its unread stack store).
// Lays the 11 x 4 table out: the row and column extents, the title and caption labels, ten rows of
// two labels and an icon, the arrow icon, and the 11 x 4 grid of cell callbacks (row 0 is the header;
// rows 1.. show the friend's icons when the buddy library knows the name).
void COnlineScreen3AC0F0::Func_ACB90()
{
    SOnlineTable3AC0F0 *t = (SOnlineTable3AC0F0 *)this;
    t->m_rowAxis = t->m_rows;
    t->m_colAxis = t->m_cols;
    t->m_cellTable = &t->m_cells[0][0];
    t->m_textBuffer = t->m_d44;
    t->m_rowCount = 11;
    t->m_colCount = 4;
    t->m_extent = CVec2(-1.0f, -1.0f);
    t->m_cols[0].b = krTableTextHeight;
    t->m_cols[0].a = 7.0f;
    t->m_cols[0].flag = false;
    t->m_cols[1].b = krArrowIconWidth;
    t->m_cols[1].a = 10.0f;
    t->m_cols[1].flag = false;
    t->m_cols[2].flag = false;
    t->m_cols[2].a = 10.0f;
    t->m_cols[2].b = 464.0f;
    t->m_cols[3].a = 0.0f;
    t->m_cols[3].b = 0.0f;
    t->m_cols[3].flag = false;
    t->m_rows[0].b = krTableTextHeight;
    t->m_rows[0].a = 0.0f;
    t->m_rows[0].flag = false;
    // written out: through a setter (SetAxis) VC fills the rows in another order (194 against 96)
    t->m_rows[1].a = 1.0f;
    t->m_rows[1].b = krTableTextHeight;
    t->m_rows[1].flag = false;
    t->m_rows[2].a = 1.0f;
    t->m_rows[2].b = krTableTextHeight;
    t->m_rows[2].flag = false;
    t->m_rows[3].a = 1.0f;
    t->m_rows[3].b = krTableTextHeight;
    t->m_rows[3].flag = false;
    t->m_rows[4].a = 1.0f;
    t->m_rows[4].b = krTableTextHeight;
    t->m_rows[4].flag = false;
    t->m_rows[5].a = 1.0f;
    t->m_rows[5].b = krTableTextHeight;
    t->m_rows[5].flag = false;
    t->m_rows[6].a = 1.0f;
    t->m_rows[6].b = krTableTextHeight;
    t->m_rows[6].flag = false;
    t->m_rows[7].a = 1.0f;
    t->m_rows[7].b = krTableTextHeight;
    t->m_rows[7].flag = false;
    t->m_rows[8].a = 1.0f;
    t->m_rows[8].b = krTableTextHeight;
    t->m_rows[8].flag = false;
    t->m_rows[9].a = 1.0f;
    t->m_rows[9].b = krTableTextHeight;
    t->m_rows[9].flag = false;
    t->m_rows[10].a = 1.0f;
    t->m_rows[10].b = krTableTextHeight;
    t->m_rows[10].flag = false;

    // The title and the caption.
    t->m_title.colour = g_feFade.colour;
    t->m_title.pivot = CVec2(0.0f, 0.0f);
    t->m_title.height = krTableTextHeight;
    t->m_title.font = g_graphicsManager.m_fontSmall;
    t->m_title.m_4c = 0;
    t->m_title.text = g_textBank->strings[0x394];
    t->m_title.pivot = CVec2(0.0f, 0.0f);
    t->m_caption.colour = g_feFade.colour;
    t->m_caption.height = krTableTextHeight;
    t->m_caption.pivot = CVec2(0.0f, 0.0f);
    t->m_caption.font = g_graphicsManager.m_fontSmall;
    t->m_caption.m_4c = 0;
    t->m_caption.text = g_textBank->strings[0x2FBC / 4];
    t->m_caption.pivot = CVec2(1.0f, 0.0f);

    // Ten rows: two labels and an icon each.
    for (int i = 0; i < 10; i++) {
        t->m_labelA[i].colour = g_feFade.colour;
        t->m_labelA[i].height = krTableTextHeight;
        t->m_labelA[i].font = g_graphicsManager.m_fontSmall;
        t->m_labelA[i].m_4c = 0;
        t->m_labelA[i].text = t->m_names[i];
        t->m_labelA[i].pivot = CVec2(0.0f, 0.0f);
        t->m_labelB[i].colour = g_feFade.colour;
        t->m_labelB[i].height = krTableTextHeight;
        t->m_labelB[i].font = g_graphicsManager.m_fontSmall;
        t->m_labelB[i].m_4c = 0;
        t->m_labelB[i].text = t->m_extra[i];
        t->m_labelB[i].pivot = CVec2(1.0f, 0.0f);
        t->m_icons[i].size = CVec2(20.0f, 22.0f);
        t->m_icons[i].colour = g_feFade.colour;
        t->m_icons[i].texture = g_fe_464618;
        t->m_icons[i].uv.uv0 = g_iconRects[0].uv0;
        t->m_icons[i].uv.uv1 = g_iconRects[0].uv1;
        t->m_icons[i].pivot = CVec2(0.5f, 0.5f);
    }
    // The arrow icon (white, pivot on its left edge: 0xADA59..0xADA76 and 0xADAB1..0xADAD1; found by i3n).
    t->m_arrow.size = CVec2(krArrowIconWidth, krArrowIconHeight);
    {
        CVec4 white;
        white.x = 1.0f;
        white.y = 1.0f;
        white.z = 1.0f;
        white.w = 1.0f;
        t->m_arrow.colour = white;
    }
    t->m_arrow.texture = (int)g_feTexture46469C;
    t->m_arrow.uv.uv0 = g_iconRects[4].uv0;
    t->m_arrow.uv.uv1 = g_iconRects[4].uv1;
    t->m_arrow.pivot = CVec2(0.0f, 0.5f);

    // The grid of cell callbacks.
    for (int row = 0; row < 11; row++) {
        for (int col = 0; col < 4; col++) {
            if (row == 0 && col == 2) {
                t->m_cells[row].m_col[col].draw = (void (*)())DrawFeCellFitB;
                t->m_cells[row].m_col[col].drawText = (void (*)())FeDrawCellText;
                t->m_cells[row].m_col[col].data = &t->m_title;
            } else if (row == 0 && col == 0) {
                t->m_cells[row].m_col[col].draw = 0;
                t->m_cells[row].m_col[col].drawText = 0;
            } else if (row == 0 && col == 1) {
                t->m_cells[row].m_col[col].draw = 0;
                t->m_cells[row].m_col[col].drawText = 0;
            } else if (row == 0 && col == 3) {
                t->m_cells[row].m_col[col].draw = 0;
                t->m_cells[row].m_col[col].drawText = 0;
                t->m_cells[row].m_col[col].data = &t->m_caption;
            } else if (col == 0) {
                bool blocked = false;
                if (g_buddyClient.m_connected && row - 1 < g_fe_57C390)
                    FriendIsBlocked3AC0F0(g_fe_57C2F0 + (unsigned char)(row - 1) * 16, &blocked);
                if (!blocked) {
                    t->m_cells[row].m_col[col].draw = 0;
                    t->m_cells[row].m_col[col].drawText = 0;
                } else {
                    t->m_cells[row].m_col[col].draw = (void (*)())DrawFeIcon;
                    t->m_cells[row].m_col[col].drawText = (void (*)())FeDrawIconTextAt;
                }
                t->m_cells[row].m_col[col].data = &t->m_icons[row - 1];
            } else if (col == 1) {
                int message = 0;
                if (g_buddyClient.m_connected && row - 1 < g_fe_57C390) {
                    BuddyRosterT *entry = BuddyApiFind(g_buddyClient.m_ref, g_fe_57C2F0 + (unsigned char)(row - 1) * 16);
                    if (entry)
                        message = BuddyRosterHasMessage(entry);
                }
                if (message == 0) {
                    t->m_cells[row].m_col[col].draw = 0;
                    t->m_cells[row].m_col[col].drawText = 0;
                } else {
                    t->m_cells[row].m_col[col].draw = (void (*)())DrawFeIcon;
                    t->m_cells[row].m_col[col].drawText = (void (*)())FeDrawIconTextAt;
                }
                t->m_cells[row].m_col[col].data = &t->m_arrow;
            } else if (col == 2) {
                t->m_cells[row].m_col[col].draw = (void (*)())DrawFeCellFitB;
                t->m_cells[row].m_col[col].drawText = (void (*)())FeDrawCellText;
                t->m_cells[row].m_col[col].data = &t->m_labelA[row - 1];
            } else if (col == 3) {
                t->m_cells[row].m_col[col].draw = 0;
                t->m_cells[row].m_col[col].drawText = 0;
                t->m_cells[row].m_col[col].data = &t->m_labelB[row - 1];
            }
        }
    }
}

// FUNCTION: 0x000add60 ?Func_ADD60@COnlineScreen3AC0F0@@
// State 3 resume with the entered text: sends it to the buddy being looked at and waits on the
// result prompt (state 4); an empty text rebuilds the menu.
void COnlineScreen3AC0F0::Func_ADD60()
{
    if (m_state == STATE_3) {
        g_widgetMgr.m_w0F40.Func_CDDD0(false, 1);
        const UTF16 *name = g_widgetMgr.m_w0F40.Raw<const UTF16 *>(0x30D4);
        if (WStrLen(name) > 0) {
            char text[200];
            UnicodeToUtf8(name, text, 200);
            m_state = STATE_4;
            g_buddyClient.m_110Done = OnlineShowPrompt;
            g_buddyClient.m_110User = this;
            int error = BuddyTranslateError(BuddyApiSendText(g_buddyClient.m_ref, m_name, text,
                                                             BuddyErrorCallback, &g_buddyClient));
            if (error == 0) {
                if (g_widgetMgr.m_w0E70.m_active)
                    g_widgetMgr.m_w0E70.Func_CCC90();
                FeSetPrompt(0, g_textBank->strings[0x2C], 0xF, false);
            } else {
                if (g_widgetMgr.m_w0E70.m_active)
                    g_widgetMgr.m_w0E70.Func_CCC90();
                FeSetPrompt(2, g_textBank->strings[0xBA], 0, false);
            }
        } else {
            BuildMenu();
        }
    }
}

// FUNCTION: 0x000adee0 ?ResumeFromState3@COnlineScreen3AC0F0@@
// State 3 goes back to the menu and shows the g_widgetMgr+0xF40 widget.
void COnlineScreen3AC0F0::ResumeFromState3()
{
    if (m_state == STATE_3) {
        m_state = STATE_MENU;
        g_widgetMgr.m_w0F40.Func_CDDD0(false, 1);
    }
}

// FUNCTION: 0x000adf10 ?PromptCallbackA@@YAXDPAX@Z
// Completion callback of a lobby request (cdecl, passed by address): shows its result as a prompt.
// One FeSetPrompt per branch: the inlined copies are tail-merged (esc8).
void PromptCallbackA(char flag, void *user)
{
    if (flag) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0x52], 0, false);
    } else {
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0x53], 0, false);
    }
}

// FUNCTION: 0x000adf90 ?AddItem@COnlineScreen3AC0F0@@
// Appends an entry (this EAX, textId ESI, value and enabled flag on the stack).
void COnlineScreen3AC0F0::AddItem(int value, bool enabled, int textId)
{
    CMenuItem *item = &m_items[m_numItems];
    item->text = g_textBank->strings[textId];
    item->enabled = enabled;
    item->highlight = false;
    m_values[m_numItems] = value;
    m_numItems++;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
#include "core/vec2init.h"
CVec2 g_feTextBoxSize(0.0f, 0.0f);                       // 0x004A3080 (q33x: from core/zerodata.cpp)
CVec2 g_fe_4A3088(0.0f, 0.0f);                           // 0x004A3088
// ==== end of data ====
