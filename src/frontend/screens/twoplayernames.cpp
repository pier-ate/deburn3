// The screen for the names of two players at one console (CB3MultiplayerNamesPage, g_screenMgr+0x3194). The text typed on the
// on-screen keyboard (widget g_widgetMgr+0xF40) lives in the buffer at 0x553F44.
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

// The file's own constants, in the game's order: none.

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants209(float r) { return r * krPopupWidth; }
#include "core/inobject.h"
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "cg1/wstring.h"
#include "core/textbank.h"
#include "core/conv.h"
#include "game/savegame.h"


#include "audio/sfxplayer.h"
#include "frontend/felist.h"
#include "game/gameobj.h"
#include "game/input.h"
#include "game/raceobj.h"
#include "frontend/menuoption.h"
#include "frontend/screenmgr.h"
#include "frontend/menudesc.h"
#include "frontend/online/boardinput.h"                // g_feFade.m_strings.m_next

#define g_playerNames IN_OBJECT(g_game, 0x28934, UTF16 (*)[][18])  // 0x004CFAD4 (g_game+0x28934), 0x24 bytes per player

// The fields NameEntryActivate fills in the screen at g_screenMgr+0x3194 (CB3MultiplayerNamesPage): three menu
// bodies from +4, the two name buffers, and the menu header.
struct CNameEntryView
{
    char            m_00[4];
    SMenuBody       body[3];            // +0x04, +0x18, +0x2C
    UTF16          *name[2];            // +0x40, +0x44
    SMenuHeader     header;             // +0x48
    char            m_keyboard;               // +0x4C keyboard shown
};

// The copy WStrNCpy (0x1B2E20) does. Must stay this helper.
static __forceinline void CopyName(UTF16 *dst, const UTF16 *src, int size)
{
    UTF16 *last = dst + size - 1;
    *dst = *src;
    while (dst < last) {
        if (*src == 0)
            return;
        *++dst = *++src;
    }
    *last = 0;
}

// FUNCTION: 0x0007a4b0
void COption::InitAction(int textId, char b, int c)
{
    label = g_textBank->strings[textId];
    m_choices = 0;
    count = 0;
    kind = OPTION_ACTION;
    m_disabled = b;
    m_choiceDisabled = c;
    shortened = 0;
}

// Fills a menu body. Must stay in this order.
static inline void SetMenuBody(SMenuBody *body, const unsigned short *title, void *items, unsigned char style,
                               unsigned char kind)
{
    body->title = title;
    body->items = items;
    body->style = style;
    body->kind = kind;
    body->m_disabled = 0;
    body->m_choiceDisabled = 0;
    body->shortened = 0;
}

// FUNCTION: 0x0007a4f0 ?NameEntryActivate@@YG_NPAX@Z
// Makes the name entry screen (g_screenMgr+0x3194) the current one: allocates the two name
// buffers, fills them with the first two player names and sets up the three-body menu.
bool __stdcall NameEntryActivate(void *screen)
{
    CNameEntryView *view = (CNameEntryView *)screen;
    if (g_feFade.m_screen == &g_screenMgr.m_loadingScreen) {
        g_feFade.Reset();
        g_feFade.m_loading = false;
    }
    g_feFade.m_screen = screen;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = 2;
    UTF16 *text = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 9;
    view->name[0] = text;
    *text = 0;
    text = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 9;
    view->name[1] = text;
    *text = 0;
    g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[419]);
    g_widgetMgr.m_background.Open(0);
    g_widgetMgr.m_prompts.Prepare(0x105, 3);
    g_widgetMgr.m_promptBar.Refresh();
    CopyName(view->name[0], g_playerNames[0], 9);
    CopyName(view->name[1], g_playerNames[1], 9);
    SMenuHeader *header = (SMenuHeader *)((char *)screen + 0x48);   // view->header; ONLY-MATCHING: through `screen`
    header->count = 0;
    header->columns = 3;
    SetMenuBody(&view->body[0], g_textBank->strings[420], view->name[0], 1, 1);
    SetMenuBody(&view->body[1], g_textBank->strings[421], view->name[1], 1, 1);
    SetMenuBody(&view->body[2], g_textBank->strings[286], 0, 0, 0);
    g_widgetMgr.m_vOptionsSelect.OpenList(&view->header, 240.0f, &view->body[0]);
    view->m_keyboard = 0;
    g_widgetMgr.m_onScreenKeyboard.Prepare();
    return true;
}

enum { NAME_CAPACITY = 9 };

#define g_viewSlots IN_OBJECT(g_game, 0x28930, CViewSlot (*)[2])  // 0x004CFAD0 (stride 0x24)

// FUNCTION: 0x0007a6c0
// Slot 0 (phase 5): drives the on-screen keyboard (widget g_widgetMgr+0xF40) while it is up,
// else the two name fields: up/down choose the field, accept starts editing it (or, on the last
// one, copies the names into the view slots and the profile and leaves), back leaves.
// `fieldMoved` must stay.
void CB3MultiplayerNamesPage::Update()
{
    CONV_ALIGN_NEED();      // ONLY-MATCHING
    if (g_feFade.m_phase != 5)
        return;
    CB3OnScreenKeyboardComponent &w = g_widgetMgr.m_onScreenKeyboard;
    switch ((unsigned char)m_keyboard) {
    case 1: {
        if (g_game.input.MenuLeft(0)) {
            w.SelectNextLeft();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_game.input.MenuRight(0)) {
            w.SelectNextRight();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_game.input.MenuUp(0)) {
            w.SelectNextUp();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_game.input.MenuDown(0)) {
            w.SelectNextDown();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_game.input.MenuAccept(0)) {
            w.PressKey(w.m_page);
            g_sfx.PlayKbSelect();
            return;
        }
        if (g_game.input.MenuPressed12(0)) {
            w.SelectShift();
            g_sfx.PlayKbSelect();
            return;
        }
        if (g_game.input.MenuPressed13(0)) {
            g_sfx.PlayKbSelect();
            w.SelectCapsLock();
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
                g_sfx.PlayKbSelect();
                w.SelectSymbols();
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
                w.SelectAccents();
                return;
            }
        }
        if (g_game.input.MenuBack(0)) {
            g_sfx.PlayKbDelete();
            HideKeyboard();
        }
        return;
    }
    case 0: {
        bool fieldMoved = false;
        if (g_game.input.MenuUp(0) && m_field != 0) {
            m_field--;
            fieldMoved = true;
        } else if (g_game.input.MenuDown(0) && ((CFeListPos *)&m_field)->Next()) {
            fieldMoved = true;
        }
        if (fieldMoved) {
            g_sfx.PlayVertical();
            return;
        }
        if (g_game.input.MenuAccept(0)) {
            g_sfx.PlaySelect();
            switch (m_field) {
            case 2: {
                g_viewSlots[0].SetName(m_name0);
                g_viewSlots[1].SetName(m_name1);
                SProfileRecord *profile = g_profile;
                if (profile) {
                    if (m_name0)
                        WStrNCpy((unsigned short *)((char *)profile + 0x1A), m_name0, NAME_CAPACITY);
                    if (m_name1)
                        WStrNCpy((unsigned short *)((char *)profile + 0x2C), m_name1, NAME_CAPACITY);
                }
                g_feFade.m_result = 0;
                g_feFade.m_startFlag = false;
                g_feFade.m_timer = g_feFadeDuration;
                g_feFade.m_phase = 3;
                g_feFade.m_pad = g_game.input.acceptPad;
                PlayFeStartSound();
                break;
            }
            case 1:
                m_keyboard = 1;
                if (g_widgetMgr.m_vSelect.m_active)
                    g_widgetMgr.m_vSelect.Release();
                w.Show(true, 0);
                w.SetAllowableCharacters(0x280);
                w.SetText(m_name1, true);
                w.m_maxLength = 9;
                break;
            case 0:
                m_keyboard = 1;
                if (g_widgetMgr.m_vSelect.m_active)
                    g_widgetMgr.m_vSelect.Release();
                w.Show(true, 0);
                w.SetAllowableCharacters(0x280);
                w.SetText(m_name0, true);
                w.m_maxLength = 9;
                break;
            }
        }
        if (g_game.input.MenuBack(0)) {
            g_feFade.m_result = 3;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 4;
            PlayFeBackSound();
        }
        return;
    }
    }
}

// FUNCTION: 0x0007ab90
// Copies the typed text (when there is any) into the field being edited and hides the keyboard.
void CB3MultiplayerNamesPage::StoreName()
{
    if (m_keyboard != 1)
        return;

    switch (m_field) {
    case 0: {
        int length = 0;
        while (g_widgetMgr.m_onScreenKeyboard.Raw<const unsigned short *>(0x30D4)[length] != 0)
            length++;
        if (length <= 0)
            return;
        WStrNCpy(m_name0, g_widgetMgr.m_onScreenKeyboard.Raw<const unsigned short *>(0x30D4), NAME_CAPACITY);
        g_widgetMgr.m_vOptionsSelect.SetItemOn(0, false);
        m_keyboard = 0;
        g_widgetMgr.m_onScreenKeyboard.Show(false, 0);
        return;
    }
    case 1: {
        int length = 0;
        while (g_widgetMgr.m_onScreenKeyboard.Raw<const unsigned short *>(0x30D4)[length] != 0)
            length++;
        if (length <= 0)
            return;
        WStrNCpy(m_name1, g_widgetMgr.m_onScreenKeyboard.Raw<const unsigned short *>(0x30D4), NAME_CAPACITY);
        g_widgetMgr.m_vOptionsSelect.SetItemOn(1, false);
        m_keyboard = 0;
        g_widgetMgr.m_onScreenKeyboard.Show(false, 0);
        return;
    }
    default:
        return;
    }
}

// FUNCTION: 0x0007ac20
void CB3MultiplayerNamesPage::HideKeyboard()
{
    if (m_keyboard == 1) {
        m_keyboard = 0;
        g_widgetMgr.m_onScreenKeyboard.Show(false, 0);
    }
}
