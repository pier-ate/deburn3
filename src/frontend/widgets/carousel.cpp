// CB3CarouselComponent (g_widgetMgr+0x61C0, also g_carousel): the scrolling list of the car select screens. Up and down
// move through the cars of a class, left and right change the class, and a car can have several colours. The same list
// shows the pictures of the collected rewards (headlines, postcards of the special events, signature takedowns). Locked
// entries are dark, a locked car has a "?".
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
#include "core/rdataconst.h"
#include "frontend/carousel.h"
#include "frontend/screenmgr.h"         // g_frontEndShared.m_phase
#include "assets/idlist.h"
#include "camera/cartables.h"
#include "frontend/online/gameoptions.h"                // g_calculatedData
#include "core/maths.h"
#include "core/conv.h"
#include "frontend/carpictures.h"
#include "cg1/fenode.h"
#include "frontend/carview.h"              // g_feShowCars
#include "physics/cardamage.h"             // SCarPartModel
#include "frontend/scrollbar.h"            // CFeSprite
#include "frontend/fesprite.h"
#include "frontend/barsprites.h"       // g_frontEndShared.m_text
#include "core/textbank.h"
#include <float.h>

// The file's own constants, in the game's order. The names of the derived ones must stay: they decide the order in memory.
const float krArrowSheetU       = 0.0390625f;
const float krArrowSheetV       = 0.234375f;
const float krPanelWidth        = 600.0f;
const float krCarsPanelX      = 32.0f;
const float krPicturesPanelX        = 96.0f;
const float krPanelY            = 72.0f;
extern const float g_k395BE0    = 128.0f;                // 0x00395BE0 (all other files read this one too)
#define krMenuRowPitch g_k395BE0
const float krSlideDistance     = 96.0f;
const float krPicturesPanelHeight   = 312.0f;
const float krCarsPanelHeight = 344.0f;
const float krSelectedRowY         = 232.0f;
const float krHighlightY        = 224.0f;
const float krShortListY        = 232.0f;
const float krShortHighlightY   = 224.0f;
const float krMedalSize         = 60.0f;
const float krPictureRowPitch     = 105.0f;
const float krCarRowPitch      = 90.0f;
const float krCarPictureWidth     = 120.0f;
const float krIconWidth         = 60.0f;
const float krFadeInTime        = 0.1f;
const float krFadeOutTime       = 0.2f;
const float krSlideTime         = 0.2f;
const float krPulseTime         = 1.25f;
const float krCaptionY          = 76.0f;
const float krCaptionTextSize   = 26.0f;
const float krCaptionGap        = 8.0f;
const float krCarNameY           = 380.0f;

const float krCarsVisibleHeight = krPicturesPanelHeight - krCarsPanelX;      // 0x00570064 280: height of the visible part of the car list
const float krRowPitch = krMenuRowPitch;                                // 0x0056FFD8 128: how far the cars slide when the class changes
const float krItemMove = krSlideDistance;                               // 0x0056FFCC 96: the same for the pictures, which have no classes
const float krArrowLastX = krMenuPageRightEdge - krTilePixels;          // 0x0056FFC4 594: right edge of the right arrow
const float krIconCaptionIconCentreY = krCaptionY + krCaptionTextSize * 0.5f; // 0x0057004C 89: middle of the two side arrows
const float krMenuPromptRightEdgeOnScreen = krMenuPageRightEdge - krTilePixels; // 0x0057005C 594: right edge of the car's name
const float krCarNameTextSize = krCaptionTextSize;             // 0x00570014 26: size of the car's name

// Never called: it only keeps constants in the file that the game's file has too.
inline float UnplacedConstants287(float r) { return r * krArrowSheetU + r * krArrowSheetV + r * krPanelWidth + r * krHighlightY + r * krShortListY + r * krMedalSize + r * krIconWidth + r * krFadeInTime + r * krFadeOutTime + r * krSlideTime + r * krPulseTime; }

extern const int g_carTextIds[];        // 0x0039FFB8 (.rdata: text id per car)
extern CVec2 g_carouselPivot, g_carouselUpArrowPosition, g_carouselDownArrowPosition, g_carouselArrowSize, g_carouselDownArrowUv1, g_carouselDownArrowUv0, g_carouselUpArrowUv1;   // 0x00406900.. (arrow pivot / pos / size / uvs)
extern CVec2 g_carouselUpArrowUv0;               // 0x004A3210 (0, 0)
extern CVec2 g_carouselSideArrowSize;               // 0x00406938 (12, 24: arrow size)
extern CVec2 g_carouselLeftArrowUv0;               // 0x00406940 (0.3125, 0)
extern CVec2 g_carouselRightArrowUv0;               // 0x00406948 (0.5, 0)
extern CVec2 g_carouselRightArrowUv1;               // 0x00406950 (0.3125, 0.65625)
extern CVec2 g_carouselLeftArrowUv1;               // 0x00406958 (0.5, 0.65625)

// FUNCTION: 0x000bca70
// Position of a vehicle among the vehicles of its class (counting only the enabled ones when
// asked), or -1.
int FeVehicleIndexInClass(CgsID id, bool onlyEnabled)
{
    int cls = GetVehicleClass(id);
    int pos = 0;
    for (int i = 0; i < g_vehicleList.CountOfClass(cls); i++) {
        CgsID v = g_vehicleList.GetNthOfClass(cls, i);
        if (onlyEnabled && !g_vehicleList.IsFlagged(v))
            continue;
        if (v == id)
            return pos;
        pos++;
    }
    return -1;
}

// FUNCTION: 0x000bcb10
// Registers the widget (one layer group of four) and clears its list state (called by the
// widget manager's set-up).
void CB3CarouselComponent::Init()
{
    m_active = false;
    m_0B = false;
    m_layer = (short)g_frontEndShared.m_nextLayer;
    g_frontEndShared.m_nextLayer += 4;
    m_next = g_frontEndShared.m_widgets;
    g_frontEndShared.m_widgets = this;
    m_panel = 0;
    m_mode = VCLASS_NONE;
    m_onlyCar = -1;
    m_page = 0;
    m_prevPage = 0;
    m_pos = 0;
    m_prevPos = 0;
    m_colour = 0;
    m_bar = 0;
    m_className = 0;
    m_carName = 0;
    m_upArrow = 0;
    m_downArrow = 0;
    m_leftArrow = 0;
    m_rightArrow = 0;
}

// FUNCTION: 0x000bcef0
// The text id of a class: compact, muscle, coupe, sports, super, (5) special, heavyweights.
int FeVehicleClassTextId(int page)
{
    switch (page) {
    case VCLASS_COMP: return TEXT_COMPACT_SERIES;
    case VCLASS_MSCL: return TEXT_MUSCLE_SERIES;
    case VCLASS_CUPE: return TEXT_COUPE_SERIES;
    case VCLASS_SPRT: return TEXT_SPORTS_SERIES;
    case VCLASS_SUPR: return TEXT_SUPER_SERIES;
    case VCLASS_HEVY: return TEXT_HEAVYWEIGHTS;
    default: return TEXT_SPECIAL_SERIES;
    }
}

// FUNCTION: 0x000bcf50
// Lays out the name of the class and the two arrows beside it (only when the class can be changed).
void __stdcall LayoutClassName(CB3CarouselComponent *w)
{
    CONV_STACK(w);
    CB3CarouselComponent *self = w;
    if (self->m_mode == VCLASS_NONE) {
        const UTF16 *text = g_textBank->strings[FeVehicleClassTextId(self->m_page)];
        CTexture *tex = g_feTextures->Find("CarArrow");
        {
            CVec2 pivot(1.0f, 0.5f);
            CVec2 pos(krArrowLastX, krIconCaptionIconCentreY);
            self->m_rightArrow->SetImage(&pos, &pivot, &g_carouselSideArrowSize, &g_frontEndShared.m_white, tex, &g_carouselRightArrowUv0, &g_carouselRightArrowUv1, 0);
        }
        {
            CVec2 pivot(1.0f, 0.0f);
            CVec2 pos(krArrowLastX - (g_carouselSideArrowSize.x + krCaptionGap), krCaptionY);
            self->m_className->SetText(&pos, &pivot, &g_frontEndShared.m_text, &g_frontEndShared.m_text2, krCaptionTextSize, 1.5f, text, FETEXT_OUTLINE | FETEXT_NARROW, FLT_MAX);
        }
        {
            CVec2 pivot(1.0f, 0.5f);
            CVec2 pos(w->m_className->pos.x - krCaptionGap, krIconCaptionIconCentreY);
            self->m_leftArrow->SetImage(&pos, &pivot, &g_carouselSideArrowSize, &g_frontEndShared.m_white, tex, &g_carouselLeftArrowUv0, &g_carouselLeftArrowUv1, 0);
        }
    }
}

// FUNCTION: 0x000bd0d0
// Shows the name of the car at the cursor (only in the car list).
void CB3CarouselComponent::ShowCarName()
{
    if (m_layout == LAYOUT_CARS) {
        unsigned __int64 car = SlotCar(m_pos);
        int idx = FindCarIndex(car);
        int textId;
        if (idx > -1)
            textId = g_carTextIds[idx];
        else
            textId = TEXT_UNKNOWN_TRACK_CAPITALS;
        const UTF16 *text = g_textBank->strings[textId];
        {
            CVec2 pivot(1.0f, 1.0f);
            CVec2 pos(krMenuPromptRightEdgeOnScreen, krCarNameY);
            m_carName->SetText(&pos, &pivot, &g_frontEndShared.m_text, &g_frontEndShared.m_text2, krCarNameTextSize, 1.5f, text, FETEXT_OUTLINE | FETEXT_NARROW, FLT_MAX);
        }
    }
}

// CGt2dFrame::AddChild (0x1C1530), inline: a new node under `parent`. Size and colour must go through pointers.
static __forceinline CGt2dFrame *FeAddChildInline(CGt2dFrame *parent)
{
    CFeBlockList *list = &parent->kids;
    CFeBlock *block = list->heap->freeList;
    if (block) {
        list->heap->freeList = block->next;
        if (block->next)
            block->next->prev = 0;
        CFeBlock *u = list->used;
        if (!u)
            block->next = u;
        else {
            block->next = u;
            u->prev = block;
        }
        list->used = block;
    }
    CGt2dFrame *n = (CGt2dFrame *)(block + 1);
    n->parent = parent;
    n->pos.x = 0.0f;
    n->pos.y = 0.0f;
    CVec2 *sz = &n->size;
    sz->x = 1.0f;
    sz->y = 1.0f;
    CVec4 *col = &n->colour;
    col->x = 1.0f;
    col->y = 1.0f;
    col->z = 1.0f;
    col->w = 1.0f;
    return n;
}

// Resets a sprite node to the origin, unit size, white.
static inline void ResetSpriteDef(CFeSpriteDef *s)
{
    s->pos.x = 0.0f;
    s->pos.y = 0.0f;
    CVec2 *sz = &s->size;
    sz->x = 1.0f;
    sz->y = 1.0f;
    s->colour.x = 1.0f;
    s->colour.y = 1.0f;
    s->colour.z = 1.0f;
    s->colour.w = 1.0f;
}

// Must stay a wrapper: direct calls of 0xBE250 change the registers of CIdList::CountOfClass (0x1574A0), which
// FeVehicleIndexInClass (0xBCA70) also calls.
static __forceinline void FillEntries(CB3CarouselComponent *w)
{
    FillCarouselEntries(w);
}

#ifndef HARNESS_STANDIN_BD180          // harness only: the CB3MyBurnoutRewardsHeadlinesPage case stands this function in
// FUNCTION: 0x000bd180 ?Prepare@CB3CarouselComponent@@QAE_NHHH_N@Z
// Opens the list at `entry`: the panel and the bar behind the selected row (when `panel`), the arrows, the node the rows
// hang on, and in the car list the names of the class and of the car. `kind` = what is listed, see FillCarouselEntries.
// `texture` is really the node that all the sprites hang on, here and in LayoutVisibleEntries.
bool CB3CarouselComponent::Prepare(int entry, int layout, int kind, bool panel)
{
    m_pos = entry;
    m_prevPos = entry;
    m_active = true;
    m_0B = false;
    m_state = STATE_IDLE;
    m_stateTime = 0.0f;
    m_kind = kind;
    m_layout = layout;
    int texture = g_frontEndShared.m_spritePool.m_rootNode;
    float x, w, y, h;
    if (layout == LAYOUT_PICTURES) {
        x = krPicturesPanelX;
        w = krSlideDistance;        // 0x00395BE4; must be this constant (the game's own choice)
        h = krPicturesPanelHeight;
        y = h;
    } else {
        float t = krCarsVisibleHeight;
        x = krCarsPanelX;
        w = 128.0f;
        h = krCarsPanelHeight;
        y = t;
    }
    if (panel) {
        CFeSpriteDef *spr = g_frontEndShared.m_spritePool.Alloc(texture, m_layer);
        m_panel = spr;
        CVec2 size(w, h);
        CVec2 pivot(0.0f, 0.0f);
        CVec2 anchor(x, krPanelY);
        spr->SetupBox(&anchor, &pivot, &size, FEBOX_FILL | FEBOX_BEVEL, 0.0f);
    }
    FillEntries(this);
    for (int i = 0; i < 2; i++)
        m_entriesA[i].colour = 0;
    LayoutVisibleEntries(this);
    // The car list: arrows up and down when there is more than one car, left and right when the class can be changed.
    if (layout == LAYOUT_CARS) {
        if (m_colour != 0)
            SetColour(m_colour);
        CTexture *tex = g_feTextures->Find("CarArrow");
        if (m_onlyCar == -1) {
            m_upArrow = (CFeSprite *)g_frontEndShared.m_spritePool.Alloc(texture, m_layer + 3);
            m_downArrow = (CFeSprite *)g_frontEndShared.m_spritePool.Alloc(texture, m_layer + 3);
        }
        if (m_mode == VCLASS_NONE) {
            m_leftArrow = (CFeSprite *)g_frontEndShared.m_spritePool.Alloc(texture, m_layer + 3);
            m_rightArrow = (CFeSprite *)g_frontEndShared.m_spritePool.Alloc(texture, m_layer + 3);
        }
        if (m_onlyCar == -1) {
            m_upArrow->SetImage(&g_carouselUpArrowPosition, &g_carouselPivot, &g_carouselArrowSize, &g_frontEndShared.m_white, tex, &g_carouselUpArrowUv0, &g_carouselUpArrowUv1, 0);
            m_downArrow->SetImage(&g_carouselDownArrowPosition, &g_carouselPivot, &g_carouselArrowSize, &g_frontEndShared.m_white, tex, &g_carouselDownArrowUv0, &g_carouselDownArrowUv1, 0);
        }
    }
    // The node of the rows; its rectangle clips them.
    CFeSpriteDef *spr = (CFeSpriteDef *)FeAddChildInline((CGt2dFrame *)texture);
    m_node = spr;
    ResetSpriteDef(m_node);
    m_node->pos = CVec2(x, krPanelY);
    m_node->size = CVec2(w, y);
    g_frontEndShared.m_spritePool.m_layers[m_layer + 1].m_clipNode = (CGt2dFrame *)m_node;
    if (panel) {
        CFeSpriteDef *bar = g_frontEndShared.m_spritePool.Alloc(texture, m_layer + 2);
        m_bar = bar;
        CVec2 pivot(0.0f, 0.0f);
        CVec2 anchor(0.0f, krShortHighlightY);      // 0x395BFC, the second of the file's two 224s
        ((CFeSpriteSetup *)bar)->SetupBar(&anchor, &pivot, 300.0f, x - krCaptionGap, w + 16.0f, &g_frontEndShared.m_white);
    }
    m_className = 0;
    m_carName = 0;
    if (m_layout == LAYOUT_CARS) {
        if (m_mode == VCLASS_NONE) {
            m_className = (CFeSprite *)g_frontEndShared.m_spritePool.Alloc(texture, m_layer + 2);
            LayoutClassName(this);
        }
        m_carName = (CFeSprite *)g_frontEndShared.m_spritePool.Alloc(texture, m_layer + 2);
        ShowCarName();
    }
    UpdateArrowColours();
    return true;
}
#endif

// FUNCTION: 0x000bd580
// Can the player choose this vehicle? It must be in the list, enabled, and unlocked if it is a car.
bool __stdcall FeVehicleAvailable(CgsID id)
{
    if (g_vehicleList.IsFlagged(id) && g_vehicleList.Contains(id)) {
        int car = FindCarIndex(id);
        if (car == -1 || g_calculatedData.m_carUnlocked[car])
            return true;
    }
    return false;
}

// FUNCTION: 0x000bd5e0
// Opens the car list on vehicle `n` of class `cls`, or on the first one of the class that is available. If there is none, it
// opens on the first compact car, or on entry 0 when the class is fixed. `mode` VCLASS_NONE lets the player change the class,
// any other is the one class to show; `onlyCar` != -1 shows only that car. `special` allows the special class and the tenth
// car of each class, `heavyweights` the heavyweights (only together with `special`). `id` must be a variable.
void CB3CarouselComponent::PrepareCarSelect(int cls, int mode, int onlyCar, int n, bool heavyweights, bool special, int colour)
{
    // a class that is not allowed: the first car of the compacts; a tenth car: the first of the same class
    if (!special) {
        if (mode == VCLASS_NONE && (cls == VCLASS_HSPC || cls == VCLASS_HEVY)) {
            cls = VCLASS_COMP;
            n = 0;
        } else if (n == 9) {
            n = 0;
        }
    } else if (!heavyweights && mode == VCLASS_NONE && cls == VCLASS_HEVY) {
        cls = VCLASS_COMP;
        n = 0;
    }
    int pos;
    if (onlyCar != -1) {
        pos = 0;
    } else {
        if (!FeVehicleAvailable(g_vehicleList.GetNthOfClass(cls, n))) {
            int i;
            for (i = 0; i < g_vehicleList.CountOfClass(cls); i++) {
                if (FeVehicleAvailable(g_vehicleList.GetNthOfClass(cls, i))) {
                    n = i;
                    break;
                }
            }
            if (i == g_vehicleList.CountOfClass(cls)) {
                if (mode == VCLASS_NONE) {
                    cls = VCLASS_COMP;
                    n = 0;
                } else {
                    n = 0;
                }
            }
        }
        CgsID id = g_vehicleList.GetNthOfClass(cls, n);
        pos = FeVehicleIndexInClass(id, true);
    }
    m_mode = mode;
    m_onlyCar = onlyCar;
    m_heavyweights = heavyweights;
    m_page = cls;
    m_prevPage = cls;
    m_pos = pos;
    m_prevPos = pos;
    m_special = special;
    m_colour = colour;
    Prepare(pos, LAYOUT_CARS, FEICONKIND_CAR, 0);
}

// FUNCTION: 0x000bd730
// Greys out the four arrow sprites (step back/forward, page back/forward) that cannot be used right
// now: full colour when the move is possible, dimmed (alpha 0.3) otherwise. Only in the car list, and the first two only
// when it shows more than one car.
void CB3CarouselComponent::UpdateArrowColours()
{
    CVec4 on, off;
    on.x = 1.0f; on.y = 1.0f; on.z = 1.0f; on.w = 1.0f;
    off.x = 1.0f; off.y = 1.0f; off.z = 1.0f; off.w = 0.3f;
    if (m_layout != LAYOUT_PICTURES) {
        if (m_onlyCar == -1) {
            if (m_state == STATE_IDLE && m_pos > 0)
                m_upArrow->colour = on;
            else
                m_upArrow->colour = off;
            if (m_state == STATE_IDLE && m_pos < m_count - 1)
                m_downArrow->colour = on;
            else
                m_downArrow->colour = off;
        }
        if (m_mode == VCLASS_NONE) {
            if (m_state == STATE_IDLE && m_page > 0)
                m_leftArrow->colour = on;
            else
                m_leftArrow->colour = off;
            if (CanPageForward())
                m_rightArrow->colour = on;
            else
                m_rightArrow->colour = off;
        }
    }
}

// FUNCTION: 0x000bd850
// Per-frame update of the slides, to another entry or to another class. `dt` is really a float, the frame time.
void CB3CarouselComponent::Update(int dt)
{
    float ft = *(float *)&dt;
    switch (m_state) {
    case STATE_STEP_BACK:
    case STATE_STEP_FORWARD:
        if (m_layout == LAYOUT_CARS)
            m_stateTime = ft * 5.0f + m_stateTime;
        else
            m_stateTime = ft * kTen + m_stateTime;
        if (1.0f > m_stateTime) {
            FreeRowSprites();
            LayoutVisibleEntries(this);
        } else {
            m_prevPos = m_pos;
            m_stateTime = 0.0f;
            m_state = STATE_IDLE;
            FreeRowSprites();
            LayoutVisibleEntries(this);
            ShowCarName();
            UpdateArrowColours();
        }
        break;
    case STATE_PAGE_FORWARD:
    case STATE_PAGE_BACK:
        m_stateTime = ft * 5.0f + m_stateTime;
        if (1.0f > m_stateTime) {
            FreeRowSprites();
            LayoutVisibleEntries(this);
        } else {
            m_prevPage = m_page;
            m_pos = 0;
            m_prevPos = 0;
            m_stateTime = 0.0f;
            m_state = STATE_IDLE;
            FreeRowSprites();
            FillEntries(this);
            for (int i = 0; i < 2; i++)
                m_entriesA[i].colour = 0;
            LayoutVisibleEntries(this);
            LayoutClassName(this);
            ShowCarName();
            UpdateArrowColours();
        }
        break;
    }
}

// FUNCTION: 0x000bd9a0
// Slot 0: updates only while the screen is shown, not while it fades in or out.
void CB3CarouselComponent::UpdateFrame(int arg)
{
    if (g_frontEndShared.m_phase == CFrontEndShared::PHASE_SHOWN)
        Update(arg);
}

// FUNCTION: 0x000bd9c0
// Frees the sprites of the four visible rows: the picture and the "?" of each.
void CB3CarouselComponent::FreeRowSprites()
{
    CFeSpriteDef **p = m_locks;         // p[-4] is the row's picture
    for (int i = 4; i != 0; i--) {
        if (p[-4]) {
            g_frontEndShared.m_spritePool.FreeInline(p[-4], m_layer + 1);
            p[-4] = 0;
        }
        if (p[0]) {
            g_frontEndShared.m_spritePool.FreeInline(p[0], m_layer + 1);
            p[0] = 0;
        }
        p++;
    }
}

// CFeSpritePool::FreeInline, which must be forced inline in Release.
static __forceinline void FreeBlockLocal(void *mem, int layer)
{
    CFeBlock *block = (CFeBlock *)mem - 1;
    CFeBlockList *list = &g_frontEndShared.m_spritePool.m_layers[layer].blocks;
    if (block->next)
        block->next->prev = block->prev;
    if (block->prev) {
        block->prev->next = block->next;
        block->prev = 0;
    } else {
        list->used = block->next;
    }
    block->next = list->heap->freeList;
    if (block->next)
        block->next->prev = block;
    list->heap->freeList = block;
}

// FUNCTION: 0x000bda90
// Slot 1: closes the list: frees its sprites and its node.
void CB3CarouselComponent::Release()
{
    m_active = false;
    if (m_panel) {
        g_frontEndShared.m_spritePool.Free(m_layer, m_panel);
        m_panel = 0;
    }
    FreeRowSprites();
    if (m_upArrow) {
        FreeBlockLocal(m_upArrow, m_layer + 3);
        m_upArrow = 0;
    }
    if (m_downArrow) {
        FreeBlockLocal(m_downArrow, m_layer + 3);
        m_downArrow = 0;
    }
    if (m_leftArrow) {
        FreeBlockLocal(m_leftArrow, m_layer + 3);
        m_leftArrow = 0;
    }
    if (m_rightArrow) {
        FreeBlockLocal(m_rightArrow, m_layer + 3);
        m_rightArrow = 0;
    }
    CGt2dFrame *node = (CGt2dFrame *)m_node;
    if (node) {
        node->FreeChildren();
        CFeBlockList *list = &node->parent->kids;
        CFeBlock *block = (CFeBlock *)node - 1;
        if (block->next)
            block->next->prev = block->prev;
        if (block->prev) {
            block->prev->next = block->next;
            block->prev = 0;
        } else {
            list->used = block->next;
        }
        block->next = list->heap->freeList;
        if (block->next)
            block->next->prev = block;
        list->heap->freeList = block;
        m_node = 0;
    }
    if (m_bar) {
        FreeBlockLocal(m_bar, m_layer + 2);
        m_bar = 0;
    }
    if (m_className) {
        FreeBlockLocal(m_className, m_layer + 2);
        m_className = 0;
    }
    if (m_carName) {
        FreeBlockLocal(m_carName, m_layer + 2);
        m_carName = 0;
    }
}

// FUNCTION: 0x000bdd90
// Position of list row `index` in the sliding list: rows are spaced by a mode-dependent step
// below a base y, and while the list moves (m_state) the whole list eases (a double
// smoothstep of the state time) one step or slides sideways.
CVec2 CB3CarouselComponent::GetEntryPosition(int index)
{
    int layout = m_layout;
    float baseY = krSelectedRowY;
    float step, slide;
    if (layout == LAYOUT_CARS) {
        step = krCarRowPitch;
        slide = krRowPitch;
    } else {
        step = krPictureRowPitch;
        slide = krItemMove;                 // 0x56FFCC
    }
    if (m_layout == LAYOUT_PICTURES && m_kind == FEICONKIND_SIGNATURE) // must be read again, not `layout`
        baseY = 231.902344f;                // 0x4367E700 at 0x3B18A0
    float x = 100.0f;
    if (layout != LAYOUT_CARS)
        x = 144.0f;
    int state = m_state;
    float y;                                // must be set in both arms
    if (state == STATE_PAGE_FORWARD || state == STATE_PAGE_BACK)
        y = (float)(index - m_prevPos) * step + baseY;
    else
        y = (float)(index - m_pos) * step + baseY;
    float eased = (3.0f - m_stateTime * 2.0f) * m_stateTime * m_stateTime;
    eased = (3.0f - eased * 2.0f) * eased * eased;
    if (state == STATE_STEP_BACK)
        y = (y - step) + eased * step;
    else if (state == STATE_STEP_FORWARD)
        y = y + step - eased * step;
    else if (state == STATE_PAGE_BACK)
        x += eased * slide;
    else if (state == STATE_PAGE_FORWARD)
        x -= eased * slide;
    return CVec2(x, y);
}

// FUNCTION: 0x000bded0
// True when idle and not on the last entry.
bool CB3CarouselComponent::CanStepForward()
{
    if (m_state != STATE_IDLE)
        return false;
    if (m_pos < m_count - 1)
        return true;
    return false;
}

// FUNCTION: 0x000bdef0
// True when idle and not on the first entry.
bool CB3CarouselComponent::CanStepBack()
{
    if (m_state != STATE_IDLE)
        return false;
    if (m_pos > 0)
        return true;
    return false;
}

// FUNCTION: 0x000bdf10
// True when the class can be changed, while idle and not on the last class: the super cars, the special class if it is
// allowed, the heavyweights if they are allowed too.
bool CB3CarouselComponent::CanPageForward()
{
    if (m_mode == VCLASS_NONE && m_state == STATE_IDLE) {
        if (!m_special) {
            if (m_page < VCLASS_SUPR)
                return true;
        } else if (!m_heavyweights) {
            if (m_page < VCLASS_HSPC)
                return true;
        } else if (m_page < VCLASS_HEVY)
            return true;
    }
    return false;
}

// FUNCTION: 0x000bdf60
// True when the class can be changed, while idle and not on the first class.
bool CB3CarouselComponent::CanPageBack()
{
    if (m_mode != VCLASS_NONE)
        return false;
    if (m_state != STATE_IDLE)
        return false;
    if (m_page > 0)
        return true;
    return false;
}

// FUNCTION: 0x000bdff0
// Start stepping forward one entry when idle and not on the last entry.
void CB3CarouselComponent::BeginStepForward()
{
    if (m_state == STATE_IDLE && m_pos < m_count - 1) {
        m_prevPos = m_pos;
        m_state = STATE_STEP_FORWARD;
        m_stateTime = 0.0f;
        m_pos = m_pos + 1;
    }
}

// FUNCTION: 0x000be030
// Start stepping back one entry when idle and not on the first entry.
void CB3CarouselComponent::BeginStepBack()
{
    if (m_state == STATE_IDLE && m_pos > 0) {
        m_prevPos = m_pos;
        m_state = STATE_STEP_BACK;
        m_stateTime = 0.0f;
        m_pos = m_pos - 1;
    }
}

// FUNCTION: 0x000beae0
// Is the entry unlocked? While the class changes the new class is in the second list.
unsigned char CB3CarouselComponent::IsUnlocked(int index)
{
    if (m_kind == FEICONKIND_CAR && (m_state == STATE_PAGE_FORWARD || m_state == STATE_PAGE_BACK))
        return m_entriesB[index].unlocked;
    return m_entriesA[index].unlocked;
}

// The colour texture of the car in the 3D viewer, which knows how many colours the car has.
static __forceinline CTexture *ShownCarColours(int slot)
{
    return (CTexture *)g_feShowCars[slot].m_model->colourTexture;   // CTexture = CPackedTexture (track/texdict.h)
}

// FUNCTION: 0x000bdf90
// True when a car is shown and it has more than one colour (at most 6 count).
bool CarouselCarHasColours()
{
    int slot = g_widgetMgr.m_carView.m_visibleSlot;
    if (slot == -1)
        return false;
    int numColours = ShownCarColours(slot)->numSurfaces;
    if (Min(numColours, 6) > 1)
        return true;
    return false;
}

// FUNCTION: 0x000be070
// Start changing to the next class when allowed.
void CB3CarouselComponent::BeginPageForward()
{
    if (CanPageForward()) {
        m_prevPage = m_page;
        m_page = m_page + 1;
        m_prevPos = m_pos;
        m_pos = 0;
        FillEntries(this);
        FreeRowSprites();
        LayoutVisibleEntries(this);
        m_state = STATE_PAGE_FORWARD;
        m_stateTime = 0.0f;
    }
}

// FUNCTION: 0x000be0d0
// Start changing to the class before when allowed.
void CB3CarouselComponent::BeginPageBack()
{
    if (m_mode == VCLASS_NONE && m_state == STATE_IDLE && m_page > 0) {
        m_prevPage = m_page;
        m_page = m_page - 1;
        m_prevPos = m_pos;
        m_pos = 0;
        FillEntries(this);
        FreeRowSprites();
        LayoutVisibleEntries(this);
        m_state = STATE_PAGE_BACK;
        m_stateTime = 0.0f;
    }
}

// FUNCTION: 0x000be140
// Gives the selected car its next colour, after the last one the first again.
void CB3CarouselComponent::NextColour()
{
    int numColours = ShownCarColours(g_widgetMgr.m_carView.m_visibleSlot)->numSurfaces;
    SetColour((m_entriesA[m_pos].colour + 1) % Min(numColours, 6));
}

// FUNCTION: 0x000bea70
// The car id of an entry (0 when out of range). While the class changes the new class is in the second list.
unsigned __int64 CB3CarouselComponent::SlotCar(int slot)
{
    if (m_kind == FEICONKIND_CAR && (m_state == STATE_PAGE_FORWARD || m_state == STATE_PAGE_BACK)) {
        if (slot >= m_countB)
            return 0;
        return g_vehicleList.GetNthOfClass(m_entriesB[slot].cls, m_entriesB[slot].idx);
    }
    if (slot >= m_count)
        return 0;
    return g_vehicleList.GetNthOfClass(m_entriesA[slot].cls, m_entriesA[slot].idx);
}

// FUNCTION: 0x000be1b0
// Sets the colour of the selected car, also on its picture in the list.
void CB3CarouselComponent::SetColour(int colour)
{
    CONV_STACK(colour);
    m_entriesA[m_pos].colour = (char)colour;
    if (m_onlyCar == -1) {
        int numColours = m_entriesA[m_pos].tex->numSurfaces;
        if (numColours) {
            int entryColour = m_entriesA[m_pos].colour;
            int palette = entryColour % Min(numColours, 6);
            // The visible rows begin with the one before the selected, if there is one.
            if (m_pos == 0)
                m_pictures[0]->palette = (char)palette;
            else
                m_pictures[1]->palette = (char)palette;
        }
    }
}

#ifndef HARNESS_STANDIN_BE250          // harness only: the CB3MyBurnoutRewardsHeadlinesPage case stands this function in
#include "game/savegame.h"              // g_profile
#include "cg1/cgsid.h"
#include "frontend/feicons.h"
#include "track/texdict.h"

// The number of a car in the 67-car table, or -1.
static __forceinline int FeCarIndex(CgsID id)
{
    for (int i = 0; i < NUM_CARS; i++)
        if (g_carIds[i] == id)
            return i;
    return -1;
}
// Is the car unlocked? Vehicles outside the table always are.
static __forceinline unsigned char FeCarUnlockedFlag(CgsID id)
{
    int i = FeCarIndex(id);
    if (i == -1)
        return 1;
    return g_calculatedData.m_carUnlocked[i];
}

// CIdList::IsFlagged (0x1575A0), inline: an id not in the list counts as enabled.
static __forceinline bool FeListEnabled(CgsID id)
{
    for (int k = 0; k < g_vehicleList.count; k++)
        if (g_vehicleList.ids[k] == id)
            return g_vehicleList.flags[k] != 0;
    return true;
}

static __forceinline bool FeInVehicleList(CgsID id)
{
    for (int i = 0; i < g_vehicleList.count; i++)
        if (g_vehicleList.ids[i] == id)
            return true;
    return false;
}

// The thumbnail of the n-th car of class cls: the texture named after the car's id, the fallback icon
// when there is none, the "missing" icon for n == -1.
static __forceinline C2DTexture *FeCarThumb(int cls, int n)
{
    if (n == -1)
        return g_feIconTextures[FEICON_MISSING];
    CgsID id = g_vehicleList.GetNthOfClass(cls, n);
    if (id == 0)
        return 0;
    char name[16];
    CgsIDToTrimmedString(id, name);
    C2DTexture *tex = (C2DTexture *)g_feTextures->Find(name);
    if (tex == 0)
        tex = g_feIconTextures[FEICON_VEHICLE_FALLBACK];
    return tex;
}
// The same with CgsIDToTrimmedString (0x1AED30) inline; the loops of FillCarouselEntries need this one.
static __forceinline C2DTexture *FeCarThumbInline(int cls, int n)
{
    if (n == -1)
        return g_feIconTextures[FEICON_MISSING];
    CgsID id = g_vehicleList.GetNthOfClass(cls, n);
    if (id == 0)
        return 0;
    char name[16];
    CgsIDToString(id, name);
    for (char *q = &name[CGSID_MAX_CHARS - 1]; *q == ' ' && q >= name; q--)
        *q = 0;
    C2DTexture *tex = (C2DTexture *)g_feTextures->Find(name);
    if (tex == 0)
        tex = g_feIconTextures[FEICON_VEHICLE_FALLBACK];
    return tex;
}

typedef CB3CarouselComponent::Entry SFeCarEntry;
static __forceinline void FeFillCarEntries(CB3CarouselComponent *w, SFeCarEntry *a, SFeCarEntry *b,
                                           int &countA, int &countB);

// FUNCTION: 0x000be250 FillCarouselEntries
// Fills the list's entries. The headlines, postcards and signature takedowns are 10, 10 and 20 fixed pictures; what is
// unlocked says the profile, for the postcards g_calculatedData (gold in the special event). The car list: when
// the class can be changed the cars of the two classes m_prevPage and m_page (into the lists A and B), otherwise those of
// the class m_mode, or only car m_onlyCar of it.
// The order of the declarations, the tests and the stores must stay.
void __stdcall FillCarouselEntries(CB3CarouselComponent *w)
{
    SFeCarEntry *a = w->m_entriesA;
    SFeCarEntry *b = w->m_entriesB;
    SProfileRecord *prof = g_profile;
    for (int i = 0; i < 20; i++) {
        a[i].drawUnlocked = 0;
        a[i].unlocked = 0;
        a[i + 20].drawUnlocked = 0;     // m_entriesB, the array behind it
        a[i + 20].unlocked = 0;
    }
    int countB = 0, countA = 0;
    switch (w->m_kind) {
    case FEICONKIND_HEADLINE:
        for (int i = 0; i < 10; i++) {
            unsigned char done = prof->headlineDone[i];
            a[i].drawUnlocked = done;
            a[i].unlocked = done;
        }
        countA = 10;
        break;
    case FEICONKIND_POSTCARD:
        for (int i = 0; i < 10; i++) {
            a[i].drawUnlocked = g_calculatedData.m_specialGold[i];
            a[i].unlocked = g_calculatedData.m_specialGold[i];
        }
        countA = 10;
        break;
    case FEICONKIND_SIGNATURE:
        for (countA = 0; countA < 20; countA++)     // must count in countA itself
            a[countA].unlocked = a[countA].drawUnlocked = prof->signatureDone[countA];
        break;
    }
    if (w->m_kind == FEICONKIND_CAR) {
        FeFillCarEntries(w, a, b, countA, countB);
        w->m_count = countA;
        w->m_countB = countB;
    } else {
        // both counts (m_count, m_countB) must be stored through one pointer
        int *counts = &w->m_count;
        counts[0] = countA;
        counts[1] = countB;
        for (int i = 0; i < w->m_count; i++) {
            a[i].idx = -1;
            a[i].cls = VCLASS_NONE;
            a[i].tex = GetFeIcon(i, w->m_kind);
        }
    }
}

// The car list of FillCarouselEntries. Without m_special the tenth car of each class is left
// out. The members must be read at every use, and the first two loops test in different orders.
static __forceinline void FeFillCarEntries(CB3CarouselComponent *w, SFeCarEntry *a, SFeCarEntry *b,
                                           int &countA, int &countB)
{
    int n;                            // must be one counter for the three loops
    if (w->m_mode == VCLASS_NONE) {
        // the class shown so far, then the one that the list turns to
        for (n = 0; n < g_vehicleList.CountOfClass(w->m_prevPage); n++) {
            if (!w->m_special && n == 9)        // the tenth car
                continue;
            CgsID id = g_vehicleList.GetNthOfClass(w->m_prevPage, n);
            if (!FeListEnabled(id))
                continue;
            unsigned char flag;
            if (!FeInVehicleList(id))
                flag = 0;
            else
                flag = FeCarUnlockedFlag(id);
            a[countA].unlocked = a[countA].drawUnlocked = flag;
            a[countA].idx = (signed char)n;
            a[countA].cls = (signed char)w->m_prevPage;
            a[countA].tex = FeCarThumbInline(w->m_prevPage, n);
            countA++;
        }
        // As above, but m_page into the list B.
        for (n = 0; n < g_vehicleList.CountOfClass(w->m_page); n++) {
            CgsID id = g_vehicleList.GetNthOfClass(w->m_page, n);
            if (!FeListEnabled(id))
                continue;
            if (!w->m_special && n == 9)
                continue;
            unsigned char flag;
            if (!FeInVehicleList(id))
                flag = 0;
            else
                flag = FeCarUnlockedFlag(id);
            b[countB].unlocked = b[countB].drawUnlocked = flag;
            b[countB].idx = (signed char)n;
            b[countB].cls = (signed char)w->m_page;
            b[countB].tex = FeCarThumbInline(w->m_page, n);
            countB++;
        }
    } else if (w->m_onlyCar == -1) {
        // One class: as above, but m_mode, with the function IsFlagged in place of its copy here.
        for (n = 0; n < g_vehicleList.CountOfClass(w->m_mode); n++) {
            if (!w->m_special && n == 9)
                continue;
            CgsID id = g_vehicleList.GetNthOfClass(w->m_mode, n);
            if (!g_vehicleList.IsFlagged(id))
                continue;
            unsigned char flag;
            if (!FeInVehicleList(id))
                flag = 0;
            else
                flag = FeCarUnlockedFlag(id);
            a[countA].unlocked = a[countA].drawUnlocked = flag;
            a[countA].idx = (signed char)n;
            a[countA].cls = (signed char)w->m_mode;
            a[countA].tex = FeCarThumbInline(w->m_mode, n);
            countA++;
        }
    } else {
        // one car
        CgsID id = g_vehicleList.GetNthOfClass(w->m_mode, w->m_onlyCar);
        // must use the member array, not `a`
        w->m_entriesA[countA].drawUnlocked = 1;
        unsigned char flag;
        if (!g_vehicleList.Contains(id))
            flag = 0;
        else
            flag = FeCarUnlockedFlag(id);
        w->m_entriesA[countA].unlocked = flag;
        w->m_entriesA[countA].idx = (signed char)w->m_onlyCar;
        w->m_entriesA[countA].cls = (signed char)w->m_mode;
        w->m_entriesA[countA].tex = FeCarThumb(w->m_mode, w->m_onlyCar);
        countA++;
    }
}
#endif

#ifndef HARNESS_STANDIN_BCBA0          // harness only: the CB3MyBurnoutRewardsHeadlinesPage case stands this function in
#include "core/vec4init.h"
extern SVec4Init g_lockedCarTintData;  // 0x00406960 (0, 0, 0, 0.65) a locked car's tint
#define g_lockedCarTint ((const CVec4 &)g_lockedCarTintData)
extern SVec4Init g_lockGlyphColourData;  // 0x00406970 the lock glyph's colour
#define g_lockGlyphColour ((const CVec4 &)g_lockGlyphColourData)
extern const unsigned short g_feLockGlyph[];    // 0x00395C34 L"?"

// EntryPos and SetVehicleIcon must stay wrappers: direct calls from LayoutVisibleEntries change the registers of GetEntryPosition and
// SetupVehicleIcon.
static __forceinline CVec2 EntryPos(CB3CarouselComponent *w, int index)
{
    return w->GetEntryPosition(index);
}
// The position must be computed inside the argument list (0xBCE71), not through EntryPos.
static __forceinline void SetIcon(CFeSpriteDef *spr, CB3CarouselComponent *w, int index, const CVec2 &size, int kind, const CVec4 &colour)
{
    spr->SetupIcon(&(const CVec2 &)w->GetEntryPosition(index), &g_carouselPivot, &size, kind, index, &colour, false);
}
static __forceinline void SetVehicleIcon(CFeSpriteDef *spr, const CVec2 *anchor, const CVec4 *colour, int cls, int id,
                                         const CVec2 *size, bool flag)
{
    spr->SetupVehicleIcon(anchor, &g_carouselPivot, colour, cls, size, id, flag);
}

// FUNCTION: 0x000bcba0 LayoutVisibleEntries
// Lays out up to four entries around the cursor, nothing when the list has only the one car: per entry a sprite at
// m_pictures (layer + 1), plus for a locked car a "?" sprite in m_locks. Cars get the vehicle icon in
// the car's palette (120 wide, 150 for the selected one if it is unlocked and the list stands still); the other kinds their
// icon 60 wide.
void __stdcall LayoutVisibleEntries(CB3CarouselComponent *w)
{
    if (w->m_kind == FEICONKIND_CAR && w->m_onlyCar != -1)
        return;
    int texture = g_frontEndShared.m_spritePool.m_rootNode;
    int idx = w->m_prevPos - 1;
    if (w->m_state == CB3CarouselComponent::STATE_STEP_BACK)
        idx--;
    SFeCarEntry *items = w->m_entriesA;
    int used = 0;
    for (int k = 4; k != 0; k--, idx++) {
        if (idx < 0 || idx >= w->m_count)
            continue;
        SFeCarEntry *it = &items[idx];
        CFeSpriteDef **lock = &w->m_locks[used];
        if (!it->drawUnlocked && w->m_kind == FEICONKIND_CAR)
            *lock = g_frontEndShared.m_spritePool.Alloc(texture, w->m_layer + 1);
        else
            *lock = 0;
        CFeSpriteDef *picture = g_frontEndShared.m_spritePool.Alloc(texture, w->m_layer + 1);
        lock[-4] = picture;             // m_pictures[used]; must be reached through `lock`
        int kind = w->m_kind;
        if (kind == FEICONKIND_CAR) {
            int id = it->idx;
            float width = krCarPictureWidth;       // 120 x 60, the selected one 150 x 75
            float height = 60.0f;
            if (w->m_state == CB3CarouselComponent::STATE_IDLE && w->m_pos == idx && it->drawUnlocked) {
                width = 150.0f;
                height = 75.0f;
            }
            int pal = it->colour % Min(it->tex->numSurfaces, 6);    // the lists show six colours at most
            CVec2 pos = EntryPos(w, idx);
            if (!it->drawUnlocked)
                ((CFeSprite *)*lock)->SetText(&pos, &g_carouselPivot, &g_lockGlyphColour, &g_lockGlyphColour, height * 0.5f, 1.5f, g_feLockGlyph, FETEXT_OUTLINE | FETEXT_NARROW, FLT_MAX);
            CVec4 colour;
            if (!it->drawUnlocked)
                memcpy(&colour, &g_lockedCarTint, sizeof colour);   // must be memcpy
            else
                colour = g_frontEndShared.m_white;
            CVec2 size(width, height);
            // The last parameter is really the palette number (0xBCD8C), not a bool; reading `pal` as one passes it whole.
            SetVehicleIcon(lock[-4], &pos, &colour, it->cls, id, &size, *(bool *)&pal);
        } else {
            CVec4 colour;
            float height;               // 60 wide; the picture's own shape
            if (it->drawUnlocked) {
                C2DTexture *tex = GetFeIcon(idx, kind);
                height = (float)tex->height * 60.0f / (float)tex->width;
                colour = g_frontEndShared.m_white;
            } else {
                C2DTexture *tex = GetFeIcon(idx, kind);
                height = (float)tex->height * 60.0f / (float)tex->width;
                colour.x = 0.15f;
                colour.y = 0.15f;
                colour.z = 0.15f;
                colour.w = 0.92f;
            }
            CVec2 size(60.0f, height);
            SetIcon(picture, w, idx, size, kind, colour);
        }
        used++;
    }
    for (; used < 4; used++) {
        w->m_pictures[used] = 0;
        w->m_locks[used] = 0;
    }
}
#endif

#include "core/startvalue.h"
#include "core/vec4init.h"
extern const unsigned short g_feLockGlyph[2] = { 63, 0 }; // 0x00395C34
CVec2 g_carouselPivot(0.5f, 0.5f);                           // 0x00406900
CVec2 g_carouselUpArrowPosition(96.0f, 97.0f);                         // 0x00406908
CVec2 g_carouselDownArrowPosition(96.0f, 367.0f);                        // 0x00406910
CVec2 g_carouselArrowSize(24.0f, 12.0f);                         // 0x00406918
CVec2 g_carouselDownArrowUv1(0.3125f, 0.0f);                        // 0x00406920
CVec2 g_carouselDownArrowUv0(0.0f, 0.34375f);                       // 0x00406928
CVec2 g_carouselUpArrowUv1(0.3125f, 0.34375f);                    // 0x00406930
CVec2 g_carouselSideArrowSize(12.0f, 24.0f);                         // 0x00406938
CVec2 g_carouselLeftArrowUv0(0.3125f, 0.0f);                        // 0x00406940
CVec2 g_carouselRightArrowUv0(0.5f, 0.0f);                           // 0x00406948
CVec2 g_carouselRightArrowUv1(0.3125f, 0.65625f);                    // 0x00406950
CVec2 g_carouselLeftArrowUv1(0.5f, 0.65625f);                       // 0x00406958
SVec4Init g_lockedCarTintData(0.0f, 0.0f, 0.0f, 0.65f);      // 0x00406960
SVec4Init g_lockGlyphColourData(0.65f, 0.65f, 0.65f, 1.0f);    // 0x00406970
CVec2 g_carouselUpArrowUv0(0.0f, 0.0f);                           // 0x004A3210
