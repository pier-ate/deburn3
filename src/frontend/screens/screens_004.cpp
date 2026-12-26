// Front-end screens (config/tu_split.csv tu 182, 0x72600-0x72810: headers H1 H2 H3 H5 H4 H6).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"
#include "frontend/fetitle.h"
#include "frontend/p17_fe.h"
#include "core/textbank.h"
#include "core/conv.h"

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
