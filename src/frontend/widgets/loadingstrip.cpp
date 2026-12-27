// The strip at the bottom of the loading screen (g_widgetMgr+0xF08): a text (0xC1) in the middle and a small picture at each
// side. The two pictures step towards the middle, become one large picture there, and begin again.
// All code reads this file's copy of the 320 from layout.h (0x00396EB0), under this name:
#define krMenuCentreX g_k396EB0
extern const float g_k396EB0;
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

// The file's own constants, in the game's order. The names of the derived ones must stay: they decide the order in memory.
const float krBlinkTime     = 0.3f;
const float krShowTime      = 0.4f;
const float krPictureWidth  = 180.0f;
const float krPictureHeight = 90.0f;
const float krIconWidth     = 80.0f;
const float krIconHeight    = 40.0f;
const float krPanelHeight   = 50.0f;
const float krBorderHeight  = 2.0f;
const float krTextSize      = 22.0f;

extern const CVec2 kHalfPivot(0.5f, 0.5f);                              // 0x004075D0
const float krInvBlinkWindow = 1.0f / krShowTime;                       // 0x00570B44 2.5
const float krBarPosY = krLayoutBottomEdge - 20.0f;                     // 0x00570B18 438
const float krPictureBaseX = krPictureHeight;                           // 0x00570AE8 90
const float krTextColumnX = krPictureWidth + krIconHeight;              // 0x00570B10 220
const float krIconMiddleAxisX = (krTextColumnX - krPictureBaseX) * 0.5f; // 0x00570B1C 65
const float krPictureY = krBarPosY - krPanelHeight * 0.5f;              // 0x00570B3C 413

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
// invisible at first. `arg` 1 gives the panel another look. The blocks and the order in them must stay.
bool CB3LoadingBarComponent::Prepare(int arg)
{
    int layer = m_layer;
    m_active = true;
    m_0B = false;
    m_holdTime = 0.0f;
    m_fadeTimer = krShowTime;
    m_place = 3;
    m_step = 0;
    int textLayer = layer + 1;
    CGt2dFrame *parent = (CGt2dFrame *)g_feFade.m_texDict.m_textureId;
    m_root = (CFeSpriteDef *)FeAddChildInline(parent);
    m_topLine = g_feFade.m_texDict.Alloc((int)m_root, layer);
    m_bottomLine = g_feFade.m_texDict.Alloc((int)m_root, layer);
    m_panel = g_feFade.m_texDict.Alloc((int)m_root, layer);
    {
        CVec2 size(krMenuTotalWidth, krBorderHeight);
        CVec2 pivot(0.0f, 1.0f);
        CVec2 anchor(0.0f, krBarPosY - krPanelHeight);
        ((CFeBarSprite *)m_topLine)->Setup(&anchor, &pivot, &size, (const CVec4 *)&g_feFade, 0.0f, &g_feFade.m_black);
    }
    {
        CVec2 size(krMenuTotalWidth, krBorderHeight);
        CVec2 pivot(0.0f, 0.0f);
        CVec2 anchor(0.0f, krBarPosY);
        ((CFeBarSprite *)m_bottomLine)->Setup(&anchor, &pivot, &size, (const CVec4 *)&g_feFade, 0.0f, &g_feFade.m_black);
    }
    {
        CVec2 size(krMenuTotalWidth, krPanelHeight);
        CVec2 pivot(0.0f, 1.0f);
        CVec2 anchor(0.0f, krBarPosY);
        CFeSpriteDef *sp = m_panel;
        int isText = 0;
        if (arg == 1)
            isText = 1;
        sp->SetupText(&anchor, &pivot, &size, isText, 0.0f);
    }
    m_picture = g_feFade.m_texDict.Alloc((int)m_root, textLayer);
    m_mirrorPicture = g_feFade.m_texDict.Alloc((int)m_root, textLayer);
    m_label = g_feFade.m_texDict.Alloc((int)m_root, textLayer);
    // The two colours and textY must be declared here; c1 is used for the pictures too.
    CVec4 c1;
    CVec4 c2;
    float textY;
    {
        c1 = g_feFade.m_text;
        c2 = g_feFade.m_text2;
        c1.w = 0.0f;
        c2.w = 0.0f;
        textY = krPictureY;
        CVec2 textPos(320.0f, textY);
        ((CFeSprite *)m_label)->SetText(&textPos, &kHalfPivot, &c1, &c2, krTextSize, 1.0f, g_textBank->strings[0xC1], 0, FLT_MAX);
    }
    {
        c1 = g_feFade.m_white;
        c1.w = 0.0f;
        float iconX = krPictureBaseX;
        {
            CVec2 imgSize(krIconWidth, krIconHeight);
            CVec2 imgPos(iconX, textY);
            ((CFeSprite *)m_picture)->SetImage(&imgPos, &kHalfPivot, &imgSize, &c1,
                                          *(CTexture **)((char *)&g_carSlots + 0x6A4), &g_iconRects[0].uv0,
                                          &g_iconRects[0].uv1, 0);
        }
        {
            CVec2 uvA(g_iconRects[0].uv0.x, g_iconRects[0].uv1.y);
            CVec2 uvB(g_iconRects[0].uv1.x, g_iconRects[0].uv0.y);
            CVec2 imgSize(krIconWidth, krIconHeight);
            CVec2 imgPos(krMenuTotalWidth - iconX, textY);
            ((CFeSprite *)m_mirrorPicture)->SetImage(&imgPos, &kHalfPivot, &imgSize, &c1,
                                          *(CTexture **)((char *)&g_carSlots + 0x6A4), &uvB, &uvA, 0);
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
        g_feFade.m_texDict.Free(textLayer, m_label);
        m_label = 0;
    }
    if (m_picture) {
        g_feFade.m_texDict.Free(textLayer, m_picture);
        m_picture = 0;
    }
    if (m_mirrorPicture) {
        g_feFade.m_texDict.Free(textLayer, m_mirrorPicture);
        m_mirrorPicture = 0;
    }
    if (m_topLine) {
        g_feFade.m_texDict.Free(layer, m_topLine);
        m_topLine = 0;
    }
    if (m_bottomLine) {
        g_feFade.m_texDict.Free(layer, m_bottomLine);
        m_bottomLine = 0;
    }
    if (m_panel) {
        g_feFade.m_texDict.Free(layer, m_panel);
        m_panel = 0;
    }
    if (m_root) {
        FeFreeRootSprite(m_root);
        m_root = 0;
    }
    m_active = false;
}


// FUNCTION: 0x000cba80 ?UpdateFrame@CB3LoadingBarComponent@@UAEXH@Z
// Slot 0: moves the pictures; `arg` holds the frame time as a float. m_step: 0 they appear, 1 stay, 2 fade, 3 go to the next
// place. m_place counts the places down from 3 to 0, where the one large picture is. The text appears with the first place and
// fades with the last but one. The picture must be set in both arms of case 3.
void CB3LoadingBarComponent::UpdateFrame(int arg)
{
    float dt = *(float *)&arg;
    if (g_screenSaverOn)
        dt *= 2.0f;
    switch (m_step) {
    case 0: {
        m_fadeTimer -= dt;
        if (m_fadeTimer < 0.0f) {
            m_step = 1;
            m_holdTime = krBlinkTime;
            return;
        }
        float a = 1.0f - m_fadeTimer * krInvBlinkWindow;
        CVec4 c;
        c = m_picture->colour;
        c.w = a;
        m_picture->colour = c;
        if (m_place == 0)
            c.w = 0.0f;
        m_mirrorPicture->colour = c;
        if (m_place == 3) {
            c = m_label->colour;
            c.w = a;
            m_label->colour.v = c.v;
        }
        break;
    }
    case 1:
        m_holdTime -= dt;
        if (m_holdTime < 0.0f) {
            m_step = 2;
            m_fadeTimer = krShowTime;
        }
        break;
    case 2: {
        m_fadeTimer -= dt;
        if (m_fadeTimer < 0.0f) {
            m_step = 3;
            return;
        }
        float a = m_fadeTimer * krInvBlinkWindow;
        CVec4 c;
        c = m_picture->colour;
        c.w = a;
        m_picture->colour = c;
        if (m_place == 0)
            c.w = 0.0f;
        m_mirrorPicture->colour = c;
        if (m_place == 1) {
            c = m_label->colour;
            c.w = a;
            m_label->colour.v = c.v;
        }
        break;
    }
    case 3: {
        m_step = 0;
        m_fadeTimer = krShowTime;
        m_place--;
        if (m_place == 0) {
            CVec2 sz(krPictureWidth, krPictureHeight);
            CFeImageCtx *img = (CFeImageCtx *)&m_picture->invSize;
            img->texture = *(CTexture **)((char *)&g_carSlots + 0x6A8);        // 0x4646C0
            img->palette = 0;
            m_picture->size = sz;
        } else if (m_place < 0) {
            m_place = 3;
            CVec2 sz(krIconWidth, krIconHeight);
            CFeImageCtx *img = (CFeImageCtx *)&m_picture->invSize;
            img->texture = *(CTexture **)((char *)&g_carSlots + 0x6A4);        // 0x4646BC
            img->palette = 0;
            m_picture->size = sz;
        }
        float x = (m_place == 0) ? 320.0f : krTextColumnX - (float)(m_place - 1) * krIconMiddleAxisX;
        CFeSpriteDef *s10 = m_picture;
        CVec2 a10(x, krPictureY);
        s10->pos = a10 - s10->size * kHalfPivot;
        CFeSpriteDef *s14 = m_mirrorPicture;
        CVec2 a14(krMenuTotalWidth - x, krPictureY);
        s14->pos = a14 - s14->size * kHalfPivot;
        break;
    }
    }
}
