// CB3TabbedDisplayComponent (g_widgetMgr+0x5B58): the list of record or trophy categories on the left of the screen, and the page of
// the chosen one on the right: the five best of a track or car, or the five takedown targets of a trophy.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"

const float krPixelsPerTexel = 2.0f;
const float krLineWidth      = 1.9f;

#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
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
#include "frontend/feheap.h"
#include "frontend/febar.h"
#include "frontend/feicons.h"
#include "frontend/fecommon.h"
#include "frontend/fetextfit.h"
#include "cg1/fenode.h"
#include "cg1/wstring.h"
#include "net/fesprites.h"
#include "audio/sfxplayer.h"
#include "core/conv.h"
#include "frontend/loadscreen.h"       // g_frontEndRequest, FindGoalSlot
#include "frontend/fetextpos.h"
#include "frontend/fedraw.h"
#include "frontend/fesprite.h"
#include "frontend/scrollbar.h"
#include "track/texdict.h"
#include "cg1/cgsid.h"
#include "vehicle/collisionhull.h"      // Vec4Min
#include "frontend/fetitle.h"           // g_medalTextures
#include "frontend/screenmgr.h"         // g_feFade.m_phase
#include "gamemodes/racestats.h"
#include "profile/calculateddata.h"
#include "camera/cartables.h"           // g_carIds
#include "frontend/fetext.h"            // FormatTime, FormatDistance
#include "assets/vehicledb.h"           // FindCrashEventIndex
#include "assets/events.h"              // FindTrackIndex
#include "game/savegame.h"              // g_progress
#include "profile/records.h"            // SRecords (BuildPage's record tables)
#include "core/rdataconst.h"            // g_k3A1248 (pi/180)
#include "render/graphicsmgr.h"
#include "core/vec2init.h"
#include "core/vec4init.h"

// The file's own constants, in the game's order. The names of the derived ones must stay: they decide the order in memory.
#include "core/vec4init.h"
const float krRowHeight           = 32.0f;
const float krBranchIndent        = 38.0f;
const float krRowBarsTop          = 120.0f;
const float krIconGap             = 8.0f;
const float krRowSpacing          = 18.0f;
const float krScrollBarWidth      = 16.0f;
const float krRowWidth            = 256.0f;
const float krRowBarHeight        = 40.0f;
const float krHeadingTextSize     = 25.0f;
const float krCellTextSize        = 20.0f;
const float krSmallIconSize       = 12.0f;
const float krTableIndent         = 15.0f;
const float krTrackNameShare      = 0.4f;                               // of the table's width
const float krVehicleNameShare    = 0.4f;
const float krGoalIconShare       = 0.1f;
const float krGoalTextShare       = 0.8f;
const float krTableMargin         = 10.0f;
const float krIconDrop            = 3.0f;
const float krStripIndent         = 5.0f;
extern const UTF16 kNoTimeText[] = { '-', '-', ':', '-', '-', ':', '-', '-', 0 }; // 0x003985E8 "--:--:--"
extern const UTF16 kNoMoneyText[] = { '$', ' ', '-', 0 }; // 0x003985FC "$ -"
extern const UTF16 kNoRecordText[] = { '-', 0 }; // 0x00398604 "-"
static const UTF16 kEllipsisText[] = { 0x2026, 0 }; // at 0x00398608, "..." as one letter; boardinput.cpp has its own copy, so this one must be static
const float krScrollVolume        = 0.6f;
const float krScrollEndVolume     = 0.6f;
const float krSelectedPulseWidth  = 0.25f;
const float krSelectedPulseHeight = 0.04f;
const float krSelectedPulseDepth  = 0.04f;
const float krPulseHalf           = 0.5f;
const float krPulsePeriod         = 2.0f;
const float krCentred             = 0.5f;
const float krStripHeight         = 2.0f;
const float krNoFade              = 0.0f;

const CVec2 kRowBarSize(256.0f, 40.0f);                                 // 0x004084B0
extern CVec2 kSelectedRowSize(256.0f, 40.0f);                           // 0x004084B8
const float krRowMarginX = krTableIndent * 2.0f;                        // 0x00571B44 30
const float krListRowTop = krScrollBarWidth * 3.0f;                     // 0x00571B04 48
const float krTrackLabelDistance = krHeadingTextSize * 2.0f;            // 0x00571AEC 50
const float krHeadingY = krTableIndent * 3.0f;                          // 0x00571AAC 45
const float krRowTableHeight = krScrollBarWidth * 3.0f;                 // 0x00571AD0 48
const float krLapGoalSizeY = krRowHeight;                               // 0x00571BA4 32
const float krRowFarX = krRowMarginX + kSelectedRowSize.x;              // 0x00571AE8 286
// The order of the terms in the sums below must stay.
const float krRowX = (krRowMarginX + krRowFarX) * 0.5f;                 // 0x00571AFC 158
const float krTableBoxPosX = krRowMarginX + kSelectedRowSize.x + krScrollBarWidth; // 0x00571AD4 302
const float krBoxWidth = krMenuPageRightEdge - krTableBoxPosX;          // 0x00571B74 308
const float krBoxRise = krRowWidth - krIconGap * 3.0f;                  // 0x00571B10 232
const CVec2 kLapFrameDimensionsPixels(krBoxWidth, krBoxRise);           // 0x00571BD0 308 232
const float krCellY = krTableIndent * 0.5f;                             // 0x00571B2C 7.5
const float krTextAreaExtentX = krBoxWidth - krTableIndent * 2.0f;      // 0x00571BE8 278
extern const float krFirstX = krTableBoxPosX + krTableIndent;           // 0x00571AA8 317
const CVec2 kTableIconSize(64.0f, 32.0f);                               // 0x004084C0
const float krTrackBoxWidth = krTextAreaExtentX * krTrackNameShare;     // 0x00571BC8 111.2
extern const float krSecondX = krFirstX + krTrackBoxWidth;            // 0x00571B94 428.2
const float krVehicleNameExtentPixels = krTextAreaExtentX * krVehicleNameShare; // 0x00571B6C 111.2
const float krThirdColumnLeftXInPixels = krSecondX + krVehicleNameExtentPixels; // 0x00571B64 539.4
const float krTableThirdExtent = krTextAreaExtentX * (1.0f - krTrackNameShare - krVehicleNameShare); // 0x00571B9C 55.6
const float krListIconMarginXPixels = krTableBoxPosX + krTableIndent;   // 0x00571B24 317
const float krMedalPixelWidth = krTextAreaExtentX * krGoalIconShare;    // 0x00571AF4 27.8
const CVec2 kGoalIconSize(18.0f, 18.0f);                                // 0x004084C8
const CVec4F kGoalIconColour(1.0f, 1.0f, 1.0f, 1.0f);                   // 0x004084D0
const CVec4F kGoalShadowColour(0.0f, 0.0f, 0.0f, 1.0f);                 // 0x004084E0
const CVec4F kTableIconColour(1.0f, 1.0f, 1.0f, 0.0f);                  // 0x004084F0
const float krGoalNameEdgeX = krListIconMarginXPixels + krMedalPixelWidth; // 0x00571BEC 344.8
const float krTableDescriptionBreadth = krTextAreaExtentX * krGoalTextShare; // 0x00571BB0 222.4
const float krTickEdgeX = krGoalNameEdgeX + krTableDescriptionBreadth;  // 0x00571B34 567.2
const float krGoalTickFullWidth = krTextAreaExtentX * (1.0f - krGoalIconShare - krGoalTextShare); // 0x00571BD8 27.8
const float krUnderlineExtent = krTextAreaExtentX + krTableMargin;      // 0x00571BE4 288
const float krOutWindow = krGoalIconShare * 3.0f;                       // 0x00571B3C 0.3
const float krHoldTime = krTrackNameShare * 3.0f;                       // 0x00571AE0 1.2
const float krLapInDuration = krGoalIconShare * 3.0f;                   // 0x00571B98 0.3
const float krGlowTime = krTrackNameShare * 3.0f;                       // 0x00571B60 1.2
const float krInvFadeTime = 1.0f / krOutWindow;                         // 0x00571B38 3.33333
const float krInvWaitLength = 1.0f / krHoldTime;                        // 0x00571B00 0.833333
const float krInvInSpan = 1.0f / krLapInDuration;                       // 0x00571B20 3.33333
const float krInversePulseLength = 1.0f / krGlowTime;                   // 0x00571BAC 0.833333
const float krTrackFadeDone = krOutWindow;                              // 0x00571B78 0.3
const float krHoldFinish = krTrackFadeDone + krHoldTime;               // 0x00571B7C 1.5
const float krInEnd = krLapInDuration;                                  // 0x00571ADC 0.3
const float krPulseEnd = krInEnd + krGlowTime;                         // 0x00571B48 1.5

// Never called: it only keeps constants in the file that the game's file has too. Several of them stand as plain
// numbers in the code below and must stay so.
inline float UnplacedConstants319(float r) { return r * krPixelsPerTexel + r * krLineWidth + r * krBranchIndent + r * krRowBarsTop + r * krRowSpacing + r * krRowBarHeight + r * krCellTextSize + r * krSmallIconSize + r * krIconDrop + r * krStripIndent + r * krScrollVolume + r * krScrollEndVolume + r * krSelectedPulseWidth + r * krSelectedPulseHeight + r * krSelectedPulseDepth + r * krPulseHalf + r * krPulsePeriod + r * krCentred + r * krStripHeight + r * krNoFade + r * krPopupWidth; }


// FUNCTION: 0x000e9d20
void CB3TabbedDisplayComponent::Init()
{
    Register(2);
    Raw<int>(0x60) = 0;
    Raw<int>(0xcc) = 0;
    Raw<int>(0xd0) = 0;
    Raw<int>(0xd4) = 0;
    Raw<int>(0xd8) = 0;
    Raw<int>(0xec) = 0;
    Raw<int>(0xdc) = 0;
    Raw<int>(0xf0) = 0;
    Raw<int>(0xe0) = 0;
    Raw<int>(0xf4) = 0;
    Raw<int>(0xe4) = 0;
    Raw<int>(0xf8) = 0;
    Raw<int>(0xe8) = 0;
    Raw<int>(0xfc) = 0;
    Raw<int>(0x58) = 0;
}

extern bool  g_showAllAwards;               // 0x004A1D44
extern const int kPlayText1[];          // 0x0039FB50 text ids "EASY TAKEDOWNS", ADVANCED, EXPERT, CHAMPION

// CGt2dFrame::AddChild (0x1C1530), inline: a new node under `parent`.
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
    n->size.x = 1.0f;
    n->size.y = 1.0f;
    n->colour.x = 1.0f;
    n->colour.y = 1.0f;
    n->colour.z = 1.0f;
    n->colour.w = 1.0f;
    return n;
}

// The same for Setup; there the child list must be passed beside the parent.
static __forceinline CGt2dFrame *FeAddRootInline(CFeBlockList *list, CGt2dFrame *parent)
{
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
    CVec2 *size = &n->size;
    size->x = 1.0f;
    size->y = 1.0f;
    n->colour.x = 1.0f;
    n->colour.y = 1.0f;
    n->colour.z = 1.0f;
    n->colour.w = 1.0f;
    return n;
}


#define FLU_BAR(slot, anchor, pivot, size) \
    w->Raw<CFeBarSprite *>(slot)->Setup(&anchor, &pivot, &size, &g_feFade.m_panelWide, 0.0f, &g_feFade.m_panelWide)
#define FLU_ALLOC(n)                                                    \
    w->Raw<int>(0x58) = (n);                                            \
    for (int k = 0; k < w->Raw<int>(0x58); k++)                         \
        (&w->Raw<CFeSpriteDef *>(0x4C))[k] = g_feFade.m_texDict.Alloc(root, w->m_layer);

// FUNCTION: 0x000e9da0 ?Setup@CB3TabbedDisplayComponent@@QAE_NHHHHHH@Z
// Opens the list for `mode`: 0 = the records of a track (four rows: lap times, takedowns, drift, oncoming), 1 = the Crash
// records of a car, 2 = its Team Crush records (one row each), 3 = the trophies (four rows), 4 = the trophies after an
// event, with a second root and the first new target that is shown as met. `a`, `b` = the id of the track or car.
bool CB3TabbedDisplayComponent::Setup(int mode, int a, int b, int selected, int useHeap, int f)
{
    CONV_STACK_THIS();
    CONV_STACK_ASM(mode);
    CONV_EXPOSE(useHeap);
    m_active = true;
    m_0B = false;
    CVec4 colour = g_feFade.m_white;
    Raw<float>(0x100) = -1.0f;
    CGt2dFrame *parent = (CGt2dFrame *)g_feFade.m_texDict.m_textureId;
    CGt2dFrame *root = FeAddRootInline(&((CGt2dFrame *)g_feFade.m_texDict.m_textureId)->kids, parent);
    Raw<CGt2dFrame *>(0xD0) = root;
    colour.w = 0.0f;            // it starts invisible
    root->colour = colour;
    CGt2dFrame *second = Raw<CGt2dFrame *>(0xD0);
    if (useHeap) {
        unsigned short *text = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 0x60;
        Raw<unsigned short *>(0xCC) = text;
    }
    Raw<int>(0x10) = a;
    Raw<int>(0xC8) = mode;
    Raw<int>(0x14) = b;
    Raw<int>(0x108) = f;
    Raw<int>(0x104) = mode;
    Raw<int>(0x58) = 0;
    Raw<bool>(0x10C) = true;
    if (selected < 0)
        Raw<int>(0x64) = 0;
    else
        Raw<int>(0x64) = selected;
    float pitch = krTrackLabelDistance;
    const unsigned short *labels[6];
    switch (mode) {
    case 4:
        Raw<CGt2dFrame *>(0xD4) = Raw<CGt2dFrame *>(0xD0)->AddChild();
        second = Raw<CGt2dFrame *>(0xD4);
        Raw<float>(0x100) = 0.0f;
        Raw<char>(0x10D) = FindGoalSlot(&g_frontEndRequest, Raw<int>(0x64) * 5 - 1, Raw<int>(0x64), g_showAllAwards);
        // fall through
    case 3:
        Raw<int>(0x60) = 4;
        for (int i = 0; i < Raw<int>(0x60); i++) {
            CGt2dFrame *owner = Raw<int>(0x64) == i ? second : Raw<CGt2dFrame *>(0xD0);
            (&Raw<CFeSpriteDef *>(0x34))[i] = g_feFade.m_texDict.Alloc((int)owner, m_layer);
            (&Raw<CFeSpriteDef *>(0x68))[i] = g_feFade.m_texDict.Alloc((int)owner, m_layer + 1);   // the labels lie one layer up
            labels[i] = g_textBank->strings[kPlayText1[i]];
        }
        Raw<CGt2dFrame *>(0xD0)->pos = CVec2(0.0f, pitch * 0.5f);
        break;
    case 0:
        Raw<int>(0x60) = 4;
        for (int i = 0; i < Raw<int>(0x60); i++) {
            (&Raw<CFeSpriteDef *>(0x34))[i] = g_feFade.m_texDict.Alloc((int)Raw<CGt2dFrame *>(0xD0), m_layer);
            (&Raw<CFeSpriteDef *>(0x68))[i] = g_feFade.m_texDict.Alloc((int)Raw<CGt2dFrame *>(0xD0), m_layer + 1);
        }
        labels[0] = g_textBank->strings[0xA4C / 4];
        labels[1] = g_textBank->strings[0xA48 / 4];
        labels[2] = g_textBank->strings[0xA58 / 4];
        labels[3] = g_textBank->strings[0xA5C / 4];
        break;
    case 1:     // must stay a second copy of case 2
        Raw<int>(0x60) = 1;
        for (int i = 0; i < Raw<int>(0x60); i++) {
            (&Raw<CFeSpriteDef *>(0x34))[i] = g_feFade.m_texDict.Alloc((int)Raw<CGt2dFrame *>(0xD0), m_layer);
            (&Raw<CFeSpriteDef *>(0x68))[i] = g_feFade.m_texDict.Alloc((int)Raw<CGt2dFrame *>(0xD0), m_layer + 1);
        }
        labels[0] = g_textBank->strings[0x27AC / 4];
        break;
    case 2:
        Raw<int>(0x60) = 1;
        for (int i = 0; i < Raw<int>(0x60); i++) {
            (&Raw<CFeSpriteDef *>(0x34))[i] = g_feFade.m_texDict.Alloc((int)Raw<CGt2dFrame *>(0xD0), m_layer);
            (&Raw<CFeSpriteDef *>(0x68))[i] = g_feFade.m_texDict.Alloc((int)Raw<CGt2dFrame *>(0xD0), m_layer + 1);
        }
        labels[0] = g_textBank->strings[0x27AC / 4];
        break;
    }
    Raw<CFeSpriteDef *>(0x30) = g_feFade.m_texDict.Alloc((int)second, m_layer);
    for (int i = 0; i < Raw<int>(0x60); i++) {
        CVec2 pivot(0.5f, 0.5f);
        float y = (float)i * pitch + 136.0f;
        const CVec4 *colour = i == Raw<int>(0x64) ? &g_feFade.m_selected : &g_feFade.m_colour30;
        CVec2 anchor(krRowX, y);
        CFeSpriteDef *spr = (&Raw<CFeSpriteDef *>(0x68))[i];
        spr->SetupFontText(25.0f, g_graphicsManager.m_font, &anchor, &pivot, colour, labels[i], g_2dTextDraw[1]);
        *(CVec2 *)&spr->textScale = CVec2(2.0f / spr->size.x, 2.0f / spr->size.y);
    }
    Select(Raw<int>(0x64));
    return true;
}

// The three sprites of a row of the page on the right (+0x80, six rows). A target has an icon (its image context sits at
// +0x20) and its text in `bar`; `label` is only used by the tables.
struct SGoalBand { CFeSpriteDef *icon, *bar, *label; };

// Must stay a wrapper: a direct call from UpdateFrame changes the registers of FindSound (0x1C9E50).
static __forceinline void GoalPickCue()
{
    g_sfx.PlayTickBox();
}

// FUNCTION: 0x000ea220 ?UpdateFrame@CB3TabbedDisplayComponent@@UAEXH@Z
// Per-frame update; `arg` is really the frame time, a float. Phases 0-4 only fade the widget. In phase 5 the targets just
// met (mode 4) pulse one after the other: at the end of a pulse the target gets the icon of a met one, with a cue, and the
// next one is looked up. When none is left and all five are met, the whole trophy page pulses.
// The timer +0x100 must be read from memory at every use, and the angles must stay two statements.
void CB3TabbedDisplayComponent::UpdateFrame(int arg)
{
    CVec4 col = g_feFade.m_white;
    switch (g_feFade.m_phase) {
    case 0:
    case 1:
        col.w = 0.0f;
        break;
    case 2:
    case 3:
    case 4:
        col.w = g_feFade.m_progress;
        break;
    case 5: {
        if (0.0f > Raw<float>(0x100))
            break;
        float dt = *(float *)&arg;
        float old = Raw<float>(0x100);
        char sel = Raw<char>(0x10D);
        float f = 0.0f;
        Raw<float>(0x100) = Raw<float>(0x100) + dt;
        SGoalBand *bands = &Raw<SGoalBand>(0x80);
        if (sel >= 0) {
            int band = sel % 5;
            float lo = krTrackFadeDone;
            if (!(lo > Raw<float>(0x100))) {
                float hi = krHoldFinish;
                if (hi > Raw<float>(0x100)) {
                    float angle = (Raw<float>(0x100) - lo) * krInvWaitLength * 720.0f;
                    angle *= g_k3A1248;
                    f = (1.0f - Cos(angle)) * 0.5f;
                    ((CFeSpriteDef **)this)[band * 3 + 0x21]->colour.v = g_feFade.m_white.v;
                } else {
                    if (hi >= old)
                        GoalPickCue();
                    Raw<char>(0x10D) = FindGoalSlot(&g_frontEndRequest, Raw<char>(0x10D), Raw<int>(0x64), g_showAllAwards);
                    CFeImageCtx *img = (CFeImageCtx *)((char *)bands[band].icon + 0x20);
                    img->texture = g_medalTextures[3];
                    img->palette = 0;
                    ((CFeSpriteDef **)this)[band * 3 + 0x21]->colour.v = g_feFade.m_colour30.v;
                    char cur = Raw<char>(0x10D);
                    Raw<float>(0x100) = 0.0f;
                    if (cur >= Raw<int>(0x64) * 5 + 5 || cur < 0) {
                        Raw<char>(0x10D) = -1;
                        int i;
                        for (i = 0; i < 5; i++) {
                            if (!g_calculatedData.m_targetMet[Raw<int>(0x64) * 5 + i])
                                break;
                        }
                        if (i < 5 && !g_showAllAwards) {
                            Raw<float>(0x100) = -1.0f;
                        } else {
                            for (int k = 0; k < 5; k++)
                                bands[k].bar->colour.v = g_feFade.m_white.v;
                        }
                    }
                }
            }
            CFeSpriteDef *a = (&Raw<CFeSpriteDef *>(0xD8))[band];
            float sa = f * 0.25f + 1.0f;
            a->size = CVec2(sa, sa);
            CFeSpriteDef *b = (&Raw<CFeSpriteDef *>(0xEC))[band];
            float sb = f * 0.04f + 1.0f;
            b->size = CVec2(sb, sb);
        } else {
            float v;
            if (krInEnd > Raw<float>(0x100)) {
                float angle = Raw<float>(0x100) * krInvInSpan * 180.0f;
                angle *= g_k3A1248;
                v = (1.0f - Cos(angle)) * 0.5f;
            } else {
                float d = Raw<float>(0x100) - krInEnd;
                float period = krGlowTime;
                float r = d - (float)(int)(d / period) * period;
                float angle = r * krInversePulseLength * 720.0f;
                angle *= g_k3A1248;
                v = (Cos(angle) + 1.0f) * 0.25f + 0.5f;
            }
            float w = v * 0.04f;
            CGt2dFrame *node = Raw<CGt2dFrame *>(0xD4);
            CVec2 size(w + 1.0f, w + 1.0f);     // must be made before `pos` is set
            node->pos = CVec2(w * -320.0f, w * -240.0f);
            node = Raw<CGt2dFrame *>(0xD4);
            node->size = size;
        }
        break;
    }
    }
    Raw<CGt2dFrame *>(0xD0)->colour.v = col.v;
}

// Frees a node's children, then the node itself from its parent's list. The body of FreeChildren must be written out.
static __forceinline void FreeRootNodeInline(CGt2dFrame *node)
{
    for (CFeBlock *k = node->kids.used; k; k = k->next)
        ((CGt2dFrame *)(k + 1))->FreeChildren();
    CFeBlock *first = node->kids.used;
    if (first) {
        CFeBlock *last = first;
        while (last->next)
            last = last->next;
        last->next = node->kids.heap->freeList;
        if (last->next)
            last->next->prev = last;
        node->kids.heap->freeList = first;
        node->kids.used = 0;
    }
    CFeBlock *block = (CFeBlock *)node - 1;
    CFeBlockList *list = &node->parent->kids;
    if (block->next)
        block->next->prev = block->prev;
    if (block->prev) {
        block->prev->next = block->next;
        block->prev = 0;
    } else {
        list->used = block->next ? block->next : 0;     // ONLY-MATCHING: the test changes nothing
    }
    CFeBlock *head = list->heap->freeList;
    block->next = head;
    if (head)
        head->prev = block;
    list->heap->freeList = block;
}

// Vtable 0x3AB4A8 of CB3TableComponent (C_vt_003AB4A8.cpp): slot 0 is the shared empty function 0x249B0, slot 1 is
// DoRelease (0xED140) itself: one function under two names.
#ifdef B3_MVP
void CB3TableComponent::Release() { DoRelease(); }
#elif defined(B3_WHOLE_PROGRAM)
#pragma comment(linker, "/alternatename:?Release@CB3TableComponent@@UAEXXZ=?DoRelease@CB3TableComponent@@QAEXXZ")
#endif

// FUNCTION: 0x000ea640
// Slot 1: closes the list: frees all its sprites and nodes.
void CB3TabbedDisplayComponent::Release()
{
    m_active = false;
    for (int i = 0; i < Raw<int>(0x60); i++) {
        void **rows = &Raw<void *>(0x34);
        g_feFade.m_texDict.FreeInline(rows[i], m_layer);
        rows[i] = 0;
        if (i < Raw<int>(0x58) && (&Raw<void *>(0x4C))[i]) {
            g_feFade.m_texDict.Free(m_layer, (&Raw<void *>(0x4C))[i]);
            (&Raw<void *>(0x4C))[i] = 0;
        }
        if (i == 0 && Raw<void *>(0x54)) {
            g_feFade.m_texDict.Free(m_layer, Raw<void *>(0x54));
            Raw<void *>(0x54) = 0;
        }
        g_feFade.m_texDict.FreeInline((&Raw<void *>(0x68))[i], m_layer + 1);
        (&Raw<void *>(0x68))[i] = 0;
    }
    void **row = &Raw<void *>(0x80);
    for (int r = 6; r != 0; r--) {
        void **p = row;
        for (int c = 3; c != 0; c--) {
            if (*p) {
                g_feFade.m_texDict.FreeInline(*p, m_layer + 1);
                *p = 0;
            }
            p++;
        }
        row = p;
    }
    g_feFade.m_texDict.FreeInline(Raw<void *>(0x30), m_layer);
    Raw<void *>(0x30) = 0;
    if (Raw<void *>(0x5C)) {
        g_feFade.m_texDict.FreeInline(Raw<void *>(0x5C), m_layer + 1);
        Raw<void *>(0x5C) = 0;
    }
    FreeRootNodeInline(Raw<CGt2dFrame *>(0xD0));
    Raw<int>(0xD0) = 0;
    Raw<int>(0xD4) = 0;
    for (int k = 0; k < 5; k++) {
        (&Raw<int>(0xD8))[k] = 0;
        (&Raw<int>(0xEC))[k] = 0;
    }
}

// FUNCTION: 0x000ea950
// One row up, with the VERTICAL cue.
void CB3TabbedDisplayComponent::SelectPrev()
{
    int index = Raw<int>(0x64);
    if (index > 0) {
        Select(index - 1);
        if (!g_sfx.m_verticalStarted) {
            g_sfx.m_verticalStarted = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(g_sfx.m_channelA, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_channelB, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, false, 0.0f);
        }
    }
}

// FUNCTION: 0x000ea9b0
// One row down, with the VERTICAL cue.
void CB3TabbedDisplayComponent::SelectNext()
{
    int index = Raw<int>(0x64);
    if (index < Raw<int>(0x60) - 1) {
        Select(index + 1);
        if (!g_sfx.m_verticalStarted) {
            g_sfx.m_verticalStarted = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(g_sfx.m_channelA, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_channelB, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, false, 0.0f);
        }
    }
}

void FeDrawListBar(CFeSpriteDef *spr, void *ctx);   // 0x000F9850
void __stdcall DrawListConnectorLines(CB3TabbedDisplayComponent *w, int index);   // 0x000EC2E0

// Must stay a wrapper: a direct call from Select changes the registers of BuildPage (0xEAC60).
static __forceinline void CallFeListScroll(CB3TabbedDisplayComponent *w, int cur) { w->BuildPage(cur); }

// One bar sprite of the list: its selection flag (kept in invSize.x), box, colour and draw callback.
static __forceinline void SetListBar(CFeSpriteDef *spr, const CVec2 &anchor, const CVec2 &pivot, const CVec2 &size,
                                     const CVec4 &colour, int unselected)
{
    int *flag = (int *)&spr->invSize;
    *flag = unselected;
    spr->pos = anchor - pivot * size;
    spr->size = size;
    spr->colour = colour;
    spr->draw = FeDrawListBar;
}

// FUNCTION: 0x000eaa10
// Moves the cursor to row `index`: lays the bars out again (the selected one reaches to the panel on the right, the others
// are 256 wide), sets the panel and builds the page of the new row. Both calls of SetListBar must be written out in full.
void CB3TabbedDisplayComponent::Select(int index)
{
    CONV_STACK(index);
    if (index < 0)
        index = 0;
    else if (index >= Raw<int>(0x60))
        index = Raw<int>(0x60) - 1;
    Raw<CFeSpriteDef *>(0x68 + Raw<int>(0x64) * 4)->colour = g_feFade.m_colour30;
    float x = krTableBoxPosX;
    for (int i = 0; i < Raw<int>(0x60); i++) {
        if (i == index)
            SetListBar(Raw<CFeSpriteDef *>(0x34 + i * 4), CVec2(krRowMarginX, (float)i * krTrackLabelDistance + 120.0f),
                       CVec2(0.0f, 0.0f), CVec2(x - krRowMarginX, 32.0f), g_feFade.m_white, 0);
        else
            SetListBar(Raw<CFeSpriteDef *>(0x34 + i * 4), CVec2(krRowMarginX, (float)i * krTrackLabelDistance + 120.0f),
                       CVec2(0.0f, 0.0f), CVec2(kRowBarSize.x, 32.0f), g_feFade.m_white, 1);
    }
    // the panel: from the right end of the selected bar, at the top of the first row
    CVec2 size;
    if (Raw<int>(0x108) != 0) {
        size.x = kLapFrameDimensionsPixels.x;
        size.y = (float)(Raw<int>(0x60) - 1) * 18.0f + (float)Raw<int>(0x60) * 32.0f - 1.9f;
    } else {
        size = kLapFrameDimensionsPixels;             // must be one copy
    }
    CVec2 zero(0.0f, 0.0f);
    CVec2 anchor(x, 120.95f);
    ((CFeSpriteSetup *)Raw<CFeSpriteDef *>(0x30))->SetupPanelEx(&anchor, &zero, &size, 0x36, 1);
    Raw<int>(0x64) = index;
    Raw<CFeSpriteDef *>(0x68 + index * 4)->colour = g_feFade.m_selected;
    CallFeListScroll(this, Raw<int>(0x64));
    DrawListConnectorLines(this, index);
}
void __stdcall BuildRecordTable(int count, CB3TabbedDisplayComponent *w, int rows, const unsigned short *const *cellA, const unsigned short *const *cellB, const int *carIdx, const int *frames, const unsigned short *const *texts, const unsigned short *const *titles);
void __stdcall BuildTargetList(int page, CB3TabbedDisplayComponent *w, int count, const unsigned short *const *texts);

extern UTF16 g_defaultRecordName[5];            // 0x003C83D4 L"#@|^", the name of a record nobody holds
extern UTF16 g_feRowNames[5][9];                // 0x004688B8 "-" for the rows without a holder
extern const int g_modeTextIds3[20];            // 0x0039FB60 the texts of the targets, five per trophy
void __stdcall BuildRecordTable(int count, CB3TabbedDisplayComponent *w, int rows, const unsigned short *const *cellA,
                          const unsigned short *const *cellB, const int *carIdx, const int *frames,
                          const unsigned short *const *texts, const unsigned short *const *titles);

// A signed record score as text (minus sign, then the digits with thousands separators). Must be a function, not a macro.
static __forceinline void ListSigned(UTF16 *dst, int v)
{
    if (v < 0) {
        v = -v;                         // must stand before the sign is stored
        *dst++ = g_minusSign;
    }
    IntToWStr(dst, v, 1, g_thousandSep);
}
#define LS_SIGNED(dst, val) ListSigned((dst), (val))

// WStrCmp (0x1B3150), inline. It must stay a do-while loop.
static inline int WStrCmpInline(const UTF16 *a, const UTF16 *b)
{
    UTF16 c, d;
    do {
        c = *a;
        if (!c) {
            if (*b)
                return -1;
            return 0;
        }
        d = *b;
        if (!d)
            return 1;
        if (c < d)
            return -1;
        if (c > d)
            return 1;
        a++;
        b++;
    } while (c <= d);
    return 1;
}

// ONLY-MATCHING: WStrCpy with the source read through a reference; BuildPage uses it once.
static __forceinline void WStrCpyRef(UTF16 *dst, const UTF16 *src)
{
    const UTF16 *const &s = src;
    *dst = *s;
    while (*s != 0) {
        src++;
        dst++;
        *dst = *s;
    }
}

// Row k's 16-character text cell in the widget's buffer (+0xCC, which must be read again at every use).
static __forceinline UTF16 *ListCell(CB3TabbedDisplayComponent *w, int k)
{
    return (UTF16 *)(w->Raw<char *>(0xCC) + k * 0x20);
}

// The grey strip under the column titles of the list page (shared by the four pages).
static __forceinline void ListPanel(CB3TabbedDisplayComponent *w, CGt2dFrame *owner)
{
    CFeSpriteDef *spr = g_feFade.m_texDict.Alloc((int)owner, w->Raw<short>(8) + 1);
    CVec2 size(krUnderlineExtent, 2.0f);
    CVec2 pivot(0.0f, 0.5f);
    CVec2 anchor;                       // x and y must be set before and after the sprite is stored
    anchor.x = krFirstX - 5.0f;
    w->Raw<CFeSpriteDef *>(0x5C) = spr;
    anchor.y = 160.0f;
    SetupGradientRect(&g_feFade.m_panelB, spr, &anchor, &pivot, &size, &g_feFade.m_panelA, 0);
}

// FUNCTION: 0x000eac60 ?BuildPage@CB3TabbedDisplayComponent@@QAEXH@Z
// Builds the page on the right for row `cur`: frees the old sprites, then fills a table with the five best of the car's
// Crash records (mode 1), Team Crush records (2) or the track's records (0), or lists the five targets of the trophy (3, 4).
// The declaration order and sizes of the arrays must stay.
void CB3TabbedDisplayComponent::BuildPage(int cur)
{
    CGt2dFrame *owner = Raw<CGt2dFrame *>(0xD4) ? Raw<CGt2dFrame *>(0xD4) : Raw<CGt2dFrame *>(0xD0);
    void **row = &Raw<void *>(0x80);
    for (int r = 6; r != 0; r--) {
        void **p = row;
        for (int c = 3; c != 0; c--) {
            if (*p) {
                g_feFade.m_texDict.FreeInline(*p, m_layer + 1);
                *p = 0;
            }
            p++;
        }
        row = p;
    }
    if (Raw<void *>(0x5C)) {
        g_feFade.m_texDict.FreeInline(Raw<void *>(0x5C), m_layer + 1);
        Raw<void *>(0x5C) = 0;
    }
    const UTF16 *cellA[6];
    const UTF16 *cellB[6];
    int carIdx[5];
    const UTF16 *titles[3];
    int frames[5];
    const UTF16 *texts[6];
    switch (Raw<int>(0xC8)) {
    case 1: {
        int idx = FindCrashEventIndex(Raw<CgsID>(0x10));
        ListPanel(this, owner);
        titles[0] = g_textBank->strings[0x284];
        titles[2] = g_textBank->strings[0x286];
        titles[1] = g_textBank->strings[0x997];
        const SRecordRow *rows = ((const SRecords *)&g_progress)->events[idx].times.rows;
        for (int k = 0; k < 5; k++) {
            cellA[k] = rows[k].name;
            carIdx[k] = (unsigned char)rows[k].car;
            frames[k] = (unsigned char)rows[k].colour;
            if (WStrCmpInline(g_defaultRecordName, cellA[k]) == 0) {
                WStrCpyRef(ListCell(this, k), kNoMoneyText);
                WStrCpy(g_feRowNames[k], kNoRecordText);
                cellA[k] = g_feRowNames[k];
                frames[k] = -999;
            } else {
                cellA[k] = FeFitText((unsigned short (*)[9])this, k, 0, cellA[k]);
                LS_SIGNED(ListCell(this, k), rows[k].value);
            }
            cellB[k] = ListCell(this, k);
        }
        BuildRecordTable(3, this, 5, cellA, cellB, carIdx, frames, 0, titles);
        break;
    }
    case 2: {
        int idx = FindCrashEventIndex(Raw<CgsID>(0x10));
        ListPanel(this, owner);
        titles[0] = g_textBank->strings[0x1A4];
        titles[1] = g_textBank->strings[0x1A5];
        titles[2] = g_textBank->strings[0x997];
        const SResultRow *rows = ((const SRecords *)&g_progress)->events[idx].results.rows;
        for (int k = 0; k < 5; k++) {
            cellA[k] = rows[k].name;
            carIdx[k] = (int)(unsigned char)rows[k].car;
            frames[k] = (int)(unsigned char)rows[k].colour;
            if (WStrCmpInline(g_defaultRecordName, rows[k].name) == 0) {
                WStrCpy(ListCell(this, k), kNoMoneyText);
                WStrCpy(g_feRowNames[k], kNoRecordText);
                cellA[k] = g_feRowNames[k];
                cellB[k] = cellA[k];            // the game does not set frames[k] here (0xEB133)
            } else {
                cellA[k] = FeFitText((unsigned short (*)[9])this, k, 0, rows[k].name);
                LS_SIGNED(ListCell(this, k), rows[k].value);
                cellB[k] = rows[k].name2;     // must be stored first (0xEB18C)
                cellB[k] = FeFitText((unsigned short (*)[9])this, k, 1, cellB[k]);
            }
            texts[k] = ListCell(this, k);
        }
        BuildRecordTable(3, this, 5, cellA, cellB, carIdx, frames, texts, titles);
        break;
    }
    case 0: {
        int idx = FindTrackIndex(Raw<CgsID>(0x10));
        // Four record tables per track, picked by `cur` below.
        const SRecordTable *base = (const SRecordTable *)((char *)&g_progress + idx * 0x230);
#if defined(_M_IX86) && _MSC_VER < 1400
        const SRecordRow *rec;          // the game sets it in the four cases only (0xEB30F)
#else
        const SRecordRow *rec = base->rows;
#endif
        bool signedFmt = false;
        bool timeFmt = false;
        ListPanel(this, owner);
        titles[0] = g_textBank->strings[0x284];
        titles[2] = g_textBank->strings[0x286];
        switch (cur) {
        case 0:
            titles[1] = g_textBank->strings[0x285];
            timeFmt = true;
            rec = base[0].rows;
            break;
        case 1:
            rec = base[1].rows;
            titles[1] = g_textBank->strings[0x2A8];
            signedFmt = true;
            break;
        case 2:
            rec = base[2].rows;
            titles[1] = g_textBank->strings[0x2AA];
            break;
        case 3:
            rec = base[3].rows;
            titles[1] = g_textBank->strings[0x2AA];
            break;
        }
        for (int k = 0; k < 5; k++) {   // the record must be indexed by k
            const UTF16 *name = rec[k].name;
            cellA[k] = name;
            carIdx[k] = (unsigned char)rec[k].car;
            frames[k] = (unsigned char)rec[k].colour;
            if (signedFmt) {
                if (WStrCmp(g_defaultRecordName, name) == 0) {
                    WStrCpy(ListCell(this, k), kNoRecordText);
                    WStrCpy(g_feRowNames[k], kNoRecordText);
                    cellA[k] = g_feRowNames[k];
                    frames[k] = -999;
                } else {
                    cellA[k] = FeFitText((unsigned short (*)[9])this, k, 0, name);
                    LS_SIGNED(ListCell(this, k), rec[k].value);
                }
            } else {
                if (WStrCmp(g_defaultRecordName, name) == 0) {
                    if (timeFmt)
                        WStrCpy(ListCell(this, k), kNoTimeText);
                    else
                        WStrCpy(ListCell(this, k), kNoRecordText);
                    WStrCpy(g_feRowNames[k], kNoRecordText);
                    cellA[k] = g_feRowNames[k];
                    frames[k] = -999;
                } else {
                    cellA[k] = FeFitText((unsigned short (*)[9])this, k, 0, name);
                    if (timeFmt)
                        FormatTime(ListCell(this, k), *(const float *)&rec[k].value);
                    else
                        FormatDistance(ListCell(this, k), *(const float *)&rec[k].value);
                }
            }
            cellB[k] = ListCell(this, k);
        }
        BuildRecordTable(3, this, 5, cellA, cellB, carIdx, frames, 0, titles);
        break;
    }
    case 3:
    case 4: {
        const UTF16 *list[6];           // must have six entries, only five are used
        int first = cur * 5;
        for (int j = 0; j < 5; j++)
            list[j] = g_textBank->strings[g_modeTextIds3[first + j]];
        BuildTargetList(cur, this, 5, list);
        break;
    }
    }
}


template <class T> static inline T &WAt(void *p, int off) { return *(T *)((char *)p + off); }
extern "C" int __cdecl _stricmp(const char *a, const char *b);

// CFeTexDict::Alloc (0x1C6850), inline. ONLY-MATCHING: the result is kept apart from the block taken.
static __forceinline CFeSpriteDef *FeListAllocZ(int parent, int layer)
{
    CFeBlockList *list = &g_feFade.m_texDict.m_layers[layer].blocks;
    CFeBlock *block = list->heap->freeList;
    CFeBlock *res = 0;
    if (block) {
        list->heap->freeList = block->next;
        if (block->next)
            block->next->prev = 0;
        CFeBlock *used = list->used;
        if (!used) {
            block->next = 0;
        } else {
            block->next = used;
            used->prev = block;
        }
        list->used = block;
        res = block;
    }
    ((int *)res)[0x10] = parent;
    return (CFeSpriteDef *)(res + 1);
}

// The same, but it returns the block (0 when the heap is empty); the caller stores the parent.
static __forceinline CFeBlock *FeListTakeBlock(CFeBlockList *list)
{
    CFeBlock *block = list->heap->freeList;
    if (!block)
        return 0;
    list->heap->freeList = block->next;
    if (block->next)
        block->next->prev = 0;
    CFeBlock *used = list->used;
    if (!used) {
        block->next = 0;
    } else {
        block->next = used;
        used->prev = block;
    }
    list->used = block;
    return block;
}

// CFeSpriteDef::SetupFontText (0x1C1B20), inline.
static __forceinline void FeListText(CFeSpriteDef *spr, CFont *font, const CVec2 *anchor, const CVec2 *pivot,
                                     const CVec4 *colour, const unsigned short *text, PFN_FeSpriteDraw draw,
                                     float height)
{
    float w = HudFontTextWidth(font, text);
    int *slot = (int *)&spr->invSize;   // font, text and 1 / width must all go through one pointer
    slot[0] = (int)font;
    slot[1] = (int)text;
    float sw = w * height;
    ((float *)slot)[2] = 1.0f / w;
    CVec2 sz(sw, height);
    CVec2 off(*pivot * CVec2(sw, height));
    spr->pos = *anchor - off;
    spr->size = sz;
    spr->colour = *colour;
    spr->draw = draw;
}

// FeListText at the column X and the row's y. X must be a template argument, not a parameter.
template <const float &X>
static __forceinline void FeListTextAt(CFeSpriteDef *spr, CFont *font, const CVec2 *row,
                                       const CVec2 *pivot, const CVec4 *colour, const unsigned short *text,
                                       PFN_FeSpriteDraw draw, float height)
{
    float w = HudFontTextWidth(font, text);
    int *slot = (int *)&spr->invSize;   // as in FeListText
    slot[0] = (int)font;
    slot[1] = (int)text;
    CVec2 sz(w * height, height);
    ((float *)slot)[2] = 1.0f / w;
    CVec2 off(*pivot * sz);
    CVec2 *pos = &spr->pos;         // must go through a pointer
    *pos = CVec2(X, row->y) - off;
    spr->size = sz;
    spr->colour = *colour;
    spr->draw = draw;
}

// CTexDict::Find (0x2DDF0), inline.
static __forceinline CTexture *FeListFindTexture(CTexDict *dict, const char *name)
{
    for (int i = 0; i < dict->count; i++) {
        CTexture *t = dict->entries[i].tex;
        if (_stricmp(t->name, name) == 0)
            return t;
    }
    return 0;
}

// CFeSprite::SetImage (0x1C19A0), inline.
static __forceinline void FeListImage(CFeSpriteDef *spr, const CVec2 *pos, const CVec2 *pivot, const CVec2 *size,
                                      const CVec4 *colour, CTexture *texture, const CVec2 *uv0, const CVec2 *uv1,
                                      int flags)
{
    CVec2 *uv = (CVec2 *)&spr->invSize; // both corners, the texture (+0x30) and the frame (+0x34)
    ((int *)uv)[4] = (int)texture;      // must go through this one pointer
    ((int *)uv)[5] = flags;
    uv[0] = *uv0;
    uv[1] = *uv1;
    CVec2 off = *size * *pivot;
    spr->pos = *pos - off;
    spr->size = *size;
    spr->colour = *colour;
    spr->draw = (PFN_FeSpriteDraw)Draw2DImage;
}

// FUNCTION: 0x000eb5e0
// Builds the rows of the 3-column list page `w` (the caller is BuildPage 0xEAC60): `count` header
// texts, then `rows` rows of two text cells and a third cell that is either a text (texts != 0) or a
// car icon (car ids in carIdx, frame numbers in frames, -999 = the plain icon).
void __stdcall BuildRecordTable(int count, CB3TabbedDisplayComponent *w, int rows, const unsigned short *const *cellA,
                          const unsigned short *const *cellB, const int *carIdx, const int *frames,
                          const unsigned short *const *texts, const unsigned short *const *titles)
{
    int j;
    float y0 = g_k3A1A00 + krCellY;
    float colX[3];
    colX[0] = krFirstX;
    colX[1] = krSecondX;
    colX[2] = krThirdColumnLeftXInPixels;
    CGt2dFrame *owner = WAt<CGt2dFrame *>(w, 0xD4) ? WAt<CGt2dFrame *>(w, 0xD4) : WAt<CGt2dFrame *>(w, 0xD0);
    for (int i = 0; i < count; i++) {
        CFeSpriteDef *spr = g_feFade.m_texDict.Alloc((int)owner, WAt<short>(w, 8) + 1);
        WAt<CFeSpriteDef *>(w, 0x80 + i * 4) = spr;
        CVec2 pivot(0.0f, 0.0f);
        CVec2 anchor(colX[i], y0);
        spr->SetupFontText(25.0f, g_graphicsManager.m_fontSmall, &anchor, &pivot, &g_feFade.m_colour30, titles[i], (PFN_FeSpriteDraw)Draw2DTextB);
    }
    float y1 = krRowTableHeight + g_k3A1A00;
    float pitch = krLapGoalSizeY;
    for (j = 1; j <= rows; j++) {
        CFeSpriteDef *spr = FeListAllocZ((int)owner, WAt<short>(w, 8) + 1);
        WAt<CFeSpriteDef *>(w, 0x8C + (j - 1) * 12) = spr;
        CVec2 row(0.0f, (float)(j - 1) * pitch + y1);
        CVec2 piv(0.0f, 0.0f);
        FeListTextAt<krFirstX>(spr, g_graphicsManager.m_fontSmall, &row, &piv, &g_feFade.m_selected, cellA[j - 1],
                     (PFN_FeSpriteDraw)Draw2DTextB, 20.0f);
    }
    for (j = 1; j <= rows; j++) {
        CFeSpriteDef *spr = FeListAllocZ((int)owner, WAt<short>(w, 8) + 1);
        WAt<CFeSpriteDef *>(w, 0x90 + (j - 1) * 12) = spr;
        CVec2 row(0.0f, (float)(j - 1) * pitch + y1);
        CVec2 piv(0.0f, 0.0f);
        FeListTextAt<krSecondX>(spr, g_graphicsManager.m_fontSmall, &row, &piv, &g_feFade.m_selected, cellB[j - 1],
                     (PFN_FeSpriteDraw)Draw2DTextB, 20.0f);
    }
    if (!texts)
        y1 += kTableIconSize.y * 0.5f;
    for (j = 1; j <= rows; j++) {
        CFeBlock *block = FeListTakeBlock(&g_feFade.m_texDict.m_layers[WAt<short>(w, 8) + 1].blocks);
        CFeSpriteDef *spr = (CFeSpriteDef *)(block + 1);
        WAt<CGt2dFrame *>(spr, 0x38) = owner;
        WAt<CFeSpriteDef *>(w, 0x94 + (j - 1) * 12) = spr;
        if (texts) {
            // ONLY-MATCHING: the pitch is read from memory here (0xEBABB)
            CVec2 at(colX[2], (float)(j - 1) * *(MATCH_VOLATILE float *)&pitch + y1);
            CVec2 piv(0.0f, 0.0f);
            FeListText(WAt<CFeSpriteDef *>(w, 0x94 + (j - 1) * 12), g_graphicsManager.m_fontSmall, &at, &piv, &g_feFade.m_selected,
                       texts[j - 1], (PFN_FeSpriteDraw)Draw2DTextB, 20.0f);
            continue;
        }
        int car = carIdx[j - 1];
        CgsID id = (car != -1 && car < 0x43) ? g_carIds[car] : 0x5B55839B95EB4000ui64;
        char name[16];
        CgsIDToString(id, name);
        for (char *p = name + 11; *p == ' ' && p >= name; p--)
            *p = 0;
        CTexture *tex = FeListFindTexture(g_feTextures, name);
        if (!tex)
            tex = FeListFindTexture(g_feTextures, "COMPCAR1");
        CVec4 colour;
        int frame;
        if (frames[j - 1] == -999) {
            colour = kTableIconColour;
            frame = 0;
        } else {
            unsigned char nframes = *(unsigned char *)((char *)tex + 0x69);
            colour = g_feFade.m_white;
            frame = nframes > 1 ? frames[j - 1] % nframes : 0;
        }
        CVec2 uv0(0.0f, 0.0f);
        CVec2 uv1(1.0f, 1.0f);
        CVec2 at(colX[2] - 10.0f, (float)(j - 1) * pitch + y1);
        CVec2 piv(0.0f, 0.5f);
        FeListImage(WAt<CFeSpriteDef *>(w, 0x94 + (j - 1) * 12), &at, &piv, &kTableIconSize, &colour, tex,
                    &uv0, &uv1, frame);
    }
}

// CFeSprite::SetImage (0x1C19A0) with frame 0, inline.
static __forceinline void SetGoalImage(CFeSpriteDef *spr, const CVec2 &anchor, const CVec2 &pivot, const CVec2 &size,
                                       const CVec4 &colour, CTexture *texture, const CVec2 &uv0, const CVec2 &uv1)
{
    WAt<CTexture *>(spr, 0x30) = texture;
    WAt<CVec2>(spr, 0x20) = uv0;
    WAt<CVec2>(spr, 0x28) = uv1;
    WAt<int>(spr, 0x34) = 0;
    spr->pos = anchor - size * pivot;
    spr->size = size;
    spr->colour = colour;
    spr->draw = (PFN_FeSpriteDraw)Draw2DImage;
}

// FUNCTION: 0x000ebe20 ?BuildTargetList@@YGXHPAVCB3TabbedDisplayComponent@@HPBQBG@Z
// Builds the target list of trophy `page` (five targets each): per row an icon that says whether the target is met, and
// its text. In mode 4 (a second root) a target just met still gets the icon of an open one, and each sprite hangs on a
// node of its own, so that UpdateFrame can make it pulse.
// The locals inside the loop must stay there.
void __stdcall BuildTargetList(int page, CB3TabbedDisplayComponent *w, int count, const unsigned short *const *texts)
{
    CGt2dFrame *owner = WAt<CGt2dFrame *>(w, 0xD4) ? WAt<CGt2dFrame *>(w, 0xD4) : WAt<CGt2dFrame *>(w, 0xD0);
    float x0 = krCellY + 120.0f;
    CONV_EXPOSE(owner);                 // ONLY-MATCHING, with the copy `parent` below
    for (int i = 0; i < count; i++) {
        float left = krListIconMarginXPixels;
        CVec2 uv1(1.0f, 1.0f);
        CVec2 uv0(0.0f, 0.0f);
        CVec2 pivot(0.0f, 0.0f);
        CVec2 anchor;
        anchor.x = krGoalNameEdgeX;
        int goal = i + page * 5;
        int arrow = g_calculatedData.m_targetMet[goal] ? 0x11 : 10;
        if (WAt<CGt2dFrame *>(w, 0xD4)) {
            signed char slot = FindGoalSlot(&g_frontEndRequest, goal - 1, WAt<int>(w, 0x64), g_showAllAwards);
            if (slot == goal)
                arrow = 10;
        }
        int parent = (int)owner;
        CFeSpriteDef *a = g_feFade.m_texDict.Alloc(parent, WAt<short>(w, 8) + 1);
        WAt<CFeSpriteDef *>(w, 0x80 + i * 12) = a;
        float y = (float)i * krLapGoalSizeY + x0;
        SetGoalImage(a, CVec2(left, y + 3.0f), pivot, kGoalIconSize, g_feFade.m_white,
                     g_feArrowTexture[arrow], uv0, uv1);
        CFeSpriteDef *b = g_feFade.m_texDict.Alloc(parent, WAt<short>(w, 8) + 1);
        WAt<CFeSpriteDef *>(w, 0x84 + i * 12) = b;
        anchor.y = y;
        b->SetupFontText(20.0f, g_graphicsManager.m_fontSmall, &anchor, &pivot, &g_feFade.m_colour30, texts[i], (PFN_FeSpriteDraw)Draw2DTextB);
        // ONLY-MATCHING: equal arms, so that `b` is still used here
        CB3TabbedDisplayComponent *row = *(CB3TabbedDisplayComponent *MATCH_VOLATILE *)&w;
        CGt2dFrame *second = (int)b > (int)row ? WAt<CGt2dFrame *>(row, 0xD4) : WAt<CGt2dFrame *>(row, 0xD4);
        if (second) {
            WAt<CGt2dFrame *>(w, 0xD8 + i * 4) = FeAddChildInline(second);
            WAt<CGt2dFrame *>(w, 0xEC + i * 4) = FeAddChildInline(WAt<CGt2dFrame *>(row, 0xD4));
            CVec2 off = WAt<CFeSpriteDef *>(w, 0x80 + i * 12)->size * CVec2(0.5f, 0.5f);
            WAt<CGt2dFrame *>(w, 0xD8 + i * 4)->pos = WAt<CFeSpriteDef *>(w, 0x80 + i * 12)->pos + off;
            WAt<CGt2dFrame *>(WAt<CFeSpriteDef *>(w, 0x80 + i * 12), 0x38) = WAt<CGt2dFrame *>(w, 0xD8 + i * 4);
            WAt<CFeSpriteDef *>(w, 0x80 + i * 12)->pos = CVec2(0.0f, 0.0f) - off;
            off = WAt<CFeSpriteDef *>(w, 0x84 + i * 12)->size * CVec2(0.0f, 0.5f);
            WAt<CGt2dFrame *>(w, 0xEC + i * 4)->pos = WAt<CFeSpriteDef *>(w, 0x84 + i * 12)->pos + off;
            WAt<CGt2dFrame *>(WAt<CFeSpriteDef *>(w, 0x84 + i * 12), 0x38) = WAt<CGt2dFrame *>(w, 0xEC + i * 4);
            WAt<CFeSpriteDef *>(w, 0x84 + i * 12)->pos = CVec2(0.0f, 0.0f) - off;
        }
    }
}
// The bar from the first row (+0x34) down to the row at +sel, on the panel's left edge.
#define FLU_LEFT(sel, height)                                                                       \
    {                                                                                               \
        CFeBarSprite *b_ = w->Raw<CFeBarSprite *>(0x34);                                            \
        CFeBarSprite *s_ = w->Raw<CFeBarSprite *>(sel);                                             \
        CFeBarSprite *a_ = w->Raw<CFeBarSprite *>(0x30);                                            \
        FLU_BAR(0x4C, CVec2(a_->pos.x, b_->pos.y), CVec2(0.5f, 0.0f), CVec2(1.9f, height));         \
    }
// The bar from the bottom of the row at +sel to the bottom of the panel. `bottom_` must be added up in two steps.
#define FLU_SIDE(slot, sel)                                                                         \
    {                                                                                               \
        CFeBarSprite *a_ = w->Raw<CFeBarSprite *>(0x30);                                            \
        CFeBarSprite *s_ = w->Raw<CFeBarSprite *>(sel);                                             \
        float bottom_ = s_->size.y;                                                                 \
        bottom_ += s_->pos.y;                                                                       \
        FLU_BAR(slot, CVec2(a_->pos.x, (s_->size.y + s_->pos.y) - 1.9f), CVec2(0.5f, 0.0f),         \
                CVec2(1.9f, a_->size.y + a_->pos.y - bottom_ + 0.95f));                             \
    }
// The bar from the row at +sel across to the panel's right edge.
#define FLU_RIGHT(sel)                                                                              \
    {                                                                                               \
        CFeBarSprite *a_ = w->Raw<CFeBarSprite *>(0x30);                                            \
        CFeBarSprite *s_ = w->Raw<CFeBarSprite *>(sel);                                             \
        FLU_BAR(0x54, CVec2(s_->pos.x + 38.0f, s_->pos.y), CVec2(0.0f, 0.0f),                       \
                CVec2((a_->size.x + a_->pos.x + 0.95f) - (s_->pos.x + 38.0f), 1.9f));               \
    }

// FUNCTION: 0x000ec2e0 ?DrawListConnectorLines@@YGXPAVCB3TabbedDisplayComponent@@H@Z
// Draws the thin lines again that join the selected row `index` to the panel on the right: along the panel's left edge
// above and below the row, and across to the panel's right edge.
void __stdcall DrawListConnectorLines(CB3TabbedDisplayComponent *w, int index)
{
    int root2 = w->Raw<int>(0xD4);
    int root = root2 ? root2 : w->Raw<int>(0xD0);
    for (int i = 0; i < w->Raw<int>(0x58); i++) {
        CFeSpriteDef **slot = &(&w->Raw<CFeSpriteDef *>(0x4C))[i];
        if (*slot) {
            g_feFade.m_texDict.FreeInline(*slot, w->m_layer);
            *slot = 0;
        }
    }
    if (w->Raw<CFeSpriteDef *>(0x54)) {
        g_feFade.m_texDict.FreeInline(w->Raw<CFeSpriteDef *>(0x54), w->m_layer);
        w->Raw<CFeSpriteDef *>(0x54) = 0;
    }
    switch (w->Raw<int>(0x104)) {
    case 0:
    case 3:
    case 4:
        if (index == 0) {
            FLU_ALLOC(1);
            FLU_SIDE(0x4C, 0x34);
            w->Raw<CFeSpriteDef *>(0x54) = g_feFade.m_texDict.Alloc(root, w->m_layer);
            FLU_RIGHT(0x34);
        } else if (index == 1 || index == 2) {
            FLU_ALLOC(2);
            FLU_LEFT(0x34 + index * 4, s_->pos.y + 1.9f - b_->pos.y);
            FLU_SIDE(0x50, 0x34 + index * 4);
        } else if (index == 3) {
            if (w->Raw<int>(0x108) == 0) {
                FLU_ALLOC(2);
                FLU_LEFT(0x40, s_->pos.y - b_->pos.y + 1.9f);
                FLU_SIDE(0x50, 0x40);
            } else {
                FLU_ALLOC(1);
                FLU_LEFT(0x40, s_->pos.y - b_->pos.y + 1.9f);
                w->Raw<CFeSpriteDef *>(0x54) = g_feFade.m_texDict.Alloc(root, w->m_layer);
                CFeBarSprite *a_ = w->Raw<CFeBarSprite *>(0x30);
                CFeBarSprite *s_ = w->Raw<CFeBarSprite *>(0x40);
                FLU_BAR(0x54, CVec2(s_->pos.x + 38.0f, s_->size.y + s_->pos.y), CVec2(0.0f, 1.0f),
                        CVec2((a_->size.x + a_->pos.x - 16.0f) - (s_->pos.x + 38.0f), 1.9f));
            }
        }
        break;
    case 1:
    case 2:
        w->Raw<int>(0x58) = 1;
        w->Raw<CFeSpriteDef *>(0x4C) = g_feFade.m_texDict.Alloc(root, w->m_layer);
        FLU_SIDE(0x4C, 0x34 + index * 4);
        w->Raw<CFeSpriteDef *>(0x54) = g_feFade.m_texDict.Alloc(root, w->m_layer);
        FLU_RIGHT(0x34 + index * 4);
        break;
    }
}
#undef FLU_SIDE
#undef FLU_ALLOC
#undef FLU_BAR

// FUNCTION: 0x000ec920 ?FeFitText@@YGPBGPAY08GHHPBG@Z
// Copies a player's name into a 9-character table slot; cuts it with an ellipsis (U+2026) when wider than its column.
// `width` must be one variable for the whole function.
const unsigned short * __stdcall FeFitText(unsigned short (*table)[9], int row, int narrow, const unsigned short *text)
{
    CONV_STACK(text);
    unsigned short *slot = table[row * 2 + narrow + 15];
    WStrCpy(slot, text);
    float width = HudFontTextWidth(g_graphicsManager.m_font, slot) * 20.0f;
    float limit = krTrackBoxWidth;
    if (narrow)
        limit = krVehicleNameExtentPixels;
    if (width > limit) {
        float dots = HudFontTextWidth(g_graphicsManager.m_font, kEllipsisText) * 20.0f;
        int n = 0;
        while (slot[n])
            n++;
        width = HudFontTextWidth(g_graphicsManager.m_font, slot) * 20.0f;
        while (n > 0 && dots + width > limit) {
            n--;
            slot[n] = 0;
            width = HudFontTextWidth(g_graphicsManager.m_font, slot) * 20.0f;
        }
        WStrCat(slot, kEllipsisText);
        return slot;
    }
    return text;
}

extern int  g_feArrowsEnabled;                // 0x004A1D70 arrows wanted (the `a` of the last PrepareRowBackgrounds)

#include "core/startvalue.h"
#include "core/vec2init.h"
#include "core/vec4init.h"
UTF16 g_feRowNames[5][9];                                // 0x004688B8
int g_feArrowsEnabled = 0;                               // 0x004A1D70
