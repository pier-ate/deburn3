// The large picture of a collected reward on the screen CB3MyBurnoutRewardsHeadlinesPage (screens/collection.cpp), always at the
// right: bright if the player has it, dark if not. Also the texts that go with it. That screen shows three kinds of rewards
// (FEICONKIND_): ten headlines, ten postcards (special events won with gold) and twenty signature takedowns.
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
// The middle of the picture is (krTextX, krTitleY) in the middle of the screen and (krPromptMarginX, krFrameAxisYB) at the
// right; the last two are the middle of the text.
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
extern const unsigned g_headlineCrashDamage[10];      // 0x0039DE4C the damage needed for each headline, dollars
extern const int g_signatureTextIds[];      // 0x0039E978 (hud/letterboxwidget.h)

// The texts per kind, for rewards the player has and (Help) has not.
extern const int g_headlineTextIds[];    // 0x0039DDF0 ten, then the ten formats for what is needed (BuildMilestoneTexts)
extern const int g_postcardTextIds[];    // 0x0039E8F8
extern const int g_postcardHelpTextIds[];   // 0x0039E8D0 of the postcards
extern const int g_signatureHelpTextIds[];   // 0x0039E9C8
extern const int g_takedownTargetTextIds[];      // 0x0039FB60 (shared by both)

// FUNCTION: 0x000d6160
// The text for reward `index` of a kind (FEICONKIND_) when the player has it. There is no default case, as in the game.
const unsigned short *RewardTextWon(int index, int kind)
{
    const unsigned short *text;
    switch (kind) {
    case FEICONKIND_HEADLINE:  text = g_textBank->strings[g_headlineTextIds[index]]; break;
    case FEICONKIND_POSTCARD:  text = g_textBank->strings[g_postcardTextIds[index]]; break;
    case FEICONKIND_SIGNATURE: text = g_textBank->strings[g_signatureTextIds[index]]; break;
    case FEICONKIND_SKILL:     text = g_textBank->strings[g_takedownTargetTextIds[index]]; break;
    }
    return text;
}

// FUNCTION: 0x000d61e0
// The text while the player does not have it. For a headline that is one of the texts made by BuildMilestoneTexts. For
// other kinds the result has no meaning; the code at the end must stay.
const unsigned short * __stdcall RewardTextNotWon(int index, int kind, CB3RewardImageComponent *widget)
{
    CONV_STACK(widget);
    switch (kind) {
    case FEICONKIND_HEADLINE:
        return widget->m_milestoneTexts[index];
    case FEICONKIND_POSTCARD:
        return g_textBank->strings[g_postcardHelpTextIds[index]];
    case FEICONKIND_SIGNATURE:
        return g_textBank->strings[g_signatureHelpTextIds[index]];
    case FEICONKIND_SKILL:
        return g_textBank->strings[g_takedownTargetTextIds[index]];
    }
    CB3RewardImageComponent *tmp1;
    CB3RewardImageComponent *tmp2 = tmp1;
    tmp1 = widget;
    return (const unsigned short *)(tmp2);
}

// FUNCTION: 0x000d6250
// Writes the ten texts that say what is needed for a headline, with the number from g_headlineCrashDamage. Their text ids
// follow the ten of g_headlineTextIds. Does nothing if they are there already.
void CB3RewardImageComponent::BuildMilestoneTexts()
{
    const unsigned short **slots = m_milestoneTexts;
    if (*slots)
        return;
    UTF16 *text = g_frontEndShared.m_strings.m_next;
    g_frontEndShared.m_strings.m_next += 0x400;
    m_milestoneBuffer = text;
    for (int i = 0; i < 10; i++, slots++) {
        *slots = text;
        int textId = g_headlineTextIds[10 + i];
        const UTF16 *format = g_textBank->strings[textId];
        char number[0x20];
        struct { UTF16 buf[0x1E]; const UTF16 *str; } t;
        t.str = 0;
        sprintf(number, "%d", g_headlineCrashDamage[i]);
        Utf8ToUnicode(number, t.buf, 0x1E);
        WStrFormat(text, format, t.str ? t.str : t.buf, 0, 0, 0);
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
// Shows picture `index` of a kind (FEICONKIND_), `dark` while the player does not have it, at the right or in the middle of
// the screen. A postcard is 1.3 times as large, a signature takedown 0.8 times and moved to the left and up. m_text is never
// allocated here.
bool CB3RewardImageComponent::ShowReward(int inMiddle, int index, int dark, int kind)
{
    BuildMilestoneTextsW(this);
    m_active = true;
    m_0B = false;
    int root = g_frontEndShared.m_spritePool.m_rootNode;
    CVec2 pos;
    // where it goes
    if (inMiddle == 0) {
        pos.x = krPromptMarginX;
        pos.y = krFrameAxisYB;
    } else {
        pos.x = krTextX;
        pos.y = krTitleY;
    }
    CONV_EXPOSE(index);                 // must stay: the game reads `index` from memory each time (0xD638C, 0xD64F4)
    C2DTexture *icon = GetFeIcon(index, kind);
    CVec2 size((float)icon->width, (float)icon->height);
    m_image = g_frontEndShared.m_spritePool.Alloc(root, m_layer);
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
    // Its size depends on the kind.
    // The goto must stay: the game jumps from the signature takedown straight to the halving (0xD6533 -> 0xD64A7).
    CVec2 ext;
    if (kind == FEICONKIND_POSTCARD) {
        size.x *= 1.3f;
        size.y *= 1.3f;
    } else if (kind == FEICONKIND_SIGNATURE) {
        size.x *= 0.8f;
        size.y *= 0.8f;
        ext.x = size.x + 20.0f;         // moves the picture only; its size stays `size`
        ext.y = size.y + 70.0f;
        goto half;
    }
    ext = size;
half:
    pos -= ext * 0.5f;
    // Nearly black while the player does not have it. The call must be written out in both arms.
    if (dark) {
        colour.x = 0.15f;
        colour.y = 0.15f;
        colour.z = 0.15f;
        colour.w = 0.92f;
        m_image->SetupIcon(&pos, &CVec2(0.0f, 0.0f), &size, kind, index, &colour, false);
    } else {
        colour.x = 1.0f;
        colour.y = 1.0f;
        colour.z = 1.0f;
        colour.w = 1.0f;
        m_image->SetupIcon(&pos, &CVec2(0.0f, 0.0f), &size, kind, index, &colour, false);
    }
    return true;
}

// FUNCTION: 0x000d65b0
void CB3RewardImageComponent::Release()
{
    m_active = false;
    if (m_text) {
        g_frontEndShared.m_spritePool.Free(m_layer + 1, m_text);
        m_text = 0;
    }
    if (m_image) {
        g_frontEndShared.m_spritePool.Free(m_layer, m_image);
        m_image = 0;
    }
}

#include "core/startvalue.h"
// Not used here: only the satellite map (widgets/satnav.cpp) sets and reads these two. Why they are in this file is not known.
CVec2 g_junctionMarkerPos;                                     // 0x00571740
CVec2 g_junctionMovieAnchor;                                     // 0x00571750
