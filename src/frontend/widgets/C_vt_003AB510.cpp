// Widget C_vt_003AB510 (g_widgetMgr+0x4AD0) (config/tu_split.csv tu 329, 0xEE710-0xEEFD0,
// .CRT$XCU segment 310: headers H1 H2 H3 H5 H4 H6). Only Release is decompiled so far.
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
#include "core/inobject.h"
#include "core/rdataconst.h"            // g_k39BF24
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"
#include "frontend/fesprite.h"
#include "core/maths.h"
#include "core/vec4.h"
#include "audio/soundmgr.h"
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order (row 324 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krTitleY             = 26.0f;
const float krSubtitleTextSize   = 21.0f;
const float krTitleTextSize      = 26.0f;
const float krSubtitleY          = 46.0f;
const float krCameraNameY        = 414.0f;
const float krCameraNameTextSize = 27.0f;
const float krPromptTextSize     = 23.0f;
const float krLogoWidth          = 455.0f;
const float krLogoHeight         = 146.0f;

const float krTitleX = krMenuPageCentreX;                               // 0x00571F14 320
const float krNamePositionX = krMenuPageCentreX;                        // 0x00571F40 320
const float krSubtitlePivotX = krMenuPageCentreX;                       // 0x00571F3C 320
const float krPromptsY = krLayoutBottomEdge - 11.5f;                    // 0x00571EC4 446.5
const float krGameLogoAnchorX = krMenuPageCentreX;                      // 0x00571F24 320
const float krCreditsGameLogoCentrePosY = krLayoutCentreY;              // 0x00571F38 240

// FUNCTION: 0x000eeea0
void C_vt_003AB510::Release()
{
    m_active = false;
    if (m_14) {
        g_feFade.m_texDict.Free(m_layer, m_14);
        m_14 = 0;
    }
    if (m_18) {
        g_feFade.m_texDict.Free(m_layer, m_18);
        m_18 = 0;
    }
    g_feFade.m_texDict.Free(m_layer + 1, m_1c);
    g_feFade.m_texDict.Free(m_layer, m_20);
    g_feFade.m_texDict.Free(m_layer, m_24);
    g_feFade.m_texDict.Free(m_layer, m_28);
    m_1c = 0;
    m_20 = 0;
    m_24 = 0;
    m_28 = 0;
    FeFreeRootSprite(m_root1);
    m_root1 = 0;
    FeFreeRootSprite(m_root0);
    m_root0 = 0;
}

extern float g_fe_4088DC;               // 0x004088DC (32.0f)

// FUNCTION: 0x000eef50
// Places the centre sprite: x from g_fe_571F40, y from t.
void C_vt_003AB510::Func_EEF50(float t)
{
    CFeSpriteDef *s = m_1c;
    CVec2 a;
    a.y = g_fe_4088DC * t + krCameraNameY;
    CVec2 half(s->size.x * 0.5f, s->size.y);
    CVec2 h2 = half;
    a.x = krNamePositionX;
    s->pos = a - h2;
}

// FUNCTION: 0x000eed30
// Per-frame update (virtual slot 0): fades the camera-target colour in/out with the screen phase.
// Phases 0-1 fade the centre sprite in (alpha 0), phases 2-4 out (alpha t), phase 5 pulses it.
void C_vt_003AB510::Slot0(int arg)
{
    CVec4 cam = g_feFade.m_white;
    switch (g_feFade.m_phase) {
    case 0:
    case 1:
        cam.w = 0.0f;
        Func_EEF50(1.0f - g_feFade.m_progress);
        break;
    case 2:
    case 3:
    case 4:
    {
        float t = g_feFade.m_progress;
        cam.w = t;
        Func_EEF50(1.0f - t);
        break;
    }
    case 5:
    {
        CVec4 white;
        white.x = 1.0f;
        white.y = 1.0f;
        white.z = 1.0f;
        float now = g_audioTime;
        float w;
        if (now - *(float *)&m_2c > 2.0f)
            w = Sin((now - (float)(int)now) * g_k39BF24) + 0.5f;
        else
            w = 0.0f;
        white.w = w;
        m_1c->colour = white;
        break;
    }
    }
    m_root0->colour = cam;
}

#include "cg1/fenode.h"
#include "frontend/C_vt_003AB5D8.h"      // CFeSprite::SetImage
#include "core/textbank.h"
#include "frontend/feicons.h"

#include "core/vec4init.h"
extern SVec4Init g_fe_4088D0Data;  // 0x004088D0 (the inner node's pos and size)
#define g_fe_4088D0 ((CVec4 &)g_fe_4088D0Data)
#define g_feTitleLogo4645D0 IN_OBJECT(g_carSlots, 0x5b8, CTexture **)  // 0x004645D0 (the BURNOUT 3 logo texture)
extern CVec2     g_feTitleLogoUV[2];    // 0x00557760 (uv0, uv1)

// 0x1C1530 CGt2dFrame::AddChild inlined (as in C_vt_003AB4C8.cpp): the free-list take with the
// early `return 0`.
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

// The first node: parent, then the rect and colour.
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

// The second node: parent, pos and size stored block-relative, the header added before the colour.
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

// FUNCTION: 0x000ee710 ?Func_EE710@C_vt_003AB510@@ (esc250: decompdecomp's body and harness context (real AddChild /
// SetupFontText / SetImage bodies, the data escaped); this=EBX, returns true)
// Builds the title screen (the screen at 0x55A0xx, C_vt_003ABF14::Func_8D790): a root node under the front-end root
// (white, alpha 0: Slot0 fades it in) and an inner node at 0x4088D0, then the texts "A Criterion Games Production"
// (#188, 26 high), the EA line (#3395, 21 high), the prompt (#0, 27 high, drawn by Draw2DTextB in layer + 1), the
// two-part line #189 + #190 (23 high, centred together in g_fe_571F2C, 30 to the right) and the logo (455x146).
bool C_vt_003AB510::Func_EE710()
{
    m_active = true;
    m_0B = false;
    CVec4 camColour = g_feFade.m_white;
    CVec4 fadeColour = g_feFade.colour;                 // front-end colour 0 (175, 210, 255)
    CGt2dFrame *parent = (CGt2dFrame *)g_feFade.m_texDict.m_textureId;
    CGt2dFrame *rootNode = FeAddChildNode(parent);
    m_root0 = (CFeSpriteDef *)rootNode;
    camColour.w = 0.0f;
    rootNode->colour = camColour;
    CGt2dFrame *contentNode = FeAddChildBlock((CGt2dFrame *)m_root0);
    m_root1 = (CFeSpriteDef *)contentNode;
    FeResetRect(m_root1);
    m_root1->pos = ((const CVec2 *)&g_fe_4088D0)[0];
    m_root1->size = ((const CVec2 *)&g_fe_4088D0)[1];
    g_feFade.m_texDict.m_layers[m_layer + 1].m_0C = (int)m_root1;
    m_14 = g_feFade.m_texDict.Alloc((int)m_root0, m_layer);
    m_18 = g_feFade.m_texDict.Alloc((int)m_root0, m_layer);
    m_1c = g_feFade.m_texDict.Alloc((int)m_root0, m_layer + 1);
    m_20 = g_feFade.m_texDict.Alloc((int)m_root0, m_layer);
    m_24 = g_feFade.m_texDict.Alloc((int)m_root0, m_layer);
    m_28 = g_feFade.m_texDict.Alloc((int)m_root0, m_layer);
    float titleX = krMenuPageCentreX;
    if (m_14) {
        CVec4 grey;
        grey.x = 0.9f;
        grey.y = 0.9f;
        grey.z = 0.9f;
        grey.w = 1.0f;
        CVec2 pivot(0.5f, 0.0f);
        CVec2 anchor(titleX, krTitleY);
        m_14->SetupFontText(krTitleTextSize, g_graphicsManager.m_font, &anchor, &pivot, &grey, g_textBank->strings[0x2F0 / 4], (PFN_FeSpriteDraw)Draw2DTextA);
    }
    if (m_18) {
        CVec2 pivot(0.5f, 0.0f);
        CVec2 anchor(titleX, krSubtitleY);
        m_18->SetupFontText(krSubtitleTextSize, g_graphicsManager.m_font, &anchor, &pivot, &fadeColour, g_textBank->strings[0x350C / 4], (PFN_FeSpriteDraw)Draw2DTextA);
    }
    {
        CVec2 pivot(0.5f, 1.0f);
        CVec2 anchor(krNamePositionX, krCameraNameY);
        m_1c->SetupFontText(krCameraNameTextSize, g_graphicsManager.m_font, &anchor, &pivot, &camColour, g_textBank->strings[0], (PFN_FeSpriteDraw)Draw2DTextB);
    }
    float labelX = krSubtitlePivotX;
    {
        CVec4 grey;
        grey.x = 0.75f;
        grey.y = 0.75f;
        grey.z = 0.75f;
        grey.w = 1.0f;
        CVec2 pivot(0.5f, 0.5f);
        CVec2 anchor(labelX, krPromptsY);
        m_20->SetupFontText(krPromptTextSize, g_graphicsManager.m_font, &anchor, &pivot, &grey, g_textBank->strings[0x2F4 / 4], (PFN_FeSpriteDraw)Draw2DTextA);
    }
    {
        CVec4 grey;
        grey.x = 0.75f;
        grey.y = 0.75f;
        grey.z = 0.75f;
        grey.w = 1.0f;
        CVec2 pivot(0.5f, 0.5f);
        CVec2 anchor(labelX, krPromptsY);
        m_24->SetupFontText(krPromptTextSize, g_graphicsManager.m_font, &anchor, &pivot, &grey, g_textBank->strings[0x2F8 / 4], (PFN_FeSpriteDraw)Draw2DTextA);
    }
    CVec2 size20 = m_20->size;
    CVec2 size24 = m_24->size;
    float leftX = (krMenuInnerMaxX - (size24.x + size20.x)) * 0.5f + 30.0f;
    {
        CVec4 grey;
        grey.x = 0.75f;
        grey.y = 0.75f;
        grey.z = 0.75f;
        grey.w = 1.0f;
        CVec2 pivot(0.0f, 0.5f);
        CVec2 anchor(leftX, krPromptsY);
        m_20->SetupFontText(krPromptTextSize, g_graphicsManager.m_font, &anchor, &pivot, &grey, g_textBank->strings[0x2F4 / 4], (PFN_FeSpriteDraw)Draw2DTextA);
    }
    {
        CVec4 grey;
        grey.x = 0.75f;
        grey.y = 0.75f;
        grey.z = 0.75f;
        grey.w = 1.0f;
        CVec2 pivot(0.0f, 0.5f);
        CVec2 anchor(size20.x + leftX, krPromptsY);
        m_24->SetupFontText(krPromptTextSize, g_graphicsManager.m_font, &anchor, &pivot, &grey, g_textBank->strings[0x2F8 / 4], (PFN_FeSpriteDraw)Draw2DTextA);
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
        ((CFeSprite *)m_28)->SetImage(&logoPos, &pivot, &logoSize, &white, g_feTitleLogo4645D0, &g_feTitleLogoUV[0],
                                      &g_feTitleLogoUV[1], 0);
    }
    *(float *)&m_2c = g_audioTime;
    return true;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
#include "core/vec4init.h"
SVec4Init g_fe_4088D0Data = { 0.0f, 384.0f, 640.0f, 32.0f }; // 0x004088D0
float g_fe_4088DC = 32.0f;                               // 0x004088DC
// ==== end of data ====
