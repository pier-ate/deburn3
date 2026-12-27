// CB3CarouselComponent (g_widgetMgr+0x61C0, also g_carousel): the scrolling list of the car select screens. Up and down
// move through the cars of a class, left and right change the class, and a car can have several colours. The same list
// shows the pictures of the EXTRAS screens. Locked entries are dark, a locked car has a "?".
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
#include "frontend/screenmgr.h"         // g_feFade.m_phase
#include "assets/idlist.h"
#include "camera/cartables.h"
#include "frontend/online/gameoptions.h"                // g_calculatedData
#include "core/maths.h"
#include "core/conv.h"
#include "frontend/felobby.h"
#include "cg1/fenode.h"
#include "frontend/carview.h"              // g_feShowCars
#include "frontend/scrollbar.h"            // CFeSprite
#include "frontend/fesprite.h"
#include "net/fesprites.h"             // g_feFade.m_text
#include "core/textbank.h"
#include <float.h>

// The file's own constants, in the game's order. The names of the derived ones must stay: they decide the order in memory.
const float krArrowSheetU       = 0.0390625f;
const float krArrowSheetV       = 0.234375f;
const float krPanelWidth        = 600.0f;
const float krNarrowPanelX      = 32.0f;
const float krWidePanelX        = 96.0f;
const float krPanelY            = 72.0f;
extern const float g_k395BE0    = 128.0f;                // 0x00395BE0 (all other files read this one too)
#define krMenuRowPitch g_k395BE0
const float krSlideDistance     = 96.0f;
const float krWidePanelHeight   = 312.0f;
const float krNarrowPanelHeight = 344.0f;
const float krFirstRowY         = 232.0f;
const float krHighlightY        = 224.0f;
const float krShortListY        = 232.0f;
const float krShortHighlightY   = 224.0f;
const float krMedalSize         = 60.0f;
const float krMedalRowPitch     = 105.0f;
const float krIconRowPitch      = 90.0f;
const float krIconRowHeight     = 120.0f;
const float krIconWidth         = 60.0f;
const float krFadeInTime        = 0.1f;
const float krFadeOutTime       = 0.2f;
const float krSlideTime         = 0.2f;
const float krPulseTime         = 1.25f;
const float krCaptionY          = 76.0f;
const float krCaptionTextSize   = 26.0f;
const float krCaptionGap        = 8.0f;
const float krPromptY           = 380.0f;

const float krSecondCaptionY = krWidePanelHeight - krNarrowPanelX;      // 0x00570064 280
const float krRowPitch = krMenuRowPitch;                                // 0x0056FFD8 128
const float krItemMove = krSlideDistance;                               // 0x0056FFCC 96
const float krArrowLastX = krMenuPageRightEdge - krTilePixels;          // 0x0056FFC4 594
const float krIconCaptionIconCentreY = krCaptionY + krCaptionTextSize * 0.5f; // 0x0057004C 89
const float krMenuPromptRightEdgeOnScreen = krMenuPageRightEdge - krTilePixels; // 0x0057005C 594
const float krIconHelpFontHeightPixels = krCaptionTextSize;             // 0x00570014 26

// Never called: it only keeps constants in the file that the game's file has too.
inline float UnplacedConstants287(float r) { return r * krArrowSheetU + r * krArrowSheetV + r * krPanelWidth + r * krHighlightY + r * krShortListY + r * krMedalSize + r * krIconWidth + r * krFadeInTime + r * krFadeOutTime + r * krSlideTime + r * krPulseTime; }

extern const int g_carTextIds[];        // 0x0039FFB8 (.rdata: text id per car)
extern CVec2 g_carouselPivot, g_carouselUpArrowPosition, g_carouselDownArrowPosition, g_carouselArrowSize, g_carouselDownArrowUv1, g_carouselDownArrowUv0, g_carouselUpArrowUv1;   // 0x00406900.. (arrow pivot / pos / size / uvs)
extern CVec2 g_carouselUpArrowUv0;               // 0x004A3210 (uv0 of the arrows)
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
        if (onlyEnabled && !g_vehicleList.IsEnabled(v))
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
    m_layer = (short)g_feFade.m_nextLayer;
    g_feFade.m_nextLayer += 4;
    m_next = g_feFade.m_widgets;
    g_feFade.m_widgets = this;
    Raw<int>(0x20C) = 0;
    m_mode = 9;
    Raw<int>(0x260) = -1;
    m_page = 0;
    Raw<int>(0x254) = 0;
    m_pos = 0;
    m_prevPos = 0;
    Raw<int>(0x250) = 0;
    Raw<int>(0x210) = 0;
    Raw<int>(0x218) = 0;
    Raw<int>(0x21C) = 0;
    Raw<int>(0x220) = 0;
    Raw<int>(0x224) = 0;
    Raw<int>(0x228) = 0;
    Raw<int>(0x22C) = 0;
}

// FUNCTION: 0x000bcef0
// The text id of a class: compact, muscle, coupe, sports, super, (5) special, heavyweights.
int FeLobbyPageTextId(int page)
{
    switch (page) {
    case 0: return 0xBDA;
    case 1: return 0xBDB;
    case 2: return 0xBDC;
    case 3: return 0xBDD;
    case 4: return 0xBDE;
    case 6: return 0xBDF;
    default: return 0xBE0;
    }
}

// FUNCTION: 0x000bcf50
// Lays out the name of the class and the two arrows beside it (only in mode 9, where the class can be changed).
void __stdcall LayoutClassName(CB3CarouselComponent *w)
{
    CONV_STACK(w);
    CB3CarouselComponent *w_0 = w;
    if (w_0->m_mode == 9) {
        const UTF16 *text = g_textBank->strings[FeLobbyPageTextId(w_0->m_page)];
        CTexture *tex = g_feTextures->Find("CarArrow");
        {
            CVec2 pivot(1.0f, 0.5f);
            CVec2 pos(krArrowLastX, krIconCaptionIconCentreY);
            w_0->Raw < CFeSprite * > (0x22C)->SetImage(&pos, &pivot, &g_carouselSideArrowSize, &g_feFade.m_white, tex, &g_carouselRightArrowUv0, &g_carouselRightArrowUv1, 0);
        }
        {
            CVec2 pivot(1.0f, 0.0f);
            CVec2 pos(krArrowLastX - (g_carouselSideArrowSize.x + krCaptionGap), krCaptionY);
            w_0->Raw < CFeSprite * > (0x218)->SetText(&pos, &pivot, &g_feFade.m_text, &g_feFade.m_text2, krCaptionTextSize, 1.5f, text, 0x21, FLT_MAX);
        }
        {
            CVec2 pivot(1.0f, 0.5f);
            CVec2 pos(w->Raw < CFeSprite * > (0x218)->pos.x - krCaptionGap, krIconCaptionIconCentreY);
            w_0->Raw < CFeSprite * > (0x228)->SetImage(&pos, &pivot, &g_carouselSideArrowSize, &g_feFade.m_white, tex, &g_carouselLeftArrowUv0, &g_carouselLeftArrowUv1, 0);
        }
    }
}

// FUNCTION: 0x000bd0d0
// Shows the name of the car at the cursor (only in the car list, +0x230 = 0).
void CB3CarouselComponent::ShowCarName()
{
    if (Raw<int>(0x230) == 0) {
        unsigned __int64 car = ((CCarouselView *)this)->SlotCar(m_pos);
        int idx = FindCarIndex(car);
        int textId;
        if (idx > -1)
            textId = g_carTextIds[idx];
        else
            textId = 0x4EA;
        const UTF16 *text = g_textBank->strings[textId];
        {
            CVec2 pivot(1.0f, 1.0f);
            CVec2 pos(krMenuPromptRightEdgeOnScreen, krPromptY);
            Raw<CFeSprite *>(0x21C)->SetText(&pos, &pivot, &g_feFade.m_text, &g_feFade.m_text2, krIconHelpFontHeightPixels, 1.5f, text, 0x21, FLT_MAX);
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
// Opens the list at entry `a`: the panel and the bar behind the selected row (when `c`), the arrows, the node the rows
// hang on (+0x214), and in the car list the names of the class and of the car. `sel` (+0x230): 0 = the car list, 1 = the
// narrower list of the other kinds. `mode` (+0x234) = what is listed, see FillCarouselEntries.
bool CB3CarouselComponent::Prepare(int a, int sel, int mode, bool c)
{
    m_pos = a;
    m_prevPos = a;
    m_active = true;
    m_0B = false;
    m_state = 0;
    m_stateTime = 0.0f;
    m_kind = mode;
    Raw<int>(0x230) = sel;
    int texture = g_feFade.m_texDict.m_textureId;
    float x, w, y, h;
    if (sel == 1) {
        x = krWidePanelX;
        w = krSlideDistance;        // 0x00395BE4; must be this constant (the game's own choice)
        h = krWidePanelHeight;
        y = h;
    } else {
        float t = krSecondCaptionY;
        x = krNarrowPanelX;
        w = 128.0f;
        h = krNarrowPanelHeight;
        y = t;
    }
    if (c) {
        CFeSpriteDef *spr = g_feFade.m_texDict.Alloc(texture, m_layer);
        Raw<CFeSpriteDef *>(0x20C) = spr;
        CVec2 size(w, h);
        CVec2 pivot(0.0f, 0.0f);
        CVec2 anchor(x, krPanelY);
        spr->SetupText(&anchor, &pivot, &size, 5, 0.0f);
    }
    FillEntries(this);
    for (int i = 0; i < 2; i++)
        Raw<unsigned char>(0x14 + i * 12) = 0;
    LayoutVisibleEntries(this);
    if (sel == 0) {
        if (Raw<int>(0x250) != 0)
            ((CCarouselView *)this)->SetColour(Raw<int>(0x250));
        CTexture *tex = g_feTextures->Find("CarArrow");
        if (Raw<int>(0x260) == -1) {
            Raw<CFeSprite *>(0x220) = (CFeSprite *)g_feFade.m_texDict.Alloc(texture, m_layer + 3);
            Raw<CFeSprite *>(0x224) = (CFeSprite *)g_feFade.m_texDict.Alloc(texture, m_layer + 3);
        }
        if (m_mode == 9) {
            Raw<CFeSprite *>(0x228) = (CFeSprite *)g_feFade.m_texDict.Alloc(texture, m_layer + 3);
            Raw<CFeSprite *>(0x22C) = (CFeSprite *)g_feFade.m_texDict.Alloc(texture, m_layer + 3);
        }
        if (Raw<int>(0x260) == -1) {
            Raw<CFeSprite *>(0x220)->SetImage(&g_carouselUpArrowPosition, &g_carouselPivot, &g_carouselArrowSize, &g_feFade.m_white, tex, &g_carouselUpArrowUv0, &g_carouselUpArrowUv1, 0);
            Raw<CFeSprite *>(0x224)->SetImage(&g_carouselDownArrowPosition, &g_carouselPivot, &g_carouselArrowSize, &g_feFade.m_white, tex, &g_carouselDownArrowUv0, &g_carouselDownArrowUv1, 0);
        }
    }
    CFeSpriteDef *spr = (CFeSpriteDef *)FeAddChildInline((CGt2dFrame *)texture);
    Raw<CFeSpriteDef *>(0x214) = spr;
    ResetSpriteDef(Raw<CFeSpriteDef *>(0x214));
    Raw<CFeSpriteDef *>(0x214)->pos = CVec2(x, krPanelY);
    Raw<CFeSpriteDef *>(0x214)->size = CVec2(w, y);
    g_feFade.m_texDict.m_layers[m_layer + 1].m_clipNode = (int)Raw<CFeSpriteDef *>(0x214);
    if (c) {
        CFeSpriteDef *bar = g_feFade.m_texDict.Alloc(texture, m_layer + 2);
        Raw<CFeSpriteDef *>(0x210) = bar;
        CVec2 pivot(0.0f, 0.0f);
        CVec2 anchor(0.0f, krShortHighlightY);      // 0x395BFC, the second of the file's two 224s
        ((CFeSpriteSetup *)bar)->SetupBar(&anchor, &pivot, 300.0f, x - krCaptionGap, w + 16.0f, &g_feFade.m_white);
    }
    Raw<int>(0x218) = 0;
    Raw<int>(0x21C) = 0;
    if (Raw<int>(0x230) == 0) {
        if (m_mode == 9) {
            Raw<CFeSpriteDef *>(0x218) = g_feFade.m_texDict.Alloc(texture, m_layer + 2);
            LayoutClassName(this);
        }
        Raw<CFeSpriteDef *>(0x21C) = g_feFade.m_texDict.Alloc(texture, m_layer + 2);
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
    if (g_vehicleList.IsEnabled(id) && g_vehicleList.Contains(id)) {
        int car = FindCarIndex(id);
        if (car == -1 || g_calculatedData.m_carUnlocked[car])
            return true;
    }
    return false;
}

// FUNCTION: 0x000bd5e0
// Opens the car list on vehicle `n` of class `cls`, or on the first one of the class that is available. `mode` 9 lets the
// player change the class, any other is the one class to show; `sel` != -1 shows only that car. `f264` allows the
// heavyweights and `f265` the special class. `extra` is the colour. `id` must be a variable.
void CB3CarouselComponent::PrepareCarSelect(int cls, int mode, int sel, int n, bool f264, bool f265, int extra)
{
    if (!f265) {
        if (mode == 9 && (cls == 5 || cls == 6)) {
            cls = 0;
            n = 0;
        } else if (n == 9) {
            n = 0;
        }
    } else if (!f264 && mode == 9 && cls == 6) {
        cls = 0;
        n = 0;
    }
    int pos;
    if (sel != -1) {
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
                if (mode == 9) {
                    cls = 0;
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
    Raw<int>(0x260) = sel;
    Raw<bool>(0x264) = f264;
    m_page = cls;
    Raw<int>(0x254) = cls;
    m_pos = pos;
    m_prevPos = pos;
    Raw<bool>(0x265) = f265;
    Raw<int>(0x250) = extra;
    Prepare(pos, 0, 4, 0);
}

// FUNCTION: 0x000bd730
// Greys out the four arrow sprites (step back/forward, page back/forward) that cannot be used right
// now: full colour when the move is possible, dimmed (alpha 0.3) otherwise. Only when the mode
// at +0x230 is not 1 and +0x260 is -1 (the sprites are fetched from the widget).
void CB3CarouselComponent::UpdateArrowColours()
{
    CVec4 on, off;
    on.x = 1.0f; on.y = 1.0f; on.z = 1.0f; on.w = 1.0f;
    off.x = 1.0f; off.y = 1.0f; off.z = 1.0f; off.w = 0.3f;
    if (Raw<int>(0x230) != 1) {
        if (Raw<int>(0x260) == -1) {
            if (m_state == 0 && m_pos > 0)
                Raw<CFeSprite *>(0x220)->colour = on;
            else
                Raw<CFeSprite *>(0x220)->colour = off;
            if (m_state == 0 && m_pos < m_count - 1)
                Raw<CFeSprite *>(0x224)->colour = on;
            else
                Raw<CFeSprite *>(0x224)->colour = off;
        }
        if (m_mode == 9) {
            if (m_state == 0 && m_page > 0)
                Raw<CFeSprite *>(0x228)->colour = on;
            else
                Raw<CFeSprite *>(0x228)->colour = off;
            if (CanPageForward())
                Raw<CFeSprite *>(0x22C)->colour = on;
            else
                Raw<CFeSprite *>(0x22C)->colour = off;
        }
    }
}

// FUNCTION: 0x000bd850
// Per-frame update of the slides: states 1/2 = one entry back / forward, 3/4 = a class forward / back. `dt` is really a
// float, the frame time.
void CB3CarouselComponent::Update(int dt)
{
    float ft = *(float *)&dt;
    switch (m_state) {
    case 1:
    case 2:
        if (Raw<int>(0x230) == 0)
            m_stateTime = ft * 5.0f + m_stateTime;
        else
            m_stateTime = ft * g_k3A7F34 + m_stateTime;
        if (1.0f > m_stateTime) {
            FreeRowSprites();
            LayoutVisibleEntries(this);
        } else {
            m_prevPos = m_pos;
            m_stateTime = 0.0f;
            m_state = 0;
            FreeRowSprites();
            LayoutVisibleEntries(this);
            ShowCarName();
            UpdateArrowColours();
        }
        break;
    case 3:
    case 4:
        m_stateTime = ft * 5.0f + m_stateTime;
        if (1.0f > m_stateTime) {
            FreeRowSprites();
            LayoutVisibleEntries(this);
        } else {
            Raw<int>(0x254) = m_page;
            m_pos = 0;
            m_prevPos = 0;
            m_stateTime = 0.0f;
            m_state = 0;
            FreeRowSprites();
            FillEntries(this);
            for (int i = 0; i < 2; i++)
                Raw<unsigned char>(0x14 + i * 12) = 0;
            LayoutVisibleEntries(this);
            LayoutClassName(this);
            ShowCarName();
            UpdateArrowColours();
        }
        break;
    }
}

// FUNCTION: 0x000bd9a0
// Slot 0: update only while the screen is idle.
void CB3CarouselComponent::UpdateFrame(int arg)
{
    if (g_feFade.m_phase == 5)
        Update(arg);
}

// FUNCTION: 0x000bd9c0
// Frees the sprites of the four visible rows: the picture (+0x1EC) and the "?" (+0x1FC) of each.
void CB3CarouselComponent::FreeRowSprites()
{
    void **p = (void **)((char *)this + 0x1FC);
    for (int i = 4; i != 0; i--) {
        if (p[-4]) {
            g_feFade.m_texDict.FreeInline(p[-4], m_layer + 1);
            p[-4] = 0;
        }
        if (p[0]) {
            g_feFade.m_texDict.FreeInline(p[0], m_layer + 1);
            p[0] = 0;
        }
        p++;
    }
}

// CFeTexDict::FreeInline, which must be forced inline in Release.
static __forceinline void FreeBlockLocal(void *mem, int layer)
{
    CFeBlock *block = (CFeBlock *)mem - 1;
    CFeBlockList *list = &g_feFade.m_texDict.m_layers[layer].blocks;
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
    if (Raw<void *>(0x20C)) {
        g_feFade.m_texDict.Free(m_layer, Raw<void *>(0x20C));
        Raw<void *>(0x20C) = 0;
    }
    FreeRowSprites();
    if (Raw<void *>(0x220)) {
        FreeBlockLocal(Raw<void *>(0x220), m_layer + 3);
        Raw<void *>(0x220) = 0;
    }
    if (Raw<void *>(0x224)) {
        FreeBlockLocal(Raw<void *>(0x224), m_layer + 3);
        Raw<void *>(0x224) = 0;
    }
    if (Raw<void *>(0x228)) {
        FreeBlockLocal(Raw<void *>(0x228), m_layer + 3);
        Raw<void *>(0x228) = 0;
    }
    if (Raw<void *>(0x22C)) {
        FreeBlockLocal(Raw<void *>(0x22C), m_layer + 3);
        Raw<void *>(0x22C) = 0;
    }
    CGt2dFrame *node = Raw<CGt2dFrame *>(0x214);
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
        Raw<CGt2dFrame *>(0x214) = 0;
    }
    if (Raw<void *>(0x210)) {
        FreeBlockLocal(Raw<void *>(0x210), m_layer + 2);
        Raw<void *>(0x210) = 0;
    }
    if (Raw<void *>(0x218)) {
        FreeBlockLocal(Raw<void *>(0x218), m_layer + 2);
        Raw<void *>(0x218) = 0;
    }
    if (Raw<void *>(0x21C)) {
        FreeBlockLocal(Raw<void *>(0x21C), m_layer + 2);
        Raw<void *>(0x21C) = 0;
    }
}

// FUNCTION: 0x000bdd90
// Position of list row `index` in the sliding list: rows are spaced by a mode-dependent step
// below a base y, and while the cursor is moving (states 1-4) the whole list eases (a double
// smoothstep of the state time) one step or slides sideways.
CVec2 CB3CarouselComponent::GetEntryPosition(int index)
{
    int mode = Raw<int>(0x230);
    float baseY = krFirstRowY;
    float step, slide;
    if (mode == 0) {
        step = krIconRowPitch;
        slide = krRowPitch;
    } else {
        step = krMedalRowPitch;
        slide = krItemMove;                 // 0x56FFCC
    }
    if (Raw<int>(0x230) == 1 && m_kind == 2) // must be read again, not `mode`
        baseY = 231.902344f;                // 0x4367E700 at 0x3B18A0
    float x = 100.0f;
    if (mode != 0)
        x = 144.0f;
    int state = m_state;
    float y;                                // must be set in both arms
    if (state == 3 || state == 4)
        y = (float)(index - m_prevPos) * step + baseY;
    else
        y = (float)(index - m_pos) * step + baseY;
    float s = (3.0f - m_stateTime * 2.0f) * m_stateTime * m_stateTime;
    s = (3.0f - s * 2.0f) * s * s;
    if (state == 1)
        y = (y - step) + s * step;
    else if (state == 2)
        y = y + step - s * step;
    else if (state == 4)
        x += s * slide;
    else if (state == 3)
        x -= s * slide;
    return CVec2(x, y);
}

// FUNCTION: 0x000bded0
// True when idle and not on the last entry.
bool CB3CarouselComponent::CanStepForward()
{
    if (m_state != 0)
        return false;
    if (m_pos < m_count - 1)
        return true;
    return false;
}

// FUNCTION: 0x000bdef0
// True when idle and not on the first entry.
bool CB3CarouselComponent::CanStepBack()
{
    if (m_state != 0)
        return false;
    if (m_pos > 0)
        return true;
    return false;
}

// FUNCTION: 0x000bdf10
// True in mode 9 while idle and not on the last class: 4, or 5 with the special class, or 6 with the heavyweights too.
bool CB3CarouselComponent::CanPageForward()
{
    if (m_mode == 9 && m_state == 0) {
        if (!m_260[5]) {
            if (m_page < 4)
                return true;
        } else if (!m_260[4]) {
            if (m_page < 5)
                return true;
        } else if (m_page < 6)
            return true;
    }
    return false;
}

// FUNCTION: 0x000bdf60
// True in mode 9 while idle and not on the first class.
bool CB3CarouselComponent::CanPageBack()
{
    if (m_mode != 9)
        return false;
    if (m_state != 0)
        return false;
    if (m_page > 0)
        return true;
    return false;
}

// FUNCTION: 0x000bdff0
// Start stepping forward one entry (state 2) when idle and not on the last entry.
void CB3CarouselComponent::BeginStepForward()
{
    if (m_state == 0 && m_pos < m_count - 1) {
        m_prevPos = m_pos;
        m_state = 2;
        m_stateTime = 0.0f;
        m_pos = m_pos + 1;
    }
}

// FUNCTION: 0x000be030
// Start stepping back one entry (state 1) when idle and not on the first entry.
void CB3CarouselComponent::BeginStepBack()
{
    if (m_state == 0 && m_pos > 0) {
        m_prevPos = m_pos;
        m_state = 1;
        m_stateTime = 0.0f;
        m_pos = m_pos - 1;
    }
}

// FUNCTION: 0x000beae0
// Is the entry unlocked? While the class changes the new class is in the second list.
unsigned char CB3CarouselComponent::IsUnlocked(int index)
{
    if (m_kind == 4 && (m_state == 3 || m_state == 4))
        return m_entriesB[index].unlocked;
    return m_entriesA[index].unlocked;
}

// The object at +0x50 / +0x60 of the car in the 3D viewer; its `count` is the number of colours the car has.
static __forceinline CFeLobbyPlayer *FeCursorPlayer(int cursor)
{
    char *car = (char *)&g_feShowCars[cursor];
    return *(CFeLobbyPlayer **)(*(char **)(car + 0x50) + 0x60);
}

// FUNCTION: 0x000bdf90
// True when a car is shown and it has more than one colour (at most 6 count).
bool CarouselCarHasColours()
{
    int cursor = g_widgetMgr.m_carView.m_slotB;
    if (cursor == -1)
        return false;
    int count = FeCursorPlayer(cursor)->count;
    if (Min(count, 6) > 1)
        return true;
    return false;
}

// FUNCTION: 0x000be070
// Start paging forward (state 3) when allowed.
void CB3CarouselComponent::BeginPageForward()
{
    if (CanPageForward()) {
        Raw<int>(0x254) = m_page;
        m_page = m_page + 1;
        m_prevPos = m_pos;
        m_pos = 0;
        FillEntries(this);
        FreeRowSprites();
        LayoutVisibleEntries(this);
        m_state = 3;
        m_stateTime = 0.0f;
    }
}

// FUNCTION: 0x000be0d0
// Start paging back (state 4) in paged mode while idle and past the first page.
void CB3CarouselComponent::BeginPageBack()
{
    if (m_mode == 9 && m_state == 0 && m_page > 0) {
        Raw<int>(0x254) = m_page;
        m_page = m_page - 1;
        m_prevPos = m_pos;
        m_pos = 0;
        FillEntries(this);
        FreeRowSprites();
        LayoutVisibleEntries(this);
        m_state = 4;
        m_stateTime = 0.0f;
    }
}

// FUNCTION: 0x000be140
// Gives the selected car its next colour, after the last one the first again.
void CCarouselView::NextColour()
{
    int count = FeCursorPlayer(g_widgetMgr.m_carView.m_slotB)->count;
    SetColour((m_entries[m_selected].index + 1) % Min(count, 6));
}

// FUNCTION: 0x000bea70
// The car id of an entry (0 when out of range). While the class changes the new class is in the second list.
unsigned __int64 CCarouselView::SlotCar(int slot)
{
    if (m_234 == 4 && (m_state == 3 || m_state == 4)) {
        if (slot >= *(int *)((char *)this + 0x24C))
            return 0;
        const signed char *row = (const signed char *)this + slot * 12;
        return g_vehicleList.GetNthOfClass(row[0x101], row[0x100]);
    }
    if (slot >= *(int *)((char *)this + 0x248))
        return 0;
    const signed char *row = (const signed char *)this + slot * 12;
    return g_vehicleList.GetNthOfClass(row[0x11], row[0x10]);
}

// FUNCTION: 0x000be1b0
// Sets the colour of the selected car, also on its picture in the list.
void CCarouselView::SetColour(int variant)
{
    CONV_STACK(variant);
    m_entries[m_selected].index = (char)variant;
    if (*(int *)((char *)this + 0x260) == -1) {
        CFeLobbyRow *entry = (CFeLobbyRow *)((char *)this + m_selected * 12);
        int count = entry->player->count;
        if (count) {
            int index = entry->index;
            int v = index % Min(count, 6);
            if (m_selected == 0)
                (*(char **)((char *)this + 0x1EC))[0x31] = (char)v;
            else
                (*(char **)((char *)this + 0x1F0))[0x31] = (char)v;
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

// CIdList::IsEnabled (0x1575A0), inline: an id not in the list counts as enabled.
static __forceinline bool FeListEnabled(CgsID id)
{
    for (int k = 0; k < g_vehicleList.count; k++)
        if (g_vehicleList.ids[k] == id)
            return g_vehicleList.enabled[k] != 0;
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

// One 12-byte list entry at this+0x0C+12*i (+0 thumbnail, +4 index in class, +5 class, +6/+7 flags).
struct SFeCarEntry { C2DTexture *tex; signed char idx; signed char cls; unsigned char drawUnlocked, unlocked; int colour; };
struct SFeCarList { char pad00[0x0C]; SFeCarEntry e[40]; };     // the widget's entry table as a member array
static __forceinline void FeFillCarEntries(CB3CarouselComponent *w, SFeCarEntry *a, SFeCarEntry *b,
                                           int &countA, int &countB);

// FUNCTION: 0x000be250 FillCarouselEntries
// Fills the list's entries. Kinds 0/1/2 (m_kind) are 10/10/20 fixed pictures with flags from the profile (1 = the special
// events won with gold, 2 = the 20 goals that are done); kind 4 is the car list: mode 9 lists the cars of the two classes
// at +0x254/+0x258 (into the lists A and B), otherwise the class m_mode, or only car m_260 of it.
// The order of the declarations, the tests and the stores must stay.
void __stdcall FillCarouselEntries(CB3CarouselComponent *w)
{
    char *p = (char *)w;
    SFeCarEntry *a = (SFeCarEntry *)(p + 0x0C);
    SFeCarEntry *b = (SFeCarEntry *)(p + 0xFC);
    unsigned char *prof = (unsigned char *)g_profile;
    for (int i = 0; i < 20; i++) {
        a[i].drawUnlocked = 0;
        a[i].unlocked = 0;
        a[i + 20].drawUnlocked = 0;
        a[i + 20].unlocked = 0;
    }
    int countB = 0, countA = 0;
    switch (w->m_kind) {
    case 0:
        for (int i = 0; i < 10; i++) {
            unsigned char f = prof[0x447 + i];
            a[i].drawUnlocked = f;
            a[i].unlocked = f;
        }
        countA = 10;
        break;
    case 1:
        for (int i = 0; i < 10; i++) {
            a[i].drawUnlocked = g_calculatedData.m_specialGold[i];
            a[i].unlocked = g_calculatedData.m_specialGold[i];
        }
        countA = 10;
        break;
    case 2:
        for (countA = 0; countA < 20; countA++)     // must count in countA itself
            a[countA].unlocked = a[countA].drawUnlocked = prof[0x433 + countA];
        break;
    }
    if (w->m_kind == 4) {
        FeFillCarEntries(w, a, b, countA, countB);
        w->m_count = countA;
        *(int *)(p + 0x24C) = countB;
    } else {
        // both counts (+0x248, +0x24C) must be stored through one pointer
        int *counts = &w->m_count;
        counts[0] = countA;
        counts[1] = countB;
        for (int i = 0; i < w->m_count; i++) {
            a[i].idx = -1;
            a[i].cls = 9;
            a[i].tex = GetFeIcon(i, w->m_kind);
        }
    }
}

// The car list of FillCarouselEntries (kind 4). Without +0x265 (the special class allowed) the tenth car of each class is left
// out. The members must be read at every use, and the two loops of mode 9 test in different orders.
static __forceinline void FeFillCarEntries(CB3CarouselComponent *w, SFeCarEntry *a, SFeCarEntry *b,
                                           int &countA, int &countB)
{
    char *p = (char *)w;
    int n;                              // must be one counter for the three loops
    if (w->m_mode == 9) {
        for (n = 0; n < g_vehicleList.CountOfClass(*(int *)(p + 0x254)); n++) {
            if (!*(bool *)(p + 0x265) && n == 9)
                continue;
            CgsID id = g_vehicleList.GetNthOfClass(*(int *)(p + 0x254), n);
            if (!FeListEnabled(id))
                continue;
            unsigned char flag;
            if (!FeInVehicleList(id))
                flag = 0;
            else
                flag = FeCarUnlockedFlag(id);
            a[countA].unlocked = a[countA].drawUnlocked = flag;
            a[countA].idx = (signed char)n;
            a[countA].cls = *(signed char *)(p + 0x254);
            a[countA].tex = FeCarThumbInline(*(int *)(p + 0x254), n);
            countA++;
        }
        for (n = 0; n < g_vehicleList.CountOfClass(*(int *)(p + 0x258)); n++) {
            CgsID id = g_vehicleList.GetNthOfClass(*(int *)(p + 0x258), n);
            if (!FeListEnabled(id))
                continue;
            if (!*(bool *)(p + 0x265) && n == 9)
                continue;
            unsigned char flag;
            if (!FeInVehicleList(id))
                flag = 0;
            else
                flag = FeCarUnlockedFlag(id);
            b[countB].unlocked = b[countB].drawUnlocked = flag;
            b[countB].idx = (signed char)n;
            b[countB].cls = *(signed char *)(p + 0x258);
            b[countB].tex = FeCarThumbInline(*(int *)(p + 0x258), n);
            countB++;
        }
    } else if (*(int *)(p + 0x260) == -1) {
        for (n = 0; n < g_vehicleList.CountOfClass(w->m_mode); n++) {
            if (!*(bool *)(p + 0x265) && n == 9)
                continue;
            CgsID id = g_vehicleList.GetNthOfClass(w->m_mode, n);
            if (!g_vehicleList.IsEnabled(id))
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
        CgsID id = g_vehicleList.GetNthOfClass(w->m_mode, *(int *)(p + 0x260));
        // must use the entries as a member array
        SFeCarList *list = (SFeCarList *)w;
        list->e[countA].drawUnlocked = 1;
        unsigned char flag;
        if (!g_vehicleList.Contains(id))
            flag = 0;
        else
            flag = FeCarUnlockedFlag(id);
        list->e[countA].unlocked = flag;
        list->e[countA].idx = *(signed char *)(p + 0x260);
        list->e[countA].cls = (signed char)w->m_mode;
        list->e[countA].tex = FeCarThumb(w->m_mode, *(int *)(p + 0x260));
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
// Lays out the four visible entries around the cursor: per entry a sprite at
// +0x1EC (layer + 1), plus for a locked car a "?" sprite at +0x1FC. Cars (kind 4) get the vehicle icon in
// the car's palette (120 wide, 150 for the selected one); the other kinds their icon 60 wide.
void __stdcall LayoutVisibleEntries(CB3CarouselComponent *w)
{
    char *p = (char *)w;
    if (w->m_kind == 4 && *(int *)(p + 0x260) != -1)
        return;
    int texture = g_feFade.m_texDict.m_textureId;
    int idx = w->m_prevPos - 1;
    if (w->m_state == 1)
        idx--;
    SFeCarEntry *items = (SFeCarEntry *)(p + 0x0C);
    int used = 0;
    for (int k = 4; k != 0; k--, idx++) {
        if (idx < 0 || idx >= w->m_count)
            continue;
        SFeCarEntry *it = &items[idx];
        CFeSpriteDef **lock = &((CFeSpriteDef **)(p + 0x1FC))[used];
        if (!it->drawUnlocked && w->m_kind == 4)
            *lock = g_feFade.m_texDict.Alloc(texture, w->m_layer + 1);
        else
            *lock = 0;
        CFeSpriteDef *s = g_feFade.m_texDict.Alloc(texture, w->m_layer + 1);
        lock[-4] = s;                   // +0x1EC; must be reached through `lock`
        int kind = w->m_kind;
        if (kind == 4) {
            int id = it->idx;
            float h = krIconRowHeight;           // 120 x 60, the selected one 150 x 75
            float glyph = 60.0f;
            if (w->m_state == 0 && w->m_pos == idx && it->drawUnlocked) {
                h = 150.0f;
                glyph = 75.0f;
            }
            int pal = (signed char)it->colour % Min(((unsigned char *)it->tex)[0x69], 6);
            CVec2 pos = EntryPos(w, idx);
            if (!it->drawUnlocked)
                ((CFeSprite *)*lock)->SetText(&pos, &g_carouselPivot, &g_lockGlyphColour, &g_lockGlyphColour, glyph * 0.5f, 1.5f, g_feLockGlyph, 0x21, FLT_MAX);
            CVec4 colour;
            if (!it->drawUnlocked)
                memcpy(&colour, &g_lockedCarTint, sizeof colour);   // must be memcpy
            else
                colour = ((const CVec4 *)&g_feFade)[0x11];
            CVec2 size(h, glyph);
            // The last parameter is really the palette number (0xBCD8C), not a bool; reading `pal` as one passes it whole.
            SetVehicleIcon(lock[-4], &pos, &colour, it->cls, id, &size, *(bool *)&pal);
        } else {
            CVec4 colour;
            float ar;
            if (it->drawUnlocked) {
                C2DTexture *tex = GetFeIcon(idx, kind);
                ar = (float)((int *)tex)[0x3C / 4] * 60.0f / (float)((int *)tex)[0x38 / 4];
                colour = ((const CVec4 *)&g_feFade)[0x11];
            } else {
                C2DTexture *tex = GetFeIcon(idx, kind);
                ar = (float)((int *)tex)[0x3C / 4] * 60.0f / (float)((int *)tex)[0x38 / 4];
                colour.x = 0.15f;
                colour.y = 0.15f;
                colour.z = 0.15f;
                colour.w = 0.92f;
            }
            CVec2 size(60.0f, ar);
            SetIcon(s, w, idx, size, kind, colour);
        }
        used++;
    }
    for (; used < 4; used++) {
        ((CFeSpriteDef **)(p + 0x1EC))[used] = 0;
        ((CFeSpriteDef **)(p + 0x1FC))[used] = 0;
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
