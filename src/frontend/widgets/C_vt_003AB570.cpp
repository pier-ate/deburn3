// Widget C_vt_003AB570 (g_widgetMgr+0x5D20) (config/tu_split.csv tu 315, 0xD6160-0xD6600,
// .CRT$XCU segment 300: headers H1 H2 H3 H5 H4 H6). Only Release is decompiled so far.
#include "core/consts/barrier.h"
#include "core/consts/randomfloat.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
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
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"
#include "frontend/fesprite.h"
#include "core/textbank.h"
#include "core/conv.h"
#include "cg1/unicode.h"
#include "cg1/wstring.h"
#include "frontend/online/screens_C_vt_003ABF04.h"
#include <stdio.h>
#include <float.h>
#include "hud/hudwidget.h"
#include "frontend/feicons.h"
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order (row 314 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krFrameCornerU   = 0.0390625f;
const float krFrameCornerV   = 0.0390625f;
const float krFrameEdgeU     = 0.0390625f;
const float krFrameEdgeV     = 0.234375f;
const float krPromptTextSize = 38.0f;

const float krTextX = krMenuPageCentreX;                                // 0x005714DC 320
const float krTitleY = krLayoutCentreY - 15.0f;                         // 0x005714B4 225
const float krPromptMarginX = krMenuPageCentreX + 96.0f;                // 0x00571538 416
const float krFrameAxisYB = krLayoutCentreY - 5.0f;                     // 0x00571518 235
const float krPromptLabelHomeXValue = krMenuPageCentreX + 110.0f;       // 0x005714A0 430
const float krPromptTextOriginY = krLayoutCentreY + 138.0f;             // 0x005714C0 378

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants314(float r) { return r * krFrameCornerU + r * krFrameCornerV + r * krFrameEdgeU + r * krFrameEdgeV; }
extern const unsigned g_milestoneNeed[10];      // 0x0039DE4C total needed per milestone
extern const int g_messageTextIds[];      // 0x0039E978 (hud/letterboxwidget.h)

// Text-id tables in .rdata, one per mode (placeholder names, sizes unknown).
extern const int g_modeTextIdsOn0[];    // 0x0039DDF0
extern const int g_modeTextIdsOn1[];    // 0x0039E8F8
extern const int g_modeTextIdsOff1[];   // 0x0039E8D0
extern const int g_modeTextIdsOff2[];   // 0x0039E9C8
extern const int g_modeTextIds3[];      // 0x0039FB60 (shared by both)

// FUNCTION: 0x000d6160
// The text for list entry `index` in `mode` (index=EAX, mode=ECX); no default case.
const unsigned short *ModeTextOn(int index, int mode)
{
    const unsigned short *text;
    switch (mode) {
    case 0: text = g_textBank->strings[g_modeTextIdsOn0[index]]; break;
    case 1: text = g_textBank->strings[g_modeTextIdsOn1[index]]; break;
    case 2: text = g_textBank->strings[g_messageTextIds[index]]; break;
    case 3: text = g_textBank->strings[g_modeTextIds3[index]]; break;
    }
    return text;
}

// FUNCTION: 0x000d61e0
// The same for the other list (mode 0: the widget's own text pointers, +0x18).
const unsigned short * __stdcall ModeTextOff(int index, int mode, C_vt_003AB570 *widget)
{
    CONV_STACK(widget);
    switch (mode) {
    case 0 :
        return ((const unsigned short * const *)((char *)widget + 0x18))[index];
    case 1 :
        return g_textBank->strings[g_modeTextIdsOff1[index]];
    case 2 :
        return g_textBank->strings[g_modeTextIdsOff2[index]];
    case 3 :
        return g_textBank->strings[g_modeTextIds3[index]];
    }
    C_vt_003AB570 *tmp1;
    C_vt_003AB570 *tmp2 = tmp1;
    tmp1 = widget;
    return (const unsigned short *)(tmp2);
}

// FUNCTION: 0x000d6250
// esc186: MATCH once the harness's Utf8ToUnicode 0x1B2C60 is the real leaf body (harness/cg1/string/utf8_real.h)
// instead of an opaque clobber-call stand-in: the "two loads swapped" (text id before g_textBank->strings) was the
// caller scheduling around a callee it believed writes memory. Needs PIN_METHOD for this=ECX in the driver.
// Formats the ten milestone texts (text id of the list at g_modeTextIdsOn0 + 10, the needed amount
// as its argument) into one block of the text heap, once.
void C_vt_003AB570::BuildMilestoneTexts()
{
    const unsigned short **slots = (const unsigned short **)((char *)this + 0x18);
    if (*slots)
        return;
    UTF16 *text = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x400;
    *(UTF16 **)((char *)this + 0x14) = text;
    for (int i = 0; i < 10; i++, slots++) {
        *slots = text;
        int textId = g_modeTextIdsOn0[10 + i];
        const UTF16 *format = g_textBank->strings[textId];
        char number[0x20];
        struct { UTF16 empty[0x1E]; const UTF16 *str; } t;
        t.str = 0;
        sprintf(number, "%d", g_milestoneNeed[i]);
        Utf8ToUnicode(number, t.empty, 0x1E);
        WStrFormat(text, format, t.str ? t.str : t.empty, 0, 0, 0);
        int length = 0;
        while (text[length])
            length++;
        text += length + 1;
    }
}

// ==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
// Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
// address order; .bss in predicted name-hash order (docs/research/bss-order.md).
extern float g_feBlendScale;
float g_feBlendScale = 3.33333325f;                      // 0x00571718 (initialiser 0x2AF590)
// ==== end datadefs ====


// esc44 wrapper (esc72): Func_D6320 realigns; its direct call into BuildMilestoneTexts -> WStrFormat took EBX
// (WStrFormat's arg4) away in the whole program.
static __forceinline void BuildMilestoneTextsW(C_vt_003AB570 *w)
{
    w->BuildMilestoneTexts();
}

// FUNCTION: 0x000d6320 (MATCH i1x 107 -> 0: the shade and the whole SetupIcon call written once per arm, and the id kept in its
// argument slot (without that 92; SetupIcon with the id before the pivot also gives 0, but costs 0xBCBA0). Older: w50h 131 -> 107: the prompt block builds colour, then pivot, then textPos (the game's store order: colour xyz/w, pivot, textPos.x/y; 131 -> 109) and every vector component is its own forward store (x, y, z, w; the chained `x = y = z = v` stores z first: 109 -> 107, also in MilestoneShade); frame, slots and the prompt-text block now match; left (diff rows all follow from it): the game's SetupIcon set-up (false, &colour, &pos, this pushes and the EAX/ECX/ESI/EDI register arguments) sits BEFORE the `c` test and the colour / pivot stores come after it, ours emits the arms first. Tried w50h: MilestoneShade as a statement before the call (107, same), pivot declared after the colour fill (118), pivot through an inline `MilestoneOrigin(&pivot)` in the argument list (118); older w27b 147 -> 131: one `colour` local for the prompt text and the icon (the game shares the slot, 142; frame still 0x48 vs 0x38), and the icon colour chosen by an inline helper evaluated inside the SetupIcon argument list (MilestoneShade, 131); a `c ? 0.15f : 1.0f` ternary pair was 171, text colour shared with the pivot 221. Left: the game pushes SetupIcon's stack arguments before the `c` test, ours after the arms.
// esc522 291 -> 147:real SetPromptText/GetFeIcon bodies in the harness (conv SAME; the symmetric GetFeIcon sink swapped id/kind), pos/size scaled memberwise (`pos.x = ..`, `size.x *= 1.3f`: no CVec2 copy-out), the anchor computed in place (`pos -= ext * 0.5f`, the game passes &pos), mode 2's goto into the halving, pivot after the colour; BEHAVIOUR FIX: mode 2's (20, 70) margin only moves the anchor, SetupIcon gets size * 0.8 (0xD654C stores the product, the adds stay in XMM0/1). Left: frame 0x48 vs 0x38 (the game shares the text block's slots with colour/pivot), the SetupIcon pushes before the `c` test (ours duplicates them per colour arm). Tried: ext *= in place (282), colour before the mode chain (217), text locals reversed (151), a switch with fall-through (186), the second `if (mode == 2)` add (192))
// Builds the milestone icon (kind `mode`, id `index`) next to its anchor: allocates the sprite,
// optionally puts the prompt text on it (when the 0x0C sprite exists) and scales/offsets the icon
// by kind (1: x1.3, 2: x0.8, anchored as if 20 x 70 bigger).
bool C_vt_003AB570::Func_D6320(int a, int index, int c, int mode)
{
    BuildMilestoneTextsW(this);
    m_active = true;
    m_0B = false;
    int tex = g_feFade.m_texDict.m_textureId;
    CVec2 pos;
    if (a == 0) {
        pos.x = krPromptMarginX;
        pos.y = krFrameAxisYB;
    } else {
        pos.x = krTextX;
        pos.y = krTitleY;
    }
    CONV_EXPOSE(index);                 // the game reads the id from its argument slot each time (0xD638C, 0xD64F4)
    int *icon = (int *)GetFeIcon(index, mode);
    CVec2 size((float)icon[0x38 / 4], (float)icon[0x3C / 4]);
    m_10 = g_feFade.m_texDict.Alloc(tex, m_layer);
    CVec4 colour;
    if (m_0c) {
        colour.x = 0.9f;
        colour.y = 0.9f;
        colour.z = 0.9f;
        colour.w = 1.0f;
        CVec2 textPivot(0.5f, 0.5f);
        CVec2 textPos(krPromptLabelHomeXValue, krPromptTextOriginY);
        ((CHudSprite *)m_0c)->SetPromptText(g_graphicsManager.m_font, &textPos, &textPivot, &colour, 1, 0, 0, krPromptTextSize, 0, 0, FLT_MAX);
    }
    // The game lays mode 1 out falling into the `ext = size` copy shared with the default and jumps
    // from mode 2 straight to the halving (0xD6533 -> 0xD64A7): a goto, not an if/else chain (esc522).
    CVec2 ext;
    if (mode == 1) {
        size.x *= 1.3f;
        size.y *= 1.3f;
    } else if (mode == 2) {
        size.x *= 0.8f;
        size.y *= 0.8f;
        ext.x = size.x + 20.0f;         // the (20, 70) margin only moves the anchor: SetupIcon gets size
        ext.y = size.y + 70.0f;
        goto half;
    }
    ext = size;
half:
    pos -= ext * 0.5f;
    // A whole call per shade: VC merges the common ends and moves the common argument set-up in front of the test.
    if (c) {
        colour.x = 0.15f;
        colour.y = 0.15f;
        colour.z = 0.15f;
        colour.w = 0.92f;
        m_10->SetupIcon(&pos, &CVec2(0.0f, 0.0f), &size, mode, index, &colour, false);
    } else {
        colour.x = 1.0f;
        colour.y = 1.0f;
        colour.z = 1.0f;
        colour.w = 1.0f;
        m_10->SetupIcon(&pos, &CVec2(0.0f, 0.0f), &size, mode, index, &colour, false);
    }
    return true;
}

// FUNCTION: 0x000d65b0
void C_vt_003AB570::Release()
{
    m_active = false;
    if (m_0c) {
        g_feFade.m_texDict.Free(m_layer + 1, m_0c);
        m_0c = 0;
    }
    if (m_10) {
        g_feFade.m_texDict.Free(m_layer, m_10);
        m_10 = 0;
    }
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
extern const int g_modeTextIdsOff1[10] = { 1818, 1820, 1821, 1822, 2460, 2461, 1824, 1825, 1819, 1827 }; // 0x0039E8D0
extern const int g_modeTextIdsOn1[10] = { 1773, 1764, 1771, 1765, 1768, 1767, 2464, 2465, 1770, 2467 }; // 0x0039E8F8
extern const int g_modeTextIdsOff2[20] = {               // 0x0039E9C8
    1778, 1779, 1780, 1781, 1782, 1783, 1784, 1785, 1786, 1787, 1788, 1789, 1790, 1791, 1792, 1793, 1794, 1795, 1796,
    1797,
};
CVec2 g_fe57173C_4;                                      // 0x00571740
CVec2 g_fe57173C_14;                                     // 0x00571750
// ==== end of data ====
