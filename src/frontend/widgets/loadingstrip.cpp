// The strip at the bottom of the loading screen (g_widgetMgr+0xF08): "LOADING" (text 0xC1) in the middle and a small
// picture of a car (texture LOADCAR2) at each side. The two pictures step towards the middle, become one large picture there
// (LOADCAR1), and begin again.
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
#include "frontend/febar.h"
#include "frontend/scrollbar.h"
#include "frontend/feicons.h"
#include "cg1/fenode.h"
#include "core/textbank.h"
#include "game/eventrequest.h"
#include "app/racetask.h"
#include <float.h>

// All code reads this file's copy of the 320 from layout.h (krMenuCentreX, 0x00396EB0). Its name for other files; the linker drops the object.
extern __declspec(selectany) const float g_k396EB0 = 320.0f;

// The file's own constants, in the game's order. The names of the derived ones must stay: they decide the order in memory.
const float krStayTime     = 0.3f;
const float krFadeTime      = 0.4f;
const float krPictureWidth  = 180.0f;
const float krPictureHeight = 90.0f;
const float krIconWidth     = 80.0f;
const float krIconHeight    = 40.0f;
const float krPanelHeight   = 50.0f;
const float krBorderHeight  = 2.0f;
const float krTextSize      = 22.0f;

extern const CVec2 kHalfPivot(0.5f, 0.5f);                              // 0x004075D0
const float krInvBlinkWindow = 1.0f / krFadeTime;                       // 0x00570B44 2.5
const float krBarPosY = krLayoutBottomEdge - 20.0f;                     // 0x00570B18 438
const float krPictureBaseX = krPictureHeight;                           // 0x00570AE8 90: the left picture's first place
const float krPictureLastX = krPictureWidth + krIconHeight;              // 0x00570B10 220: its last one before the middle
const float krPictureStepX = (krPictureLastX - krPictureBaseX) * 0.5f; // 0x00570B1C 65: from one place to the next
const float krPictureY = krBarPosY - krPanelHeight * 0.5f;              // 0x00570B3C 413: the middle of text and pictures

// (0x570B20 is this file's krMenuTotalWidth, 640.)

// CGt2dFrame::AddChild (0x1C1530), inline: a new node under `parent`.
static __forceinline CGt2dFrame *FeAddChildInline(CGt2dFrame *parent)
{
    CFeBlock *block = parent->kids.heap->freeList;
    if (block) {
        parent->kids.heap->freeList = block->next;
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
    }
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

// FUNCTION: 0x000cb5f0
// Opens the strip: a panel between two thin lines, the text, and the picture with its mirror image; text and pictures are
// invisible at first. With `arg` 1 the panel is filled, else it is not drawn. The blocks and the order in them must stay.
bool CB3LoadingBarComponent::Prepare(int arg)
{
    int layer = m_layer;
    CFeWidget::Prepare();
    m_holdTime = 0.0f;
    m_fadeTimer = krFadeTime;
    m_place = PLACE_FIRST;
    m_step = STEP_APPEAR;
    int textLayer = layer + 1;
    CGt2dFrame *parent = (CGt2dFrame *)g_frontEndShared.m_spritePool.m_rootNode;
    m_root = (CFeSpriteDef *)FeAddChildInline(parent);
    m_topLine = g_frontEndShared.m_spritePool.Alloc((int)m_root, layer);
    m_bottomLine = g_frontEndShared.m_spritePool.Alloc((int)m_root, layer);
    m_panel = g_frontEndShared.m_spritePool.Alloc((int)m_root, layer);
    {
        CVec2 size(krMenuTotalWidth, krBorderHeight);
        CVec2 pivot(0.0f, 1.0f);
        CVec2 anchor(0.0f, krBarPosY - krPanelHeight);
        ((CFeBarSprite *)m_topLine)->Setup(&anchor, &pivot, &size, (const CVec4 *)&g_frontEndShared, 0.0f, &g_frontEndShared.m_black);
    }
    {
        CVec2 size(krMenuTotalWidth, krBorderHeight);
        CVec2 pivot(0.0f, 0.0f);
        CVec2 anchor(0.0f, krBarPosY);
        ((CFeBarSprite *)m_bottomLine)->Setup(&anchor, &pivot, &size, (const CVec4 *)&g_frontEndShared, 0.0f, &g_frontEndShared.m_black);
    }
    {
        CVec2 size(krMenuTotalWidth, krPanelHeight);
        CVec2 pivot(0.0f, 1.0f);
        CVec2 anchor(0.0f, krBarPosY);
        CFeSpriteDef *sp = m_panel;
        int flags = 0;
        if (arg == 1)
            flags = FEBOX_FILL;
        sp->SetupBox(&anchor, &pivot, &size, flags, 0.0f);
    }
    m_picture = g_frontEndShared.m_spritePool.Alloc((int)m_root, textLayer);
    m_mirrorPicture = g_frontEndShared.m_spritePool.Alloc((int)m_root, textLayer);
    m_label = g_frontEndShared.m_spritePool.Alloc((int)m_root, textLayer);
    // The two colours and textY must be declared here; c1 is used for the pictures too.
    CVec4 c1;
    CVec4 c2;
    float textY;
    {
        c1 = g_frontEndShared.m_text;
        c2 = g_frontEndShared.m_text2;
        c1.w = 0.0f;
        c2.w = 0.0f;
        textY = krPictureY;
        CVec2 textPos(krMenuCentreX, textY);
        ((CFeSprite *)m_label)->SetText(&textPos, &kHalfPivot, &c1, &c2, krTextSize, 1.0f, g_textBank->strings[TEXT_LOADING_TITLE], 0, FLT_MAX);
    }
    {
        c1 = g_frontEndShared.m_white;
        c1.w = 0.0f;
        float iconX = krPictureBaseX;
        {
            CVec2 imgSize(krIconWidth, krIconHeight);
            CVec2 imgPos(iconX, textY);
            ((CFeSprite *)m_picture)->SetImage(&imgPos, &kHalfPivot, &imgSize, &c1,
                                          g_feSharedIconTextures[26], &g_iconRects[0].uv0,
                                          &g_iconRects[0].uv1, 0);
        }
        {
            CVec2 uvA(g_iconRects[0].uv0.x, g_iconRects[0].uv1.y);
            CVec2 uvB(g_iconRects[0].uv1.x, g_iconRects[0].uv0.y);
            CVec2 imgSize(krIconWidth, krIconHeight);
            CVec2 imgPos(krMenuTotalWidth - iconX, textY);
            ((CFeSprite *)m_mirrorPicture)->SetImage(&imgPos, &kHalfPivot, &imgSize, &c1,
                                          g_feSharedIconTextures[26], &uvB, &uvA, 0);
        }
    }
    return true;
}

// FUNCTION: 0x000cb9d0
void CB3LoadingBarComponent::Release()
{
    int layer = m_layer;
    int textLayer = layer + 1;
    if (m_label) {
        g_frontEndShared.m_spritePool.Free(textLayer, m_label);
        m_label = 0;
    }
    if (m_picture) {
        g_frontEndShared.m_spritePool.Free(textLayer, m_picture);
        m_picture = 0;
    }
    if (m_mirrorPicture) {
        g_frontEndShared.m_spritePool.Free(textLayer, m_mirrorPicture);
        m_mirrorPicture = 0;
    }
    if (m_topLine) {
        g_frontEndShared.m_spritePool.Free(layer, m_topLine);
        m_topLine = 0;
    }
    if (m_bottomLine) {
        g_frontEndShared.m_spritePool.Free(layer, m_bottomLine);
        m_bottomLine = 0;
    }
    if (m_panel) {
        g_frontEndShared.m_spritePool.Free(layer, m_panel);
        m_panel = 0;
    }
    if (m_root) {
        FeFreeNode(m_root);
        m_root = 0;
    }
    m_active = false;
}


// FUNCTION: 0x000cba80 ?UpdateFrame@CB3LoadingBarComponent@@UAEXH@Z
// Slot 0: moves the pictures (m_step, m_place); `arg` holds the frame time as a float. The text appears with the first place
// and fades with the last but one. The picture must be set in both arms of STEP_MOVE.
void CB3LoadingBarComponent::UpdateFrame(int arg)
{
    float dt = *(float *)&arg;
    if (g_halfRateOn)
        dt *= 2.0f;
    switch (m_step) {
    case STEP_APPEAR: {
        m_fadeTimer -= dt;
        if (m_fadeTimer < 0.0f) {
            m_step = STEP_STAY;
            m_holdTime = krStayTime;
            return;
        }
        float alpha = 1.0f - m_fadeTimer * krInvBlinkWindow;
        CVec4 colour;
        colour = m_picture->colour;
        colour.w = alpha;
        m_picture->colour = colour;
        if (m_place == PLACE_MIDDLE)
            colour.w = 0.0f;
        m_mirrorPicture->colour = colour;
        if (m_place == PLACE_FIRST) {
            colour = m_label->colour;
            colour.w = alpha;
            m_label->colour.v = colour.v;
        }
        break;
    }
    case STEP_STAY:
        m_holdTime -= dt;
        if (m_holdTime < 0.0f) {
            m_step = STEP_FADE;
            m_fadeTimer = krFadeTime;
        }
        break;
    case STEP_FADE: {
        m_fadeTimer -= dt;
        if (m_fadeTimer < 0.0f) {
            m_step = STEP_MOVE;
            return;
        }
        float alpha = m_fadeTimer * krInvBlinkWindow;
        CVec4 colour;
        colour = m_picture->colour;
        colour.w = alpha;
        m_picture->colour = colour;
        if (m_place == PLACE_MIDDLE)
            colour.w = 0.0f;
        m_mirrorPicture->colour = colour;
        if (m_place == PLACE_LAST) {
            colour = m_label->colour;
            colour.w = alpha;
            m_label->colour.v = colour.v;
        }
        break;
    }
    case STEP_MOVE: {
        m_step = STEP_APPEAR;
        m_fadeTimer = krFadeTime;
        m_place--;
        // in the middle the large picture, after it the small one again
        if (m_place == PLACE_MIDDLE) {
            CVec2 sz(krPictureWidth, krPictureHeight);
            CFeImageCtx *img = (CFeImageCtx *)&m_picture->invSize;
            img->texture = g_feSharedIconTextures[27];     // 0x4646C0
            img->palette = 0;
            m_picture->size = sz;
        } else if (m_place < 0) {
            m_place = PLACE_FIRST;
            CVec2 sz(krIconWidth, krIconHeight);
            CFeImageCtx *img = (CFeImageCtx *)&m_picture->invSize;
            img->texture = g_feSharedIconTextures[26];     // 0x4646BC
            img->palette = 0;
            m_picture->size = sz;
        }
        // both pictures, as far from the left as from the right
        float x = (m_place == PLACE_MIDDLE) ? krMenuCentreX : krPictureLastX - (float)(m_place - 1) * krPictureStepX;
        CFeSpriteDef *picture = m_picture;
        CVec2 middle(x, krPictureY);
        picture->pos = middle - picture->size * kHalfPivot;
        CFeSpriteDef *mirrored = m_mirrorPicture;
        CVec2 mirroredMiddle(krMenuTotalWidth - x, krPictureY);
        mirrored->pos = mirroredMiddle - mirrored->size * kHalfPivot;
        break;
    }
    }
}
