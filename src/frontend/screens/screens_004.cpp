// The front-end's message screen (C_vt_003ABEDC): one question with two answers over the background.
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
#include "frontend/p17_fe.h"
#include "core/textbank.h"
#include "core/conv.h"
#include "core/inobject.h"
#include "frontend/loadscreen.h"
#include "frontend/C_vt_003AB4C0.h"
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
    if (g_feFade.m_screen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFade.m_19fd = false;
    }
    g_feFade.m_screen = this;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = 2;
    m_04 = code;
    m_08 = textId;
    m_0c = false;

    CB3HeadingComponent &w = g_widgetMgr.m_w0A98;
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
    w.m_0c = 0;
    w.m_10 = g_feFade.m_texDict.Alloc(texId, layer);
    float extra = 0.0f;
    if (g_feFade.m_phase != 0)
        extra = krBarTitleSlidePixels;
    // ONLY-MATCHING: pivot (x, y) and anchor (z, w) in one vector
    CVec4 box;
    box.x = 0.0f;
    box.y = 0.0f;
    box.z = 0.0f;
    box.w = krBarTitleOutY + extra;
    S004SetupFull(w.m_10, (const CVec2 *)&box.z, (const CVec2 *)&box.x);
    g_widgetMgr.m_w0D80.Func_D4700(0x105, 3);
    g_widgetMgr.m_w0A7C.Refresh();

    CB3BackgroundComponent &fader = g_widgetMgr.m_w0000;
    // the two layers, as in Open (0xB9620); must be read from the widget itself, not through `fader`
    int lo = g_widgetMgr.m_w0000.m_layer + 1;
    int hi = g_widgetMgr.m_w0000.m_layer + 2;
    fader.m_64 = g_feFade.m_19fd;
    fader.m_active = true;
    fader.m_0B = false;
    fader.m_style = 8;
    fader.m_fade = -1.0f;
    fader.m_fadeTime = -1.0f;
    fader.m_68 = false;
    g_feFade.m_texDict.m_layers[hi].mode = 16;
    g_feFade.m_texDict.m_layers[lo].mode = 8;
    if (fader.m_64) {
        fader.Start(0);
        fader.Update();
    }

    const unsigned short *const *strings = g_textBank->strings;
    const unsigned short *text = strings[m_08];
    const unsigned short *button1 = 0;
    const unsigned short *button2 = 0;
    if (g_promptButtons[7].first <= 9)
        button1 = strings[g_buttonTextIds[g_promptButtons[7].first]];
    if (g_promptButtons[7].second <= 9)
        button2 = strings[g_buttonTextIds[g_promptButtons[7].second]];
    g_widgetMgr.m_w0E70.SetPromptTexts(7, text, button1, button2, 5, true);
    return true;
}

extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_fe_46889C IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C

// Slot0 must call FeStartScreenForward (0x63A80) through this helper: called directly, that function takes its
// parameters in other registers.
static __forceinline void MsgStartScreenForward(int result)
{
    FeStartScreenForward(&g_feFade, result, false);
}

// FUNCTION: 0x00072810 ?Slot0@C_vt_003ABEDC@@UAEXXZ
// Per-frame update of the message screen (phase 5 only). While the fader flag is up it shows a
// one-line help instead of the prompt; otherwise it polls the prompt: button 4 leaves with the
// stored code, 5 or a back press leaves with the back sound. m_0c and the flag must be read again at every use.
void C_vt_003ABEDC::Slot0()
{
    CScreenView0D78 *view = (CScreenView0D78 *)this;
    g_widgetMgr.m_w0D80.Raw<bool>(0xAC) = view->m_0c;
    if (g_feFade.m_phase != 5)
        return;
    if (view->m_0c != g_feFade.m_19fd) {
        view->m_0c = g_feFade.m_19fd;
        if (view->m_0c) {
            g_widgetMgr.m_w0A98.Raw<short>(0x24) = 0xC1;
            const unsigned short *help = g_textBank->strings[0xC1];
            g_fe_46889C.list.pos = 0;   // must be stored before the text
            g_fe_46889C.text = help;
            g_fe_46889C.list.count = 1;
            g_widgetMgr.m_w0D08.SetHelp(&g_fe_46889C, krPopupTop, &g_fe_46889C.list, 0);
            g_widgetMgr.m_w0E70.Func_CCC90();
        } else {
            const unsigned short *const *strings = g_textBank->strings;
            const unsigned short *text = strings[view->m_08];
            const unsigned short *button1 = 0;
            const unsigned short *button2 = 0;
            if (g_promptButtons[7].first <= 9)
                button1 = strings[g_buttonTextIds[g_promptButtons[7].first]];
            if (g_promptButtons[7].second <= 9)
                button2 = strings[g_buttonTextIds[g_promptButtons[7].second]];
            g_widgetMgr.m_w0E70.SetPromptTexts(7, text, button1, button2, 5, true);
            g_widgetMgr.m_w0A98.Raw<int>(0x20) = 0;
            g_widgetMgr.m_w0D08.Release();
        }
    }
    if (view->m_0c)
        return;
    switch (g_widgetMgr.m_w0E70.Poll(0, true)) {
    case 4:
        MsgStartScreenForward(view->m_04);
        return;
    case 5:
        g_feFade.m_result = 3;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 4;
        if (!g_sfx.m_backStarted) {
            g_sfx.m_backStarted = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(g_sfx.m_channelA, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_channelB, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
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
                g_sfx.Play(g_sfx.m_channelA, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_channelB, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
        }
        return;
    }
}
