// CB3TabbedDisplayComponent (g_widgetMgr+0x5B58): the list of record or trophy categories on the left of the screen, and the page of
// the chosen one on the right: the five best of a track or crash junction, or the five takedown targets of a trophy.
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
#include "frontend/barsprites.h"
#include "audio/sfxplayer.h"
#include "core/conv.h"
#include "frontend/raceresults.h"      // g_frontEndRequest, NextNewTarget
#include "frontend/fetextpos.h"
#include "frontend/fedraw.h"
#include "frontend/fesprite.h"
#include "frontend/scrollbar.h"
#include "track/texdict.h"
#include "cg1/cgsid.h"
#include "vehicle/collisionhull.h"      // Vec4Min
#include "frontend/fetitle.h"           // g_medalTextures
#include "frontend/screenmgr.h"         // g_frontEndShared.m_phase
#include "gamemodes/racestats.h"
#include "profile/calculateddata.h"
#include "camera/cartables.h"           // g_carIds
#include "frontend/fetext.h"            // FormatTime, FormatDistance
#include "assets/progressiondata.h"     // FindCrashEventIndex
#include "assets/events.h"              // FindTrackIndex
#include "game/savegame.h"              // g_progress
#include "profile/records.h"            // SRecords (BuildPage's record tables)
#include "core/rdataconst.h"
#include "render/graphicsmgr.h"
#include "core/vec2init.h"
#include "core/vec4init.h"

// The file's own constants, in the game's order. The names of the derived ones must stay: they decide the order in memory.
// Several do not say what the constant is used for; then the comment beside it does.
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
const float krFirstColumnShare      = 0.4f;                               // width of the first column (the player's name), of the table's
const float krSecondColumnShare    = 0.4f;                               // and of the second (time, takedowns, money, or the partner)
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
const float krCategoryPitch = krHeadingTextSize * 2.0f;            // 0x00571AEC 50: from one row at the left to the next, in all lists
const float krHeadingY = krTableIndent * 3.0f;                          // 0x00571AAC 45
const float krRowTableHeight = krScrollBarWidth * 3.0f;                 // 0x00571AD0 48: from the top of the panel to the first row of a table
const float krPageRowPitch = krRowHeight;                               // 0x00571BA4 32: from one row on the right to the next, records or targets
const float krRowFarX = krRowMarginX + kSelectedRowSize.x;              // 0x00571AE8 286
// The order of the terms in the sums below must stay.
const float krRowX = (krRowMarginX + krRowFarX) * 0.5f;                 // 0x00571AFC 158
const float krTableBoxPosX = krRowMarginX + kSelectedRowSize.x + krScrollBarWidth; // 0x00571AD4 302
const float krBoxWidth = krMenuPageRightEdge - krTableBoxPosX;          // 0x00571B74 308
const float krBoxRise = krRowWidth - krIconGap * 3.0f;                  // 0x00571B10 232
const CVec2 kPagePanelSize(krBoxWidth, krBoxRise);           // 0x00571BD0 308 232: of the panel on the right, in all lists
const float krCellY = krTableIndent * 0.5f;                             // 0x00571B2C 7.5
const float krTextAreaExtentX = krBoxWidth - krTableIndent * 2.0f;      // 0x00571BE8 278
extern const float krFirstX = krTableBoxPosX + krTableIndent;           // 0x00571AA8 317
const CVec2 kTableIconSize(64.0f, 32.0f);                               // 0x004084C0
const float krFirstTableColumnWidth = krTextAreaExtentX * krFirstColumnShare;     // 0x00571BC8 111.2: width of the first column
extern const float krSecondX = krFirstX + krFirstTableColumnWidth;            // 0x00571B94 428.2
const float krSecondTableColumnWidth = krTextAreaExtentX * krSecondColumnShare; // 0x00571B6C 111.2: width of the second column
const float krThirdColumnLeftXInPixels = krSecondX + krSecondTableColumnWidth; // 0x00571B64 539.4
const float krTableThirdExtent = krTextAreaExtentX * (1.0f - krFirstColumnShare - krSecondColumnShare); // 0x00571B9C 55.6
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
// The times of UpdateFrame, in seconds. A target that was just met waits 0.3, then pulses for 1.2 (the first of each pair below);
// the whole page grows for 0.3, then swells and shrinks twice in every 1.2 (the second).
const float krTargetPulseWait = krGoalIconShare * 3.0f;                       // 0x00571B3C 0.3: the wait before a target pulses
const float krTargetPulseTime = krFirstColumnShare * 3.0f;                       // 0x00571AE0 1.2: how long it pulses
const float krPageGrowTime = krGoalIconShare * 3.0f;                   // 0x00571B98 0.3: the page's first growth
const float krPagePulsePeriod = krFirstColumnShare * 3.0f;                       // 0x00571B60 1.2: its period (two pulses)
const float krInvFadeTime = 1.0f / krTargetPulseWait;                         // 0x00571B38 3.33333, not used
const float krInvWaitLength = 1.0f / krTargetPulseTime;                        // 0x00571B00 0.833333
const float krInvInSpan = 1.0f / krPageGrowTime;                       // 0x00571B20 3.33333
const float krInversePulseLength = 1.0f / krPagePulsePeriod;                   // 0x00571BAC 0.833333
const float krTargetPulseStart = krTargetPulseWait;                              // 0x00571B78 0.3: a target's pulse begins
const float krTargetPulseEnd = krTargetPulseStart + krTargetPulseTime;               // 0x00571B7C 1.5: a target's pulse ends
const float krPageGrowEnd = krPageGrowTime;                                  // 0x00571ADC 0.3: the page's first growth ends
const float krPulseEnd = krPageGrowEnd + krPagePulsePeriod;                         // 0x00571B48 1.5, not used

// Never called: it only keeps constants in the file that the game's file has too. Several of them stand as plain
// numbers in the code below and must stay so.
inline float UnplacedConstants319(float r) { return r * krPixelsPerTexel + r * krLineWidth + r * krBranchIndent + r * krRowBarsTop + r * krRowSpacing + r * krRowBarHeight + r * krCellTextSize + r * krSmallIconSize + r * krIconDrop + r * krStripIndent + r * krScrollVolume + r * krScrollEndVolume + r * krSelectedPulseWidth + r * krSelectedPulseHeight + r * krSelectedPulseDepth + r * krPulseHalf + r * krPulsePeriod + r * krCentred + r * krStripHeight + r * krNoFade + r * krPopupWidth; }


// FUNCTION: 0x000e9d20
void CB3TabbedDisplayComponent::Init()
{
    Register(2);
    m_numRows = 0;
    m_cellTexts = 0;
    m_root = 0;
    m_trophyRoot = 0;
    m_iconNodes[0] = 0;
    m_textNodes[0] = 0;
    m_iconNodes[1] = 0;
    m_textNodes[1] = 0;
    m_iconNodes[2] = 0;
    m_textNodes[2] = 0;
    m_iconNodes[3] = 0;
    m_textNodes[3] = 0;
    m_iconNodes[4] = 0;
    m_textNodes[4] = 0;
    m_numSideLines = 0;
}

extern bool  g_showAllAwards;               // 0x004A1D44
extern const int g_goalGroupTextIds[];          // 0x0039FB50 text ids "EASY TAKEDOWNS", ADVANCED, EXPERT, CHAMPION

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


#define FLU_BAR(line, anchor, pivot, size) \
    ((CFeBarSprite *)w->line)->Setup(&anchor, &pivot, &size, &g_frontEndShared.m_panelWide, 0.0f, &g_frontEndShared.m_panelWide)
#define FLU_ALLOC(n)                                                    \
    w->m_numSideLines = (n);                                            \
    for (int k = 0; k < w->m_numSideLines; k++)                         \
        w->m_sideLines[k] = g_frontEndShared.m_spritePool.Alloc(root, w->m_layer);

// FUNCTION: 0x000e9da0 ?Setup@CB3TabbedDisplayComponent@@QAE_NHHHHHH@Z
// Opens the list for `mode` (LIST_): the records of a track and the trophies have four rows, the records of a crash
// junction one. LIST_NEW_TROPHIES has a second root, which pulses, and begins with the first of the targets just met. `idLow`, `idHigh` = the
// two halves of the id of the track or crash event.
bool CB3TabbedDisplayComponent::Setup(int mode, int idLow, int idHigh, int selected, int useHeap, int fitPanel)
{
    CONV_STACK_THIS();
    CONV_STACK_ASM(mode);
    CONV_EXPOSE(useHeap);
    m_active = true;
    m_0B = false;
    CVec4 colour = g_frontEndShared.m_white;
    m_pulseTime = -1.0f;
    CGt2dFrame *parent = (CGt2dFrame *)g_frontEndShared.m_spritePool.m_rootNode;
    CGt2dFrame *root = FeAddRootInline(&((CGt2dFrame *)g_frontEndShared.m_spritePool.m_rootNode)->kids, parent);
    m_root = root;
    colour.w = 0.0f;            // it starts invisible
    root->colour = colour;
    CGt2dFrame *second = m_root;
    if (useHeap) {
        unsigned short *text = g_frontEndShared.m_strings.m_next;
        g_frontEndShared.m_strings.m_next += 0x60;
        m_cellTexts = (unsigned short (*)[16])text;
    }
    m_id[0] = idLow;
    m_mode = mode;
    m_id[1] = idHigh;
    m_fitPanel = fitPanel;
    m_lineMode = mode;
    m_numSideLines = 0;
    m_10C = true;
    if (selected < 0)
        m_selected = 0;
    else
        m_selected = selected;
    float pitch = krCategoryPitch;
    const unsigned short *labels[6];
    // the bars and labels of the rows at the left
    switch (mode) {
    case LIST_NEW_TROPHIES:
        m_trophyRoot = m_root->AddChild();
        second = m_trophyRoot;
        m_pulseTime = 0.0f;
        m_newTarget = NextNewTarget(&g_frontEndRequest, m_selected * 5 - 1, m_selected, g_showAllAwards);
        // fall through
    case LIST_TROPHIES:
        m_numRows = 4;
        for (int i = 0; i < m_numRows; i++) {
            CGt2dFrame *owner = m_selected == i ? second : m_root;
            m_bars[i] = g_frontEndShared.m_spritePool.Alloc((int)owner, m_layer);
            m_labels[i] = g_frontEndShared.m_spritePool.Alloc((int)owner, m_layer + 1);   // the labels lie one layer up
            labels[i] = g_textBank->strings[g_goalGroupTextIds[i]];
        }
        m_root->pos = CVec2(0.0f, pitch * 0.5f);
        break;
    case LIST_TRACK_RECORDS:
        m_numRows = 4;
        for (int i = 0; i < m_numRows; i++) {
            m_bars[i] = g_frontEndShared.m_spritePool.Alloc((int)m_root, m_layer);
            m_labels[i] = g_frontEndShared.m_spritePool.Alloc((int)m_root, m_layer + 1);
        }
        labels[0] = g_textBank->strings[TEXT_TOP_LAP_TIMES];
        labels[1] = g_textBank->strings[TEXT_TOP_TAKEDOWNS];
        labels[2] = g_textBank->strings[TEXT_RECORD_LONGEST_DRIFT];
        labels[3] = g_textBank->strings[TEXT_RECORD_LONGEST_ONCOMING];
        break;
    case LIST_CRASH_RECORDS:    // must stay a second copy of the next case
        m_numRows = 1;
        for (int i = 0; i < m_numRows; i++) {
            m_bars[i] = g_frontEndShared.m_spritePool.Alloc((int)m_root, m_layer);
            m_labels[i] = g_frontEndShared.m_spritePool.Alloc((int)m_root, m_layer + 1);
        }
        labels[0] = g_textBank->strings[TEXT_CRASH_DOLLARS];
        break;
    case LIST_TEAM_RECORDS:
        m_numRows = 1;
        for (int i = 0; i < m_numRows; i++) {
            m_bars[i] = g_frontEndShared.m_spritePool.Alloc((int)m_root, m_layer);
            m_labels[i] = g_frontEndShared.m_spritePool.Alloc((int)m_root, m_layer + 1);
        }
        labels[0] = g_textBank->strings[TEXT_CRASH_DOLLARS];
        break;
    }
    // the panel at the right, the names of the rows, and the page of the selected one
    m_panel = g_frontEndShared.m_spritePool.Alloc((int)second, m_layer);
    for (int i = 0; i < m_numRows; i++) {
        CVec2 pivot(0.5f, 0.5f);
        float y = (float)i * pitch + 136.0f;
        const CVec4 *colour = i == m_selected ? &g_frontEndShared.m_selected : &g_frontEndShared.m_colour30;
        CVec2 anchor(krRowX, y);
        CFeSpriteDef *spr = m_labels[i];
        spr->SetupFontText(25.0f, g_graphicsManager.m_font, &anchor, &pivot, colour, labels[i], g_2dTextDraw[1]);
        *(CVec2 *)&spr->textScale = CVec2(2.0f / spr->size.x, 2.0f / spr->size.y);
    }
    Select(m_selected);
    return true;
}

// Must stay a wrapper: a direct call from UpdateFrame changes the registers of FindSound (0x1C9E50).
static __forceinline void GoalPickCue()
{
    g_sfx.PlayTickBox();
}

// FUNCTION: 0x000ea220 ?UpdateFrame@CB3TabbedDisplayComponent@@UAEXH@Z
// Per-frame update; `arg` is really the frame time, a float. While the menu opens and closes the widget only fades. In
// between the targets just met (LIST_NEW_TROPHIES) pulse one after the other, twice each: at the end the target gets the tick of a
// met one, with a cue, and the next one is looked up. When none is left and all five are met, the whole trophy page pulses.
// The timer m_pulseTime must be read from memory at every use, and the angles must stay two statements.
void CB3TabbedDisplayComponent::UpdateFrame(int arg)
{
    CVec4 fade = g_frontEndShared.m_white;
    switch (g_frontEndShared.m_phase) {
    case CFrontEndShared::PHASE_START:
    case CFrontEndShared::PHASE_END:
        fade.w = 0.0f;
        break;
    case CFrontEndShared::PHASE_FADE_IN:
    case CFrontEndShared::PHASE_FORWARD:
    case CFrontEndShared::PHASE_BACK:
        fade.w = g_frontEndShared.m_progress;
        break;
    case CFrontEndShared::PHASE_SHOWN: {
        if (0.0f > m_pulseTime)
            break;
        float dt = *(float *)&arg;
        float oldTime = m_pulseTime;
        char target = m_newTarget;
        float pulse = 0.0f;
        m_pulseTime = m_pulseTime + dt;
        SRow *bands = m_page;
        if (target >= 0) {
            // a target that was just met: its icon and its text swell, then comes the next one
            int band = target % 5;
            float pulseStart = krTargetPulseStart;
            if (!(pulseStart > m_pulseTime)) {
                float pulseEnd = krTargetPulseEnd;
                if (pulseEnd > m_pulseTime) {
                    float angle = (m_pulseTime - pulseStart) * krInvWaitLength * 720.0f;
                    angle *= kDegToRad;
                    pulse = (1.0f - Cos(angle)) * 0.5f;
                    m_page[band].text->colour.v = g_frontEndShared.m_white.v;
                } else {
                    if (pulseEnd >= oldTime)
                        GoalPickCue();
                    m_newTarget = NextNewTarget(&g_frontEndRequest, m_newTarget, m_selected, g_showAllAwards);
                    CFeImageCtx *img = (CFeImageCtx *)&bands[band].icon->invSize;
                    img->texture = g_medalTextures[3];      // "Tick", after the three medals
                    img->palette = 0;
                    m_page[band].text->colour.v = g_frontEndShared.m_colour30.v;
                    char cur = m_newTarget;
                    m_pulseTime = 0.0f;
                    if (cur >= m_selected * 5 + 5 || cur < 0) {
                        m_newTarget = -1;
                        int i;
                        for (i = 0; i < 5; i++) {
                            if (!g_calculatedData.m_targetMet[m_selected * 5 + i])
                                break;
                        }
                        if (i < 5 && !g_showAllAwards) {
                            m_pulseTime = -1.0f;
                        } else {
                            for (int k = 0; k < 5; k++)
                                bands[k].text->colour.v = g_frontEndShared.m_white.v;
                        }
                    }
                }
            }
            CGt2dFrame *iconNode = m_iconNodes[band];
            float iconSize = pulse * 0.25f + 1.0f;
            iconNode->size = CVec2(iconSize, iconSize);
            CGt2dFrame *textNode = m_textNodes[band];
            float textSize = pulse * 0.04f + 1.0f;
            textNode->size = CVec2(textSize, textSize);
        } else {
            // all are met: the whole page pulses around the middle of the screen
            float glow;
            if (krPageGrowEnd > m_pulseTime) {
                float angle = m_pulseTime * krInvInSpan * 180.0f;
                angle *= kDegToRad;
                glow = (1.0f - Cos(angle)) * 0.5f;
            } else {
                float since = m_pulseTime - krPageGrowEnd;
                float period = krPagePulsePeriod;
                float inPeriod = since - (float)(int)(since / period) * period;
                float angle = inPeriod * krInversePulseLength * 720.0f;
                angle *= kDegToRad;
                glow = (Cos(angle) + 1.0f) * 0.25f + 0.5f;
            }
            float growth = glow * 0.04f;
            CGt2dFrame *node = m_trophyRoot;
            CVec2 size(growth + 1.0f, growth + 1.0f);   // must be made before `pos` is set
            node->pos = CVec2(growth * -320.0f, growth * -240.0f);
            node = m_trophyRoot;
            node->size = size;
        }
        break;
    }
    }
    m_root->colour.v = fade.v;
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

// Vtable 0x3AB4A8 of CB3TableComponent: slot 0 is the shared empty function 0x249B0, slot 1 is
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
    for (int i = 0; i < m_numRows; i++) {
        CFeSpriteDef **rows = m_bars;
        g_frontEndShared.m_spritePool.FreeInline(rows[i], m_layer);
        rows[i] = 0;
        if (i < m_numSideLines && m_sideLines[i]) {
            g_frontEndShared.m_spritePool.Free(m_layer, m_sideLines[i]);
            m_sideLines[i] = 0;
        }
        if (i == 0 && m_acrossLine) {
            g_frontEndShared.m_spritePool.Free(m_layer, m_acrossLine);
            m_acrossLine = 0;
        }
        g_frontEndShared.m_spritePool.FreeInline(m_labels[i], m_layer + 1);
        m_labels[i] = 0;
    }
    void **row = (void **)m_page;
    for (int r = 6; r != 0; r--) {
        void **p = row;
        for (int c = 3; c != 0; c--) {
            if (*p) {
                g_frontEndShared.m_spritePool.FreeInline(*p, m_layer + 1);
                *p = 0;
            }
            p++;
        }
        row = p;
    }
    g_frontEndShared.m_spritePool.FreeInline(m_panel, m_layer);
    m_panel = 0;
    if (m_titleStrip) {
        g_frontEndShared.m_spritePool.FreeInline(m_titleStrip, m_layer + 1);
        m_titleStrip = 0;
    }
    FreeRootNodeInline(m_root);
    m_root = 0;
    m_trophyRoot = 0;
    for (int k = 0; k < 5; k++) {
        m_iconNodes[k] = 0;
        m_textNodes[k] = 0;
    }
}

// FUNCTION: 0x000ea950
// One row up, with the VERTICAL cue.
void CB3TabbedDisplayComponent::SelectPrev()
{
    int index = m_selected;
    if (index > 0) {
        Select(index - 1);
        if (!g_sfx.m_verticalStarted) {
            g_sfx.m_verticalStarted = true;
            if (g_sfx.m_inGame)
                g_sfx.Play(g_sfx.m_gameBank, SOUND_VERTICAL, 0.6f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_frontEndBank, SOUND_VERTICAL, 0.6f, 1.0f, false, 0.0f);
        }
    }
}

// FUNCTION: 0x000ea9b0
// One row down, with the VERTICAL cue.
void CB3TabbedDisplayComponent::SelectNext()
{
    int index = m_selected;
    if (index < m_numRows - 1) {
        Select(index + 1);
        if (!g_sfx.m_verticalStarted) {
            g_sfx.m_verticalStarted = true;
            if (g_sfx.m_inGame)
                g_sfx.Play(g_sfx.m_gameBank, SOUND_VERTICAL, 0.6f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_frontEndBank, SOUND_VERTICAL, 0.6f, 1.0f, false, 0.0f);
        }
    }
}

void FeDrawListBar(CFeSpriteDef *spr, void *ctx);   // 0x000F9850
void __stdcall DrawListConnectorLines(CB3TabbedDisplayComponent *w, int index);   // 0x000EC2E0

// Must stay a wrapper: a direct call from Select changes the registers of BuildPage (0xEAC60).
static __forceinline void CallFeListScroll(CB3TabbedDisplayComponent *w, int cur) { w->BuildPage(cur); }

// One bar sprite of the list: its FELISTBAR_ flags (kept in invSize.x), box, colour and draw callback.
static __forceinline void SetListBar(CFeSpriteDef *spr, const CVec2 &anchor, const CVec2 &pivot, const CVec2 &size,
                                     const CVec4 &colour, int flags)
{
    int *drawFlags = (int *)&spr->invSize;
    *drawFlags = flags;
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
    else if (index >= m_numRows)
        index = m_numRows - 1;
    m_labels[m_selected]->colour = g_frontEndShared.m_colour30;
    float x = krTableBoxPosX;
    for (int i = 0; i < m_numRows; i++) {
        if (i == index)
            SetListBar(m_bars[i], CVec2(krRowMarginX, (float)i * krCategoryPitch + 120.0f),
                       CVec2(0.0f, 0.0f), CVec2(x - krRowMarginX, 32.0f), g_frontEndShared.m_white, 0);
        else
            SetListBar(m_bars[i], CVec2(krRowMarginX, (float)i * krCategoryPitch + 120.0f),
                       CVec2(0.0f, 0.0f), CVec2(kRowBarSize.x, 32.0f), g_frontEndShared.m_white, FELISTBAR_END);
    }
    // the panel: from the right end of the selected bar, at the top of the first row
    CVec2 size;
    if (m_fitPanel != 0) {
        size.x = kPagePanelSize.x;
        size.y = (float)(m_numRows - 1) * 18.0f + (float)m_numRows * 32.0f - 1.9f;
    } else {
        size = kPagePanelSize;             // must be one copy
    }
    CVec2 zero(0.0f, 0.0f);
    CVec2 anchor(x, 120.95f);
    ((CFeSpriteSetup *)m_panel)->SetupPanelEx(&anchor, &zero, &size, FEPANEL_OPEN_END | FEPANEL_SMALL | FEPANEL_LINE_RIGHT | FEPANEL_GRADIENT_A, 1);
    m_selected = index;
    m_labels[index]->colour = g_frontEndShared.m_selected;
    CallFeListScroll(this, m_selected);
    DrawListConnectorLines(this, index);
}
void __stdcall BuildRecordTable(int count, CB3TabbedDisplayComponent *w, int rows, const unsigned short *const *cellA, const unsigned short *const *cellB, const int *cars, const int *frames, const unsigned short *const *texts, const unsigned short *const *titles);
void __stdcall BuildTargetList(int page, CB3TabbedDisplayComponent *w, int count, const unsigned short *const *texts);

extern UTF16 g_defaultRecordName[5];            // 0x003C83D4 L"#@|^", the name of a record nobody holds
extern UTF16 g_feRowNames[5][9];                // 0x004688B8 "-" for the rows without a holder
extern const int g_takedownTargetTextIds[20];            // 0x0039FB60 the texts of the targets, five per trophy
void __stdcall BuildRecordTable(int count, CB3TabbedDisplayComponent *w, int rows, const unsigned short *const *cellA,
                          const unsigned short *const *cellB, const int *cars, const int *frames,
                          const unsigned short *const *texts, const unsigned short *const *titles);

// A signed record score as text (minus sign, then the digits with thousands separators). Must be a function, not a macro.
static __forceinline void ListSigned(UTF16 *dst, int value)
{
    if (value < 0) {
        value = -value;                 // must stand before the sign is stored
        *dst++ = g_minusSign;
    }
    IntToWStr(dst, value, 1, g_thousandSep);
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

// Row k's 16-character text cell in the widget's buffer (m_cellTexts, which must be read again at every use).
static __forceinline UTF16 *ListCell(CB3TabbedDisplayComponent *w, int k)
{
    return w->m_cellTexts[k];
}

// The strip under the column titles of a table of records (the trophies have none).
static __forceinline void ListPanel(CB3TabbedDisplayComponent *w, CGt2dFrame *owner)
{
    CFeSpriteDef *spr = g_frontEndShared.m_spritePool.Alloc((int)owner, w->m_layer + 1);
    CVec2 size(krUnderlineExtent, 2.0f);
    CVec2 pivot(0.0f, 0.5f);
    CVec2 anchor;                       // x and y must be set before and after the sprite is stored
    anchor.x = krFirstX - 5.0f;
    w->m_titleStrip = spr;
    anchor.y = 160.0f;
    SetupGradientRect(&g_frontEndShared.m_panelB, spr, &anchor, &pivot, &size, &g_frontEndShared.m_panelA, 0);
}

// FUNCTION: 0x000eac60 ?BuildPage@CB3TabbedDisplayComponent@@QAEXH@Z
// Builds the page on the right for row `cur`: frees the old sprites, then fills a table with the five best of the crash
// junction's records or of the track's (`cur` 0 best lap, 1 takedowns, 2 longest drift, 3 longest distance in
// oncoming traffic), or lists the five targets of the trophy.
// The declaration order and sizes of the arrays must stay.
void CB3TabbedDisplayComponent::BuildPage(int cur)
{
    CGt2dFrame *owner = m_trophyRoot ? m_trophyRoot : m_root;
    void **row = (void **)m_page;
    for (int r = 6; r != 0; r--) {
        void **p = row;
        for (int c = 3; c != 0; c--) {
            if (*p) {
                g_frontEndShared.m_spritePool.FreeInline(*p, m_layer + 1);
                *p = 0;
            }
            p++;
        }
        row = p;
    }
    if (m_titleStrip) {
        g_frontEndShared.m_spritePool.FreeInline(m_titleStrip, m_layer + 1);
        m_titleStrip = 0;
    }
    const UTF16 *cellA[6];
    const UTF16 *cellB[6];
    int cars[5];
    const UTF16 *titles[3];
    int frames[5];
    const UTF16 *texts[6];
    // each case fills the cells of the table row by row; a record nobody holds shows dashes and no car
    switch (m_mode) {
    case LIST_CRASH_RECORDS: {
        int idx = FindCrashEventIndex(*(CgsID *)m_id);
        ListPanel(this, owner);
        titles[0] = g_textBank->strings[TEXT_RECORD_NAME];
        titles[2] = g_textBank->strings[TEXT_RECORD_CAR];
        titles[1] = g_textBank->strings[TEXT_CRASH_CASH];
        const SRecordRow *rows = ((const SRecords *)&g_progress)->events[idx].crashTotals.rows;
        for (int k = 0; k < 5; k++) {
            cellA[k] = rows[k].name;
            cars[k] = (unsigned char)rows[k].car;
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
        BuildRecordTable(3, this, 5, cellA, cellB, cars, frames, 0, titles);
        break;
    }
    case LIST_TEAM_RECORDS: {
        int idx = FindCrashEventIndex(*(CgsID *)m_id);
        ListPanel(this, owner);
        titles[0] = g_textBank->strings[TEXT_P1];
        titles[1] = g_textBank->strings[TEXT_P2];
        titles[2] = g_textBank->strings[TEXT_CRASH_CASH];
        const SResultRow *rows = ((const SRecords *)&g_progress)->events[idx].results.rows;
        for (int k = 0; k < 5; k++) {
            cellA[k] = rows[k].name;
            cars[k] = (int)(unsigned char)rows[k].car;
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
        BuildRecordTable(3, this, 5, cellA, cellB, cars, frames, texts, titles);
        break;
    }
    case LIST_TRACK_RECORDS: {
        int idx = FindTrackIndex(*(CgsID *)m_id);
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
        titles[0] = g_textBank->strings[TEXT_RECORD_NAME];
        titles[2] = g_textBank->strings[TEXT_RECORD_CAR];
        switch (cur) {
        case RECORDTABLE_LAP_TIME:
            titles[1] = g_textBank->strings[TEXT_RECORD_TIME];
            timeFmt = true;
            rec = base[RECORDTABLE_LAP_TIME].rows;
            break;
        case RECORDTABLE_TAKEDOWNS:
            rec = base[RECORDTABLE_TAKEDOWNS].rows;
            titles[1] = g_textBank->strings[TEXT_RECORD_TAKEDOWNS];
            signedFmt = true;
            break;
        case RECORDTABLE_DRIFT:
            rec = base[RECORDTABLE_DRIFT].rows;
            titles[1] = g_textBank->strings[TEXT_RECORD_DISTANCE];
            break;
        case RECORDTABLE_ONCOMING:
            rec = base[RECORDTABLE_ONCOMING].rows;
            titles[1] = g_textBank->strings[TEXT_RECORD_DISTANCE];
            break;
        }
        for (int k = 0; k < 5; k++) {   // the record must be indexed by k
            const UTF16 *name = rec[k].name;
            cellA[k] = name;
            cars[k] = (unsigned char)rec[k].car;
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
        BuildRecordTable(3, this, 5, cellA, cellB, cars, frames, 0, titles);
        break;
    }
    case LIST_TROPHIES:
    case LIST_NEW_TROPHIES: {
        const UTF16 *list[6];           // must have six entries, only five are used
        int first = cur * 5;
        for (int j = 0; j < 5; j++)
            list[j] = g_textBank->strings[g_takedownTargetTextIds[first + j]];
        BuildTargetList(cur, this, 5, list);
        break;
    }
    }
}


extern "C" int __cdecl _stricmp(const char *a, const char *b);

// CFeSpritePool::Alloc (0x1C6850), inline. ONLY-MATCHING: the result is kept apart from the block taken.
static __forceinline CFeSpriteDef *FeListAllocZ(int parent, int layer)
{
    CFeBlockList *list = &g_frontEndShared.m_spritePool.m_layers[layer].blocks;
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
        CTexture *texture = dict->entries[i].tex;
        if (_stricmp(texture->name, name) == 0)
            return texture;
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
// picture of a car (`cars`: numbers in g_carIds; `frames`: the car's colour, -999 = nobody holds the record: the picture
// is there but quite transparent).
void __stdcall BuildRecordTable(int count, CB3TabbedDisplayComponent *w, int rows, const unsigned short *const *cellA,
                          const unsigned short *const *cellB, const int *cars, const int *frames,
                          const unsigned short *const *texts, const unsigned short *const *titles)
{
    int j;
    float titleY = k120 + krCellY;
    float colX[3];
    colX[0] = krFirstX;
    colX[1] = krSecondX;
    colX[2] = krThirdColumnLeftXInPixels;
    CGt2dFrame *owner = w->m_trophyRoot ? w->m_trophyRoot : w->m_root;
    // the titles, then the table column by column
    for (int i = 0; i < count; i++) {
        CFeSpriteDef *spr = g_frontEndShared.m_spritePool.Alloc((int)owner, w->m_layer + 1);
        (&w->m_page[0].icon)[i] = spr;
        CVec2 pivot(0.0f, 0.0f);
        CVec2 anchor(colX[i], titleY);
        spr->SetupFontText(25.0f, g_graphicsManager.m_fontSmall, &anchor, &pivot, &g_frontEndShared.m_colour30, titles[i], (PFN_FeSpriteDraw)Draw2DTextB);
    }
    float firstRowY = krRowTableHeight + k120;
    float pitch = krPageRowPitch;
    for (j = 1; j <= rows; j++) {
        CFeSpriteDef *spr = FeListAllocZ((int)owner, w->m_layer + 1);
        w->m_page[j].icon = spr;
        CVec2 row(0.0f, (float)(j - 1) * pitch + firstRowY);
        CVec2 pivot(0.0f, 0.0f);
        FeListTextAt<krFirstX>(spr, g_graphicsManager.m_fontSmall, &row, &pivot, &g_frontEndShared.m_selected, cellA[j - 1],
                     (PFN_FeSpriteDraw)Draw2DTextB, 20.0f);
    }
    for (j = 1; j <= rows; j++) {
        CFeSpriteDef *spr = FeListAllocZ((int)owner, w->m_layer + 1);
        w->m_page[j].text = spr;
        CVec2 row(0.0f, (float)(j - 1) * pitch + firstRowY);
        CVec2 pivot(0.0f, 0.0f);
        FeListTextAt<krSecondX>(spr, g_graphicsManager.m_fontSmall, &row, &pivot, &g_frontEndShared.m_selected, cellB[j - 1],
                     (PFN_FeSpriteDraw)Draw2DTextB, 20.0f);
    }
    if (!texts)
        firstRowY += kTableIconSize.y * 0.5f;
    for (j = 1; j <= rows; j++) {
        CFeBlock *block = FeListTakeBlock(&g_frontEndShared.m_spritePool.m_layers[w->m_layer + 1].blocks);
        CFeSpriteDef *spr = (CFeSpriteDef *)(block + 1);
        spr->node = owner;
        w->m_page[j].label = spr;
        if (texts) {
            // ONLY-MATCHING: the pitch is read from memory here (0xEBABB)
            CVec2 at(colX[2], (float)(j - 1) * *(MATCH_VOLATILE float *)&pitch + firstRowY);
            CVec2 pivot(0.0f, 0.0f);
            FeListText(w->m_page[j].label, g_graphicsManager.m_fontSmall, &at, &pivot, &g_frontEndShared.m_selected,
                       texts[j - 1], (PFN_FeSpriteDraw)Draw2DTextB, 20.0f);
            continue;
        }
        // the small picture of the car, in the colour it had
        int car = cars[j - 1];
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
            unsigned char nframes = tex->numSurfaces;
            colour = g_frontEndShared.m_white;
            frame = nframes > 1 ? frames[j - 1] % nframes : 0;
        }
        CVec2 uv0(0.0f, 0.0f);
        CVec2 uv1(1.0f, 1.0f);
        CVec2 at(colX[2] - 10.0f, (float)(j - 1) * pitch + firstRowY);
        CVec2 pivot(0.0f, 0.5f);
        FeListImage(w->m_page[j].label, &at, &pivot, &kTableIconSize, &colour, tex,
                    &uv0, &uv1, frame);
    }
}

// CFeSprite::SetImage (0x1C19A0) with frame 0, inline.
static __forceinline void SetGoalImage(CFeSpriteDef *spr, const CVec2 &anchor, const CVec2 &pivot, const CVec2 &size,
                                       const CVec4 &colour, CTexture *texture, const CVec2 &uv0, const CVec2 &uv1)
{
    CFeImageCtx *img = (CFeImageCtx *)&spr->invSize;
    img->texture = texture;
    img->uv0 = uv0;
    img->uv1 = uv1;
    img->palette = 0;
    spr->pos = anchor - size * pivot;
    spr->size = size;
    spr->colour = colour;
    spr->draw = (PFN_FeSpriteDraw)Draw2DImage;
}

// FUNCTION: 0x000ebe20 ?BuildTargetList@@YGXHPAVCB3TabbedDisplayComponent@@HPBQBG@Z
// Builds the target list of trophy `page` (five targets each): per row an icon that says whether the target is met, and
// its text. In LIST_NEW_TROPHIES (a second root) a target just met still gets the icon of an open one, and each sprite hangs on a
// node of its own, so that UpdateFrame can make it pulse.
// The locals inside the loop must stay there.
void __stdcall BuildTargetList(int page, CB3TabbedDisplayComponent *w, int count, const unsigned short *const *texts)
{
    CGt2dFrame *owner = w->m_trophyRoot ? w->m_trophyRoot : w->m_root;
    float firstRowY = krCellY + 120.0f;
    CONV_EXPOSE(owner);                 // ONLY-MATCHING, with the copy `parent` below
    for (int i = 0; i < count; i++) {
        float left = krListIconMarginXPixels;
        CVec2 uv1(1.0f, 1.0f);
        CVec2 uv0(0.0f, 0.0f);
        CVec2 pivot(0.0f, 0.0f);
        CVec2 anchor;
        anchor.x = krGoalNameEdgeX;
        int goal = i + page * 5;
        int iconIndex = g_calculatedData.m_targetMet[goal] ? 0x11 : 10;    // "Tick" when met, "circle" when open
        if (w->m_trophyRoot) {
            signed char slot = NextNewTarget(&g_frontEndRequest, goal - 1, w->m_selected, g_showAllAwards);
            if (slot == goal)
                iconIndex = 10;
        }
        int parent = (int)owner;
        CFeSpriteDef *box = g_frontEndShared.m_spritePool.Alloc(parent, w->m_layer + 1);
        w->m_page[i].icon = box;
        float y = (float)i * krPageRowPitch + firstRowY;
        SetGoalImage(box, CVec2(left, y + 3.0f), pivot, kGoalIconSize, g_frontEndShared.m_white,
                     g_feSharedIconTextures[iconIndex], uv0, uv1);
        CFeSpriteDef *label = g_frontEndShared.m_spritePool.Alloc(parent, w->m_layer + 1);
        w->m_page[i].text = label;
        anchor.y = y;
        label->SetupFontText(20.0f, g_graphicsManager.m_fontSmall, &anchor, &pivot, &g_frontEndShared.m_colour30, texts[i], (PFN_FeSpriteDraw)Draw2DTextB);
        // ONLY-MATCHING: equal arms, so that `label` is still used here
        CB3TabbedDisplayComponent *list = *(CB3TabbedDisplayComponent *MATCH_VOLATILE *)&w;
        CGt2dFrame *second = (int)label > (int)list ? list->m_trophyRoot : list->m_trophyRoot;
        if (second) {
            w->m_iconNodes[i] = FeAddChildInline(second);
            w->m_textNodes[i] = FeAddChildInline(list->m_trophyRoot);
            CVec2 off = w->m_page[i].icon->size * CVec2(0.5f, 0.5f);
            w->m_iconNodes[i]->pos = w->m_page[i].icon->pos + off;
            w->m_page[i].icon->node = w->m_iconNodes[i];
            w->m_page[i].icon->pos = CVec2(0.0f, 0.0f) - off;
            off = w->m_page[i].text->size * CVec2(0.0f, 0.5f);
            w->m_textNodes[i]->pos = w->m_page[i].text->pos + off;
            w->m_page[i].text->node = w->m_textNodes[i];
            w->m_page[i].text->pos = CVec2(0.0f, 0.0f) - off;
        }
    }
}
// The bar from the first row down to row `sel`, on the panel's left edge.
#define FLU_LEFT(sel, height)                                                                       \
    {                                                                                               \
        CFeSpriteDef *b_ = w->m_bars[0];                                                            \
        CFeSpriteDef *s_ = w->m_bars[sel];                                                          \
        CFeSpriteDef *a_ = w->m_panel;                                                              \
        FLU_BAR(m_sideLines[0], CVec2(a_->pos.x, b_->pos.y), CVec2(0.5f, 0.0f), CVec2(1.9f, height)); \
    }
// The bar from the bottom of row `sel` to the bottom of the panel. `bottom_` must be added up in two steps.
#define FLU_SIDE(slot, sel)                                                                         \
    {                                                                                               \
        CFeSpriteDef *a_ = w->m_panel;                                                              \
        CFeSpriteDef *s_ = w->m_bars[sel];                                                          \
        float bottom_ = s_->size.y;                                                                 \
        bottom_ += s_->pos.y;                                                                       \
        FLU_BAR(slot, CVec2(a_->pos.x, (s_->size.y + s_->pos.y) - 1.9f), CVec2(0.5f, 0.0f),         \
                CVec2(1.9f, a_->size.y + a_->pos.y - bottom_ + 0.95f));                             \
    }
// The bar from row `sel` across to the panel's right edge.
#define FLU_RIGHT(sel)                                                                              \
    {                                                                                               \
        CFeSpriteDef *a_ = w->m_panel;                                                              \
        CFeSpriteDef *s_ = w->m_bars[sel];                                                          \
        FLU_BAR(m_acrossLine, CVec2(s_->pos.x + 38.0f, s_->pos.y), CVec2(0.0f, 0.0f),               \
                CVec2((a_->size.x + a_->pos.x + 0.95f) - (s_->pos.x + 38.0f), 1.9f));               \
    }

// FUNCTION: 0x000ec2e0 ?DrawListConnectorLines@@YGXPAVCB3TabbedDisplayComponent@@H@Z
// Draws the thin lines again that join the selected row `index` to the panel on the right: along the panel's left edge
// above and below the row, and across to the panel's right edge.
void __stdcall DrawListConnectorLines(CB3TabbedDisplayComponent *w, int index)
{
    int root2 = (int)w->m_trophyRoot;
    int root = root2 ? root2 : (int)w->m_root;
    for (int i = 0; i < w->m_numSideLines; i++) {
        CFeSpriteDef **slot = &w->m_sideLines[i];
        if (*slot) {
            g_frontEndShared.m_spritePool.FreeInline(*slot, w->m_layer);
            *slot = 0;
        }
    }
    if (w->m_acrossLine) {
        g_frontEndShared.m_spritePool.FreeInline(w->m_acrossLine, w->m_layer);
        w->m_acrossLine = 0;
    }
    switch (w->m_lineMode) {
    case CB3TabbedDisplayComponent::LIST_TRACK_RECORDS:
    case CB3TabbedDisplayComponent::LIST_TROPHIES:
    case CB3TabbedDisplayComponent::LIST_NEW_TROPHIES:
        if (index == 0) {
            FLU_ALLOC(1);
            FLU_SIDE(m_sideLines[0], 0);
            w->m_acrossLine = g_frontEndShared.m_spritePool.Alloc(root, w->m_layer);
            FLU_RIGHT(0);
        } else if (index == 1 || index == 2) {
            FLU_ALLOC(2);
            FLU_LEFT(index, s_->pos.y + 1.9f - b_->pos.y);
            FLU_SIDE(m_sideLines[1], index);
        } else if (index == 3) {
            if (w->m_fitPanel == 0) {
                FLU_ALLOC(2);
                FLU_LEFT(3, s_->pos.y - b_->pos.y + 1.9f);
                FLU_SIDE(m_sideLines[1], 3);
            } else {
                FLU_ALLOC(1);
                FLU_LEFT(3, s_->pos.y - b_->pos.y + 1.9f);
                w->m_acrossLine = g_frontEndShared.m_spritePool.Alloc(root, w->m_layer);
                CFeSpriteDef *a_ = w->m_panel;
                CFeSpriteDef *s_ = w->m_bars[3];
                FLU_BAR(m_acrossLine, CVec2(s_->pos.x + 38.0f, s_->size.y + s_->pos.y), CVec2(0.0f, 1.0f),
                        CVec2((a_->size.x + a_->pos.x - 16.0f) - (s_->pos.x + 38.0f), 1.9f));
            }
        }
        break;
    case CB3TabbedDisplayComponent::LIST_CRASH_RECORDS:
    case CB3TabbedDisplayComponent::LIST_TEAM_RECORDS:
        w->m_numSideLines = 1;
        w->m_sideLines[0] = g_frontEndShared.m_spritePool.Alloc(root, w->m_layer);
        FLU_SIDE(m_sideLines[0], index);
        w->m_acrossLine = g_frontEndShared.m_spritePool.Alloc(root, w->m_layer);
        FLU_RIGHT(index);
        break;
    }
}
#undef FLU_SIDE
#undef FLU_ALLOC
#undef FLU_BAR

// FUNCTION: 0x000ec920 ?FeFitText@@YGPBGPAY08GHHPBG@Z
// Copies a player's name into its slot of m_fittedNames and cuts it with an ellipsis (U+2026) when it is wider than its column:
// `column` 0 or 1, both are 111.2 wide. `table` is the widget itself (15 slots before m_fittedNames).
// `width` must be one variable for the whole function.
const unsigned short * __stdcall FeFitText(unsigned short (*table)[9], int row, int column, const unsigned short *text)
{
    CONV_STACK(text);
    unsigned short *slot = table[row * 2 + column + 15];
    WStrCpy(slot, text);
    float width = HudFontTextWidth(g_graphicsManager.m_font, slot) * 20.0f;
    float limit = krFirstTableColumnWidth;
    if (column)
        limit = krSecondTableColumnWidth;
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
