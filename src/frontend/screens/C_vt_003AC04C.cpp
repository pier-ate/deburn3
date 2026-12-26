// Front-end screen C_vt_003AC04C (g_screenMgr+0x2210?), a two-item options menu (config/tu_split.csv tu 228,
// 0x84E20-0x85170: headers H1 H2 H3 H5 H4 H6). Func_84E20 is its activation (this in EAX), Slot0 (0x84F90)
// the idle input. The range's tail (0x85170) belongs to the next screen.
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

// The file's own constants, in the game's order: the tables and texts further down, or none (row 230 of config/xcu/header_profiles.csv).

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants230(float r) { return r * krPopupWidth; }
#include "core/inobject.h"
#include "frontend/fescreen.h"
#include "frontend/flow.h"
#include "frontend/widgetmgr.h"
#include "frontend/menudesc.h"
#include "frontend/felist.h"
#include "frontend/C_vt_003AB4C8.h"
#include "net/netsession_min.h"
#include "game/savegame.h"
#include "core/textbank.h"

extern float g_fe_572104[];             // 0x00572104 the scale per item type
#define g_hudShowIcon IN_OBJECT(g_game, 0x703c, bool *)  // 0x004AE1DC
extern int   g_fe_3EAFE4[];             // 0x003EAFE4 the item records of the first menu
extern int   g_fe_3EAFEC[];             // 0x003EAFEC and of the second

enum { MENU_LEFT = 0, MENU_RIGHT = 1, MENU_UP = 2, MENU_DOWN = 3, MENU_SELECT = 4, MENU_BACK = 6 };

// This screen's members: the cursor/count pair and two menu descriptions.
struct CMenuScreenView
{
    void       *vptr;                   // +0x00
    union {
        CFeListPos  m_list;             // +0x04 cursor and item count
        SMenuHeader m_header;           // (also the header the widget takes)
    };
    SMenuBody   m_body0;                // +0x08
    SMenuBody   m_body1;                // +0x1C
};

// FUNCTION: 0x00084e20
// Activation (this in EAX): lays out the two menus and sets the first two items from the options.
// esc78: the cursor pair is written through a CFeListPos pointer; `v->m_list.pos/count` let the scheduler
// put the +6 store (the constant 2 already in EDX) first.
bool C_vt_003AC04C::Func_84E20()
{
    CMenuScreenView *v = (CMenuScreenView *)this;
    SetCurrentScreen(this);
    CFeListPos *l = &v->m_list;
    l->pos = 0;
    l->count = 2;
    SMenuBody *body = &v->m_body0;
    body->title = g_textBank->strings[2430];        // +0x25F8
    body->items = g_fe_3EAFE4;
    body->style = 2;
    body->kind = 4;
    body->m_0e = 0;
    body->m_10 = 0;
    body->m_04 = 0;
    v->m_body1.title = g_textBank->strings[2431];   // +0x25FC
    v->m_body1.items = g_fe_3EAFEC;
    v->m_body1.style = 2;
    v->m_body1.kind = 4;
    v->m_body1.m_0e = 0;
    v->m_body1.m_10 = 0;
    v->m_body1.m_04 = 0;
    g_widgetMgr.m_w0B9C.Func_EF170(&v->m_header, 240.0f, body);
    unsigned char type = g_widgetMgr.m_w0B9C.Items()[0].type;
    if (type != 0 && type != 6)
        g_widgetMgr.m_w0B9C.SetItem(0, (int)((char *)&g_options)[0x3B], g_fe_572104[type]);
    type = g_widgetMgr.m_w0B9C.Items()[1].type;
    if (type != 0 && type != 6)
        g_widgetMgr.m_w0B9C.SetItem(1, (int)(*(char *)&g_hudShowIcon != 0), g_fe_572104[type]);
    g_widgetMgr.m_w0A98.SetText(0xe, g_textBank->strings[2429]);    // +0x25F4
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x10a, 0xf);
    g_widgetMgr.m_w0A7C.Refresh();
    return true;
}

// FUNCTION: 0x00084f90
// (esc599 26 -> MATCH: the accept arm writes g_feFade.m_result before g_feFade.m_pad, BeginScreenExit's order;
// esc259 140 -> 26: ddc's body, nested ifs per pad test, the back-sound body written out in the back arm)
// Idle input: up/down move the cursor, left/right flip the option under it, accept and back leave.
void C_vt_003AC04C::Slot0()
{
    if (g_feFade.m_phase != 5) {
        return;
    }
    CMenuScreenView *v = (CMenuScreenView *) this;
    CPad *pad = &g_game.input.pads[g_game.input.padOfPlayer[0]];
    if ((pad->menu.rep[MENU_UP]).pressed) {
        if (v->m_list.pos) {
            v->m_list.pos--;
            return;
        }
    }
    if ((pad->menu.rep[MENU_DOWN]).pressed) {
        if (v->m_list.pos + 1 < v->m_list.count) {
            v->m_list.pos++;
            return;
        }
    }
    if (!pad->menu.rep[MENU_LEFT].pressed) {
        if (!pad->menu.rep[MENU_RIGHT].pressed) {
            if (pad->menu.rep[MENU_SELECT].pressed) {
                // esc599: 557A68 before 557A6C in source (BeginScreenExit's order); the scheduler still
                // stores 557A6C first, but the m_b38 value now takes ECX like the game (A3 mov [abs],eax
                // was one byte short)
                g_feFade.m_result = 1;
                g_feFade.m_pad = g_game.input.m_b38;
                g_feFade.m_startFlag = false;
                g_feFade.m_timer = g_feFadeDuration;
                g_feFade.m_phase = 4;
                PlayFeBackSound();
                return;
            } else if (pad->menu.rep[MENU_BACK].pressed) {
                g_menuFlow.Notify(0x4A, 0);
                g_feFade.m_result = 3;
                g_feFade.m_startFlag = false;
                g_feFade.m_timer = g_feFadeDuration;
                g_feFade.m_phase = 4;
                if (g_sfx.m_backStarted) {
                    return;
                }
                g_sfx.m_backStarted = true;
                if (g_sfx.m_enabled) {
                    g_sfx.Play(g_sfx.m_channelA, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
                } else {
                    g_sfx.Play(g_sfx.m_channelB, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
                }
                return;
            }
            return;
        }
    }
    switch (v->m_list.pos) {
    case 0 :
        {
            char &flag = ((char *) & g_options)[0x3B];
            flag = (1 != flag);
            g_widgetMgr.m_w0B9C.SetItemOn(v->m_list.pos, (int)flag);
            break;
        }
    case 1 :
        g_hudShowIcon = !g_hudShowIcon;
        g_widgetMgr.m_w0B9C.SetItemOn(v->m_list.pos, (int)(*(char *)&g_hudShowIcon != 0));
        break;
    }
    g_sfx.Func_141400();
    CState *cur = g_menuFlow.m_current;
    if (cur) {
        cur->OnMessage(5, g_menuFlow.m_context, 0x4B, 0);
    }
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
int g_fe_3EAFE4[2] = { 395, 394 };                       // 0x003EAFE4
int g_fe_3EAFEC[2] = { 2433, 2432 };                     // 0x003EAFEC
// ==== end of data ====
