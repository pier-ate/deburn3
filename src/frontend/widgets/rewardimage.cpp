// The large picture of a collected reward on the screens CB3MyBurnoutRewardsHeadlinesPage and CB3MyBurnoutRewardsTrophiesPage: bright if the player has it, dark
// if not. Also the texts that go with it. There are three kinds of rewards (`mode` 0 to 2) with ten entries each.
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
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"
#include "frontend/fesprite.h"
#include "core/textbank.h"
#include "core/conv.h"
#include "cg1/unicode.h"
#include "cg1/wstring.h"
#include "frontend/online/boardinput.h"
#include <stdio.h>
#include <float.h>
#include "hud/hudwidget.h"
#include "frontend/feicons.h"
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order. The names of the derived ones must stay: they decide the order in memory.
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

// Never called: it only keeps constants in the file that the game's file has too.
inline float UnplacedConstants314(float r) { return r * krFrameCornerU + r * krFrameCornerV + r * krFrameEdgeU + r * krFrameEdgeV; }
extern const unsigned g_milestoneNeed[10];      // 0x0039DE4C total needed per milestone
extern const int g_messageTextIds[];      // 0x0039E978 (hud/letterboxwidget.h)

// The texts per mode, for rewards the player has (On) and has not (Off).
extern const int g_modeTextIdsOn0[];    // 0x0039DDF0
extern const int g_modeTextIdsOn1[];    // 0x0039E8F8
extern const int g_modeTextIdsOff1[];   // 0x0039E8D0
extern const int g_modeTextIdsOff2[];   // 0x0039E9C8
extern const int g_modeTextIds3[];      // 0x0039FB60 (shared by both)

// FUNCTION: 0x000d6160
// The text for reward `index` when the player has it. There is no default case, as in the game.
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
// The text while the player does not have it. In mode 0 that is one of the texts made by BuildMilestoneTexts (+0x18). For
// other modes the result has no meaning; the code at the end must stay.
const unsigned short * __stdcall ModeTextOff(int index, int mode, CB3RewardImageComponent *widget)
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
    CB3RewardImageComponent *tmp1;
    CB3RewardImageComponent *tmp2 = tmp1;
    tmp1 = widget;
    return (const unsigned short *)(tmp2);
}

// FUNCTION: 0x000d6250
// Writes the ten texts that say what is needed for a reward of mode 0, with the number from g_milestoneNeed. Their text ids
// follow the ten of g_modeTextIdsOn0. Does nothing if they are there already.
void CB3RewardImageComponent::BuildMilestoneTexts()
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

// Must stay a wrapper: a direct call from ShowReward changes the registers of WStrFormat.
static __forceinline void BuildMilestoneTextsW(CB3RewardImageComponent *w)
{
    w->BuildMilestoneTexts();
}

// FUNCTION: 0x000d6320
// Shows picture `index` of kind `mode`, dark if `c` is set. `a` 0: at the right, else in the middle of the screen. Mode 1 is
// 1.3 times as large, mode 2 0.8 times and moved to the left and up. m_text is never allocated here.
bool CB3RewardImageComponent::ShowReward(int a, int index, int c, int mode)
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
    CONV_EXPOSE(index);                 // must stay: the game reads `index` from memory each time (0xD638C, 0xD64F4)
    int *icon = (int *)GetFeIcon(index, mode);
    CVec2 size((float)icon[0x38 / 4], (float)icon[0x3C / 4]);
    m_image = g_feFade.m_texDict.Alloc(tex, m_layer);
    CVec4 colour;
    if (m_text) {
        colour.x = 0.9f;
        colour.y = 0.9f;
        colour.z = 0.9f;
        colour.w = 1.0f;
        CVec2 textPivot(0.5f, 0.5f);
        CVec2 textPos(krPromptLabelHomeXValue, krPromptTextOriginY);
        ((CHudSprite *)m_text)->SetPromptText(g_graphicsManager.m_font, &textPos, &textPivot, &colour, 1, 0, 0, krPromptTextSize, 0, 0, FLT_MAX);
    }
    // The goto must stay: the game jumps from mode 2 straight to the halving (0xD6533 -> 0xD64A7).
    CVec2 ext;
    if (mode == 1) {
        size.x *= 1.3f;
        size.y *= 1.3f;
    } else if (mode == 2) {
        size.x *= 0.8f;
        size.y *= 0.8f;
        ext.x = size.x + 20.0f;         // moves the picture only; its size stays `size`
        ext.y = size.y + 70.0f;
        goto half;
    }
    ext = size;
half:
    pos -= ext * 0.5f;
    // The call must be written out in both arms.
    if (c) {
        colour.x = 0.15f;
        colour.y = 0.15f;
        colour.z = 0.15f;
        colour.w = 0.92f;
        m_image->SetupIcon(&pos, &CVec2(0.0f, 0.0f), &size, mode, index, &colour, false);
    } else {
        colour.x = 1.0f;
        colour.y = 1.0f;
        colour.z = 1.0f;
        colour.w = 1.0f;
        m_image->SetupIcon(&pos, &CVec2(0.0f, 0.0f), &size, mode, index, &colour, false);
    }
    return true;
}

// FUNCTION: 0x000d65b0
void CB3RewardImageComponent::Release()
{
    m_active = false;
    if (m_text) {
        g_feFade.m_texDict.Free(m_layer + 1, m_text);
        m_text = 0;
    }
    if (m_image) {
        g_feFade.m_texDict.Free(m_layer, m_image);
        m_image = 0;
    }
}

#include "core/startvalue.h"
CVec2 g_fe57173C_4;                                      // 0x00571740
CVec2 g_fe57173C_14;                                     // 0x00571750
