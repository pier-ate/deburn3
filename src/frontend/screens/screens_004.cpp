// Front-end screens (config/tu_split.csv tu 182, 0x72600-0x72810: headers H1 H2 H3 H5 H4 H6).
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

// The file's own constants, in the game's order: the tables and texts further down, or none (row 192 of config/xcu/header_profiles.csv).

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

extern float g_fe_5707B0;               // 0x005707B0
extern float g_fe_5707EC;               // 0x005707EC

// esc44: the call into SetupFull through a wrapper with no aligned object keeps its register params (R11).
static __forceinline void S004SetupFull(CFeSpriteDef *spr, const CVec2 *anchor, const CVec2 *pivot)
{
    ((CFeTitleSprite *)spr)->SetupFull(anchor, pivot);
}

// FUNCTION: 0x00072600 ?Show@CScreenView0D78@@QAE_NHH@Z (f7d 25 -> MATCH: the heading's texture id read into a local BEFORE its layer (texId ECX; alone 29),
// and the fader's layers as `lo` / `hi` locals read from g_widgetMgr.m_w0000.m_layer itself (not through the `fader` reference: 27-31; a single
// `fl` local with fl + 1 / fl + 2 or lo/hi derived from it: 29). History: esc601 27 -> 25: the driver's leaf SetupFull (conv SAME) and anchor=&box.z / pivot=&box.x as the
// game's EDX/ECX; left: the fader layer in EAX (game ESI, freeing the zero ESI so Start gets `push 0`) and the
// layers base loaded after the m_64 byte store (game before); a hoisted `layers` local in 3 positions 25-35;
// esc389 BEHAVIOUR FIX: the prompt buttons are g_promptButtons[7] (0x3EBCD0), not [0]; score 27 unchanged.SetupFull stand-in convention: game passes this=EAX, ECX=&box.x, EDX=&box.z, the harness stand-in (still not a register-exact copy) takes ESI/EDI; fader layer in ESI vs ours EAX and `push 0` vs zero in ESI follow from that; tried: CONV_ALIGN16_OBJ, CVec2 pair, store order, escaping globals, esc44 S004SetupFull wrapper (42->27 with a register-param stand-in), leaf stand-ins (pointer stores in each order give this=EDX); suspect: stand-in needs the real body shape of 0xC7F10 (leaf, this=EAX pivot=ECX anchor=EDX; then pass &box.z as anchor); best score 27)
// Makes the message screen (g_screenMgr.m_s0D78) current (phase 2), shows the title backdrop and
// the fader, and asks the prompt widget for the text `textId` with the two pad buttons. this=EBX,
// code and textId on the stack (ret 8).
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
    int texId = g_feFade.m_texDict.m_textureId;    // read before the layer (game ECX, then EAX)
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
        extra = g_fe_5707B0;
    // anchor and pivot share one 16-byte stack block (the game's frame is `and esp,-16`)
    CVec4 box;
    box.x = 0.0f;
    box.y = 0.0f;
    box.z = 0.0f;
    box.w = g_fe_5707EC + extra;
    S004SetupFull(w.m_10, (const CVec2 *)&box.z, (const CVec2 *)&box.x);
    g_widgetMgr.m_w0D80.Func_D4700(0x105, 3);
    g_widgetMgr.m_w0A7C.Refresh();

    CB3BackgroundComponent &fader = g_widgetMgr.m_w0000;
    // the two heap layers as Open's (0xB9620) own lo/hi locals, read from the widget itself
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
    if (g_promptButtons[7].first <= 9)            // esc389: the game reads 0x3EBCD0 = [7] (prompt 7)
        button1 = strings[g_buttonTextIds[g_promptButtons[7].first]];
    if (g_promptButtons[7].second <= 9)
        button2 = strings[g_buttonTextIds[g_promptButtons[7].second]];
    g_widgetMgr.m_w0E70.SetPromptTexts(7, text, button1, button2, 5, true);
    return true;
}

// ---- C_vt_003ABEDC.cpp until q2x (tools/filemerge.py) ----
extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_fe_46889C IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C

// esc66 (esc44 wrapper): Slot0's aligned body would take FeStartScreenForward 0x63A80's flag=DL away in the final link.
static __forceinline void MsgStartScreenForward(int result)
{
    FeStartScreenForward(&g_feFade, result, false);
}

// FUNCTION: 0x00072810 ?Slot0@C_vt_003ABEDC@@UAEXXZ
// h4l 27 -> MATCH: no `held` local, the flag and m_0c are read as members / global at every use (rule 5 of h2l), which gives
// `this` the first register. History before the match: esc394 122 -> 32: the `and esp,-8` frame is R7b's provider realign (no local: Slot0 calls >= 4 W callees), so the driver gives ALIGN_NEED to the SetHelp, Func_CCC90, Release and MenuBack stand-ins and calls Slot0 virtually, and the dead CONV_ALIGN_OBJ is gone (it added a `push ecx` local); SetHelp then keeps help=EBX and EBP is the button-id register as in the game; esc396 32 -> 27: the held arm reads the help string into a local and stores list.pos before text (the game's store order): the g_textBank load is no longer hoisted above the `je` (both arms now load it, ECX / EAX, as the game); left: a register rotation over the whole body (game this=ESI, text/Poll-4=EDI, button id=EBP; ours this=EBP, ESI, EDI) and ours pushes EDI with the others at entry (game after the phase test); esc396 tried: help load before the 0xC1 word store (43), local without pos-first (34 = pos-first alone), m_08 read after the button locals (31), `if (view->m_0c)` for `if (held)` (27); earlier tried: m_08 read before strings (32), list.pos stored before text (34), g_textBank escaped in the driver (34 -> 32, kept); earlier tried: CONV_ALIGN_NEED, CONV_ALIGN_OBJ, CVec4-holding SetPromptTexts stand-in (flips its convention))
// f9d: tools/regwebs.py shows the same webs on both sides, in other homes (this ESI / ours EBP; button id EBP / EDI;
// text and the constant 4 EDI / ESI): `this` is allocated first in the game and last in ours. Button ids in locals
// 37, text inline in the call 52, text read before `strings` 27, buttons declared first 31, if/else for the
// buttons 61.
// Per-frame update of the message screen (phase 5 only). While the fader flag is up it shows a
// one-line help instead of the prompt; otherwise it polls the prompt: button 4 leaves with the
// stored code, 5 or a back press leaves with the back cue.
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
            g_fe_46889C.list.pos = 0;   // esc396: pos stored before text keeps the g_textBank load in this arm
            g_fe_46889C.text = help;
            g_fe_46889C.list.count = 1;
            g_widgetMgr.m_w0D08.SetHelp(&g_fe_46889C, krPopupTop, &g_fe_46889C.list, 0);
            g_widgetMgr.m_w0E70.Func_CCC90();
        } else {
            const unsigned short *const *strings = g_textBank->strings;
            const unsigned short *text = strings[view->m_08];
            const unsigned short *button1 = 0;
            const unsigned short *button2 = 0;
            if (g_promptButtons[7].first <= 9)    // esc389: the game reads 0x3EBCD0 = [7] (prompt 7)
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
