// Front-end widgets / presentation (config/tu_split.csv tu 313, 0xD3F30-0xD5DD0: headers H1 H2 H3 H5 H4 H6).
// The button-prompt widget's label builders (this=EDI) and its Func_D5DA0 wrapper.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"
#include "frontend/feicons.h"
#include "core/textbank.h"
#include "core/conv.h"
#include "frontend/online/onlinefe.h"
#include "cg1/buddyclient.h"

extern CVec2 g_feLayoutPos[];           // 0x00407EB0 (.data pairs: anchors of the prompt row)
extern CVec4 g_feFadeColour2;           // 0x00557950 (g_feFade+0xD0)
void DrawFeTextCB(CFeSpriteDef *spr, void *ctx);    // 0x001C51A0 (2D library text draw callback)

typedef CFeSpriteDef *CFeSpritePtr;

void BuildPromptLabelFlag(C_vt_003AB5D0 *w, bool flag);   // 0xD44D0
void BuildPromptLabelLeft(C_vt_003AB5D0 *w);              // 0xD42E0
void BuildPromptLabelAlt(C_vt_003AB5D0 *w);               // 0xD4080
void BuildPromptLabelRight(C_vt_003AB5D0 *w);             // 0xD43D0

// Prompt labels: a text sprite and a button glyph beside it, each allocated on first use in the
// layer of the widget. Only called from Func_D4700 (this=EDI).

// FUNCTION: 0x000d4080 BuildPromptLabelAlt (NONMATCHING xmm register assignment only: the game keeps the anchor x in xmm1 with a copy in xmm6 for the button anchor, we get xmm6=x and the copy in xmm0, and builds the button anchor from xmm6/xmm5 into [ebp-0x10]; tried: CVec2 anchor copy, float locals ax/ay, ay-first, x in place, -half+ax; esc11: also tried ax loaded first, x = ax; x -= half, textPos(ax - half), CVec2 anchor copy of g_feLayoutPos[6], re-reading the global for the anchor, x declared at its use)
void BuildPromptLabelAlt(C_vt_003AB5D0 *w)
{
    int layer = w->m_layer;
    int texId = g_feTextureId;
    float half = g_feButtonSizes[3].x * 0.5f + 5.0f;
    float ax = g_feLayoutPos[6].x;
    float ay = g_feLayoutPos[6].y;
    float x = ax - half;
    if (!w->Raw<CFeSpritePtr>(0x28))
        w->Raw<CFeSpritePtr>(0x28) = g_feTexDict.Alloc(layer, texId);
    const unsigned short *text = g_textBank->strings[0xBFA];
    CVec2 pivot(1.0f, 0.5f);
    CVec2 textPos(x, ay);
    w->Raw<CFeSpritePtr>(0x28)->SetupFontText(g_font, &textPos, &pivot, &g_feFadeColour2, text,
                                              DrawFeTextCB, 24.0f);
    if (!w->Raw<CFeSpritePtr>(0x54))
        w->Raw<CFeSpritePtr>(0x54) = g_feTexDict.Alloc(layer, texId);
    CVec2 btnPivot(0.5f, 0.5f);
    CVec2 anchor(ax, ay);
    w->Raw<CFeSpritePtr>(0x54)->SetupButton(&anchor, &btnPivot, 3);
}

// FUNCTION: 0x000d42e0
void BuildPromptLabelLeft(C_vt_003AB5D0 *w)
{
    int layer = w->m_layer;
    int texId = g_feTextureId;
    float x = g_feButtonSizes[3].x * 0.5f + 5.0f;
    x += g_feLayoutPos[2].x;
    if (!w->Raw<CFeSpritePtr>(0x7C))
        w->Raw<CFeSpritePtr>(0x7C) = g_feTexDict.Alloc(layer, texId);
    const unsigned short *text = g_textBank->strings[0x147];
    CVec2 pivot(0.0f, 0.5f);
    CVec2 textPos(x, g_feLayoutPos[2].y);
    w->Raw<CFeSpritePtr>(0x7C)->SetupFontText(g_font, &textPos, &pivot, &g_feFade.colour, text,
                                              DrawFeTextCB, 24.0f);
    if (!w->Raw<CFeSpritePtr>(0x90))
        w->Raw<CFeSpritePtr>(0x90) = g_feTexDict.Alloc(layer, texId);
    CVec2 btnPivot(0.5f, 0.5f);
    w->Raw<CFeSpritePtr>(0x90)->SetupButton(&g_feLayoutPos[2], &btnPivot, 3);
}

// FUNCTION: 0x000d43d0
void BuildPromptLabelRight(C_vt_003AB5D0 *w)
{
    int layer = w->m_layer;
    int texId = g_feTextureId;
    float x = g_feLayoutPos[4].x - (g_feButtonSizes[3].x * 0.5f + 5.0f);
    if (!w->Raw<CFeSpritePtr>(0x84))
        w->Raw<CFeSpritePtr>(0x84) = g_feTexDict.Alloc(layer, texId);
    const unsigned short *text = g_textBank->strings[0x1C7];
    CVec2 pivot(1.0f, 0.5f);
    CVec2 textPos(x, g_feLayoutPos[4].y);
    w->Raw<CFeSpritePtr>(0x84)->SetupFontText(g_font, &textPos, &pivot, &g_feFade.colour, text,
                                              DrawFeTextCB, 24.0f);
    if (!w->Raw<CFeSpritePtr>(0x98))
        w->Raw<CFeSpritePtr>(0x98) = g_feTexDict.Alloc(layer, texId);
    CVec2 btnPivot(0.5f, 0.5f);
    w->Raw<CFeSpritePtr>(0x98)->SetupButton(&g_feLayoutPos[4], &btnPivot, 3);
}

// FUNCTION: 0x000d44d0
void BuildPromptLabelFlag(C_vt_003AB5D0 *w, bool flag)
{
    int layer = w->m_layer;
    int texId = g_feTextureId;
    int textId = flag ? 0x1C5 : 0x1C6;
    float x = g_feLayoutPos[3].x - (g_feButtonSizes[8].x * 0.5f + 5.0f);
    if (!w->Raw<CFeSpritePtr>(0x80))
        w->Raw<CFeSpritePtr>(0x80) = g_feTexDict.Alloc(layer, texId);
    const unsigned short *text = g_textBank->strings[textId];
    CVec2 pivot(1.0f, 0.5f);
    CVec2 textPos(x, g_feLayoutPos[3].y);
    w->Raw<CFeSpritePtr>(0x80)->SetupFontText(g_font, &textPos, &pivot, &g_feFade.colour, text,
                                              DrawFeTextCB, 24.0f);
    if (!w->Raw<CFeSpritePtr>(0x94))
        w->Raw<CFeSpritePtr>(0x94) = g_feTexDict.Alloc(layer, texId);
    CVec2 btnPivot(0.5f, 0.5f);
    w->Raw<CFeSpritePtr>(0x94)->SetupButton(&g_feLayoutPos[3], &btnPivot, 8);
}

// FUNCTION: 0x000d5da0
void C_vt_003AB5D0::Func_D5DA0(int a, int b, int c)
{
    if (m_active)
        Release();
    Func_D4700(a, b, c);
}

// FUNCTION: 0x000d4700 ?Func_D4700@C_vt_003AB5D0@@QAEXHHH@Z (NONMATCHING convention (this on the stack, c in EDX; Func_D5DA0 matches against it), prologue, the uninitialised-id arms and the call order match; the game keeps -1.0f in xmm7 across the AddHint calls (we reload it per call), duplicates the push/call tail into each arm of the first chain, lays the fade-phase blocks as [0.4][mul][zero] and ends `mov al,1` (our decl is void); tried: {a,b} combined by shifts vs a 64-bit view of &a, per-arm AddHint calls vs one call after the chain, fade if-chain forms, non-opaque AddHint stand-in clobber)
// Opens the button-prompt overlay for the 64-bit prompt-flag mask {a, b} (c is stored with it): adds a
// hint for each flag that is set. (this on the stack, c in EDX, ret 0xC)
void C_vt_003AB5D0::Func_D4700(int a, int b, int c)
{
    CONV_STACK_THIS();
    CONV_STACK(a);
    CONV_STACK(b);
    unsigned __int64 flags = *(unsigned __int64 *)&a;     // {a, b}: the 64-bit prompt-flag mask
    int id;                             // left unassigned on the paths where no flag matched
    m_active = true;
    m_0B = false;
    Raw<unsigned __int64>(0x10) = flags;
    Raw<int>(0x18) = c;
    Raw<bool>(0xAC) = false;
    float fade;
    if (g_feScreenPhase < 2)
        fade = 0.0f;
    else if (g_feScreenPhase > 4) {
        if (g_feScreenPhase == 5)
            fade = 0.4f;
        else
            fade = 0.0f;
    } else
        fade = g_fe_557A60 * 0.4f;
    Raw<float>(0xA8) = fade;
    if (flags & 0x419E9003) {
        if (flags & 1)
            id = 0x13D;
        else if (flags & 2)
            id = 0x13E;
        else if (flags & 0x1000)
            id = 0x1AC;
        else if (flags & 0x8000)
            id = 0x1AD;
        else if (flags & 0x20000)
            id = 0x148;
        else if (flags & 0x800000)
            id = 0x2F2;
        else if (flags & 0x40000)
            id = 0x2ED;
        else if (flags & 0x80000)
            id = 0x258;
        else if (flags & 0x100000)
            id = 0x146;
        else if (flags & 0x1000000)
            id = 0x82;
        else if (flags & 0x40000000)
            id = 0xBFB;
        AddHint(id, 0, -1.0f);
    }
    if (Raw<unsigned __int64>(0x10) & 0x1C00020681CULL) {
        unsigned __int64 f = Raw<unsigned __int64>(0x10);
        if (f & 4)
            id = 0x13F;
        else if (f & 8)
            id = 0x140;
        else if (f & 0x10)
            id = 0x144;
        else if (f & 0x800)
            id = 0x1AB;
        else if (f & 0x4000)
            id = 0x1A9;
        else if (f & 0x2000)
            id = 0x1AD;
        else if (f & 0x200000)
            id = 0x2F1;
        else if (f & 0x4000000000ULL)
            id = 0xC3D;
        else if (f & 0x8000000000ULL)
            id = 0xBF6;
        else if (f & 0x10000000000ULL)
            id = 0xC4D;
        AddHint(id, 1, -1.0f);
    }
    if (Raw<unsigned __int64>(0x10) & 0x480) {
        float scale = -1.0f;
        if (Raw<unsigned __int64>(0x10) & 0x400)
            id = 0x396;
        else if (Raw<unsigned __int64>(0x10) & 0x80) {
            scale = 0.24f;
            id = 0x145;
        }
        AddHint(id, 2, scale);
    }
    if (Raw<unsigned __int64>(0x10) & 0x4000000)
        AddHint(0x986, 6, -1.0f);
    if (Raw<unsigned __int64>(0x10) & 0x200)
        Func_D4180(0);
    if (Raw<unsigned __int64>(0x10) & 0x400000)
        Func_D4180(1);
    if (Raw<unsigned __int64>(0x10) & 0x2000000)
        BuildPromptLabelLeft(this);
    if (Raw<unsigned __int64>(0x10) & 0x2000000000ULL)
        BuildPromptLabelAlt(this);
    if (Raw<unsigned __int64>(0x10) & 0x20000000)
        BuildPromptLabelRight(this);
    if (Raw<unsigned __int64>(0x10) & 0x18000000)
        BuildPromptLabelFlag(this, (Raw<unsigned __int64>(0x10) & 0x10000000) != 0);
    if (Raw<unsigned __int64>(0x10) & 0x20)
        AddHint(0x143, 3, -1.0f);
    if (Raw<unsigned __int64>(0x10) & 0x1000000040ULL) {
        if (Raw<unsigned __int64>(0x10) & 0x40)
            id = 0x13;
        else if (Raw<unsigned __int64>(0x10) & 0x1000000000ULL)
            id = 0xBF0;
        AddHint(id, 4, -1.0f);
    }
    if (Raw<unsigned __int64>(0x10) & 0x10000)
        AddHint(0x411, 4, -1.0f);
    if (Raw<unsigned __int64>(0x10) & 0x100)
        Func_D45E0(0x141, (Raw<unsigned __int64>(0x10) & 0x80000000) != 0);
    if (Raw<unsigned __int64>(0x10) & 0x80000000)
        AddHint(0x9CF, 7, -1.0f);
    if (Raw<unsigned __int64>(0x10) & 0x100000000ULL)
        AddHint(0x28, 9, -1.0f);
    if (Raw<unsigned __int64>(0x10) & 0x200000000ULL)
        AddHint(0x29, 9, -1.0f);
    if (Raw<unsigned __int64>(0x10) & 0x400000000ULL)
        AddHint(0x20, 10, -1.0f);
    if (Raw<unsigned __int64>(0x10) & 0x800000000ULL)
        AddHint(0xBE2, 9, -1.0f);
    Raw<bool>(0xB0) = g_buddyClient.HasMessages();
    Raw<bool>(0xB1) = g_buddyClient.HasGameInvites();
    Raw<bool>(0xB2) = g_buddyClient.HasInvites();
    Func_D4C80();
    Slot0(0);
}
