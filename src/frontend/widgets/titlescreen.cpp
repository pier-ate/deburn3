// The contents of the title screen (g_widgetMgr+0x4AD0): the logo of the game, the lines of the makers above and below, and
// the pulsing text near the bottom (text 0, "Press START to continue").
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
#include "core/inobject.h"
#include "core/rdataconst.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"
#include "frontend/fesprite.h"
#include "core/maths.h"
#include "core/vec4.h"
#include "audio/soundmgr.h"
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order. The names of the derived ones must stay: they decide the order in memory.
// krNamePositionX is the middle of the pulsing text, krSubtitlePivotX and krCopyrightY that of the copyright line at the
// bottom, krCreditsGameLogoCentrePosY the height of the logo's middle.
const float krCriterionLineY             = 26.0f;
const float krEaTextSize   = 21.0f;
const float krCriterionTextSize      = 26.0f;
const float krEaLineY          = 46.0f;
const float krStartPromptY        = 414.0f;
const float krStartPromptTextSize = 27.0f;
const float krCopyrightTextSize     = 23.0f;
const float krLogoWidth          = 455.0f;
const float krLogoHeight         = 146.0f;

const float krTitleX = krMenuPageCentreX;                               // 0x00571F14 320
const float krNamePositionX = krMenuPageCentreX;                        // 0x00571F40 320
const float krSubtitlePivotX = krMenuPageCentreX;                       // 0x00571F3C 320
const float krCopyrightY = krLayoutBottomEdge - 11.5f;                    // 0x00571EC4 446.5
const float krGameLogoAnchorX = krMenuPageCentreX;                      // 0x00571F24 320
const float krCreditsGameLogoCentrePosY = krLayoutCentreY;              // 0x00571F38 240

#include "cg1/fenode.h"
#include "frontend/scrollbar.h"          // CFeSprite::SetImage
#include "core/textbank.h"
#include "frontend/feicons.h"

#include "core/vec4init.h"
extern SVec4Init g_titlePromptAreaData;  // 0x004088D0 (place and size of the rectangle that clips the pulsing text)
#define g_titlePromptArea ((CVec4 &)g_titlePromptAreaData)
#define g_titleLogoTexture IN_OBJECT(g_carSlots, 0x5b8, CTexture **)  // 0x004645D0 (the BURNOUT 3 logo texture)
#include "frontend/feiconuvs.h"          // g_iconRects: [11] (0x00557760) is the logo

// CGt2dFrame::AddChild (0x1C1530), inline, in two parts: this one takes the memory for a new node under `parent`.
static __forceinline CFeBlock *FeTakeBlock(CGt2dFrame *parent)
{
    CFeHeap *heap = parent->kids.heap;
    CFeBlock *block = heap->freeList;
    if (!block)
        return 0;
    heap->freeList = block->next;
    if (block->next)
        block->next->prev = 0;
    CFeBlock *u = parent->kids.used;
    if (!u)
        block->next = u;
    else {
        block->next = u;
        u->prev = block;
    }
    parent->kids.used = block;
    return block;
}

// The whole of it, for the first node.
static __forceinline CGt2dFrame *FeAddChildNode(CGt2dFrame *parent)
{
    CFeBlock *block = FeTakeBlock(parent);
    CGt2dFrame *n = (CGt2dFrame *)(block + 1);
    n->parent = parent;
    n->pos.x = 0.0f;
    n->pos.y = 0.0f;
    n->size.x = 1.0f;
    n->size.y = 1.0f;
    n->colour.x = 1.0f;
    n->colour.y = 1.0f;
    n->colour.z = 1.0f;
    n->colour.w = 1.0f;
    return n;
}

// The same for the second node, which needs `block++` in the middle.
static __forceinline CGt2dFrame *FeAddChildBlock(CGt2dFrame *parent)
{
    CFeBlock *block = FeTakeBlock(parent);
    CGt2dFrame *n = (CGt2dFrame *)(block + 1);
    n->parent = parent;
    n->pos.x = 0.0f;
    n->pos.y = 0.0f;
    n->size.x = 1.0f;
    n->size.y = 1.0f;
    block++;
    n = (CGt2dFrame *)block;
    n->colour.x = 1.0f;
    n->colour.y = 1.0f;
    n->colour.z = 1.0f;
    n->colour.w = 1.0f;
    return n;
}

static __forceinline void FeResetRect(CFeSpriteDef *n)
{
    n->pos.x = 0.0f;
    n->pos.y = 0.0f;
    n->size.x = 1.0f;
    n->size.y = 1.0f;
    n->colour.x = 1.0f;
    n->colour.y = 1.0f;
    n->colour.z = 1.0f;
    n->colour.w = 1.0f;
}

// FUNCTION: 0x000ee710 ?Prepare@CB3TitleScreenComponent@@
// Opens the title screen, still invisible; called from CB3TitleScreenPage::PrepareTitleScreenPage. From the top: "A
// Criterion Games Production" (text 188), the line of EA (3395), the logo, the pulsing text (0), and at the bottom one line in
// two parts (189 and 190), which are set up twice to find their widths.
bool CB3TitleScreenComponent::Prepare()
{
    m_active = true;
    m_0B = false;
    CVec4 invisible = g_frontEndShared.m_white;                 // its alpha is cleared below
    CVec4 normalColour = g_frontEndShared.colour;               // front-end colour 0 (175, 210, 255)
    CGt2dFrame *parent = (CGt2dFrame *)g_frontEndShared.m_spritePool.m_rootNode;
    CGt2dFrame *rootNode = FeAddChildNode(parent);
    m_root = (CFeSpriteDef *)rootNode;
    invisible.w = 0.0f;
    rootNode->colour = invisible;
    CGt2dFrame *clipNode = FeAddChildBlock((CGt2dFrame *)m_root);
    m_promptClip = (CFeSpriteDef *)clipNode;
    FeResetRect(m_promptClip);
    m_promptClip->pos = ((const CVec2 *)&g_titlePromptArea)[0];
    m_promptClip->size = ((const CVec2 *)&g_titlePromptArea)[1];
    g_frontEndShared.m_spritePool.m_layers[m_layer + 1].m_clipNode = (CGt2dFrame *)m_promptClip;
    m_criterionText = g_frontEndShared.m_spritePool.Alloc((int)m_root, m_layer);
    m_eaText = g_frontEndShared.m_spritePool.Alloc((int)m_root, m_layer);
    m_promptText = g_frontEndShared.m_spritePool.Alloc((int)m_root, m_layer + 1);
    m_bottomTextLeft = g_frontEndShared.m_spritePool.Alloc((int)m_root, m_layer);
    m_bottomTextRight = g_frontEndShared.m_spritePool.Alloc((int)m_root, m_layer);
    m_logo = g_frontEndShared.m_spritePool.Alloc((int)m_root, m_layer);
    float titleX = krMenuPageCentreX;
    if (m_criterionText) {
        CVec4 grey;
        grey.x = 0.9f;
        grey.y = 0.9f;
        grey.z = 0.9f;
        grey.w = 1.0f;
        CVec2 pivot(0.5f, 0.0f);
        CVec2 anchor(titleX, krCriterionLineY);
        m_criterionText->SetupFontText(krCriterionTextSize, g_graphicsManager.m_font, &anchor, &pivot, &grey, g_textBank->strings[TEXT_CRITERION_PRODUCTION], (PFN_FeSpriteDraw)Draw2DTextA);
    }
    if (m_eaText) {
        CVec2 pivot(0.5f, 0.0f);
        CVec2 anchor(titleX, krEaLineY);
        m_eaText->SetupFontText(krEaTextSize, g_graphicsManager.m_font, &anchor, &pivot, &normalColour, g_textBank->strings[TEXT_IN_ASSOCIATION_WITH_EA], (PFN_FeSpriteDraw)Draw2DTextA);
    }
    {
        CVec2 pivot(0.5f, 1.0f);
        CVec2 anchor(krNamePositionX, krStartPromptY);
        m_promptText->SetupFontText(krStartPromptTextSize, g_graphicsManager.m_font, &anchor, &pivot, &invisible, g_textBank->strings[TEXT_PRESS_START], (PFN_FeSpriteDraw)Draw2DTextB);
    }
    float labelX = krSubtitlePivotX;
    {
        CVec4 grey;
        grey.x = 0.75f;
        grey.y = 0.75f;
        grey.z = 0.75f;
        grey.w = 1.0f;
        CVec2 pivot(0.5f, 0.5f);
        CVec2 anchor(labelX, krCopyrightY);
        m_bottomTextLeft->SetupFontText(krCopyrightTextSize, g_graphicsManager.m_font, &anchor, &pivot, &grey, g_textBank->strings[TEXT_COPYRIGHT], (PFN_FeSpriteDraw)Draw2DTextA);
    }
    {
        CVec4 grey;
        grey.x = 0.75f;
        grey.y = 0.75f;
        grey.z = 0.75f;
        grey.w = 1.0f;
        CVec2 pivot(0.5f, 0.5f);
        CVec2 anchor(labelX, krCopyrightY);
        m_bottomTextRight->SetupFontText(krCopyrightTextSize, g_graphicsManager.m_font, &anchor, &pivot, &grey, g_textBank->strings[TEXT_ALL_RIGHTS_RESERVED], (PFN_FeSpriteDraw)Draw2DTextA);
    }
    CVec2 leftSize = m_bottomTextLeft->size;
    CVec2 rightSize = m_bottomTextRight->size;
    float leftX = (krMenuInnerMaxX - (rightSize.x + leftSize.x)) * 0.5f + 30.0f;
    {
        CVec4 grey;
        grey.x = 0.75f;
        grey.y = 0.75f;
        grey.z = 0.75f;
        grey.w = 1.0f;
        CVec2 pivot(0.0f, 0.5f);
        CVec2 anchor(leftX, krCopyrightY);
        m_bottomTextLeft->SetupFontText(krCopyrightTextSize, g_graphicsManager.m_font, &anchor, &pivot, &grey, g_textBank->strings[TEXT_COPYRIGHT], (PFN_FeSpriteDraw)Draw2DTextA);
    }
    {
        CVec4 grey;
        grey.x = 0.75f;
        grey.y = 0.75f;
        grey.z = 0.75f;
        grey.w = 1.0f;
        CVec2 pivot(0.0f, 0.5f);
        CVec2 anchor(leftSize.x + leftX, krCopyrightY);
        m_bottomTextRight->SetupFontText(krCopyrightTextSize, g_graphicsManager.m_font, &anchor, &pivot, &grey, g_textBank->strings[TEXT_ALL_RIGHTS_RESERVED], (PFN_FeSpriteDraw)Draw2DTextA);
    }
    {
        CVec2 logoSize(krLogoWidth, krLogoHeight);
        CVec2 logoPos;
        logoPos.x = krGameLogoAnchorX;
        CVec4 white;
        white.x = 1.0f;
        white.y = 1.0f;
        white.z = 1.0f;
        white.w = 1.0f;
        CVec2 pivot(0.5f, 0.5f);
        logoPos.y = krCreditsGameLogoCentrePosY;
        ((CFeSprite *)m_logo)->SetImage(&logoPos, &pivot, &logoSize, &white, g_titleLogoTexture, &g_iconRects[11].uv0,
                                      &g_iconRects[11].uv1, 0);
    }
    m_openTime = g_audioTime;
    return true;
}

// FUNCTION: 0x000eed30
// Slot 0: fades everything with the screen while it opens or closes, and slides the text near the bottom in or out. When the
// screen is open that text is invisible until 2 s after the screen was opened, then its alpha goes from 0.5 up and back once
// a second.
void CB3TitleScreenComponent::UpdateFrame(int arg)
{
    CVec4 rootColour = g_frontEndShared.m_white;
    switch (g_frontEndShared.m_phase) {
    case CFrontEndShared::PHASE_START:
    case CFrontEndShared::PHASE_END:
        rootColour.w = 0.0f;
        PlacePrompt(1.0f - g_frontEndShared.m_progress);
        break;
    case CFrontEndShared::PHASE_FADE_IN:
    case CFrontEndShared::PHASE_FORWARD:
    case CFrontEndShared::PHASE_BACK:
    {
        float t = g_frontEndShared.m_progress;
        rootColour.w = t;
        PlacePrompt(1.0f - t);
        break;
    }
    case CFrontEndShared::PHASE_SHOWN:
    {
        CVec4 white;
        white.x = 1.0f;
        white.y = 1.0f;
        white.z = 1.0f;
        float now = g_audioTime;
        float w;
        if (now - m_openTime > 2.0f)
            w = Sin((now - (float)(int)now) * kPiRadians) + 0.5f;
        else
            w = 0.0f;
        white.w = w;
        m_promptText->colour = white;
        break;
    }
    }
    m_root->colour = rootColour;
}

// FUNCTION: 0x000eeea0
void CB3TitleScreenComponent::Release()
{
    m_active = false;
    if (m_criterionText) {
        g_frontEndShared.m_spritePool.Free(m_layer, m_criterionText);
        m_criterionText = 0;
    }
    if (m_eaText) {
        g_frontEndShared.m_spritePool.Free(m_layer, m_eaText);
        m_eaText = 0;
    }
    g_frontEndShared.m_spritePool.Free(m_layer + 1, m_promptText);
    g_frontEndShared.m_spritePool.Free(m_layer, m_bottomTextLeft);
    g_frontEndShared.m_spritePool.Free(m_layer, m_bottomTextRight);
    g_frontEndShared.m_spritePool.Free(m_layer, m_logo);
    m_promptText = 0;
    m_bottomTextLeft = 0;
    m_bottomTextRight = 0;
    m_logo = 0;
    FeFreeNode(m_promptClip);
    m_promptClip = 0;
    FeFreeNode(m_root);
    m_root = 0;
}

// FUNCTION: 0x000eef50
// Places the pulsing text: `t` 0 = its place, 1 = below the rectangle that clips it, where it is not seen.
void CB3TitleScreenComponent::PlacePrompt(float t)
{
    CFeSpriteDef *s = m_promptText;
    CVec2 a;
    a.y = g_titlePromptArea.w * t + krStartPromptY;        // 0x4088DC, the height of that rectangle
    CVec2 half(s->size.x * 0.5f, s->size.y);
    CVec2 h2 = half;
    a.x = krNamePositionX;
    s->pos = a - h2;
}

#include "core/startvalue.h"
#include "core/vec4init.h"
SVec4Init g_titlePromptAreaData(0.0f, 384.0f, 640.0f, 32.0f); // 0x004088D0
