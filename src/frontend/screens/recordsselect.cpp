// Two front-end screens: RECORDS (CB3RecordsSelectPage, g_screenMgr+0x3294), a choice in two pages, first racing, crash or team
// crash, then USA, Europe or Asia; and the screen over a replay (CB3ReplayPage), with the game mode's text line.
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
#include "vehicle/snapshotbuffer.h"
#include "frontend/fescreen.h"
#include "frontend/online/lobbypage.h"

// FUNCTION: 0x00089950 ?ShowRecordsSelect@@YG_NPAVCB3RecordsSelectPage@@H@Z
// Becomes the current screen and shows its picture; `mode` is the page to open with (PAGE_KIND starts with
// the first row highlighted).
bool __stdcall ShowRecordsSelect(CB3RecordsSelectPage *self, int mode)
{
    CONV_STACK(mode);       // ONLY-MATCHING
    CB3RecordsSelectPage *view = self;
    if (g_frontEndShared.m_screen == &g_screenMgr.m_loadingScreen) {
        g_frontEndShared.Reset();
        g_frontEndShared.m_loading = false;
    }
    g_frontEndShared.m_screen = self;
    g_frontEndShared.m_startFlag = false;
    g_frontEndShared.m_timer = 0.0f;
    g_frontEndShared.m_phase = CFrontEndShared::PHASE_FADE_IN;
    int icon = FEICON_GLOBE;
    g_widgetMgr.m_imageRow.Setup(&kPictureColour.x, 1, &icon, &kPicturePosition.x, &kPicturePivot.x, &kPictureSize.x, &kPictureOffset.x, &kPictureScale.x);
    g_widgetMgr.m_background.Open(CB3BackgroundComponent::STYLE_DARK_MOVIE);
    g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_SELECT | HINT_CHANGE, PADARROW_UP_DOWN);
    g_widgetMgr.m_promptBar.Refresh();
    view->m_page = mode;
    if (mode == CB3RecordsSelectPage::PAGE_KIND)
        view->m_openRow = mode;
    LayoutChoicePage(self);
    return true;
}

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
// Choice screen update: accept confirms the highlighted row (the kind of event, then the region, which leaves the screen),
// up/down move the highlight, back returns to the first page or leaves. The up and down moves must share one `if`.
void CB3RecordsSelectPage::Update()
{
    CB3RecordsSelectPage *view = this;
    if (g_frontEndShared.m_phase == CFrontEndShared::PHASE_SHOWN) {
        CPad *pad = &g_pads[g_padOfPlayer1];
        if (pad->menu.rep[kMenuAccept].pressed) {
            view->m_openRow = view->m_list.pos;
            switch (view->m_page) {
            case PAGE_REGION:
                switch (view->m_list.pos) {
                case ROW_USA:
                    view->m_choiceB = REGION_US;
                    break;
                case ROW_EUROPE:
                    view->m_choiceB = REGION_EU;
                    break;
                case ROW_ASIA:
                    view->m_choiceB = REGION_AS;
                    break;
                }
                g_frontEndShared.m_pad = g_game.input.acceptPad;
                g_frontEndShared.m_result = CFrontEndShared::RESULT_DONE_0;
                g_frontEndShared.m_startFlag = false;
                g_frontEndShared.m_timer = g_feFadeDuration;
                g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
                PlayFeStartSound();
                break;
            case PAGE_KIND:
                switch (view->m_list.pos) {
                case ROW_RACING:
                    view->m_choiceA = KIND_RACING;
                    break;
                case ROW_CRASH:
                    view->m_choiceA = KIND_CRASH;
                    break;
                case ROW_TEAM_CRUSH:
                    view->m_choiceA = KIND_TEAM_CRUSH;
                    break;
                }
                view->m_openRow = 0;
                view->m_firstChoice = view->m_choiceA;
                view->m_page = PAGE_REGION;
                LayoutChoicePage(this);
                break;
            }
        } else {
            CFeListPos *list = &view->m_list;
            if ((pad->menu.rep[kMenuUp].pressed && ChoiceListPrev(list))
                || (pad->menu.rep[kMenuDown].pressed && ChoiceListNext(list))) {
                view->m_openRow = view->m_list.pos;
                return;
            }
            if (!pad->menu.rep[kMenuBack].pressed)
                return;
            switch (view->m_page) {
            case PAGE_REGION:           // back to the kinds, on the row that was chosen
                switch (view->m_firstChoice) {
                case KIND_TEAM_CRUSH:
                    view->m_page = PAGE_KIND;
                    view->m_openRow = 2;
                    break;
                case KIND_CRASH:
                    view->m_page = PAGE_KIND;
                    view->m_openRow = 1;
                    break;
                case KIND_RACING:
                    view->m_openRow = 0;
                default:
                    view->m_page = PAGE_KIND;
                    break;
                }
                LayoutChoicePage(this);
                break;
            case PAGE_KIND:
                g_frontEndShared.m_result = CFrontEndShared::RESULT_BACK;
                g_frontEndShared.m_startFlag = false;
                g_frontEndShared.m_timer = g_feFadeDuration;
                g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
                PlayFeBackSound();
                break;
            }
        }
    }
}

// FUNCTION: 0x00089c70
// Lays the choice screen out: fills the three item texts for the shown page, builds the vertical
// menu and sets the title, or leaves the new title id for the title widget when it is still up.
// (Update 0x89A20 jumps to it at 0x89B34/0x89B48/0x89B5D.)
void LayoutChoicePage(CB3RecordsSelectPage *self)
{
    CB3RecordsSelectPage *view = self;
    if (g_widgetMgr.m_vSelect.m_active)
        g_widgetMgr.m_vSelect.DoRelease();
    CFeListPos *list = &view->m_list;
    list->pos = (short)view->m_openRow;
    list->count = 3;
    switch (view->m_page) {
    case CB3RecordsSelectPage::PAGE_KIND:
        view->m_items[0].text = g_textBank->strings[TEXT_RACING];
        view->m_items[0].disabled = false;
        view->m_items[0].isNew = false;
        view->m_items[1].text = g_textBank->strings[TEXT_CRASH];
        view->m_items[1].disabled = false;
        view->m_items[1].isNew = false;
        view->m_items[2].text = g_textBank->strings[TEXT_TEAM_CRUSH];
        view->m_items[2].disabled = false;
        view->m_items[2].isNew = false;
        break;
    case CB3RecordsSelectPage::PAGE_REGION:
        view->m_items[0].text = g_textBank->strings[TEXT_REGION_USA];
        view->m_items[0].disabled = false;
        view->m_items[0].isNew = false;
        view->m_items[1].text = g_textBank->strings[TEXT_REGION_EUROPE];
        view->m_items[1].disabled = false;
        view->m_items[1].isNew = false;
        view->m_items[2].text = g_textBank->strings[TEXT_ASIA];
        view->m_items[2].disabled = false;
        view->m_items[2].isNew = false;
        break;
    }
    g_widgetMgr.m_vSelect.Setup(84.0f, 240.0f, 30.0f, 40.0f, list, view->m_items, false, krScreenWidth, false);

    int title = TEXT_RECORDS;
    if (view->m_page == CB3RecordsSelectPage::PAGE_REGION) {
        switch (view->m_firstChoice) {
        case CB3RecordsSelectPage::KIND_RACING:
            title = TEXT_RACE_RECORDS;
            break;
        case CB3RecordsSelectPage::KIND_CRASH:
            title = TEXT_CRASH_RECORDS;
            break;
        case CB3RecordsSelectPage::KIND_TEAM_CRUSH:
            title = TEXT_RANKING_TEAM_CRUSH;
            break;
        }
    }
    if (g_widgetMgr.m_heading.m_active)
        g_widgetMgr.m_heading.m_newTextId = (unsigned short)title;
    else
        g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[title]);
}

// ONLY-MATCHING: 16-aligns Prepare's stack. Must stay a helper: in the function itself it changes the registers
// Prepare takes its parameters in.
static __forceinline void AlignStack()
{
    CONV_ALIGN16_OBJ();
}

// FUNCTION: 0x00089dc0 ?Prepare@CB3ReplayPage@@QAE_N_N@Z
// Makes the screen current and opens the background as STYLE_LOADING (CB3BackgroundComponent::Open expanded),
// with the help line when `showText` is set. The screen-state stores must come before the fader's, and the layers
// must be read from g_widgetMgr.m_background, not through `fader`.
bool CB3ReplayPage::Prepare(bool showText)
{
    CONV_STACK_THIS();      // ONLY-MATCHING
    AlignStack();
    CB3ReplayPage *view = this;
    view->m_showText = showText;
    if (g_frontEndShared.m_screen == &g_screenMgr.m_loadingScreen) {
        g_frontEndShared.Reset();
        g_frontEndShared.m_loading = false;
    }
    g_frontEndShared.m_screen = this;
    g_frontEndShared.m_startFlag = false;
    g_frontEndShared.m_timer = 0.0f;
    g_frontEndShared.m_phase = CFrontEndShared::PHASE_START;
    CB3BackgroundComponent &fader = g_widgetMgr.m_background;
    int lowerLayer = g_widgetMgr.m_background.m_layer + 1;
    int upperLayer = g_widgetMgr.m_background.m_layer + 2;
    fader.m_loadingShown = g_frontEndShared.m_loading;
    fader.m_active = true;
    fader.m_0B = false;
    fader.m_style = CB3BackgroundComponent::STYLE_LOADING;
    fader.m_fade = -1.0f;
    fader.m_fadeTime = -1.0f;
    fader.m_68 = false;
    g_frontEndShared.m_spritePool.m_layers[upperLayer].mode = 16;
    g_frontEndShared.m_spritePool.m_layers[lowerLayer].mode = 8;
    if (fader.m_loadingShown) {
        fader.Start(CB3BackgroundComponent::STYLE_DARK_MOVIE);
        fader.LayPattern();
    }
    g_widgetMgr.m_prompts.Prepare(HINT_CONTINUE, PADARROW_UP_DOWN);
    if (view->m_showText) {
        g_widgetMgr.m_promptBar.Refresh();
        g_widgetMgr.m_helpBar.Prepare();
    }
    view->m_shownText = 0;
    g_widgetMgr.m_replaySymbol.Prepare();
    return true;
}

// FUNCTION: 0x00089ee0
// While the screen is up: accept leaves; otherwise, with m_showText, the game mode's line of text is shown whenever it
// changes.
void CB3ReplayPage::Update()
{
    CB3ReplayPage *view = this;
    if (g_frontEndShared.m_phase == CFrontEndShared::PHASE_SHOWN) {
        if (g_game.input.MenuAccept(0)) {
            BeginScreenExit(false);
        } else if (view->m_showText) {
            CB3StageLogic *mode = g_session->mode;
            const unsigned short *text = mode->GetResultsPageString();
            if (view->m_shownText != text) {
                view->m_shownText = text;
                g_widgetMgr.m_helpBar.SetText(text, 1, 0, 140.0f);        // must be a plain number
            }
        }
    }
}
