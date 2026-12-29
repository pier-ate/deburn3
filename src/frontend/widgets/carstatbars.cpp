// The two bars under the car on SELECT CAR, TOP SPEED and WEIGHT (g_widgetMgr+0x6428): each has a label, a dark "CarArrow"
// picture of ten arrows and a white one over it that grows or shrinks to the value of the shown car.
// CB3CarouselComponent::SlotColour at the top belongs to the list of cars (0x5560F0).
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
#include "core/inobject.h"
#include "core/rdataconst.h"
#include "core/maths.h"
#include "cg1/fenode.h"                // CGt2dFrame (FreeRootInline)
#include "frontend/carstatbars.h"
#include "frontend/carpictures.h"
#include "frontend/feicons.h"           // FEICONKIND_
#include "frontend/widgetmgr.h"        // g_widgetMgr.m_carView (the 3D view of the car)
#include "frontend/fesprite.h"
#include "frontend/fecommon.h"
#include "frontend/screenmgr.h"         // g_frontEndShared.m_phase
#include "render/graphicsmgr.h"

#include "core/vec2init.h"

#include "frontend/freeroot.h"             // FreeRootInline (0xBF860, both roots)

#include "cg1/fenode.h"                // CGt2dFrame, HudFontTextWidth
#include "core/textbank.h"
#include "track/texdict.h"
#include "core/vec4init.h"

// The file's own constants, in the game's order. A top speed of 140 to 205 and a weight of 500 to 2500 fill the bars.
#include "core/vec4init.h"
const float krStatLabelSize  = 20.0f;
const float krFillSpeed       = 3.0f;
const float krSmallestFill    = 0.1f;
const float krFastestTopSpeed  = 205.0f;
const float krSlowestTopSpeed  = 140.0f;
const float krHeaviestCar = 2500.0f;
const float krLightestCar  = 500.0f;

extern const CVec2 kCarStatTextPivot(0.5f, 0.0f);                        // 0x00406A20
extern const CVec2 kCarStatArrowPivot(0.5f, 0.5f);                       // 0x00406A28
extern const CVec2 kCarStatArrowSize(0.25f, 0.4f);                       // 0x00406A30 times kCarStatScale
const CVec2 kCursorTopRight(1.0f, 0.0f);                                // 0x00406A38 no reader known, as the next two
const CVec2 kCursorBottomLeft(0.0f, 1.0f);                              // 0x00406A40
const CVec2 kCursorBottomRight(1.0f, 1.0f);                             // 0x00406A48
extern const CVec2 kCarStatArrowUV0(0.015625f, 0.6875f);                 // 0x00406A50
extern const CVec2 kCarStatArrowUV1(0.953125f, 1.0f);                    // 0x00406A58
extern const CVec2 kCarStatTextOffset(256.0f, 384.0f);                   // 0x00406A60
extern const CVec2 kCarStatArrowOffset(256.0f, 408.0f);                  // 0x00406A68
extern const CVec2 kCarStatScale(384.0f, 32.0f);                         // 0x00406A70
extern const CVec2 kCarStatRootPosition(0.0f, 384.0f);                   // 0x00406A78
extern const CVec2 kCarStatRootSize(640.0f, 32.0f);                      // 0x00406A80
extern const CVec4F kCarStatArrowWhite(1.0f, 1.0f, 1.0f, 1.0f);        // 0x00406A90
extern const CVec4F kCarStatArrowDark(0.3f, 0.3f, 0.3f, 1.0f);        // 0x00406AA0

// Never called: it only keeps constants in the file that the game's file has too.
inline float UnplacedConstants288(float r) { return r * krFastestTopSpeed + r * krHeaviestCar + r * krLightestCar + r * krPopupWidth; }

// FUNCTION: 0x000beb10
// The colour chosen for entry `slot` of the list of cars, kept below the car's number of colours; 0 while the list changes
// to another class.
int CB3CarouselComponent::SlotColour(int slot)
{
    if (m_state != STATE_PAGE_FORWARD && m_state != STATE_PAGE_BACK) {
        int n = 0;
        if (m_entriesA[slot].tex)
            n = m_entriesA[slot].tex->numSurfaces;
        return m_entriesA[slot].colour % Max(n, 1);
    }
    return 0;
}

// Where the two bars are, as shares of kCarStatScale; set by Init, read by Open.
extern CVec2 g_carStatPos[2];         // 0x00570088

// FUNCTION: 0x000beb80
void CB3CarStatsComponent::Init()
{
    Register(3);
    m_cur[0] = kTenth;
    m_target[0] = kTenth;
    m_cur[1] = kTenth;
    m_target[1] = kTenth;
    m_darkArrows[0] = 0;
    m_whiteArrows[0] = 0;
    m_labels[0] = 0;
    m_darkArrows[1] = 0;
    m_whiteArrows[1] = 0;
    m_labels[1] = 0;
    g_carStatPos[0].x = 0.481f;
    g_carStatPos[0].y = 0.0f;
    g_carStatPos[1].x = 0.789f;
    g_carStatPos[1].y = 0.0f;
}

extern "C" int __cdecl _stricmp(const char *a, const char *b);

// CGt2dFrame::AddChild (0x1C1530), inline: a new node under `parent`.
static __forceinline CGt2dFrame *CursorAddChild(CGt2dFrame *parent)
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

// A node back at (0,0), size 1x1, white.
static __forceinline void CursorResetNode(CGt2dFrame *n)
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

// CTexDict::Find (0x2DDF0), inline.
static __forceinline CTexture *CursorFindTexture(CTexDict *dict, const char *name)
{
    for (int i = 0; i < dict->count; i++) {
        CTexture *t = dict->entries[i].tex;
        if (_stricmp(t->name, name) == 0)
            return t;
    }
    return 0;
}

// CFeSpriteDef::SetupFontText (0x1C1B20), inline.
static __forceinline void CursorSetupText(CFeSpriteDef *spr, CFont *font, const CVec2 *anchor, const CVec2 *pivot,
                                          const CVec4 *colour, const unsigned short *text, PFN_FeSpriteDraw draw,
                                          float height)
{
    float w = HudFontTextWidth(font, text);
    float sw = w * height;
    CVec2 sz(sw, height);
    *(CFont **)&spr->invSize.x = font;
    *(const unsigned short **)&spr->invSize.y = text;
    *(float *)&spr->drawData = 1.0f / w;
    CVec2 off = *pivot * sz;
    spr->pos = *anchor - off;
    spr->size = sz;
    spr->colour = *colour;
    spr->draw = draw;
}

static __forceinline void CursorSetupTextAt(CFeSpriteDef *spr, CFont *font, const CVec2 &anchor, const CVec2 *pivot,
                                            const CVec4 *colour, const unsigned short *text, PFN_FeSpriteDraw draw,
                                            float height)
{
    CursorSetupText(spr, font, &anchor, pivot, colour, text, draw, height);
}

// CFeSprite::SetImage (0x1C19A0), inline.
static __forceinline void CursorSetImage(CFeSpriteDef *def, const CVec2 *pos, const CVec2 *pivot, const CVec2 *size,
                                         const CVec4 *colour, CTexture *texture, const CVec2 *uv0, const CVec2 *uv1)
{
    CFeSprite *spr = (CFeSprite *)def;
    int *raw = (int *)spr;
    raw[0xC] = (int)texture;
    raw[0xD] = 0;
    raw[8] = ((const int *)uv0)[0];
    raw[9] = ((const int *)uv0)[1];
    *(CVec2 *)&raw[0xA] = *uv1;
    spr->pos = *pos - *pivot * *size;
    spr->size = *size;
    spr->colour = *colour;
    spr->draw = (PFN_FeSpriteFn)Draw2DImage;
}

// The same for the second label. ONLY-MATCHING: it stores font and text earlier; the two cannot share one helper.
static __forceinline void CursorSetupTextAt2(CFeSpriteDef *spr, CFont *font, const CVec2 &anchor, const CVec2 *pivot,
                                             const CVec4 *colour, const unsigned short *text, PFN_FeSpriteDraw draw,
                                             float height)
{
    float w = HudFontTextWidth(font, text);
    *(CFont **)&spr->invSize.x = font;
    *(const unsigned short **)&spr->invSize.y = text;
    float sw = w * height;
    CVec2 sz(sw, height);
    *(float *)&spr->drawData = 1.0f / w;
    CVec2 off = *pivot * sz;
    spr->pos = anchor - off;
    spr->size = sz;
    spr->colour = *colour;
    spr->draw = draw;
}

// t + o, for the place of the first label. ONLY-MATCHING: volatile
static __forceinline CVec2 CursorPlus(const CVec2 &t, const CVec2 &o)
{
    CVec2 r;
    r.x = *(MATCH_VOLATILE const float *)&o.x + t.x;
    r.y = t.y + o.y;
    return r;
}

// FUNCTION: 0x000bec10 ?Open@CB3CarStatsComponent@@
// Opens the two bars: labels "TOP SPEED" and "WEIGHT" (texts 0x16E / 0x170), dark and white arrows, all
// under one node (m_rootPos, which slides) and cut off by another (m_root: the strip at y = 384, 32 high). With
// `showLocked` they are shown for locked cars too.
bool CB3CarStatsComponent::Open(bool showLocked)
{
    m_active = true;
    m_0B = false;
    CGt2dFrame *root = (CGt2dFrame *)g_frontEndShared.m_spritePool.m_rootNode;
    m_rootPos = (CFeSpriteDef *)CursorAddChild(root);
    CursorResetNode((CGt2dFrame *)m_rootPos);
    m_showLocked = showLocked;
    for (int i = 0; i < 2; i++) {
        m_labels[i] = g_frontEndShared.m_spritePool.Alloc((int)m_rootPos, m_layer);
        m_darkArrows[i] = g_frontEndShared.m_spritePool.Alloc((int)m_rootPos, m_layer + 1);
        m_whiteArrows[i] = g_frontEndShared.m_spritePool.Alloc((int)m_rootPos, m_layer + 2);
    }
    m_root = (CFeSpriteDef *)CursorAddChild(root);
    CursorResetNode((CGt2dFrame *)m_root);
    m_root->pos = kCarStatRootPosition;
    m_root->size = kCarStatRootSize;
    g_frontEndShared.m_spritePool.m_layers[m_layer].m_clipNode = (CGt2dFrame *)m_root;
    g_frontEndShared.m_spritePool.m_layers[m_layer + 1].m_clipNode = (CGt2dFrame *)m_root;
    g_frontEndShared.m_spritePool.m_layers[m_layer + 2].m_clipNode = (CGt2dFrame *)m_root;
    // ONLY-MATCHING: never runs. The compiler orders the operands of an inline expression differently the first time it
    // meets it; the game's code is that of the later times throughout. Both the text and the picture are needed here.
    if (0) {
        CursorSetupTextAt(m_labels[0], g_graphicsManager.m_fontSmall, g_carStatPos[0] * kCarStatScale + kCarStatTextOffset,
                          &kCarStatTextPivot, &kCarStatArrowDark, g_textBank->strings[TEXT_TOP_SPEED],
                          (PFN_FeSpriteDraw)Draw2DTextA, krStatLabelSize);
        CVec2 size = kCarStatArrowSize * kCarStatScale;
        CVec2 anchor = g_carStatPos[0] * kCarStatScale + kCarStatArrowOffset;
        CursorSetImage(m_darkArrows[0], &anchor, &kCarStatArrowPivot, &size, &kCarStatArrowDark, 0,
                       &kCarStatArrowUV0, &kCarStatArrowUV1);
    }
    CVec4 colour(g_frontEndShared.colour.v);
    {
        const unsigned short *text = g_textBank->strings[TEXT_TOP_SPEED];
        CursorSetupTextAt(m_labels[0], g_graphicsManager.m_fontSmall, CursorPlus(g_carStatPos[0] * kCarStatScale, kCarStatTextOffset),
                          &kCarStatTextPivot, &colour, text, (PFN_FeSpriteDraw)Draw2DTextA, krStatLabelSize);
    }
    {
        const unsigned short *text = g_textBank->strings[TEXT_WEIGHT];
        CursorSetupTextAt2(m_labels[1], g_graphicsManager.m_fontSmall, g_carStatPos[1] * kCarStatScale + kCarStatTextOffset,
                          &kCarStatTextPivot, &colour, text, (PFN_FeSpriteDraw)Draw2DTextA, krStatLabelSize);
    }
    for (int i = 0; i < 2; i++) {
        CTexture *tex = CursorFindTexture(g_feTextures, "CarArrow");
        CVec2 size = kCarStatArrowSize * kCarStatScale;
        CVec2 anchor = g_carStatPos[i] * kCarStatScale + kCarStatArrowOffset;
        CursorSetImage(m_darkArrows[i], &anchor, &kCarStatArrowPivot, &size, &kCarStatArrowDark, tex,
                       &kCarStatArrowUV0, &kCarStatArrowUV1);
        tex = CursorFindTexture(g_feTextures, "CarArrow");
        CVec2 sizeB = kCarStatArrowSize * kCarStatScale;
        CVec2 anchorB = g_carStatPos[i] * kCarStatScale + kCarStatArrowOffset;
        CursorSetImage(m_whiteArrows[i], &anchorB, &kCarStatArrowPivot, &sizeB, &kCarStatArrowWhite, tex,
                       &kCarStatArrowUV0, &kCarStatArrowUV1);
    }
    m_wantHidden = false;
    m_isHidden = false;
    return true;
}

// FUNCTION: 0x000bf4c0
// Takes the values of the shown car (0.1 to 1; 0.1 while there is none or it is being changed), and whether the bars should
// be hidden (m_wantHidden): they are for a locked car.
void CB3CarStatsComponent::RefreshTargets()
{
    int slot = g_widgetMgr.m_carView.m_visibleSlot;
    unsigned char unlocked;
    if (g_carousel.m_kind == FEICONKIND_CAR &&
        (g_carousel.m_state == CB3CarouselComponent::STATE_PAGE_FORWARD || g_carousel.m_state == CB3CarouselComponent::STATE_PAGE_BACK))
        unlocked = g_carousel.m_entriesB[g_carousel.m_pos].unlocked;
    else
        unlocked = g_carousel.m_entriesA[g_carousel.m_pos].unlocked;
    m_wantHidden = (unlocked == 0);
    if (slot > -1 && g_widgetMgr.m_carView.m_loadStep != CB3CarViewComponent::LOAD_CHANGE) {
        m_target[0] = ClampF((g_widgetMgr.m_carView.m_phys[slot][1] - krSlowestTopSpeed) * (1.0f / 65.0f), kTenth, 1.0f);
        m_target[1] = ClampF((g_widgetMgr.m_carView.m_phys[slot][0] - k500) * 0.0005f, kTenth, 1.0f);
    } else {
        m_target[0] = kTenth;
        m_target[1] = kTenth;
    }
}

// FUNCTION: 0x000bf5f0
// Moves both bars towards their values, cuts the white pictures off after a whole number of tenths, and shows or hides
// the three layers.
void CB3CarStatsComponent::Update(float dt)
{
    if (m_target[0] > m_cur[0]) {
        m_cur[0] = dt * krFillSpeed + m_cur[0];
        if (m_cur[0] > m_target[0])
            m_cur[0] = m_target[0];
    } else if (m_cur[0] > m_target[0]) {
        m_cur[0] = m_cur[0] - dt * krFillSpeed;
        if (m_cur[0] < krSmallestFill)
            m_cur[0] = krSmallestFill;
    }
    if (m_target[1] > m_cur[1]) {
        m_cur[1] = dt * krFillSpeed + m_cur[1];
        if (m_cur[1] > m_target[1])
            m_cur[1] = m_target[1];
    } else if (m_cur[1] > m_target[1]) {
        m_cur[1] = m_cur[1] - dt * krFillSpeed;
        if (m_cur[1] < krSmallestFill)
            m_cur[1] = krSmallestFill;
    }
    for (int i = 0; i < 2; i++) {
        CFeSpriteDef *s = m_whiteArrows[i];
        float v = (float)(int)((m_cur[i] + 0.0001f) * 10.0f) * 0.1f;
        CVec2 sz(kCarStatScale.x * kCarStatArrowSize.x * v, kCarStatScale.y * kCarStatArrowSize.y);   // the order of the factors must stay
        CVec2 uv((kCarStatArrowUV1.x - kCarStatArrowUV0.x) * v + kCarStatArrowUV0.x, kCarStatArrowUV1.y);
        s->size = sz;
        s = m_whiteArrows[i];
        CVec2 *p = &s->invSize;
        p[0] = kCarStatArrowUV0;
        p[1] = uv;
    }
    if (g_carousel.m_state == CB3CarouselComponent::STATE_IDLE && m_wantHidden != m_isHidden) {
        bool show;
        if (!m_wantHidden || m_showLocked)
            show = true;
        else
            show = false;
        int mode = !show;
        g_frontEndShared.m_spritePool.m_layers[m_layer].mode = mode;
        g_frontEndShared.m_spritePool.m_layers[m_layer + 1].mode = mode;
        g_frontEndShared.m_spritePool.m_layers[m_layer + 2].mode = mode;
        m_isHidden = m_wantHidden;
    }
}

// ONLY-MATCHING: nothing reads this array, and the linker drops it, but it keeps the order of the loads in UpdateFrame.
__declspec(selectany) void *volatile g_linkEscapeFe578[] = { &g_frontEndShared.m_progress, &g_frontEndShared.m_phase };

// FUNCTION: 0x000bf7f0
// Slot 0: the bars rise into their strip while the menu opens (PHASE_FADE_IN) and sink while the next one is called
// (PHASE_FORWARD), but not on the way back. `arg` holds a float.
void CB3CarStatsComponent::UpdateFrame(int arg)
{
    if (g_frontEndShared.m_phase == CFrontEndShared::PHASE_FADE_IN || g_frontEndShared.m_phase == CFrontEndShared::PHASE_FORWARD) {
        CVec2 p(kCarStatRootPosition.x, (1.0f - g_frontEndShared.m_progress) * kCarStatRootSize.y);
        m_rootPos->pos = p;
    }
    RefreshTargets();
    Update(*(float *)&arg);
}

// FUNCTION: 0x000bf860
// Slot 1: closes the bars.
void CB3CarStatsComponent::Release()
{
    m_active = false;
    for (int i = 0; i < 2; i++) {
        if (m_labels[i]) {
            g_frontEndShared.m_spritePool.FreeInline(m_labels[i], m_layer);
            m_labels[i] = 0;
        }
        if (m_darkArrows[i]) {
            g_frontEndShared.m_spritePool.FreeInline(m_darkArrows[i], m_layer + 1);
            m_darkArrows[i] = 0;
        }
        if (m_whiteArrows[i]) {
            g_frontEndShared.m_spritePool.FreeInline(m_whiteArrows[i], m_layer + 2);
            m_whiteArrows[i] = 0;
        }
    }
    g_frontEndShared.m_spritePool.m_layers[m_layer].m_clipNode = 0;
    g_frontEndShared.m_spritePool.m_layers[m_layer + 1].m_clipNode = 0;
    g_frontEndShared.m_spritePool.m_layers[m_layer + 2].m_clipNode = 0;
    FreeRootInline(m_root);
    m_root = 0;
    FreeRootInline(m_rootPos);
    m_rootPos = 0;
}

#include "core/vec2init.h"
#include "core/vec4init.h"
CVec2 g_carStatPos[2];                                 // 0x00570088
