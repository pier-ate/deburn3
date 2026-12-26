// Front-end widget C_vt_003AB520 (g_widgetMgr+0x5B58, a selectable list) and CB3TableComponent
// (g_widgetMgr+0x49D0, a text box) (config/tu_split.csv, 0xE9DA0-0xED530). Only the small
// helpers so far.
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
#include "frontend/C_vt_003AB5D8.h"
#include "track/texdict.h"
#include "cg1/cgsid.h"
#include "vehicle/collisionhull.h"      // Vec4Min
#include "frontend/fetitle.h"           // g_feTexture46468C
#include "frontend/screenmgr.h"         // g_feFade.m_phase
#include "gamemodes/racestats.h"
#include "profile/calculateddata.h"
#include "camera/cartables.h"           // g_carIds
#include "frontend/fetext.h"            // FormatTime, FormatDistance
#include "assets/vehicledb.h"           // FindVehicleIndex
#include "assets/events.h"              // FindTrackIndex
#include "game/savegame.h"              // g_progress
#include "profile/records.h"            // SRecords (FeListScroll's record tables)
#include "core/rdataconst.h"            // g_k3A1248 (pi/180: the game reads the .rdata object, esc208)
#include "render/graphicsmgr.h"
#include "core/vec2init.h"
#include "core/vec4init.h"

// The file's own constants, in the game's order (row 319 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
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
static const UTF16 kEllipsisText[] = { 0x2026, 0 }; // at 0x00398608 (C_vt_003ABF04.cpp has its own copy; static since q24x: two extern ones were one in the link. "at": tools/datadefs.py takes `// 0x..` for the address of the name, which is the other one's)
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
// (q28x) The sums below stand in this order because the compiler loads the second term of `a + b` first in a start-up function.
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

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
// (q8x) Those with a comment or a place in the code above stand there as numbers: the name would change the order of its instructions.
inline float UnplacedConstants319(float r) { return r * krPixelsPerTexel + r * krLineWidth + r * krBranchIndent + r * krRowBarsTop + r * krRowSpacing + r * krRowBarHeight + r * krCellTextSize + r * krSmallIconSize + r * krIconDrop + r * krStripIndent + r * krScrollVolume + r * krScrollEndVolume + r * krSelectedPulseWidth + r * krSelectedPulseHeight + r * krSelectedPulseDepth + r * krPulseHalf + r * krPulsePeriod + r * krCentred + r * krStripHeight + r * krNoFade + r * krPopupWidth; }


// ---- from C_vt_003AB500.cpp (tools/filemerge.py --move) ----
// FUNCTION: 0x000e9d20
void C_vt_003AB520::Init()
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

extern bool  g_fe_4A1D44;               // 0x004A1D44 (next to g_hudMaxPools)
extern const int kPlayText1[];          // 0x0039FB50 (.rdata: text ids of the four rows)

// CGt2dFrame::AddChild (0x1C1530) expanded in place (0xEBE20 inlines both of its calls; the same helper as
// C_vt_003AB480.cpp's FeAddChildInline: parent stored first).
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

// The same with the child list passed beside the parent (Setup: the game holds both, `lea edx,[eax+0x40]; mov esi,eax`).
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

// FUNCTION: 0x000e9da0 ?Setup@C_vt_003AB520@@QAE_NHHHHHH@Z (h13w 6 -> 0: the driver escapes g_textBank, as in the whole program; older: h11w 205 -> 6: the root through FeAddRootInline, `second` and the case-4 child read back from the widget, labels[6], the row's y and colour named before the anchor, stores in the order a, mode, b, f, mode; left: in the mode 3/4 loop the game stores the label sprite before it loads g_textBank (about 25 forms of the two statements, AssignRef included: no change); older: f43i 217 -> 205 (CONV_EXPOSE(useHeap): the parameter is read from its slot as the game; f43i exposure sweep); w52g 302 -> 263: returns bool true as the game (`mov al,1` at 0xEA1FB; the `Setup` decorated name carries the return type, `_N`); w52b 516 -> 302 (insns 287 vs 300): the switch cases in the game's layout order `case 4 (falls into) case 3, case 0, case 1, case 2` with modes 1 and 2 as TWO copies (the game has separate row loops, label tail cross-jumped): 516 -> 261; harness: g_2dTextDraw moved to widgets_007.rdata.nogl.cpp with stub entries (the game reads [0x3A7AE0] per label; a /GL zero table folded to `push 0`): 261 -> 302 (truer, more rows to align). Left: the game returns true (`mov al,1` before the epilogue: the declaration in the shared header is void; the callers ignore it: merge item), mode in EDI + constant 4 in ESI (`cmp edi,esi`, `mov [ebx+0x60],esi`) where ours homes mode in ESI and 1 in ECX (`mov ecx,1; mov [ebx+0xa],cl`, shared with the 0x10C store: a char-typed 0x10C store did not change it), frame 0x64 vs 0x54, the root's `list = &parent->kids` in EDX with pos stores first (ours: heap in EDI, [eax+0x44]); tried: label polarity `i == sel ? selected : unselected` (302 -> 300 with the table, but the colour loads reorder), `spr` declared next to the call (same). w50i tried: the label loop's SetupFontText anchor / pivot as expression temporaries (const CVec2 & wrapper): 516 -> 527, reverted; t7 547 -> 516: the root's pos/size written as four scalar floats (CVec2 assignments bounced them through the stack: -28) and `colour.w = 0.0f` before the copy into the root (the game stores xmm1 over the copy's w at 0xE9E69; behaviour fix: the root's alpha starts at 0); the FeAddChildInline helper (moved above Setup) gives the same code as the open-coded pop (516 both). NOT the w38 double-store pattern: the game has ONE 8-float group here. Left: the game keeps `list = &parent->kids` in EDX (`lea edx,[eax+0x40]`, then [edx+4] for list->used) and parent in ESI, ours folds [eax+0x44] and keeps this in EDI/frame 0x64 vs 0x54; earlier text: first compile only: frame 0x64 vs 0x54, this in EDI/constant 1 in EBX where the game has this in EBX and loads the four camera-target dwords after the two byte stores; tried: nothing beyond the Ghidra-shaped first draft; return value not verified (game may return 1 in AL))
// Builds the selectable list for `mode`: the root node, the bar and label sprites per row (0 and 3/4:
// four rows, 1/2: one row; mode 4 also a second root with the goal slot) and the row labels.
bool C_vt_003AB520::Setup(int mode, int a, int b, int selected, int useHeap, int f)
{
    CONV_STACK_THIS();
    CONV_STACK_ASM(mode);       // esc693: the game reads mode from [ebp+0xc] (all seven on the stack, ret 0x1C); the whole-program link took it in EAX (0x70B40, 0x80730, 0x809D0)
    CONV_EXPOSE(useHeap);       // f43i 217 -> 205: read from its slot [ebp+0x1c] at 0xE9E78
    m_active = true;
    m_0B = false;
    CVec4 colour = g_feFade.m_white;
    Raw<float>(0x100) = -1.0f;
    CGt2dFrame *parent = (CGt2dFrame *)g_feFade.m_texDict.m_textureId;
    CGt2dFrame *root = FeAddRootInline(&((CGt2dFrame *)g_feFade.m_texDict.m_textureId)->kids, parent);
    Raw<CGt2dFrame *>(0xD0) = root;
    colour.w = 0.0f;            // t7: the game stores a 0 over the copy's w (0xE9E69) before copying it into the root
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
        Raw<char>(0x10D) = FindGoalSlot(&g_frontEndRequest, Raw<int>(0x64) * 5 - 1, Raw<int>(0x64), g_fe_4A1D44);
        // fall through
    case 3:
        Raw<int>(0x60) = 4;
        for (int i = 0; i < Raw<int>(0x60); i++) {
            CGt2dFrame *owner = Raw<int>(0x64) == i ? second : Raw<CGt2dFrame *>(0xD0);
            (&Raw<CFeSpriteDef *>(0x34))[i] = g_feFade.m_texDict.Alloc((int)owner, m_layer);
            (&Raw<CFeSpriteDef *>(0x68))[i] = g_feFade.m_texDict.Alloc((int)owner, m_layer + 1);   // labels one layer up (`inc eax`, 0xE9F79)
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
    case 1:     // modes 1 and 2 are two copies in the game (separate row loops; the label tail is cross-jumped)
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
    return true;                        // w52g: `mov al, 1` at 0xEA1FB
}

// Timings of the goal list's intro/outro (0xEA220): the intro ramps up until g_fe_571B78, the
// flash lasts until g_fe_571B7C; the outro pulse uses g_fe_571ADC and the period g_fe_571B60.

// Three sprites per list row (+0x80, six rows): the icon (its image context sits at +0x20), the bar
// whose colour fades and the label.
struct SGoalBand { CFeSpriteDef *icon, *bar, *label; };

// esc683: the goal-pick cue through an inline candidate. Slot0 is an aligned frame; its direct call took FindSound
// 0x1C9E50's id out of EBX for the whole program (hubscan depth 2, with audio_012). esc568's rule.
static __forceinline void GoalPickCue()
{
    g_sfx.Func_142480();
}

// FUNCTION: 0x000ea220 ?Slot0@C_vt_003AB520@@UAEXH@Z (h15w MATCH 23 -> 0)
// h15w: no local for the stepped time, the member at every use: the outro's product is then formed in place (6).
// AL / EDI in front of FindGoalSlot = that function's parameter order, (req, cur, key, plain) (0).
// f5d (32 -> 23): (a) the three angles multiply by pi/180 in a statement of their own (`angle *= g_k3A1248`): in one
// expression VC moves the const object in front of the other factors (ours x*k*g*720, the game x*g*720*k; the
// address mask hid it, the score did not change for the two in-place chains: 32 -> 28 from the outro's);
// (b) `old` holds the time before the step and `t = Raw(0x100) + dt` re-reads the member: old then has two
// references and takes XMM4 after hi (XMM3) (28 -> 23; `t = old + dt` 28, `t = Raw; old = t; t += dt` 25 with the
// load in XMM0, store-then-re-read 31). Left: the outro's `t * g` (game multiplies XMM0 in place, ours loads g into
// XMM1 and multiplies by XMM0; same with `g * t`, `t *= g`, a re-read of +0x100, a DegToRad/CosWave forceinline
// helper, one `angle` for both arms (35)) and the al/edi load order before FindGoalSlot (a `plain` local: same).
// esc528 (52 -> 32): the frame time read into a `dt` local before t (the game adds [ebp+8] as a memory operand to a
// copy of t: 52 -> 35); the two limits in `lo`/`hi` locals loaded where the game loads them (35 -> 32). Left: t in
// XMM4 / hi in XMM3 (ours swapped), the al/edi load order before FindGoalSlot, the outro angle (the game multiplies
// nt in place by g, 180, k; ours copies g into XMM1 first). Tried esc528: hi declared before the test, no lo local,
// `nt < g_fe_571ADC`, outro angle as g*nt / split / re-read of +0x100, t declared after sel (all same or worse).
// esc410 (145 -> 52): the bar colour stores index the sprite pointers from `this` (`lea edx,[ebx+ebx*2+0x21];
// mov eax,[esi+edx*4]`: the 0x84 displacement folded into the index, which a struct/array access off a
// this+0x80 base never produces) 145 -> 110; `char cur` (the game tests `cl` and compares `movsx edi,cl`)
// 110 -> 107; the goal-met scan in index form (the game's two induction variables come from
// g_calculatedData.m_targetMet[n * 5 + i], not a pointer walk) 107 -> 100; the outro's size CVec2 built before the pos
// store 100 -> 52. Left: t in XMM4 vs ours XMM2 (limits XMM2/3 vs XMM3/4), the al/edi load order before
// FindGoalSlot, and the intro angle copies g into XMM1 (`nt * g * 180` gets nt*g first only as
// `angle = nt; angle *= g;`, still a copy). Tried here: flat bands[band*3+1] off a this+0x80 pointer (folds,
// 145), `nt = t + dt` (same), `g * nt * 180` (same).
// Structure, calls, jump table, frame class and the band/sprite loads agree; differs in XMM homes (the game
// keeps the old time in XMM4, the two limits in XMM2/XMM3 and loads the frame time as a memory operand;
// ours XMM2/XMM3/XMM4 and loads it first), the frame is 0x28 vs 0x24 (f lives at [esp+0xc] in the game),
// the bar pointer is loaded after f's store in the game, and the goal-met scan keeps two induction
// variables (ecx, eax) where ours indexes [eax+ecx]. Tried: .v colour copies (fixed the out-of-line
// operator= calls), real FindGoalSlot leaf stand-in (fixed XMM5 zero and EBX band), layer/char locals,
// nt = t; nt += dt, pointer-walk scan.
// f18a (23, nothing moved; 15 forms, every one 23): outro angle as `angle = t; angle *= g; ..`, `t * g` then two `*=`,
// `t * (g * 180)`, a by-value OutroAngle(float) helper (expression and in-place forms), v reused as the angle, a `d`
// copy of t shared by both arms, g_fe_571B20 declared block-scope after t (symbol order is not it); FindGoalSlot's
// arguments through key / from / plain locals in every combination, `sel` reused, a `next` result local. The game's
// four FindGoalSlot sites load AL and EDI in different orders (0xE9F2F, 0xEBF1C: EDI first), so that row is scheduling.
// Per-frame update (slot 0; `arg` is really the frame time, a float on the stack). Phases 0-4 only set
// the backdrop alpha; phase 5 animates the goal list: the intro tween of the selected band, the
// cue and goal-slot pick when it ends, and the outro pulse when no band is selected.
void C_vt_003AB520::Slot0(int arg)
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
                    Raw<char>(0x10D) = FindGoalSlot(&g_frontEndRequest, Raw<char>(0x10D), Raw<int>(0x64), g_fe_4A1D44);
                    CFeImageCtx *img = (CFeImageCtx *)((char *)bands[band].icon + 0x20);
                    img->texture = g_feTexture46468C[3];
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
                        if (i < 5 && !g_fe_4A1D44) {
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
            CVec2 size(w + 1.0f, w + 1.0f);     // matching: built before the pos store (esc410)
            node->pos = CVec2(w * -320.0f, w * -240.0f);
            node = Raw<CGt2dFrame *>(0xD4);
            node->size = size;
        }
        break;
    }
    }
    Raw<CGt2dFrame *>(0xD0)->colour.v = col.v;
}
// ---- end of it ----

// Frees a node's children, then the node itself from its parent's list (FeFreeRootSprite's body).
// FreeChildren's own body is written out, as in the game (i5x: the whole-program link calls the real one
// out of line; the same helper as in C_vt_003AB4D0.cpp and C_vt_003AB578.cpp).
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
        list->used = block->next ? block->next : 0;     // i4w: the null test sets the ECX / EDX order of the push
    }
    CFeBlock *head = list->heap->freeList;
    block->next = head;
    if (head)
        head->prev = block;
    list->heap->freeList = block;
}

#ifdef B3_MVP   // mvploop94: the widget is live now (the profile stats box shows it); its harness drivers keep stand-ins
// vtable 0x3AB4A8: slot 0 is the shared nop (CB3GameMode::NopArg 0x249B0; frontend/widgetmgr.cpp since p5x), slot 1 is Func_ED140 itself.
void CB3TableComponent::Release() { Func_ED140(); }
#elif defined(B3_WHOLE_PROGRAM)
// b4x: vtable 0x3AB4A8 slot 1 is 0xED140 itself: one function under two names (the port defines a forwarder, port/gamegaps).
#pragma comment(linker, "/alternatename:?Release@CB3TableComponent@@UAEXXZ=?Func_ED140@CB3TableComponent@@QAEXXZ")
#endif

// FUNCTION: 0x000ea640
// MATCH i5x: i4w's null test in the root node's unlink. Older note (4 regalloc in the root node's unlink: game loads list->heap into ECX then EDX, ours EDX then ECX; the trailing zero stores as a k<5 loop fixed pop edi placement; tried: count local vs reload, nested row loops, node->parent direct vs list local, freeList local, forceinline FreeRootNodeInline helper, plain inline helper, head local for list->heap->freeList (all 4), list declared before block (24); suspect: tie between ECX/EDX for the two heap loads (esc149: the same tie in 0xC3620, 0xB5AE0, 0x1C9DE0; a real FreeChildren body did not move 0xC3620); esc156: a second driver site (the game's four all pass this = 0x555A88): unchanged; esc318 class: scratch-register tie only (4 regalloc rows, the free-list push shared with 0xC3620/0xB5AE0/0x1C9DE0); esc563: still 4, the class is documented at 0xC3620 (game heap register = the else arm's next temp, ours EDX when the list is callee-saved; 10 game sites, none matched); f2d: 15 more helper forms tried on the twin 0xF0910 (its note), none moves the tie; best score 4)
// Slot 1: frees the list's sprites (two with the out-of-line FeFree, the rest inlined), the row
// pointers and the root node's block, then clears the node pointers.
void C_vt_003AB520::Release()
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
// One entry up, with the VERTICAL cue (CSfxPlayer::Func_141400 inlined).
void C_vt_003AB520::SelectPrev()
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
// One entry down, with the VERTICAL cue.
void C_vt_003AB520::SelectNext()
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

void FeDrawListBar(CFeSpriteDef *spr, void *ctx);   // 0x000F9850 (not decompiled)
void __stdcall FeListUpdate(C_vt_003AB520 *w, int index);   // 0x000EC2E0 (not decompiled)

// esc44: FeListScroll (0xEAC60, this=ESI) is called through a wrapper that holds no aligned object, so
// the realigning Select does not push its `this` onto the stack.
static __forceinline void CallFeListScroll(C_vt_003AB520 *w, int cur) { w->FeListScroll(cur); }

// h1j: one bar sprite of the list: its selection flag (kept in invSize.x), box, colour and draw callback.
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

// FUNCTION: 0x000eaa10 (h1j 55 -> MATCH: SetListBar called in both arms with every argument, the sprite and the row's y included, written out in each; VC hoists the common parts, and the doubled uses give the pitch, 120.0 and FeDrawListBar the game's registers. One arm's expression in a local: 44-64. History: f39d 123 -> 109: the unselected bar width is the .data float 0x4084B0 (g_fe_4084B0, 256.0), loaded at 0xEAB06, not a literal; esc571 136 -> 123:both invSize flag stores through a named `int *` local (esc569's punned-store form; the first alone: 131). Before: structure, frame (and esp,-16; 0x48), clamp, loop and tail calls right; the game hoists 571B44/571AEC/120.0/571AD4/32.0 into xmm3-7 and keeps 0xF9850 in ESI with `index` written back to [ebp+8] and ebx as scratch, ours reloads the constants per iteration and keeps index in EBX; esc399: the harness convention verdict says FeListScroll 0xEAC60 (this TU) comes out this+cur on the stack (ret 8) where the game has this=ESI, cur on the stack (ret 4; the game's only caller does `mov esi,edi; call`): fix 0xEAC60's convention first, it changes this function's tail and register pressure; tried: CONV_STACK(index), zero pivot as loop-local CVec2 vs shared, `anchor - zero * size` temporaries vs named off, draw callback in a local, un-escaped constant globals in the driver; esc541: left/pitch/120/32 as locals before the loop 150 (hoisted, but before the count guard: the game's are loop-invariant hoists after it, and ours does not hoist even the 120.0 literal), the three globals file-static 137)
// Clamps `index`, un-highlights the old row, re-lays every bar sprite (the selected one at its own width,
// the rest 256 wide), repositions the scroll panel and highlights the new row.
// f42i 103 -> 55: (1) the panel size's else arm is ONE CVec2 copy of the pair at 0x571BD0 (the game's `mov eax,[g];
// mov ecx,[g+4]` + two stores), the if arm reads its .x: g_fe_571BD0 is a CVec2 now, not two floats (103 -> 60);
// (2) the 256.0 at 0x4084B0 is the .x of a .data CVec2 {256, 40}: read as a struct member it stays a load inside
// the loop as in the game (a plain float was hoisted and took the register of the 120.0 literal): 60 -> 55.
// Left at f42i (closed by h1j's SetListBar): the game keeps FeDrawListBar's address in ESI (ours stores the immediate), so `index` is spilled to [ebp+8]
// around the body's dword copies (EBX scratch, ours ESI), and x / 32.0 sit in XMM7 / XMM6 with the pitch / 120.0 in
// XMM4 / XMM5 (ours 5 / 4 and 6 / 7). No change: `s->draw = FeDrawListBar` without the local, draw declared before
// x or assigned separately, no CONV_STACK, a `sel` copy of index (55); the draw store in each arm or before the
// colour 58.
void C_vt_003AB520::Select(int index)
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
    // The list panel: top-left at (selected bar's right end, the first row's top), the height of the rows. The
    // game passes this size in ECX and the anchor in ESI (SetupPanelEx 0xFAD30: ESI = anchor, EDX = pivot, ECX =
    // size); an earlier draft had them crossed, which put the panel's top at y = 232 (the third row).
    CVec2 size;
    if (Raw<int>(0x108) != 0) {
        size.x = kLapFrameDimensionsPixels.x;
        size.y = (float)(Raw<int>(0x60) - 1) * 18.0f + (float)Raw<int>(0x60) * 32.0f - 1.9f;
    } else {
        size = kLapFrameDimensionsPixels;             // f42i: one CVec2 copy (the game's two dword moves), not two float members
    }
    CVec2 zero(0.0f, 0.0f);
    CVec2 anchor(x, 120.95f);
    ((CFeSpriteSetup *)Raw<CFeSpriteDef *>(0x30))->SetupPanelEx(&anchor, &zero, &size, 0x36, 1);
    Raw<int>(0x64) = index;
    Raw<CFeSpriteDef *>(0x68 + index * 4)->colour = g_feFade.m_selected;
    CallFeListScroll(this, Raw<int>(0x64));
    FeListUpdate(this, index);
}
void __stdcall Func_EB5E0(int count, C_vt_003AB520 *w, int rows, const unsigned short *const *cellA, const unsigned short *const *cellB, const int *carIdx, const int *frames, const unsigned short *const *texts, const unsigned short *const *titles);
void __stdcall Func_EBE20(int page, C_vt_003AB520 *w, int count, const unsigned short *const *texts);


// The lists' texts for an empty record, and the ellipsis (p5x: constant arrays in the game, in this order).

extern UTF16 g_defaultRecordName[5];            // 0x003C83D4 L"#@|^"
extern UTF16 g_feRowNames[5][9];                // 0x004688B8 (0x12 bytes per row)
extern const int g_modeTextIds3[20];            // 0x0039FB60 (five text ids per page)
void __stdcall Func_EB5E0(int count, C_vt_003AB520 *w, int rows, const unsigned short *const *cellA,
                          const unsigned short *const *cellB, const int *carIdx, const int *frames,
                          const unsigned short *const *texts, const unsigned short *const *titles);

// A signed record score as text (minus sign, then the digits with thousands separators). esc402: a function,
// not a macro: its arguments are evaluated right to left, so the score is read before the cell address
// (mode 1: `mov ecx,[rec+0x18]` before `mov eax,[esi+0xcc]`).
static __forceinline void ListSigned(UTF16 *dst, int v)
{
    if (v < 0) {
        v = -v;                         // i6x: before the sign is stored (the game's `neg` sits between load and store)
        *dst++ = g_minusSign;
    }
    IntToWStr(dst, v, 1, g_thousandSep);
}
#define LS_SIGNED(dst, val) ListSigned((dst), (val))

// Inlined twin of WStrCmp 0x1B3150 (string_001.cpp, same body): FeListScroll 0xEAC60 inlines it twice
// (esc166: the do-while keeps the loop unrotated, esc164's rule).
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

// WStrCpy with the source read through a reference. FeListScroll uses it once: it turns the base / index order of the
// copy loop behind it to the game's (m4v 1 -> 0).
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

// Row k's 16-character text cell in the widget's buffer (m_cc). FeListScroll re-reads m_cc at every use
// (`mov eax,[esi+0xcc]; add eax,off`): a hoisted buffer local took a register and pushed `this` to the stack.
static __forceinline UTF16 *ListCell(C_vt_003AB520 *w, int k)
{
    return (UTF16 *)(w->Raw<char *>(0xCC) + k * 0x20);
}

// The grey strip under the column titles of the list page (shared by the four pages).
static __forceinline void ListPanel(C_vt_003AB520 *w, CGt2dFrame *owner)
{
    CFeSpriteDef *spr = g_feFade.m_texDict.Alloc((int)owner, w->Raw<short>(8) + 1);
    CVec2 size(krUnderlineExtent, 2.0f);
    CVec2 pivot(0.0f, 0.5f);
    CVec2 anchor;                       // i6x: x and y set around the sprite store give the game's three slots
    anchor.x = krFirstX - 5.0f;
    w->Raw<CFeSpriteDef *>(0x5C) = spr;
    anchor.y = 160.0f;
    SetupGradientRect(&g_feFade.m_panelB, spr, &anchor, &pivot, &size, &g_feFade.m_panelA, 0);
}

// FUNCTION: 0x000eac60 ?FeListScroll@C_vt_003AB520@@QAEXH@Z (MATCH m4v 1 -> 0: WStrCpyRef in mode 1. History: i7x 4 -> 1: mode 0's records typed and indexed by k; left: base / index of mode 1's second copy loop; i6x 291 -> 4: anchor.y stored after the sprite,
// array declaration order cellA, cellB, carIdx, titles, frames, texts, mode 1's name read back from cellA[k], mode 0's loop
// as do / while with k++ in front of the record step, `first = cur * 5` for modes 3 / 4. Left: the base / index order of two
// [r+r] accesses in mode 1's inlined string loops and the place of mode 0's `add ebx,0x20`. Older: f43i 435 -> 396 (CONV_EXPOSE(cur): the game parks spills in cur's slot [ebp+8]); f42h 435 unchanged: tools/diffiv.py rates it SAME 2/2, both inlined WStrCmp loops already hang g_defaultRecordName off the row walker (`mov r,0x3C83D4; sub r,row`), nothing to share. The `cur` EBX homing comes from mode 0's `default: rec = (char *)cur`: with the arm deleted (rec unset) cur stays on the stack, k sits in [ebp+8] as in the game and the score is 394, but the game's `mov edi,[ebp+8]` at 0xEB30F (the default arm's load of cur into rec) is then missing, so the arm stays; `rec = *(char **)&cur` 435 (same code), the loop counter written as `cur` itself 450 (394 with rec unset); the game reads cur from memory at the `cmp eax,3` and again at the default arm, i.e. never enregisters it. w49w 437 -> 435: the mode 3/4 text ids through one `const int *ids = &g_modeTextIds3[cur * 5]` (cur read once); cur is still homed in EBX from entry (`mov ebx,[ebp+8]` at +0x11 and a reload after the free loop; the game keeps it on the stack: it reads [ebp+8] only at the mode 0 switch and the mode 3/4 tail and reuses the slot as a spill in modes 1/2) so the frame stays 0x94 vs 0xa4; FindTrackIndex / FindVehicleIndex conventions are SAME now and moved nothing. esc404: 417 -> 437 when Func_EBE20 got the game's convention (page=ECX, w on the stack): ours now homes `cur` in EBX from entry (frame 0x94 vs the game's 0xa4), the game reads it from [ebp+8] into EDX only in the mode 3/4 tail and reuses [ebp+8] as a spill slot in mode 0; the tail's text ids are indexed [cur*5*4 + table] in ours vs the game's lea eax,[cur+cur*4] + [eax*4+table] (a 2D g_modeTextIds3[4][5] was neutral); esc402 1190 -> 417, convention now the
// game's (this=ESI, ret 4): the stack `this` came from a hoisted `char *buf = m_cc` local (the game re-reads
// [esi+0xcc] at every cell use: ListCell), which took a callee-saved register; plus `case 3: case 4:` (jump
// table), ListSigned as a function (value read before the cell address), SRecords struct indexing in modes
// 1/2 (the game's loop pointer sits at row+0x13) and mode 1's title load order. Left: stack slots (frame 0x9c
// vs 0xa4; arrays: game texts -0xa0, carIdx -0x88, frames -0x74, cellA -0x60, cellB -0x48, titles -0x30 =
// declaration order ascending, ours texts, cellB, frames, carIdx, cellA, titles; ListPanel's size/anchor
// swapped), mode 1's loop pointer (game: row+0x13 in the [ebp+8] slot, name in EDI; ours row in EDI), the
// Func_EBE20 tail (its own convention: game page=ECX, w on the stack). Tried esc402: arrays declared at the
// top (neutral), reverse declaration order (neutral), m_5c store before `anchor` in ListPanel (462), the
// full g_progress expression per access instead of a `rows` pointer (506). Older: esc401: the stack `this` is a
// BODY effect, not Select's alignment context: a probe call from a plain noinline driver helper also gave
// ret 8. First draft, 2 compiles: logic follows the disassembly (free the 18 row sprites and the strip, then by page mode 1/2: the two progress record tables, 0: the per-track tables by `cur`, 3/4: the text list of Func_EBE20); the build keeps `this` and `cur` on the stack (ret 8, frame 0x9c vs the game's this=ESI, ret 4, frame 0xa4) so every later line is shifted; the game also inlines the default-name test as a WStrCmp loop in modes 1 and 2 and calls 0x1B3150 in mode 0; tried: Select calls it through a static __forceinline wrapper (esc44), no change; not tried: register homes, array order, ListPanel inline vs open-coded; esc166: the two inlined copies are the mode 1/2 tests (they precede the L"$ " copy), written WStrCmpInline(g_defaultRecordName, name): loops unrotated like the game's, 1237 -> 1190; the same twin in mode 3/4 instead was 1350)
// i3x 390 -> 291 (supersedes the array layout, the `cur` exposure and the `default: rec = (char *)cur` arm above):
// texts / cellA / cellB / list have six entries, carIdx / frames five; mode 0 has no default arm: `rec` is a second
// pointer set per arm, and the `mov edi,[ebp+8]` at 0xEB30F is the reload of its unset spill slot (guarded, UNSAFE
// FORM); modes 0 and 2 store cellA, carIdx, frames in that order. Left: the small slots (owner -8 in the game, -0x10
// here; panel size -0x14, anchor -0x24), frame 0xA4 vs 0xAC, mode 1's loop pointer and title order.
// Rebuilds the sprites of the list page after the selection moved to row `cur` (this=ESI, ret 4).
void C_vt_003AB520::FeListScroll(int cur)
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
    // i3x: the pointer arrays have six entries (the game's slots -0xA0, -0x60, -0x48), the two int ones five
    const UTF16 *cellA[6];
    const UTF16 *cellB[6];
    int carIdx[5];
    const UTF16 *titles[3];
    int frames[5];
    const UTF16 *texts[6];
    switch (Raw<int>(0xC8)) {
    case 1: {
        int idx = FindVehicleIndex(Raw<CgsID>(0x10));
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
        Func_EB5E0(3, this, 5, cellA, cellB, carIdx, frames, 0, titles);
        break;
    }
    case 2: {
        int idx = FindVehicleIndex(Raw<CgsID>(0x10));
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
                cellB[k] = cellA[k];            // esc402 BEHAVIOUR FIX: no `frames[k] = -999` here (0xEB133-0xEB13E)
            } else {
                cellA[k] = FeFitText((unsigned short (*)[9])this, k, 0, rows[k].name);
                LS_SIGNED(ListCell(this, k), rows[k].value);
                cellB[k] = rows[k].name2;     // stored, then replaced by the fitted text (0xEB18C)
                cellB[k] = FeFitText((unsigned short (*)[9])this, k, 1, cellB[k]);
            }
            texts[k] = ListCell(this, k);
        }
        Func_EB5E0(3, this, 5, cellA, cellB, carIdx, frames, texts, titles);
        break;
    }
    case 0: {
        int idx = FindTrackIndex(Raw<CgsID>(0x10));
        // Four record tables per track, picked by `cur` below.
        const SRecordTable *base = (const SRecordTable *)((char *)&g_progress + idx * 0x230);
#if defined(_M_IX86) && _MSC_VER < 1400
        const SRecordRow *rec;          // i3x: the game sets it in the four arms only (0xEB30F reloads its unset slot)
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
        for (int k = 0; k < 5; k++) {   // i7x: the record indexed by k, not a walking pointer (4 -> 1)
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
                        WStrCpy(ListCell(this, k), kNoTimeText);   // esc391 BEHAVIOUR FIX: 0x3985E8 (0xEB431), was L"--"; the score cells above are L"$ -" (0x3985FC), were L"$ "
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
        Func_EB5E0(3, this, 5, cellA, cellB, carIdx, frames, 0, titles);
        break;
    }
    case 3:
    case 4: {   // esc402 BEHAVIOUR FIX: was `default:`; the game's table (0xEB5B0) has cases 0-4 and `ja` skips modes > 4
        const UTF16 *list[6];           // i3x: cellB's slot -0x48 (six entries, 390 -> 324 alone)
        int first = cur * 5;
        for (int j = 0; j < 5; j++)
            list[j] = g_textBank->strings[g_modeTextIds3[first + j]];
        Func_EBE20(cur, this, 5, list);
        break;
    }
    }
}


template <class T> static inline T &WAt(void *p, int off) { return *(T *)((char *)p + off); }
extern "C" int __cdecl _stricmp(const char *a, const char *b);

// FeListAlloc: CFeTexDict::Alloc (0x1C6850) expanded in place, with the result kept apart from the free-list
// head (0 until a block is taken): the game keeps that zero in a register for the pop's compares and stores
// (0xEB5E0's text-cell loops).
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

// The same pop as a block taker (0 when the heap is empty); the caller stores the parent.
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

// CFeSpriteDef::SetupFontText (0x1C1B20) expanded in place.
static __forceinline void FeListText(CFeSpriteDef *spr, CFont *font, const CVec2 *anchor, const CVec2 *pivot,
                                     const CVec4 *colour, const unsigned short *text, PFN_FeSpriteDraw draw,
                                     float height)
{
    float w = HudFontTextWidth(font, text);
    int *slot = (int *)&spr->invSize;   // m1x: font, text and 1 / width all through one pointer (one each: 34, this: 18)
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

// FeListText with the anchor's x read from the layout global X (a column) at its use; y from the row's point.
// m13w: X is a template argument, not a `const float &` parameter: the compiler then knows that the sprite stores can't
// change it and loads it in front of the 1 / width store, as the game does.
template <const float &X>
static __forceinline void FeListTextAt(CFeSpriteDef *spr, CFont *font, const CVec2 *row,
                                       const CVec2 *pivot, const CVec4 *colour, const unsigned short *text,
                                       PFN_FeSpriteDraw draw, float height)
{
    float w = HudFontTextWidth(font, text);
    int *slot = (int *)&spr->invSize;   // font, text and 1 / width all through one pointer, as in FeListText
    slot[0] = (int)font;
    slot[1] = (int)text;
    CVec2 sz(w * height, height);
    ((float *)slot)[2] = 1.0f / w;
    CVec2 off(*pivot * sz);
    CVec2 *pos = &spr->pos;         // m1x: also puts the two texture searches' [base+index] in the game's order
    *pos = CVec2(X, row->y) - off;
    spr->size = sz;
    spr->colour = *colour;
    spr->draw = draw;
}

// CTexDict::Find (0x2DDF0) expanded in place.
static __forceinline CTexture *FeListFindTexture(CTexDict *dict, const char *name)
{
    for (int i = 0; i < dict->count; i++) {
        CTexture *t = dict->entries[i].tex;
        if (_stricmp(t->name, name) == 0)
            return t;
    }
    return 0;
}

// CFeSprite::SetImage (0x1C19A0) expanded in place.
static __forceinline void FeListImage(CFeSpriteDef *spr, const CVec2 *pos, const CVec2 *pivot, const CVec2 *size,
                                      const CVec4 *colour, CTexture *texture, const CVec2 *uv0, const CVec2 *uv1,
                                      int flags)
{
    CVec2 *uv = (CVec2 *)&spr->invSize; // h10w: both corners through one pointer (0xEB5E0 70 -> 61); m1x: the texture and
    ((int *)uv)[4] = (int)texture;      // the frame (+0x30, +0x34) through it too
    ((int *)uv)[5] = flags;
    uv[0] = *uv0;
    uv[1] = *uv1;
    CVec2 off = *size * *pivot;
    spr->pos = *pos - off;
    spr->size = *size;
    spr->colour = *colour;
    spr->draw = (PFN_FeSpriteDraw)Draw2DImage;
}

// h7w (72, no change kept): a template climb over the text / image helpers, the sums and the pitch read found 70 at best.
// FUNCTION: 0x000eb5e0 (m13w 43 -> MATCH, 43 forms: the column's x read straight from the global (a template argument of FeListTextAt),
// font / text / 1/w through one pointer there too, a volatile read of the pitch in loop 4; m1x 61 -> 43: FeListText and FeListImage store their run of fields through one pointer, FeListTextAt places through `CVec2 *pos`; h10w 70 -> 61: FeListImage's UV pair through one CVec2 pointer; h8w 72 -> 70: 0x4084C0 / 0x4084C8 declared as the CVec2s they are; esc592 98 -> 72: y0 written `k + g` (VC loads a sum's operands in reverse, esc578: the game
// loads g_fe_571B2C into XMM0 and adds the hoisted k in XMM6; 91 -> 72), FeListText's font/text/1-over-w stores
// through named slot locals as the matched SetupFontText 0x1C1B20 (98 -> 91). Tried: the slots in FeListTextAt too (121), only
// the 1/w slot (95), off before the slot stores (98), `float ax = x` or `CVec2 anc(x, row->y)` before the 1/w store for (a)
// (180-188: the x load then CSEs with colX[0] at the top), y0 after colX[0] (94). ddc port notes:
// scheduling/allocation rows only. The text-cell loops
// read the column x through a reference to the layout global at its use; (a) the game loads x before the 1/w store, ours
// after; (b) loop 4 keeps pitch in memory ([esp+0x64]) with 1/w in XMM6; (c) the COMPCAR1 search's [eax+esi+8] base/index order)
// Builds the rows of the 3-column list page `w` (the caller is FeListScroll 0xEAC60): `count` header
// texts, then `rows` rows of two text cells and a third cell that is either a text (texts != 0) or a
// car icon (car ids in carIdx, frame numbers in frames, -999 = the plain icon).
void __stdcall Func_EB5E0(int count, C_vt_003AB520 *w, int rows, const unsigned short *const *cellA,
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
            // matching (m13w): the pitch is read from its stack slot here (0xEBABB)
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

// h1j: CFeSprite::SetImage (0x1C19A0) with frame 0, expanded in place.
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

// h7w 121 -> 109 (template climb, 252 builds): the slot search's result in a signed char local (the game reloads goal
// and sign-extends AL before the compare). Left: the frame slot order (i, goal, goal - 1) and owner's register.
// FUNCTION: 0x000ebe20 ?Func_EBE20@@YGXHPAVC_vt_003AB520@@HPBQBG@Z (MATCH m20w 31 -> 0, 37 builds: the label sprite kept in use past its call. Older: m15w 31 unchanged, 32 builds: on the 22 form, equal arms on the slot store no effect, on the anchor's y store 88-117. m13w 31 unchanged, 36 builds: one sprite variable for both, a label helper, y or the slot first, equal arms on b after the call: 22 at best. m9w: 46 forms on top of m6x's, none below 22. m6x, not applied, 22: `t = texts[i]` right
// before the label's SetupFontText and `t ? t : t` as its argument (one register out of the rotation); left then: the label
// sprite in ECX, game ESI. i7x 45 -> 31 with FeListScroll's typed records, body unchanged; h1j 135 -> 121: the arrow sprite through the inlined SetGoalImage with by-reference vectors; tried on top: goal written out as page * 5 + i at each use 296, y written out for both anchors 180, y after the image 171, uv corners as argument temporaries 140, owner through an if 157, sprite stored without the local, texts[i] in a local, x0 + i * pitch: no change. w49ad 224 -> 135: the loop-invariant CVec2 locals (uv0, uv1, pivot, anchor.x) and `left` (g_fe_571B24) are declared INSIDE the loop body, so VC hoists them out of the loop AFTER the count guard (the game's xorps / constant loads and the six constant stores follow `jle`, `left` in XMM7), declared before the loop they were emitted above the guard (224 -> 169 -> 146; x0 stays before the loop: the game computes it before the guard and spills it to [esp+0x54]); the driver now escapes &g_fe_571BA4 (the pitch, the game reads it from memory in the loop: `mulss xmm0,[0x571ba4]`) INSTEAD of &g_fe_571B24 (escaped, `left` was re-read in the loop and the pitch hoisted into XMM7, the reverse of the game): 146 -> 141; `float y = i * pitch + x0` right after the `w+0x80+i*12 = a` store (the game's cvtsi2ss / mulss sit before the sprite field stores): 141 -> 135; left: frame slot ORDER (the game ranks i lowest [esp+0xc], owner highest [esp+0x28], page*5 [esp+0x14], page*5-1 [esp+0x24]; ours i [esp+0x28], owner [esp+0x14], page*5-1 [esp+0x10]), the game reloads i for the cvtsi2ss / texts[i] (ours holds it in EDI across the Alloc call) and keeps owner in EDI, so the slot / EDI / ECX swaps follow; tried: x0 declared after left (no change); esc404 762 -> 224,convention now the game's (page=ECX, w/count/texts on the stack, ret 0xC; was page=EAX, w=EBX, ret 8): uv0/uv1/pivot/anchor.x as CVec2 locals set before the loop (the game copies them memberwise from stack slots), the positions as by-value CVec2 operator expressions (`CVec2(left, y + 3) - size * CVec2(0, 0)`, `size * CVec2(0.5, 0.5)` copied into one `off` reused for both sprites), the re-parenting written through the widget members (the game re-reads w+0x80/0xd8 rows after every store), AddChild expanded in place (FeAddChildInline, parent stored first), `left` = 0x571B24 copied before the loop with the global escaped in the driver (the game keeps it in XMM7), owner as a ternary (one store after the join: that put page in ECX); BEHAVIOUR FIX: the label draw is Draw2DTextB 0x1C51A0 (game pushes the immediate), not g_2dTextDraw[1]. Left: register/slot choice only: the game spills x0 to [esp+0x54] and keeps 0x571B24 in XMM7 and owner in EDI with `i` in memory; ours keeps x0 in XMM7, spills `left`, keeps i in EDI and owner in memory; tried: `left` declared first (245), uv1 before uv0 (neutral, kept: the game's store order))
// Builds the goal-selector rows of the list widget `w` for `page` (five goals per page): per row an
// arrow image sprite (green when the goal is met) and a label sprite; when the widget has a second
// root node, each sprite is re-parented to its own child node placed at the sprite's pivot.
void __stdcall Func_EBE20(int page, C_vt_003AB520 *w, int count, const unsigned short *const *texts)
{
    CGt2dFrame *owner = WAt<CGt2dFrame *>(w, 0xD4) ? WAt<CGt2dFrame *>(w, 0xD4) : WAt<CGt2dFrame *>(w, 0xD0);
    float x0 = krCellY + 120.0f;
    CONV_EXPOSE(owner);                 // i3x: owner stays in its slot, `parent` takes EDI for a row (104 -> 45)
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
            signed char slot = FindGoalSlot(&g_frontEndRequest, goal - 1, WAt<int>(w, 0x64), g_fe_4A1D44);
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
        // m20w: `b` has to be in use past the call to take ESI there (the game's `mov esi,eax`): the second root is read in
        // two equal arms on a compare with it, `w` through a volatile read so that the compare folds to nothing.
        C_vt_003AB520 *row = *(C_vt_003AB520 *MATCH_VOLATILE *)&w;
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
// The bar from the bottom of the row at +sel to the bottom of the panel. The row's bottom is added up in two
// steps for the height: as one expression VC keeps it for the anchor too, the game works it out again there.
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

// FUNCTION: 0x000ec2e0 ?FeListUpdate@@YGXPAVC_vt_003AB520@@H@Z (MATCH, i1x 234 -> 0: each bar's anchor, pivot and size
// as temporaries of its own block (194), the row bottom added up in two steps so that it is not reused (0). History, 2026-11-25 222 -> 234: the bars' anchor and
// size were crossed (CFeBarSprite::Setup(anchor, pivot, size): the game passes the position [ebp-8] last at 0xEC411,
// 0xEC5AF, 0xEC6B7, 0xEC733, 0xEC888 ..), which drew the Trophies page's connector line as a 68x111 box (found by the
// PC port); re-tune with the right roles)
// w61b 400 -> 222 (insns 422 vs 431): (1) `int root2 = [0xD4]; int root = root2 ? root2 : [0xD0];` (the game stores root
// to [ebp+8] at the join, ours spilled the first load before the compare): 400 -> 392; (2) mode 1/2 without the alloc
// loop (`m_58 = 1; m_4c = Alloc(..)`, the game's straight form; the earlier 567 was with the `side` local): 392 -> 358;
// (3) FLU_SIDE loads s_ before a_ (declaration order): the index-3 and index-1/2 side-bar tails are cross-jumped again
// as the game's (one `ret 8` less per copy): 358 -> 225; (4) `size.x = 1.9f` first in the index-0 arm (the constant
// is loaded earlier): 222. Left: the game recomputes `s_->size.y + s_->pos.y` for size.y after the stores to
// pivot/size.x (ours CSEs it), `push 0x5579D0` immediates vs `push edi`, XMM/ECX numbering of the sums. Tried and
// worse: anchor.y first in the index-0 arm (235), `anchor.x = gap_` first in FLU_SIDE (225, neutral).
// w52b 560 -> 400 (insns 459 vs 431): (1) harness: the REAL CFeBarSprite::Setup 0xB52A0 (harness/frontend/widgets/
// widgets_007.febar.inc) replaces the opaque stand-in (whose this/outer registers came out swapped, this=EDI, and which
// left ESI/EDI alone): 560 -> 524 alone; (2) index 3 as `if (m_108 == 0) {ALLOC2; left; side} else {ALLOC1; left; Alloc
// 0x54; right}` (the game's shape) 524 -> 400 only with the real callee (with the stand-in it was 516/insns 481); (3) a
// mode-1/2 arm without the alloc loop (`m_58 = 1; side = Alloc; m_4c = side`, the game's shape) scored 567: the loop form
// stays; `ay_` local for the a-side sum (operand order of the s-side: size.y + pos.y as the game). Left: the game's
// `mov edi,0x5579D0` before every Setup call and `push 0x5579D0` immediates in the shared side-bar tail (0xEC733): ours
// keeps edi across the call and pushes edi, so the two side-bar copies (index 1/2, index 3) do not cross-jump: tried a
// `gap_` const local, drv-first link order, a stand-in that rewrites ESI/EDI (rep movsd: save/restore, loses `this`):
// none changed it; the 1.9 constant register is loaded late in ours (game: first, before esi).
// NONMATCHING: w33b 560 unchanged (skeleton diff 141 of 431; insns 446 vs 431). The game's control flow, from its
// disassembly: case 1/2 (0xEC7C2) has NO alloc loop (a straight `m_58 = 1; Alloc; m_4c = it`, then the 0x4C side
// bar, Alloc 0x54, then falls into the right bar); index 3 tests m_108 FIRST and has two copies of the 0x4C left bar
// (one per arm: ALLOC(2) loop + bar + side bar / ALLOC(1) loop + bar + Alloc 0x54 + right bar variant); the side
// bar (0x50, `mov eax,sel; jmp 0xEC733`) is one code copy shared by index 1/2 and index 3 (m_108 == 0), the right
// bar (0x54, `ecx=[0x30]; ebx=sel; jmp 0xEC888`) one copy shared by index 0 and mode 1/2, and the Setup call
// (0xEC8CD) shared again by the right bar variants: 7 Setup calls, 8 Alloc calls. Tried: index 3 as `if (m_108 == 0)
// {ALLOC2; left; side} else {ALLOC1; left; Alloc 0x54; right}` (the game's shape): 582, insns 481 (the side-bar
// tails of index 1/2 and 3 are no longer cross-jumped: 3 `ret 8` instead of 2), a `sel` local before the side bar
// changed nothing. Left: bar operand order (the game computes a.size.y + a.pos.y before b's), tail sharing, the
// mode-1/2 arm without the alloc loop. Older: logic follows the disassembly (frees the old bar sprites, then by mode 0/3/4 (index 0, 1-2, 3)
// or 1-2 allocates one or two new bar sprites and sets up the highlight bars from the panel A, the first
// row B, the selected row and (index 3) the third row C). Rebuilds the thin highlight bars beside the list
// panel after the selection moved to `index`. this/index: both on the stack, ret 8. See the report for the diff.
void __stdcall FeListUpdate(C_vt_003AB520 *w, int index)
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
// (esc292: MATCH by re-using `width` for the trim loop's width instead of a new local w: one variable whose
// live range spans the whole function makes the loop's `dots + width` go to a copy (movaps xmm1,xmm2;
// addss xmm1,xmm0), and the loop head then gets the game's alignment pad. Earlier best 18.)
// Copies a menu string into a 9-character table slot; cuts it with an ellipsis (U+2026) when wider than the box.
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
        WStrCat(slot, kEllipsisText); // U+2026 ellipsis (0x398608; esc320)
        return slot;
    }
    return text;
}

extern int  g_feArrowsEnabled;                // 0x004A1D70 (the `a` of the last Func_ECB60: arrows wanted)

// Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
// address order; .bss in predicted name-hash order (docs/research/bss-order.md).
// ==== end datadefs ====

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
#include "core/vec2init.h"
#include "core/vec4init.h"
extern const float g_k3A1A00 = 120.0f;                   // 0x003A1A00
UTF16 g_feRowNames[5][9];                                // 0x004688B8
int g_feArrowsEnabled = 0;                               // 0x004A1D70
// ==== end of data ====
