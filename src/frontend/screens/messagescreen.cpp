// The front-end's message screen (CB3ConfirmPage): one question with the answers YES and NO over the background. After an event
// it asks before the player starts again or leaves (AskToConfirm in flow/postevent.cpp).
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
inline float UnplacedConstants192(float r) { return r * krPopupWidth; }
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"
#include "frontend/fetitle.h"
#include "frontend/flowviews.h"
#include "core/textbank.h"
#include "core/conv.h"
#include "core/inobject.h"
#include "frontend/raceresults.h"
#include "frontend/helpbar.h"
#include "audio/sfxplayer.h"
#include "game/b3game.h"

extern const float krBarTitleSlidePixels;  // 0x005707B0
extern const float krBarTitleOutY;  // 0x005707EC

// Show must call SetupFull through this helper: called directly, SetupFull takes its parameters in other registers.
static __forceinline void SetupBackdrop(CFeSpriteDef *spr, const CVec2 *anchor, const CVec2 *pivot)
{
    ((CFeTitleSprite *)spr)->SetupFull(anchor, pivot);
}

// FUNCTION: 0x00072600 ?Show@CB3ConfirmPage@@QAE_NHH@Z
// Makes the message screen (g_screenMgr.m_confirm) current, shows the title backdrop and
// the fader, and asks the question `textId` with YES and NO. `code` is the result of a yes.
bool CB3ConfirmPage::Show(int code, int textId)
{
    if (g_frontEndShared.m_screen == &g_screenMgr.m_loadingScreen) {
        g_frontEndShared.Reset();
        g_frontEndShared.m_loading = false;
    }
    g_frontEndShared.m_screen = this;
    g_frontEndShared.m_startFlag = false;
    g_frontEndShared.m_timer = 0.0f;
    g_frontEndShared.m_phase = CFrontEndShared::PHASE_FADE_IN;
    m_code = code;
    m_textId = textId;
    m_loadingShown = false;

    // The bar of the heading, without a text.
    CB3HeadingComponent &heading = g_widgetMgr.m_heading;
    int parent = g_frontEndShared.m_spritePool.m_rootNode;   // must be read before the layer
    int layer = heading.m_layer;
    heading.m_active = true;
    heading.m_0B = false;
    heading.m_style = HEADING_PLAIN;
    heading.m_newTextId = TEXT_NONE;
    heading.m_newText = 0;
    heading.m_slideTime = -1.0f;
    heading.m_medalToPlace = false;
    heading.m_medalRolling = false;
    heading.m_text = 0;
    heading.m_backdrop = g_frontEndShared.m_spritePool.Alloc(parent, layer);
    float extra = 0.0f;
    if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_START)
        extra = krBarTitleSlidePixels;
    // ONLY-MATCHING: pivot (x, y) and anchor (z, w) in one vector
    CVec4 box;
    box.x = 0.0f;
    box.y = 0.0f;
    box.z = 0.0f;
    box.w = krBarTitleOutY + extra;
    SetupBackdrop(heading.m_backdrop, (const CVec2 *)&box.z, (const CVec2 *)&box.x);
    g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_SELECT | HINT_CHANGE, PADARROW_UP_DOWN);
    g_widgetMgr.m_promptBar.Refresh();

    // The background.
    CB3BackgroundComponent &fader = g_widgetMgr.m_background;
    // the two layers, as in Open (0xB9620); must be read from the widget itself, not through `fader`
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

    // The question.
    const unsigned short *const *strings = g_textBank->strings;
    const unsigned short *text = strings[m_textId];
    const unsigned short *button1 = 0;
    const unsigned short *button2 = 0;
    if (g_promptButtons[MSGBOX_YES_NO].first <= 9)
        button1 = strings[g_buttonTextIds[g_promptButtons[MSGBOX_YES_NO].first]];
    if (g_promptButtons[MSGBOX_YES_NO].second <= 9)
        button2 = strings[g_buttonTextIds[g_promptButtons[MSGBOX_YES_NO].second]];
    g_widgetMgr.m_messageBox.SetPromptTexts(MSGBOX_YES_NO, text, button1, button2, ANSWER_NO, true);
    return true;
}

extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_singleHelp IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C

// Update must call FeStartScreenForward (0x63A80) through this helper: called directly, that function takes its
// parameters in other registers.
static __forceinline void MsgStartScreenForward(int result)
{
    FeStartScreenForward(&g_frontEndShared, result, false);
}

// FUNCTION: 0x00072810 ?Update@CB3ConfirmPage@@UAEXXZ
// Per-frame update of the message screen. While something is loading
// (g_frontEndShared.m_loading) it shows "LOADING" instead of the question; otherwise it polls the question: YES
// leaves with the stored code, NO or a back press leaves with the back sound.
// m_loadingShown and the flag must be read again at every use.
void CB3ConfirmPage::Update()
{
    CB3ConfirmPage *view = this;
    g_widgetMgr.m_prompts.m_hidden = view->m_loadingShown;
    if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_SHOWN)
        return;
    // Loading has begun or ended: "LOADING", or the question again.
    if (view->m_loadingShown != g_frontEndShared.m_loading) {
        view->m_loadingShown = g_frontEndShared.m_loading;
        if (view->m_loadingShown) {
            g_widgetMgr.m_heading.m_newTextId = TEXT_LOADING_TITLE;
            const unsigned short *help = g_textBank->strings[TEXT_LOADING_TITLE];
            g_singleHelp.list.pos = 0;   // must be stored before the text
            g_singleHelp.text = help;
            g_singleHelp.list.count = 1;
            g_widgetMgr.m_helpBar.SetHelp(&g_singleHelp, krPopupTop, &g_singleHelp.list, 0);
            g_widgetMgr.m_messageBox.DoRelease();
        } else {
            const unsigned short *const *strings = g_textBank->strings;
            const unsigned short *text = strings[view->m_textId];
            const unsigned short *button1 = 0;
            const unsigned short *button2 = 0;
            if (g_promptButtons[MSGBOX_YES_NO].first <= 9)
                button1 = strings[g_buttonTextIds[g_promptButtons[MSGBOX_YES_NO].first]];
            if (g_promptButtons[MSGBOX_YES_NO].second <= 9)
                button2 = strings[g_buttonTextIds[g_promptButtons[MSGBOX_YES_NO].second]];
            g_widgetMgr.m_messageBox.SetPromptTexts(MSGBOX_YES_NO, text, button1, button2, ANSWER_NO, true);
            g_widgetMgr.m_heading.m_newText = 0;
            g_widgetMgr.m_helpBar.Release();
        }
    }
    if (view->m_loadingShown)
        return;
    // The answer.
    switch (g_widgetMgr.m_messageBox.Poll(0, true)) {
    case ANSWER_YES:
        MsgStartScreenForward(view->m_code);
        return;
    case ANSWER_NO:
        g_frontEndShared.m_result = CFrontEndShared::RESULT_BACK;
        g_frontEndShared.m_startFlag = false;
        g_frontEndShared.m_timer = g_feFadeDuration;
        g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
        if (!g_sfx.m_backStarted) {
            g_sfx.m_backStarted = true;
            if (g_sfx.m_inGame)
                g_sfx.Play(g_sfx.m_gameBank, SOUND_BACK, 0.2f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_frontEndBank, SOUND_BACK, 0.2f, 1.0f, false, 0.0f);
        }
        return;
    default:
        if (!g_game.input.MenuBack(0))
            return;
        g_frontEndShared.m_result = CFrontEndShared::RESULT_BACK;
        g_frontEndShared.m_startFlag = false;
        g_frontEndShared.m_timer = g_feFadeDuration;
        g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
        if (!g_sfx.m_backStarted) {
            g_sfx.m_backStarted = true;
            if (g_sfx.m_inGame)
                g_sfx.Play(g_sfx.m_gameBank, SOUND_BACK, 0.2f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_frontEndBank, SOUND_BACK, 0.2f, 1.0f, false, 0.0f);
        }
        return;
    }
}
