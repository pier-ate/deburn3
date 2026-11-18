// Front-end screens (config/tu_split.csv tu 236, 0x89950-0x89FE0: headers H1 H2 H3 H5 H4 H6).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/rdataconst.h"
#include "core/hconst/h6.h"
#include "frontend/p23_fe.h"
#include "core/textbank.h"
#include "core/conv.h"
#include "vehicle/netsnapshot.h"
#include "frontend/fescreen.h"
#include "frontend/online/screens_C_vt_003ABF34.h"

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
    g_widgetMgr.m_w0D80.Func_D4700(0x105, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    view->m_64 = mode;
    if (mode == 0)
        view->m_68 = mode;
    Func_89C70(self);
    return true;
}

// The choice screen's fields as Slot0 uses them (C_vt_003ABF7C, g_screenMgr+0x3294).
struct CChoiceSlotView
{
    void          *vptr;                // +0x00
    int            m_04;                // +0x04 the first choice (0..2)
    int            m_08;                // +0x08 the second choice (0..2)
    unsigned short m_0c;                // +0x0C the highlighted row
    unsigned short m_0e;                // +0x0E the row count
    char           pad10[0x64 - 0x10];
    int            m_64;                // +0x64 which page is shown (0 = first choice, 1 = second)
    int            m_68;                // +0x68 the highlighted row to show
    int            m_6c;                // +0x6C
};
typedef char CheckSize_CChoiceSlotView[sizeof(CChoiceSlotView) == 0x70 ? 1 : -1];

// CFeListPos::Prev (0xCBDA0) inlined.
static inline bool ChoiceListPrev(CFeListPos *l)
{
    if (l->pos == 0)
        return false;
    l->pos--;
    return true;
}

// CFeListPos::Next (0xCBDC0) inlined.
static inline bool ChoiceListNext(CFeListPos *l)
{
    if (l->pos + 1 >= l->count)
        return false;
    l->pos++;
    return true;
}

// FUNCTION: 0x00089a20 ?Slot0@C_vt_003ABF7C@@UAEXXZ
// Choice screen update: accept confirms the highlighted row (page 0 stores the first choice and moves
// to page 1, page 1 stores the second and leaves), up/down move the highlight, back returns to page 0
// or leaves.
// (f3c: the up and down moves share ONE `m_68 = m_0c; return` tail behind `up && Prev() || down && Next()`;
// the compiler duplicates the tail per arm, and only then forwards the stored row into the reload, which
// puts `movzx edx, dx` after the store. With one tail per arm the down move's movzx came before the store
// in a fresh register (7, worked by esc324/esc573 as a regalloc tie).)
void C_vt_003ABF7C::Slot0()
{
    CChoiceSlotView *view = (CChoiceSlotView *)this;
    if (g_feScreenPhase == 5) {
        COnlinePlayerInput *pad = &g_onlinePlayers[g_onlineActivePlayer];
        if (P23Raw<short>(pad, 0x40)) {
            view->m_68 = view->m_0c;
            switch (view->m_64) {
            case 1:
                switch (view->m_0c) {
                case 0:
                    view->m_08 = 0;
                    break;
                case 1:
                    view->m_08 = 1;
                    break;
                case 2:
                    view->m_08 = 2;
                    break;
                }
                g_fe_557A6C = g_game.input.m_b38;
                g_fe_557A68 = 0;
                g_feFlag_55927F = false;
                g_feScreenTimer = g_fe_557838;
                g_feScreenPhase = 3;
                PlayFeStartSound();
                break;
            case 0:
                switch (view->m_0c) {
                case 0:
                    view->m_04 = 0;
                    break;
                case 1:
                    view->m_04 = 1;
                    break;
                case 2:
                    view->m_04 = 2;
                    break;
                }
                view->m_68 = 0;
                view->m_6c = view->m_04;
                view->m_64 = 1;
                Func_89C70((CChoiceView *)this);
                break;
            }
        } else {
            CFeListPos *list = (CFeListPos *)&view->m_0c;
            if ((P23Raw<short>(pad, 0x28) && ChoiceListPrev(list))
                || (P23Raw<short>(pad, 0x34) && ChoiceListNext(list))) {
                view->m_68 = view->m_0c;
                return;
            }
            if (!P23Raw<short>(pad, 0x58))
                return;
            switch (view->m_64) {
            case 1:
                switch (view->m_6c) {
                case 2:
                    view->m_64 = 0;
                    view->m_68 = 2;
                    break;
                case 1:
                    view->m_64 = 0;
                    view->m_68 = 1;
                    break;
                case 0:
                    view->m_68 = 0;
                default:
                    view->m_64 = 0;
                    break;
                }
                Func_89C70((CChoiceView *)this);
                break;
            case 0:
                g_fe_557A68 = 3;
                g_feFlag_55927F = false;
                g_feScreenTimer = g_fe_557838;
                g_feScreenPhase = 4;
                PlayFeBackSound();
                break;
            }
        }
    }
}

// The choice screen's fields as the layout reads them (list at +0x0C, the three icon-row items at +0x10).
struct CChoiceLayoutView
{
    void      *vptr;                    // +0x00
    int        m_04;                    // +0x04
    int        m_08;                    // +0x08
    CFeListPos m_list;                  // +0x0C highlighted row / row count
    CMenuItem  m_items[3];              // +0x10
    char       pad28[0x64 - 0x28];
    int        m_64;                    // +0x64 which page is shown
    int        m_68;                    // +0x68 the highlighted row
    int        m_6c;                    // +0x6C
};
typedef char CheckSize_CChoiceLayoutView[sizeof(CChoiceLayoutView) == 0x70 ? 1 : -1];

// FUNCTION: 0x00089c70
// Lays the choice screen out (this=EAX): fills the three item texts for the shown page, builds the vertical
// menu and sets the title, or leaves the new title id for the title widget when it is still up.
// (A real function: Slot0 0x89A20 tail-jumps to it at 0x89B34/0x89B48/0x89B5D and ChoiceViewShow calls it;
// tools/falsestarts.py had folded it into Slot0.)
void Func_89C70(CChoiceView *self)
{
    CChoiceLayoutView *view = (CChoiceLayoutView *)self;
    if (g_widgetMgr.m_w0AC4.m_active)
        g_widgetMgr.m_w0AC4.Func_F1DB0();
    CFeListPos *list = &view->m_list;
    list->pos = (short)view->m_68;
    list->count = 3;
    switch (view->m_64) {
    case 0:
        view->m_items[0].text = g_textBank->strings[0xCB];
        view->m_items[0].enabled = false;
        view->m_items[0].highlight = false;
        view->m_items[1].text = g_textBank->strings[0x150];
        view->m_items[1].enabled = false;
        view->m_items[1].highlight = false;
        view->m_items[2].text = g_textBank->strings[0x14D];
        view->m_items[2].enabled = false;
        view->m_items[2].highlight = false;
        break;
    case 1:
        view->m_items[0].text = g_textBank->strings[0x17B];
        view->m_items[0].enabled = false;
        view->m_items[0].highlight = false;
        view->m_items[1].text = g_textBank->strings[0x17C];
        view->m_items[1].enabled = false;
        view->m_items[1].highlight = false;
        view->m_items[2].text = g_textBank->strings[0xC57];
        view->m_items[2].enabled = false;
        view->m_items[2].highlight = false;
        break;
    }
    g_widgetMgr.m_w0AC4.Setup(84.0f, 240.0f, 30.0f, 40.0f, list, view->m_items, false, kScreenWidth, false);

    int title = 0x283;
    if (view->m_64 == 1) {
        switch (view->m_6c) {
        case 0:
            title = 0xC9E;
            break;
        case 1:
            title = 0x290;
            break;
        case 2:
            title = 0x29D;
            break;
        }
    }
    if (g_widgetMgr.m_w0A98.m_active)
        g_widgetMgr.m_w0A98.Raw<unsigned short>(0x24) = (unsigned short)title;
    else
        g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[title]);
}

// Func_89DC0's fader block's dead 16-byte object (the `and esp,-16` frame) in a call-free inline helper, not the
// body's own scope: in the body it limits the callees below (R11) and Func_D5DD0's EBX `this` went to the stack.
static __forceinline void FeFaderAlign89DC0()
{
    CONV_ALIGN16_OBJ();
}

// FUNCTION: 0x00089dc0 ?Func_89DC0@C_vt_003ABE0C@@QAE_N_N@Z (NONMATCHING esc585: still 21; the align helper moved above
// this annotation (tryfn --variants replaces up to the first closing brace); `this` cast again after D4700 (21), a
// second view local there (21), m_04 stored after the if through `this` (28: ours then splits view into ECX at entry,
// EDI from the global store and a reload before the m_04 store, the game holds ESI from entry to the global store
// and reloads once after D4700), m_08/global store through `this` (21); permuter --gen mix 600 s 21 -> 20 only by
// adding a g_feCurrentScreen test around D5DD0 (behaviour change, rejected); esc328 24 -> 21: the dead CVec4 moved from the body into a call-free inline helper (R11) and Func_D5DD0's stand-in in the P23_D5DD0_EBX form now takes this in EBX directly as the game; left: the game keeps `view` in ESI and re-reads it from [ebp+8] after D4700, ours keeps it in EDI; m_04 store after the if with D5DD0 in EBX: 28 (still worse); esc304: Func_D5DD0's stand-in with the game's body shape (P23_D5DD0_SHAPE: member stores, three Allocs, an escaped CVec2) takes this in a register like the game, 24 -> 22, but ESI where the game has EBX; giving the stand-in ESI/EDI-param calls (the game's SetupFontText/SetImage) moves it to EDI and then the stack; with this in a register the m_04 store after the if (the game's place) scores 29: the game keeps `view` in ESI and reloads it after Start/Update, which needs D5DD0's this in EBX first; esc257: ddc's `view->m_04 = 0` before the help-line test (the game stores it after the two calls; sunk by the compiler) 31 -> 24 (ddc 22): this now in EDI loaded once, the game ESI and reloaded after D4700. Before: the screen pointer lives in EDI (the game: ESI, reloaded after the 0xD4700 call, `this` of Start/Update) and a few scratch registers (layer in ECX/EDX swapped) follow from that; frame, call order and store order match; tried: dead CVec4 for `and esp,-16`, escaped globals for the store order, member vs __stdcall free function, no `screen` copy local (same 43), no dead CVec4 (58: frame not aligned, this in EBP), `layer+1+1` index; suspect: live-range split of the stack `this` around the Start/Update ESI calls, maybe SetCurrentScreen inline + phase=0 / an inlined fader Open helper (untested); esc113: fader lo/hi reads through the global at the top (esc112 rule) fix the fader block, 43 -> 31; what is left is the `this` register (ESI in the game, EDI reloaded in ours))
// f7d (21, unchanged): CONV_STACK_THIS is not what puts `this` on the stack here (without it: same code for the
// m_04-after-the-if forms, 28; 48 for the current form), the driver's constant `this` push does. With m_04 after the if
// (the game's place) VC reloads `this` from [ebp+8] as the game does, but picks ECX at entry, EDI from the global
// store (clobbered by Refresh's EDI, so reloaded before the m_04 store) where the game holds ESI from entry across
// Reset and reloads once after D4700 (ESI is Start's `this`): a register choice, ESI vs EDI. Forms tried on top of
// it: `this` cast at each use, a view local only after D4700, a second local `again` after D4700: all 28.
// Makes the screen current and opens the front-end fader in mode 8 (CB3BackgroundComponent::Open expanded),
// with the help line when `flag` is set.
bool C_vt_003ABE0C::Func_89DC0(bool flag)
{
    CONV_STACK_THIS();
    FeFaderAlign89DC0();
    CScreenView0C *view = (CScreenView0C *)this;
    view->m_08 = flag;
    if (g_feCurrentScreen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFlag_55927D = false;
    }
    CB3BackgroundComponent &fader = g_widgetMgr.m_w0000;
    int lo = g_widgetMgr.m_w0000.m_layer + 1;
    int hi = g_widgetMgr.m_w0000.m_layer + 2;
    fader.m_64 = g_feFlag_55927D;
    g_feScreenTimer = 0.0f;
    g_feCurrentScreen = view;
    g_feFlag_55927F = false;
    g_feScreenPhase = 0;
    fader.m_active = true;
    fader.m_0B = false;
    fader.m_style = 8;
    fader.m_fade = -1.0f;
    fader.m_fadeTime = -1.0f;
    fader.m_68 = false;
    g_feTexDict.m_layers[hi].mode = 16;
    g_feTexDict.m_layers[lo].mode = 8;
    if (fader.m_64) {
        fader.Start(0);
        fader.Update();
    }
    g_widgetMgr.m_w0D80.Func_D4700(0x10, 3);
    view->m_04 = 0;
    if (view->m_08) {
        g_widgetMgr.m_w0A7C.Refresh();
        g_widgetMgr.m_w0D08.Func_C9F50();
    }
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
        if (g_game.input.MenuAccept(0)) {
            BeginScreenExit(false);
        } else if (view->m_08) {
            ISessionText *obj = *(ISessionText **)((char *)g_session + 0x1B8);
            const unsigned short *text = obj->Text();
            if (view->m_04 != text) {
                view->m_04 = text;
                g_widgetMgr.m_w0D08.SetText(text, 1, 0, g_k395D54);
            }
        }
    }
}
