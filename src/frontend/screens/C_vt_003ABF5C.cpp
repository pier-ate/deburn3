// Front-end screen C_vt_003ABF5C (config/tu_split.csv tu 220, 0x80DE0-0x81090, .CRT$XCU segment 209:
// headers H1 H2 H3 H5 H4 H6). Not yet decompiled here: Slot0/Slot1 (0x80DE0...).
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

// The file's own constants, in the game's order: the tables and texts further down, or none (row 222 of config/xcu/header_profiles.csv).

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants222(float r) { return r * krPopupWidth; }
#include "core/inobject.h"
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/felobby.h"
#include "frontend/C_vt_003AB4C0.h"
#include "camera/cartables.h"
#include "core/textbank.h"
#include "core/conv.h"
#include "frontend/C_vt_003AB4E0.h"
#include "frontend/C_vt_003AB4E8.h"
#include "frontend/fecommon.h"
#include "frontend/fescreen.h"
#include "audio/sfxplayer.h"
#include "game/raceobj.h"

extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_fe_46889C IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C


// This screen's +0x10 member (the private m_data of C_vt_003ABF5C starts at +4).
// MERGE ITEM: name it in the class (bool m_shown).
static inline bool &Shown(C_vt_003ABF5C *s) { return *(bool *)((char *)s + 0x10); }

// FUNCTION: 0x00080de0
// The car-pick screen's update: back leaves, the pad moves the selection (step / page) and the
// selected car (when its slot is usable) goes to the car-stats widget.
void C_vt_003ABF5C::Slot0()
{
    if (g_feFade.m_phase != 5)
        return;
    if (g_game.input.MenuBack(0)) {
        g_feFade.m_result = 3;
        g_feFade.m_phase = 3;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        PlayFeStartSound();
        return;
    }
    if (*(int *)((char *)this + 4) <= 0)
        return;
    Func_80FF0();
    int sel = -1;
    if (g_game.input.MenuUp(0) && g_feLobby.m_state == 0 && g_feLobby.m_selected > 0) {
        ((CB3CarouselComponent *)&g_feLobby)->BeginStepBack();
        sel = g_feLobby.m_selected;
        g_sfx.Func_141400();
    }
    if (g_game.input.MenuDown(0) && ((CB3CarouselComponent *)&g_feLobby)->CanStepForward()) {
        ((CB3CarouselComponent *)&g_feLobby)->BeginStepForward();
        sel = g_feLobby.m_selected;
        g_sfx.Func_141400();
    }
    if (g_game.input.MenuLeft(0) && ((CB3CarouselComponent *)&g_feLobby)->CanPageBack()) {
        ((CB3CarouselComponent *)&g_feLobby)->BeginPageBack();
        sel = g_feLobby.m_selected;
        g_sfx.Func_141400();
    }
    if (g_game.input.MenuRight(0) && ((CB3CarouselComponent *)&g_feLobby)->CanPageForward()) {
        ((CB3CarouselComponent *)&g_feLobby)->BeginPageForward();
        sel = g_feLobby.m_selected;
        g_sfx.Func_141400();
    }
    if (sel < 0)
        return;
    unsigned __int64 car = g_feLobby.SlotCar(sel);
    if (car != 0 && ((CB3CarouselComponent *)&g_feLobby)->EntryFlag(sel))
        g_widgetMgr.m_w60C0.SetSelection(car, g_feLobby.SlotIndex(sel));
    else
        g_widgetMgr.m_w60C0.SetSelection(0, 0);
}

// FUNCTION: 0x00080ff0
// While the lobby is idle, shows the selected car's name as the help text (once per change).
void C_vt_003ABF5C::Func_80FF0()
{
    if (g_feLobby.m_state != 0) {
        Shown(this) = true;
        return;
    }
    if (Shown(this)) {
        g_widgetMgr.m_w0D08.Release();
        int car = FindCarIndex(g_feLobby.SlotCar(g_feLobby.m_selected));
        int textId = car > -1 ? g_carNameIds[car] : 0x4EA;
        g_fe_46889C.text = g_textBank->strings[textId];
        g_fe_46889C.list.pos = 0;
        g_fe_46889C.list.count = 1;
        g_widgetMgr.m_w0D08.SetHelp(&g_fe_46889C, krPopupTop, &g_fe_46889C.list, 0);
        Shown(this) = false;
    }
}
