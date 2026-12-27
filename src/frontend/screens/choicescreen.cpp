// Two front-end screens: a two-page choice of three entries each (CB3RecordsSelectPage, g_screenMgr+0x3294) and a plain screen
// with the game mode's text line (CB3ReplayPage).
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

// The file's own constants, in the game's order: the one picture of the choice screen.
#include "core/vec2.h"
#include "core/vec4init.h"
const CVec2 kPicturePosition(450.0f, 215.0f);                           // 0x00404670
const CVec2 kPicturePivot(0.5f, 0.5f);                                  // 0x00404678
const CVec2 kPictureSize(240.0f, 272.0f);                               // 0x00404680
const CVec4F kPictureColour(1.0f, 1.0f, 1.0f, 1.0f);                    // 0x00404690
const CVec2 kPictureOffset(0.0f, 0.0f);                                 // 0x004A2E10
const CVec2 kPictureScale(1.0f, 1.0f);                                  // 0x004046A0

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants238(float r) { return r * krPopupWidth; }
#include "core/rdataconst.h"
#include "frontend/screenviews.h"
#include "core/textbank.h"
#include "core/conv.h"
#include "vehicle/netsnapshot.h"
#include "frontend/fescreen.h"
#include "frontend/online/lobbypage.h"

// FUNCTION: 0x00089950 ?ChoiceViewShow@@YG_NPAUCChoiceView@@H@Z
// Becomes the current screen and shows its picture; `mode` is the page to open with (page 0 starts with
// the first row highlighted).
bool __stdcall ChoiceViewShow(CChoiceView *self, int mode)
{
    CONV_STACK(mode);       // ONLY-MATCHING
    CChoiceViewFull *view = (CChoiceViewFull *)self;
    if (g_feFade.m_screen == &g_screenMgr.m_loadingScreen) {
        g_feFade.Reset();
        g_feFade.m_loading = false;
    }
    g_feFade.m_screen = self;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = 2;
    int id = 0x88;
    g_widgetMgr.m_imageRow.Setup(&kPictureColour.x, 1, &id, &kPicturePosition.x, &kPicturePivot.x, &kPictureSize.x, &kPictureOffset.x, &kPictureScale.x);
    g_widgetMgr.m_background.Open(0);
    g_widgetMgr.m_prompts.Prepare(0x105, 3);
    g_widgetMgr.m_promptBar.Refresh();
    view->m_page = mode;
    if (mode == 0)
        view->m_openRow = mode;
    LayoutChoicePage(self);
    return true;
}

// The choice screen's fields as Update uses them (CB3RecordsSelectPage, g_screenMgr+0x3294).
struct CChoiceSlotView
{
    void          *vptr;                // +0x00
    int            m_choiceA;                // +0x04 the first choice (0..2)
    int            m_choiceB;                // +0x08 the second choice (0..2)
    unsigned short m_listPos;                // +0x0C the highlighted row
    unsigned short m_listCount;                // +0x0E the row count
    char           pad10[0x64 - 0x10];
    int            m_page;                // +0x64 which page is shown (0 = first choice, 1 = second)
    int            m_openRow;                // +0x68 the highlighted row to show
    int            m_firstChoice;                // +0x6C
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

// FUNCTION: 0x00089a20 ?Update@CB3RecordsSelectPage@@UAEXXZ
// Choice screen update: accept confirms the highlighted row (page 0 stores the first choice and moves
// to page 1, page 1 stores the second and leaves), up/down move the highlight, back returns to page 0
// or leaves. The up and down moves must share one `if`.
void CB3RecordsSelectPage::Update()
{
    CChoiceSlotView *view = (CChoiceSlotView *)this;
    if (g_feFade.m_phase == 5) {
        COnlinePlayerInput *pad = &g_onlinePlayers[g_onlineActivePlayer];
        if (P23Raw<short>(pad, 0x40)) {
            view->m_openRow = view->m_listPos;
            switch (view->m_page) {
            case 1:
                switch (view->m_listPos) {
                case 0:
                    view->m_choiceB = 0;
                    break;
                case 1:
                    view->m_choiceB = 1;
                    break;
                case 2:
                    view->m_choiceB = 2;
                    break;
                }
                g_feFade.m_pad = g_game.input.m_b38;
                g_feFade.m_result = 0;
                g_feFade.m_startFlag = false;
                g_feFade.m_timer = g_feFadeDuration;
                g_feFade.m_phase = 3;
                PlayFeStartSound();
                break;
            case 0:
                switch (view->m_listPos) {
                case 0:
                    view->m_choiceA = 0;
                    break;
                case 1:
                    view->m_choiceA = 1;
                    break;
                case 2:
                    view->m_choiceA = 2;
                    break;
                }
                view->m_openRow = 0;
                view->m_firstChoice = view->m_choiceA;
                view->m_page = 1;
                LayoutChoicePage((CChoiceView *)this);
                break;
            }
        } else {
            CFeListPos *list = (CFeListPos *)&view->m_listPos;
            if ((P23Raw<short>(pad, 0x28) && ChoiceListPrev(list))
                || (P23Raw<short>(pad, 0x34) && ChoiceListNext(list))) {
                view->m_openRow = view->m_listPos;
                return;
            }
            if (!P23Raw<short>(pad, 0x58))
                return;
            switch (view->m_page) {
            case 1:
                switch (view->m_firstChoice) {
                case 2:
                    view->m_page = 0;
                    view->m_openRow = 2;
                    break;
                case 1:
                    view->m_page = 0;
                    view->m_openRow = 1;
                    break;
                case 0:
                    view->m_openRow = 0;
                default:
                    view->m_page = 0;
                    break;
                }
                LayoutChoicePage((CChoiceView *)this);
                break;
            case 0:
                g_feFade.m_result = 3;
                g_feFade.m_startFlag = false;
                g_feFade.m_timer = g_feFadeDuration;
                g_feFade.m_phase = 4;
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
    int        m_choiceA;                    // +0x04
    int        m_choiceB;                    // +0x08
    CFeListPos m_list;                  // +0x0C highlighted row / row count
    CMenuItem  m_items[3];              // +0x10
    char       pad28[0x64 - 0x28];
    int        m_page;                    // +0x64 which page is shown
    int        m_openRow;                    // +0x68 the highlighted row
    int        m_firstChoice;                    // +0x6C
};
typedef char CheckSize_CChoiceLayoutView[sizeof(CChoiceLayoutView) == 0x70 ? 1 : -1];

// FUNCTION: 0x00089c70
// Lays the choice screen out: fills the three item texts for the shown page, builds the vertical
// menu and sets the title, or leaves the new title id for the title widget when it is still up.
// (Update 0x89A20 jumps to it at 0x89B34/0x89B48/0x89B5D.)
void LayoutChoicePage(CChoiceView *self)
{
    CChoiceLayoutView *view = (CChoiceLayoutView *)self;
    if (g_widgetMgr.m_vSelect.m_active)
        g_widgetMgr.m_vSelect.Func_F1DB0();
    CFeListPos *list = &view->m_list;
    list->pos = (short)view->m_openRow;
    list->count = 3;
    switch (view->m_page) {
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
    g_widgetMgr.m_vSelect.Setup(84.0f, 240.0f, 30.0f, 40.0f, list, view->m_items, false, krScreenWidth, false);

    int title = 0x283;
    if (view->m_page == 1) {
        switch (view->m_firstChoice) {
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
    if (g_widgetMgr.m_heading.m_active)
        g_widgetMgr.m_heading.Raw<unsigned short>(0x24) = (unsigned short)title;
    else
        g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[title]);
}

// ONLY-MATCHING: 16-aligns Prepare's stack. Must stay a helper: in the function itself it changes the registers
// Prepare takes its parameters in.
static __forceinline void FeFaderAlign89DC0()
{
    CONV_ALIGN16_OBJ();
}

// FUNCTION: 0x00089dc0 ?Prepare@CB3ReplayPage@@QAE_N_N@Z
// Makes the screen current and opens the front-end fader in mode 8 (CB3BackgroundComponent::Open expanded),
// with the help line when `flag` is set. The screen-state stores must come before the fader's, and the layers
// must be read from g_widgetMgr.m_background, not through `fader`.
bool CB3ReplayPage::Prepare(bool flag)
{
    CONV_STACK_THIS();      // ONLY-MATCHING
    FeFaderAlign89DC0();
    CScreenView0C *view = (CScreenView0C *)this;
    view->m_showText = flag;
    if (g_feFade.m_screen == &g_screenMgr.m_loadingScreen) {
        g_feFade.Reset();
        g_feFade.m_loading = false;
    }
    g_feFade.m_screen = this;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = 0;
    CB3BackgroundComponent &fader = g_widgetMgr.m_background;
    int lo = g_widgetMgr.m_background.m_layer + 1;
    int hi = g_widgetMgr.m_background.m_layer + 2;
    fader.m_loadingShown = g_feFade.m_loading;
    fader.m_active = true;
    fader.m_0B = false;
    fader.m_style = 8;
    fader.m_fade = -1.0f;
    fader.m_fadeTime = -1.0f;
    fader.m_68 = false;
    g_feFade.m_texDict.m_layers[hi].mode = 16;
    g_feFade.m_texDict.m_layers[lo].mode = 8;
    if (fader.m_loadingShown) {
        fader.Start(0);
        fader.Update();
    }
    g_widgetMgr.m_prompts.Prepare(0x10, 3);
    if (view->m_showText) {
        g_widgetMgr.m_promptBar.Refresh();
        g_widgetMgr.m_helpBar.Prepare();
    }
    view->m_shownText = 0;
    g_widgetMgr.m_replaySymbol.Prepare();
    return true;
}

// FUNCTION: 0x00089ee0
// While idle: accept leaves; otherwise (with the flag set) shows the session's current text line
// whenever it changes.
void CB3ReplayPage::Update()
{
    CScreenView0C *view = (CScreenView0C *)this;
    if (g_feFade.m_phase == 5) {
        if (g_game.input.MenuAccept(0)) {
            BeginScreenExit(false);
        } else if (view->m_showText) {
            ISessionText *obj = *(ISessionText **)((char *)g_session + 0x1B8);
            const unsigned short *text = obj->Text();
            if (view->m_shownText != text) {
                view->m_shownText = text;
                g_widgetMgr.m_helpBar.SetText(text, 1, 0, 140.0f);        // must be a plain number
            }
        }
    }
}
