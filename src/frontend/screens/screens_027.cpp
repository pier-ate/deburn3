// Front-end screens (config/tu_split.csv tu 236, 0x89950-0x89FE0: headers H1 H2 H3 H5 H4 H6).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/p23_fe.h"
#include "core/textbank.h"
#include "core/conv.h"
#include "vehicle/netsnapshot.h"

// FUNCTION: 0x00089950 ?ChoiceViewShow@@YG_NPAUCChoiceView@@H@Z
// CChoiceView::Show: this=ESI, mode on the stack. Becomes the current screen and shows the icon row;
// remembers the mode (a non-zero mode keeps the second choice).
bool __stdcall ChoiceViewShow(CChoiceView *self, int mode)
{
    CONV_STACK(mode);
    CChoiceViewFull *view = (CChoiceViewFull *)self;
    if (g_feCurrentScreen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFlag_55927D = false;
    }
    g_feCurrentScreen = self;
    g_feFlag_55927F = false;
    g_feScreenTimer = 0.0f;
    g_feScreenPhase = 2;
    int id = 0x88;
    g_widgetMgr.m_w6ED0.Setup(g_fe_404690, 1, &id, g_fe_404670, g_fe_404678, g_fe_404680, g_fe_4A2E10, g_fe_4046A0);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x105, 0, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    view->m_64 = mode;
    if (mode == 0)
        view->m_68 = mode;
    Func_89C70(self);
    return true;
}

// FUNCTION: 0x00089dc0 ?Func_89DC0@C_vt_003ABE0C@@QAE_N_N@Z (NONMATCHING the screen pointer lives in EDI (the game: ESI, reloaded after the 0xD4700 call, `this` of Start/Update) and a few scratch registers (layer in ECX/EDX swapped) follow from that; frame, call order and store order match; tried: dead CVec4 for `and esp,-16`, escaped globals for the store order, member vs __stdcall free function)
// Makes the screen current and opens the front-end fader in mode 8 (C_vt_003AB4F0::Open expanded),
// with the help line when `flag` is set.
bool C_vt_003ABE0C::Func_89DC0(bool flag)
{
    CONV_STACK_THIS();
    CVec4 dead;
    C_vt_003ABE0C *screen = this;
    CScreenView0C *view = (CScreenView0C *)screen;
    view->m_08 = flag;
    if (g_feCurrentScreen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFlag_55927D = false;
    }
    C_vt_003AB4F0 &fader = g_widgetMgr.m_w0000;
    int layer = fader.m_layer;
    fader.m_64 = g_feFlag_55927D;
    g_feScreenTimer = 0.0f;
    g_feCurrentScreen = screen;
    g_feFlag_55927F = false;
    g_feScreenPhase = 0;
    fader.m_active = true;
    fader.m_0B = false;
    fader.m_style = 8;
    fader.m_fade = -1.0f;
    fader.m_fadeTime = -1.0f;
    fader.m_68 = false;
    g_feHeapLayers[layer + 2].mode = 16;
    g_feHeapLayers[layer + 1].mode = 8;
    if (fader.m_64) {
        fader.Start(0);
        fader.Update();
    }
    g_widgetMgr.m_w0D80.Func_D4700(0x10, 0, 3);
    if (view->m_08) {
        g_widgetMgr.m_w0A7C.Refresh();
        g_widgetMgr.m_w0D08.Func_C9F50();
    }
    view->m_04 = 0;
    g_widgetMgr.m_w5B3C.Func_D5DD0();
    return true;
}

// FUNCTION: 0x00089ee0
// While idle: accept leaves; otherwise (with the flag set) shows the session's current text line
// whenever it changes.
void C_vt_003ABE0C::Slot0()
{
    CScreenView0C *view = (CScreenView0C *)this;
    if (g_feScreenPhase == 5) {
        if (g_race.input.MenuAccept(0)) {
            BeginScreenExit(false);
        } else if (view->m_08) {
            ISessionText *obj = *(ISessionText **)((char *)g_session + 0x1B8);
            const unsigned short *text = obj->Text();
            if (view->m_04 != text) {
                view->m_04 = text;
                g_widgetMgr.m_w0D08.SetText(text, 1, 0, 140.0f);
            }
        }
    }
}
