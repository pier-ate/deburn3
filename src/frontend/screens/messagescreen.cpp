// The front-end's message screen (CB3ConfirmPage): one question with two answers over the background.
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
#include "frontend/loadscreen.h"
#include "frontend/helpbar.h"
#include "audio/sfxplayer.h"
#include "game/raceobj.h"

extern const float krBarTitleSlidePixels;  // 0x005707B0
extern const float krBarTitleOutY;  // 0x005707EC

// Show must call SetupFull through this helper: called directly, SetupFull takes its parameters in other registers.
static __forceinline void S004SetupFull(CFeSpriteDef *spr, const CVec2 *anchor, const CVec2 *pivot)
{
    ((CFeTitleSprite *)spr)->SetupFull(anchor, pivot);
}

// FUNCTION: 0x00072600 ?Show@CScreenView0D78@@QAE_NHH@Z
// Makes the message screen (g_screenMgr.m_s0D78) current (phase 2), shows the title backdrop and
// the fader, and asks the prompt widget for the text `textId` with the two pad buttons. `code` is the result of a yes.
bool CScreenView0D78::Show(int code, int textId)
{
    if (g_feFade.m_screen == &g_screenMgr.m_loadingScreen) {
        g_feFade.Reset();
        g_feFade.m_loading = false;
    }
    g_feFade.m_screen = this;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = 2;
    m_code = code;
    m_textId = textId;
    m_loadingShown = false;

    CB3HeadingComponent &w = g_widgetMgr.m_heading;
    int texId = g_feFade.m_texDict.m_textureId;    // must be read before the layer
    int layer = w.m_layer;
    w.m_active = true;
    w.m_0B = false;
    w.Raw<char>(0x26) = 5;
    w.Raw<short>(0x24) = 0xF90;
    w.Raw<int>(0x20) = 0;
    w.Raw<float>(0x1C) = -1.0f;
    w.Raw<char>(0x27) = 0;
    w.Raw<char>(0x28) = 0;
    w.m_text = 0;
    w.m_backdrop = g_feFade.m_texDict.Alloc(texId, layer);
    float extra = 0.0f;
    if (g_feFade.m_phase != 0)
        extra = krBarTitleSlidePixels;
    // ONLY-MATCHING: pivot (x, y) and anchor (z, w) in one vector
    CVec4 box;
    box.x = 0.0f;
    box.y = 0.0f;
    box.z = 0.0f;
    box.w = krBarTitleOutY + extra;
    S004SetupFull(w.m_backdrop, (const CVec2 *)&box.z, (const CVec2 *)&box.x);
    g_widgetMgr.m_prompts.Prepare(0x105, 3);
    g_widgetMgr.m_promptBar.Refresh();

    CB3BackgroundComponent &fader = g_widgetMgr.m_background;
    // the two layers, as in Open (0xB9620); must be read from the widget itself, not through `fader`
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
        fader.LayPattern();
    }

    const unsigned short *const *strings = g_textBank->strings;
    const unsigned short *text = strings[m_textId];
    const unsigned short *button1 = 0;
    const unsigned short *button2 = 0;
    if (g_promptButtons[7].first <= 9)
        button1 = strings[g_buttonTextIds[g_promptButtons[7].first]];
    if (g_promptButtons[7].second <= 9)
        button2 = strings[g_buttonTextIds[g_promptButtons[7].second]];
    g_widgetMgr.m_messageBox.SetPromptTexts(7, text, button1, button2, 5, true);
    return true;
}

extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_singleHelp IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C

// Update must call FeStartScreenForward (0x63A80) through this helper: called directly, that function takes its
// parameters in other registers.
static __forceinline void MsgStartScreenForward(int result)
{
    FeStartScreenForward(&g_feFade, result, false);
}

// FUNCTION: 0x00072810 ?Update@CB3ConfirmPage@@UAEXXZ
// Per-frame update of the message screen (phase 5 only). While the fader flag is up it shows a
// one-line help instead of the prompt; otherwise it polls the prompt: button 4 leaves with the
// stored code, 5 or a back press leaves with the back sound. m_loadingShown and the flag must be read again at every use.
void CB3ConfirmPage::Update()
{
    CScreenView0D78 *view = (CScreenView0D78 *)this;
    g_widgetMgr.m_prompts.Raw<bool>(0xAC) = view->m_loadingShown;
    if (g_feFade.m_phase != 5)
        return;
    if (view->m_loadingShown != g_feFade.m_loading) {
        view->m_loadingShown = g_feFade.m_loading;
        if (view->m_loadingShown) {
            g_widgetMgr.m_heading.Raw<short>(0x24) = 0xC1;
            const unsigned short *help = g_textBank->strings[0xC1];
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
            if (g_promptButtons[7].first <= 9)
                button1 = strings[g_buttonTextIds[g_promptButtons[7].first]];
            if (g_promptButtons[7].second <= 9)
                button2 = strings[g_buttonTextIds[g_promptButtons[7].second]];
            g_widgetMgr.m_messageBox.SetPromptTexts(7, text, button1, button2, 5, true);
            g_widgetMgr.m_heading.Raw<int>(0x20) = 0;
            g_widgetMgr.m_helpBar.Release();
        }
    }
    if (view->m_loadingShown)
        return;
    switch (g_widgetMgr.m_messageBox.Poll(0, true)) {
    case 4:
        MsgStartScreenForward(view->m_code);
        return;
    case 5:
        g_feFade.m_result = 3;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 4;
        if (!g_sfx.m_backStarted) {
            g_sfx.m_backStarted = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(g_sfx.m_gameBank, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_frontEndBank, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
        }
        return;
    default:
        if (!g_game.input.MenuBack(0))
            return;
        g_feFade.m_result = 3;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 4;
        if (!g_sfx.m_backStarted) {
            g_sfx.m_backStarted = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(g_sfx.m_gameBank, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_frontEndBank, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
        }
        return;
    }
}
