// The screen CB3MyBurnoutTrainingPage (g_screenMgr+0x2324): a menu of two entries. m_selection is the entry chosen last.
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
#include "core/inobject.h"
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "frontend/felist.h"
#include "frontend/helpbar.h"
#include "core/textbank.h"
#include "cg1/wstring.h"
#include "frontend/menudesc.h"
#include "frontend/voptionsselect.h"
#include "core/conv.h"

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory: do not rename.
const float krIconSpan = krTilePixels * 7.0f;                           // 0x0056C258 112
const float krHalfIconSizeX = krIconSpan * 0.5f;                        // 0x0056C234 56

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants232(float r) { return r * krPopupWidth; }

template <class T> static inline T &At(void *base, int offset) { return *(T *)((char *)base + offset); }

extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_singleHelp IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C

struct CPickView
{
    void      *vptr;                    // +0x00
    int        m_selection;             // +0x04
    CFeListPos m_list;                  // +0x08
    CMenuItem  m_item0;                 // +0x0C
    CMenuItem  m_item1;                 // +0x14
};

// FUNCTION: 0x00085440
// Becomes the current screen and builds the menu. Called by CB3MyBurnoutTrainingState::OnMessage (0x69B35).
// ONLY-MATCHING: the count set through a pointer of its own, the width copied as an int.
bool CB3MyBurnoutTrainingPage::Activate()
{
    CPickView *v = (CPickView *)this;
    SetCurrentScreen(this);
    v->m_list.pos = (unsigned short)v->m_selection;
    unsigned short *count = (unsigned short *)&v->m_list.count;
    *count = 2;
    CMenuItem *items = &v->m_item0;
    items->text = g_textBank->strings[2434];      // +0x2608
    items->enabled = false;
    items->highlight = false;
    v->m_item1.text = g_textBank->strings[2435];      // +0x260C
    int widthBits = *(int *)&krMenuTotalWidth;
    v->m_item1.enabled = false;
    v->m_item1.highlight = false;
    g_widgetMgr.m_vSelect.Setup(84.0f, 240.0f, 30.0f, 40.0f, &v->m_list, items, false, *(float *)&widthBits, false);
    g_widgetMgr.m_heading.SetText(0xe, g_textBank->strings[220]);     // +0x370
    g_widgetMgr.m_background.Open(0);
    g_widgetMgr.m_prompts.Prepare(0x105, 3);
    g_widgetMgr.m_promptBar.Refresh();
    const unsigned short *help = g_textBank->strings[225];    // +0x384
    g_singleHelp.list.pos = 0;
    g_singleHelp.text = help;
    g_singleHelp.list.count = 1;
    g_widgetMgr.m_helpBar.SetHelp(&g_singleHelp, krPopupTop, &g_singleHelp.list, 0);
    return true;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
// ==== end of data ====

enum { MENU_UP = 2, MENU_DOWN = 3, MENU_ACCEPT = 4, MENU_BACK = 6 };

// FUNCTION: 0x00085590
// Idle input of the pick list: accept stores the highlighted entry, back leaves, up/down move.
void CB3MyBurnoutTrainingPage::Update()
{
    if (g_feFade.m_phase != 5)
        return;
    CPad *pad = &g_game.input.pads[g_game.input.padOfPlayer[0]];
    if (pad->menu.rep[MENU_ACCEPT].pressed) {
        m_selection = At<CFeListPos>(this, 8).pos;
        g_feFade.m_pad = g_game.input.m_b38;
        g_feFade.m_result = 1;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 3;
        PlayFeStartSound();
        return;
    }
    if (pad->menu.rep[MENU_BACK].pressed) {
        g_feFade.m_result = 3;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 4;
        PlayFeBackSound();
        return;
    }
    if (pad->menu.rep[MENU_UP].pressed) {
        unsigned short p = At<CFeListPos>(this, 8).pos;
        if (p) {
            At<CFeListPos>(this, 8).pos = p - 1;
            return;
        }
    }
    if (pad->menu.rep[MENU_DOWN].pressed)
        At<CFeListPos>(this, 8).Next();
}
