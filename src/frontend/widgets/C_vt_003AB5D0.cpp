// Front-end widgets / presentation (config/tu_split.csv tu 313, 0xD3F30-0xD5DD0: headers H1 H2 H3 H5 H4 H6).
// The button-prompt widget's label builders (this=EDI) and its Func_D5DA0 wrapper.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"

const float krIconSize     = 24.0f;
const float krIconTextSize = 24.0f;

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
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"
#include "frontend/feicons.h"
#include "core/textbank.h"
#include "core/conv.h"
#include "frontend/online/onlinefe.h"
#include "cg1/buddyclient.h"
#include "audio/sfxplayer.h"
#include "frontend/C_vt_003AB5D8.h"

#include "core/vec2init.h"
#include "render/graphicsmgr.h"
#include "frontend/fesprite.h"          // Draw2DTextB 0x001C51A0 (2D library text draw callback)
#include "cg1/fenode.h"
#include "net/fesprites.h"
#include "vehicle/netsnapshot.h"
#include "app/feloader.h"

// The file's own constants, in the game's order (row 312 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krBarWidth64      = 64.0f;
const float krBarHeight32     = 32.0f;
const float krButtonSize      = 30.0f;
const float krSmallButtonSize = 31.0f;
const float krPromptTextSize  = 24.0f;
const float krButtonGap       = 5.0f;
const float krHalfShown       = 0.5f;
const float krIconGap         = 3.0f;
extern const float krHintScales[11] = { 0.0f, 1.0f, 0.84f, 0.75f, 0.25f, 0.0f, 0.24f, 0.24f, 0.0f, 0.17f, 0.8f }; // 0x00397AF8: default scale per hint slot
// Hint placement order (0x397B24, .rdata): the slots in the order the layout pass visits them.
extern const int kHintOrder[11] = { 5, 8, 0, 9, 6, 7, 4, 3, 10, 2, 1 };
const float krHiddenScale     = 0.24f;

const float krIconWidth = krButtonSize;                                 // 0x00571354 30
const float krButtonRise = krSmallButtonSize;                           // 0x00571328 31
const float krShownOffsetY = krLayoutBottomEdge - krButtonRise * 0.5f;  // 0x00571364 442.5
extern const float krLeftBaseX = krIconWidth * 0.5f + 30.0f;            // 0x00571348 45
extern const float krRightLeft = krMenuPageRightEdge - krIconWidth * 0.5f; // 0x00571368 595
const float krMiddleHintMiddle = (krRightLeft - krLeftBaseX) * 0.5f + krLeftBaseX; // 0x0057134C 320
extern const float krLabelCentre = krRightLeft * 0.65f;                 // 0x00571318 386.75
const float krHiddenRowInsetY = (float)knMenuHeight + krPromptTextSize; // 0x0057131C 504
extern const float krHelpShift = krShownOffsetY - krHiddenRowInsetY;    // 0x00571394 -61.5
const CVec2 kNoticeAnchor(41.25f, 400.0f);                              // 0x00407EB0 no reader known
const CVec2 kFlagAnchor(64.0f, 368.0f);                                 // 0x00407EB8
const CVec2 kBackAnchor(64.0f, 336.0f);                                 // 0x00407EC0
const CVec2 kUpperRightAnchor(krRightLeft - 7.0f, 91.0f);               // 0x00407EC8 588
const CVec2 kLowerRightAnchor(krRightLeft - 7.0f, 119.0f);              // 0x00407ED0 588
const CVec2 kSlideAnchor(280.5f, krHiddenRowInsetY + krHelpShift);      // 0x00407ED8 442.5 (q28x: the second term is loaded first, 0x2AD860)
const CVec2 kAltAnchor(krRightLeft, 104.0f);                            // 0x00407EE0 595

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants312(float r) { return r * krIconTextSize + r * krBarWidth64 + r * krBarHeight32 + r * krButtonGap + r * krListTop; }

// ---- from C_vt_003AB4A0.cpp (tools/filemerge.py --move) ----
// FUNCTION: 0x000d3ea0
// Registers the prompt-hint widget (CB3PromptsComponent) and clears its slots (this=EAX).
void CB3PromptsComponent::Init()
{
    Register(1);
    int *a = &Raw<int>(0x1C);
    int *b = &Raw<int>(0x48);
    for (unsigned __int64 i = 0; i < 11; i++) {
        a[i] = 0;
        b[i] = 0;
    }
    int *c = &Raw<int>(0x74);
    int *d = &Raw<int>(0x88);
    c[0] = 0;
    d[0] = 0;
    c[1] = 0;
    d[1] = 0;
    c[2] = 0;
    d[2] = 0;
    c[3] = 0;
    d[3] = 0;
    c[4] = 0;
    d[4] = 0;
    Raw<int>(0x9C) = 0;
    Raw<int>(0xA0) = 0;
}
// ---- end of it ----

typedef CFeSpriteDef *CFeSpritePtr;

// Hint rows: a text sprite at +0x1C + slot*4 and its button glyph at +0x48 + slot*4. Opened by Func_D4700.
// FUNCTION: 0x000d3f30 ?AddHint@CB3PromptsComponent@@QAEXHHM@Z
// Adds a button hint to the prompts bar: a button sprite plus its text label for the given slot, placed by
// scale (negative = use the slot's default); the label goes left or right of the button depending on the side.
void CB3PromptsComponent::AddHint(int textId, int slot, float scale)
{
    int layer = m_layer;
    int texId = g_feFade.m_texDict.m_textureId;
    if (scale < 0.0f)
        scale = krHintScales[slot];
    float pivotX = 0.0f;
    float buttonX = (krRightLeft - krLeftBaseX) * scale + krLeftBaseX;
    float posY = krHiddenRowInsetY;
    if (g_feFade.m_phase == 5)
        posY = krHiddenRowInsetY + krHelpShift;
    float textX;
    float halfWidth = 0.5f * g_feButtonSizes[slot].x + 5.0f;
    if (scale > krHalfShown) {
        pivotX = 1.0f;
        textX = buttonX - halfWidth;
    } else
        textX = halfWidth + buttonX;
    if (!Raw < CFeSpritePtr > (0x1C + slot * 4))
        Raw < CFeSpritePtr > (0x1C + slot * 4) = g_feFade.m_texDict.Alloc(texId, layer);
    CVec2 textPivot(pivotX, 0.5f);
    CVec2 textPos(textX, posY);
    Raw < CFeSpritePtr > (0x1C + slot * 4)->SetupFontText(g_k3A35C4, g_graphicsManager.m_font, &textPos, &textPivot, &g_feFade.m_fade2, g_textBank->strings[textId], (PFN_FeSpriteDraw)Draw2DTextB);
    if (!Raw < CFeSpritePtr > (0x48 + slot * 4))
        Raw < CFeSpritePtr > (0x48 + slot * 4) = g_feFade.m_texDict.Alloc(texId, layer);
    CVec2 buttonPivot(0.5f, 0.5f);
    CVec2 buttonPos(buttonX, posY);
    Raw < CFeSpritePtr > (0x48 + slot * 4)->SetupButton(&buttonPos, &buttonPivot, slot);
}

// FeFree with the layer table g_feFade.m_texDict.m_layers (0x557A4C) indexed by byte offset.
static __forceinline void FreeSpriteLayer(void *mem, int layer)
{
    CFeBlock *block = (CFeBlock *)mem - 1;
    CFeBlockList *list = (CFeBlockList *)((char *)&g_feFade.m_texDict.m_layers->blocks + layer * sizeof(CFeHeapLayer));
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

// w49ai: the free with the layer given as a byte offset into the layer table. Release computes the offset
// (layer * 16) once per iteration and hands it to both frees: VC then shares the shift as the game does and folds
// the +4 into each free's lea (a layer index here made it share layer*16+4 instead: 179 -> 123).
static __forceinline void FreeSpriteAtOffset(void *mem, int off)
{
    CFeBlock *block = (CFeBlock *)mem - 1;
    CFeBlockList *list = (CFeBlockList *)((char *)g_feFade.m_texDict.m_layers + off + offsetof(CFeHeapLayer, blocks));
    if (block->next)
        block->next->prev = block->prev;
    if (block->prev) {
        block->prev->next = block->next;
        block->prev = 0;
    } else {
        list->used = block->next ? block->next : 0;     // i4w: the null test sets the ECX / EDX order of the push
    }
    block->next = list->heap->freeList;
    if (block->next)
        block->next->prev = block;
    list->heap->freeList = block;
}

// The same free with the layer's list formed before the block (Release's order).
static __forceinline void FreeSpriteInLayer(int layer, void *mem)
{
    CFeBlockList *list = &g_feFade.m_texDict.m_layers[layer].blocks;
    CFeBlock *block = (CFeBlock *)mem - 1;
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

void BuildPromptLabelFlag(CB3PromptsComponent *w, bool flag);   // 0xD44D0
void BuildPromptLabelLeft(CB3PromptsComponent *w);              // 0xD42E0
void BuildPromptLabelAlt(CB3PromptsComponent *w);               // 0xD4080
void BuildPromptLabelRight(CB3PromptsComponent *w);             // 0xD43D0

// Prompt labels: a text sprite and a button glyph beside it, each allocated on first use in the
// layer of the widget. Only called from Func_D4700 (this=EDI).

// FUNCTION: 0x000d4080 BuildPromptLabelAlt (m2x 9 -> 0, MATCH: an equal-arm ternary on the load of `half`; before that, xmm register assignment only: the game keeps the anchor x in xmm1 with a copy in xmm6 for the button anchor, we get xmm6=x and the copy in xmm0, and builds the button anchor from xmm6/xmm5 into [ebp-0x10]; tried: CVec2 anchor copy, float locals ax/ay, ay-first, x in place, -half+ax; esc11: also tried ax loaded first, x = ax; x -= half, textPos(ax - half), CVec2 anchor copy of kAltAnchor, re-reading the global for the anchor, x declared at its use; sv53: x loaded then copied to bx before x -= half gives 9 (x now in xmm1 like the game, remaining: half/0.5 in xmm1/xmm4 vs game xmm0, 1.0f in xmm1 vs xmm0); textPos copy of anchor CVec2 (73), anchor at top (21), half after loads, pointer to kAltAnchor, scoped text block, reuse pivot/textPos for button: all worse or same; suspect: half's first-use order vs x; best score 9; esc325: class register tie: 8 orders of the x/y/bx/half statements all 9, one-expression text x (15), and the widget_standins FE_FONTTEXT_GAMEBODY SetupFontText in place of the driver's own stand-in (9))
// w20c (still 9): the twins 0xD43D0/0xD42E0 pass g_feLayoutPos[n] straight to SetupButton; Alt's copy ({bx, y}) is
// the one difference. Their shape (`labelX = pos.x - (size*0.5+5)`, anchor re-read or copied) gives 15 / 45, in-place
// textPos.x -= half 57, y-first / half-first / size-first orders 9 (the identical rows: game x=xmm1 half=xmm0, ours swapped).
// f38k (still 9, 91 forms, build/agent_f38k/d4080_a.py .. d4080_d.py): the statement order of x / y / bx / half
// never changes the code (the locals are forwarded: 3 half spellings x 2 orders x 5 x forms x 2 y forms, the kept
// form is the only 9); half through a forceinline helper taking the size by value / index / reference / pointer,
// called at the use, into a local or first: 9; bx read from the global apart from x: 9 when it is declared before
// the subtraction, 16 after; the pivot / textPos declarations moved up (23-58); CVec2 operator forms 99-110. The
// matched twin BuildPromptLabelRight has the same expression with x = XMM0, half = XMM1 (half loaded first); here
// the game loads x first and gives it XMM1: in both the first of the two loads emitted takes XMM1.
void BuildPromptLabelAlt(CB3PromptsComponent *w)
{
    int layer = w->m_layer;
    int texId = g_feFade.m_texDict.m_textureId;
    float x = kAltAnchor.x;
    float y = kAltAnchor.y;
    float bx = x;
    // m2x: both arms are the same load, and no test is left in the code: it only gives `half` XMM0 and x XMM1, as in the game.
    float half = w ? g_feButtonSizes[3].x : g_feButtonSizes[3].x;
    half = half * 0.5f + 5.0f;
    x -= half;
    if (!w->Raw<CFeSpritePtr>(0x28))
        w->Raw<CFeSpritePtr>(0x28) = g_feFade.m_texDict.Alloc(texId, layer);
    CVec2 pivot(1.0f, 0.5f);
    const unsigned short *text = g_textBank->strings[0xBFA];
    CVec2 textPos(x, y);
    w->Raw<CFeSpritePtr>(0x28)->SetupFontText(g_k3A35C4, g_graphicsManager.m_font, &textPos, &pivot, &g_feFade.m_fade2, text, (PFN_FeSpriteDraw)Draw2DTextB);
    if (!w->Raw<CFeSpritePtr>(0x54))
        w->Raw<CFeSpritePtr>(0x54) = g_feFade.m_texDict.Alloc(texId, layer);
    CVec2 btnPivot(0.5f, 0.5f);
    CVec2 anchor(bx, y);
    w->Raw<CFeSpritePtr>(0x54)->SetupButton(&anchor, &btnPivot, 3);
}

// FUNCTION: 0x000d4180 ?Func_D4180@CB3PromptsComponent@@QAEX_N@Z
// Sets up a prompt's label text and button icon sprites; the alternate layout (slot 5) or the default one (slot 1).
// (esc81: the pivots are declared in each arm; one pivot in a block before the `if` got a slot of its own.)
void CB3PromptsComponent::Func_D4180(bool useAltLayout)
{
    int layer = m_layer;
    int texId = g_feFade.m_texDict.m_textureId;
    if (!Raw<CFeSpritePtr>(0x78))
        Raw<CFeSpritePtr>(0x78) = g_feFade.m_texDict.Alloc(texId, layer);
    float textOffsetX = g_feButtonSizes[5].x * 0.5f + 5.0f;
    if (useAltLayout) {
        const unsigned short *label = g_textBank->strings[0x14];
        CVec2 textPivot(0.0f, 0.5f);
        CVec2 textPos(kSlideAnchor.x + textOffsetX, kSlideAnchor.y);
        Raw<CFeSpritePtr>(0x78)->SetupFontText(g_k3A35C4, g_graphicsManager.m_font, &textPos, &textPivot, &g_feFade.m_fade2, label, (PFN_FeSpriteDraw)Draw2DTextB);
    } else {
        const unsigned short *label = g_textBank->strings[0x14];
        CVec2 textPivot(0.0f, 0.5f);
        CVec2 textPos(kFlagAnchor.x + textOffsetX, kFlagAnchor.y);
        Raw<CFeSpritePtr>(0x78)->SetupFontText(g_k3A35C4, g_graphicsManager.m_font, &textPos, &textPivot, &g_feFade.colour, label, (PFN_FeSpriteDraw)Draw2DTextB);
    }
    if (!Raw<CFeSpritePtr>(0x8C))
        Raw<CFeSpritePtr>(0x8C) = g_feFade.m_texDict.Alloc(texId, layer);
    if (useAltLayout) {
        CVec2 buttonPivot(0.5f, 0.5f);
        Raw<CFeSpritePtr>(0x8C)->SetupButton(&kSlideAnchor, &buttonPivot, 5);
    } else {
        CVec2 buttonPivot(0.5f, 0.5f);
        Raw<CFeSpritePtr>(0x8C)->SetupButton(&kFlagAnchor, &buttonPivot, 5);
    }
}

// FUNCTION: 0x000d42e0
void BuildPromptLabelLeft(CB3PromptsComponent *w)
{
    int layer = w->m_layer;
    int texId = g_feFade.m_texDict.m_textureId;
    float x = g_feButtonSizes[3].x * 0.5f + 5.0f;
    x += kBackAnchor.x;
    if (!w->Raw<CFeSpritePtr>(0x7C))
        w->Raw<CFeSpritePtr>(0x7C) = g_feFade.m_texDict.Alloc(texId, layer);
    const unsigned short *text = g_textBank->strings[0x147];
    CVec2 pivot(0.0f, 0.5f);
    CVec2 textPos(x, kBackAnchor.y);
    w->Raw<CFeSpritePtr>(0x7C)->SetupFontText(g_k3A35C4, g_graphicsManager.m_font, &textPos, &pivot, &g_feFade.colour, text, (PFN_FeSpriteDraw)Draw2DTextB);
    if (!w->Raw<CFeSpritePtr>(0x90))
        w->Raw<CFeSpritePtr>(0x90) = g_feFade.m_texDict.Alloc(texId, layer);
    CVec2 btnPivot(0.5f, 0.5f);
    w->Raw<CFeSpritePtr>(0x90)->SetupButton(&kBackAnchor, &btnPivot, 3);
}

// FUNCTION: 0x000d43d0
// Build the right-hand prompt: a text label and its button icon, anchored at the fourth layout position.
void BuildPromptLabelRight(CB3PromptsComponent *prompts)
{
    int layer = prompts->m_layer;
    int texId = g_feFade.m_texDict.m_textureId;
    float labelX = kLowerRightAnchor.x - (g_feButtonSizes[3].x * 0.5f + 5.0f);
    if (!prompts->Raw<CFeSpritePtr>(0x84))
        prompts->Raw<CFeSpritePtr>(0x84) = g_feFade.m_texDict.Alloc(texId, layer);
    const unsigned short *labelText = g_textBank->strings[0x1C7];
    CVec2 labelPivot(1.0f, 0.5f);
    CVec2 labelPos(labelX, kLowerRightAnchor.y);
    prompts->Raw<CFeSpritePtr>(0x84)->SetupFontText(g_k3A35C4, g_graphicsManager.m_font, &labelPos, &labelPivot, &g_feFade.colour, labelText, (PFN_FeSpriteDraw)Draw2DTextB);
    if (!prompts->Raw<CFeSpritePtr>(0x98))
        prompts->Raw<CFeSpritePtr>(0x98) = g_feFade.m_texDict.Alloc(texId, layer);
    CVec2 buttonPivot(0.5f, 0.5f);
    prompts->Raw<CFeSpritePtr>(0x98)->SetupButton(&kLowerRightAnchor, &buttonPivot, 3);
}

// FUNCTION: 0x000d44d0
// Builds the prompts component's label sprite (text string 0x1C5 or 0x1C6 by flag) and its button sprite.
void BuildPromptLabelFlag(CB3PromptsComponent *prompts, bool flag)
{
    int layer = prompts->m_layer;
    int texDictId = g_feFade.m_texDict.m_textureId;
    int stringId = flag ? 0x1C5 : 0x1C6;
    float labelX = kUpperRightAnchor.x - (g_feButtonSizes[8].x * 0.5f + 5.0f);
    if (!prompts->Raw<CFeSpritePtr>(0x80))
        prompts->Raw<CFeSpritePtr>(0x80) = g_feFade.m_texDict.Alloc(texDictId, layer);
    const unsigned short *text = g_textBank->strings[stringId];
    CVec2 labelPivot(1.0f, 0.5f);
    CVec2 labelPos(labelX, kUpperRightAnchor.y);
    prompts->Raw<CFeSpritePtr>(0x80)->SetupFontText(g_k3A35C4, g_graphicsManager.m_font, &labelPos, &labelPivot, &g_feFade.colour, text, (PFN_FeSpriteDraw)Draw2DTextB);
    if (!prompts->Raw<CFeSpritePtr>(0x94))
        prompts->Raw<CFeSpritePtr>(0x94) = g_feFade.m_texDict.Alloc(texDictId, layer);
    CVec2 buttonPivot(0.5f, 0.5f);
    prompts->Raw<CFeSpritePtr>(0x94)->SetupButton(&kUpperRightAnchor, &buttonPivot, 8);
}

// FUNCTION: 0x000d45e0
// Lays out one prompt entry: its label text sprite (offset 21 right of the anchor) and the
// flag box sprite at the anchor, creating the sprites on first use.
void CB3PromptsComponent::Func_D45E0(int textId, bool flag)
{
    int layer = m_layer;
    int texDictId = g_feFade.m_texDict.m_textureId;
    float anchorX = krLabelCentre;
    float anchorY = krHiddenRowInsetY;
    if (!flag)
        anchorX = krMiddleHintMiddle;
    if (g_feFade.m_phase == 5)
        anchorY = krHelpShift + krHiddenRowInsetY;
    if (!Raw<CFeSpritePtr>(0x9C))
        Raw<CFeSpritePtr>(0x9C) = g_feFade.m_texDict.Alloc(texDictId, layer);
    const unsigned short *text = g_textBank->strings[textId];
    CVec2 textPivot(0.0f, 0.5f);
    CVec2 textPos(anchorX + 21.0f, anchorY);
    Raw<CFeSpritePtr>(0x9C)->SetupFontText(g_k3A35C4, g_graphicsManager.m_font, &textPos, &textPivot, &g_feFade.m_fade2, text, (PFN_FeSpriteDraw)Draw2DTextB);
    if (!Raw<CFeSpritePtr>(0xA0))
        Raw<CFeSpritePtr>(0xA0) = g_feFade.m_texDict.Alloc(texDictId, layer);
    CVec2 boxPivot(0.5f, 0.5f);
    CVec2 boxAnchor(anchorX, anchorY);
    Raw<CFeSpritePtr>(0xA0)->SetupFlagBox(&boxAnchor, &boxPivot, Raw<int>(0x18));
}

// esc692: Func_D4700's AddHint / Func_D45E0 calls go through inline candidates. Func_D4700 is a plain frame with
// ~190 callers, 14 of whose objects hold aligned functions; each took `this` out of EBX for AddHint 0xD3F30 and
// Func_D45E0 0xD45E0 in the whole-program link (hubscan depth 2). One esc568 cut here, below every caller,
// instead of one wrapper per aligned caller (esc602).
static __forceinline void PromptsAddHint(CB3PromptsComponent *w, int textId, int slot, float scale)
{
    w->AddHint(textId, slot, scale);
}
static __forceinline void PromptsFlagBox(CB3PromptsComponent *w, int textId, bool flag)
{
    w->Func_D45E0(textId, flag);
}

// FUNCTION: 0x000d4700 ?Func_D4700@CB3PromptsComponent@@QAE_N_KH@Z
// (ddc: matches with D4C80 pinned as a plain thiscall in the driver (this=ECX at both game sites). History: sv62_04 best score 10, only the Func_D4C80 call differed. sv62_04 fixed: `Has*() ? true : false` gives the game's test/setne; Has* stand-ins shaped like the real bodies give this=EDI. Older note: the game calls the three CBuddyClient::Has* queries with this=EDI (0x57C1CC, loaded once) and normalises each result (`test al,al / setne`) before the +0xB0..+0xB2 stores; the harness stand-ins take this on the stack and store al directly; everything before (entry, the 64-bit flag tests, xmm7 = -1.0f, the fade switch, all hint chains) matches since esc67's (unsigned __int64 flags, int c) signature. Earlier tries: {a,b} combined by shifts vs a 64-bit view of &a, fade if-chain forms)
// Opens the button-prompt overlay for the 64-bit prompt-flag mask (extra is stored with it): adds a
// hint for each flag that is set. (this and flags on the stack, extra in EDX, ret 0xC)
bool CB3PromptsComponent::Func_D4700(unsigned __int64 promptFlags, int extra)
{
    CONV_STACK_THIS();
    CONV_STACK(promptFlags);
    int stringId;                      // left unassigned on the paths where no flag matched
    m_active = true;
    m_0B = false;
    Raw<unsigned __int64>(0x10) = promptFlags;
    Raw<int>(0x18) = extra;
    Raw<bool>(0xAC) = false;
    float fadeAlpha;
    switch (g_feFade.m_phase) {
    case 2: case 3: case 4:
        fadeAlpha = g_feFade.m_progress * 0.4f;
        break;
    case 5:
        fadeAlpha = 0.4f;
        break;
    default:
        fadeAlpha = 0.0f;
        break;
    }
    Raw<float>(0xA8) = fadeAlpha;
    if (promptFlags & 0x419E9003) {
        if (promptFlags & 1)
            stringId = 0x13D;
        else if (promptFlags & 2)
            stringId = 0x13E;
        else if (promptFlags & 0x1000)
            stringId = 0x1AC;
        else if (promptFlags & 0x8000)
            stringId = 0x1AD;
        else if (promptFlags & 0x20000)
            stringId = 0x148;
        else if (promptFlags & 0x800000)
            stringId = 0x2F2;
        else if (promptFlags & 0x40000)
            stringId = 0x2ED;
        else if (promptFlags & 0x80000)
            stringId = 0x258;
        else if (promptFlags & 0x100000)
            stringId = 0x146;
        else if (promptFlags & 0x1000000)
            stringId = 0x82;
        else if (promptFlags & 0x40000000)
            stringId = 0xBFB;
        PromptsAddHint(this,stringId, 0, -1.0f);
    }
    unsigned __int64 flags = Raw<unsigned __int64>(0x10);
    if (flags & 0x1C00020681CULL) {
        if (flags & 4)
            stringId = 0x13F;
        else if (flags & 8)
            stringId = 0x140;
        else if (flags & 0x10)
            stringId = 0x144;
        else if (flags & 0x800)
            stringId = 0x1AB;
        else if (flags & 0x4000)
            stringId = 0x1A9;
        else if (flags & 0x2000)
            stringId = 0x1AD;
        else if (flags & 0x200000)
            stringId = 0x2F1;
        else if (flags & 0x4000000000ULL)
            stringId = 0xC3D;
        else if (flags & 0x8000000000ULL)
            stringId = 0xBF6;
        else if (flags & 0x10000000000ULL)
            stringId = 0xC4D;
        PromptsAddHint(this,stringId, 1, -1.0f);
    }
    if (Raw<unsigned __int64>(0x10) & 0x480) {
        float scale = -1.0f;
        if (Raw<unsigned __int64>(0x10) & 0x400)
            stringId = 0x396;
        else if (Raw<unsigned __int64>(0x10) & 0x80) {
            scale = krHiddenScale;
            stringId = 0x145;
        }
        PromptsAddHint(this,stringId, 2, scale);
    }
    if (Raw<unsigned __int64>(0x10) & 0x4000000)
        PromptsAddHint(this,0x986, 6, -1.0f);
    if (Raw<unsigned __int64>(0x10) & 0x200)
        Func_D4180(0);
    if (Raw<unsigned __int64>(0x10) & 0x400000)
        Func_D4180(1);
    if (Raw<unsigned __int64>(0x10) & 0x2000000)
        BuildPromptLabelLeft(this);
    if (Raw<unsigned __int64>(0x10) & 0x2000000000ULL)
        BuildPromptLabelAlt(this);
    if (Raw<unsigned __int64>(0x10) & 0x20000000)
        BuildPromptLabelRight(this);
    if (Raw<unsigned __int64>(0x10) & 0x18000000)
        BuildPromptLabelFlag(this, (Raw<unsigned __int64>(0x10) & 0x10000000) == 0x10000000);
    if (Raw<unsigned __int64>(0x10) & 0x20) {
        stringId = 0x143;
        PromptsAddHint(this,stringId, 3, -1.0f);
    }
    if (Raw<unsigned __int64>(0x10) & 0x1000000040ULL) {
        if (Raw<unsigned __int64>(0x10) & 0x40)
            stringId = 0x13;
        else if (Raw<unsigned __int64>(0x10) & 0x1000000000ULL)
            stringId = 0xBF0;
        PromptsAddHint(this,stringId, 4, -1.0f);
    }
    if (Raw<unsigned __int64>(0x10) & 0x10000)
        PromptsAddHint(this,0x411, 4, -1.0f);
    if (Raw<unsigned __int64>(0x10) & 0x100)
        PromptsFlagBox(this, 0x141,(Raw<unsigned __int64>(0x10) & 0x80000000) != 0);
    if (Raw<unsigned __int64>(0x10) & 0x80000000)
        PromptsAddHint(this,0x9CF, 7, -1.0f);
    if (Raw<unsigned __int64>(0x10) & 0x100000000ULL)
        PromptsAddHint(this,0x28, 9, -1.0f);
    if (Raw<unsigned __int64>(0x10) & 0x200000000ULL)
        PromptsAddHint(this,0x29, 9, -1.0f);
    if (Raw<unsigned __int64>(0x10) & 0x400000000ULL)
        PromptsAddHint(this,0x20, 10, -1.0f);
    if (Raw<unsigned __int64>(0x10) & 0x800000000ULL)
        PromptsAddHint(this,0xBE2, 9, -1.0f);
    Raw<bool>(0xB0) = g_buddyClient.HasMessages() ? true : false;
    Raw<bool>(0xB1) = g_buddyClient.HasGameInvites() ? true : false;
    Raw<bool>(0xB2) = g_buddyClient.HasFriendRequests() ? true : false;
    Func_D4C80();
    Slot0(0);
    return true;
}


// A hint slot takes part in the layout when it has a button sprite and its text sprite is not above 416.
static __forceinline bool HintVisible(CB3PromptsComponent *w, int slot)
{
    if (!w->Raw<CFeSpritePtr>(0x48 + slot * 4))
        return false;
    return !(416.0f > w->Raw<CFeSpritePtr>(0x1C + slot * 4)->pos.y);
}
static __forceinline int FindPrevHint(CB3PromptsComponent *w, int i)
{
    int j = i - 1;
    while (j >= 0 && !HintVisible(w, kHintOrder[j]))
        j--;
    return j;
}
// esc683: the invite/message cue through an inline candidate. Slot0 0xD5180 is an aligned frame; its direct
// Play calls took FindSound 0x1C9E50's id out of EBX for the whole program (hubscan depth 2). esc568's rule.
static __forceinline void PromptsNotifyCue()
{
    g_sfx.Play(g_sfx.m_channelB, 0x937D5199EDFC0000ui64, 0.5f, 1.0f, false, 0.0f);
}
static __forceinline int FindNextHint(CB3PromptsComponent *w, int i)
{
    int j = i + 1;
    while (j < 11 && !HintVisible(w, kHintOrder[j]))
        j++;
    return j;
}

// The slot's text sprite, read from the slot again at each use (Func_D4C80).
static __forceinline CFeSpriteDef *SlotText(CB3PromptsComponent *w, int slot)
{
    return w->Raw<CFeSpritePtr>(0x1C + slot * 4);
}
// Room between two text sprites (Func_D4C80), less the 5 pixel margin: right edge to right edge.
static __forceinline float RightEdge(const CFeSpriteDef *s)
{
    return s->size.x + s->pos.x;
}
// n3x: the two edges are values of their own here, the other sprite's first. As `RightEdge(other) < RightEdge(text)` the text's sum comes first.
static __forceinline bool EndsBeyond(const CFeSpriteDef *text, const CFeSpriteDef *other)
{
    float otherEnd = other->size.x;
    otherEnd += other->pos.x;
    float textEnd = text->size.x;
    textEnd += text->pos.x;
    return otherEnd < textEnd;
}
static __forceinline float RightEdgeGap(const CFeSpriteDef *text, const CFeSpriteDef *other)
{
    return RightEdge(text) - RightEdge(other) - 5.0f;
}

// FUNCTION: 0x000d4c80 (MATCH n3x 12 -> 0, 11 builds, plain C++: the text sprite is the local `hint` in both arms (12 -> 6). The compiler splits that local
// and reads each piece again from the slot, which gives the game's registers at the 0xA0 test, +0x9C before the text pointer at +1C8 and the button's x
// before the text pointer at 0xD50A5 (m59x's helper with a null test after the read is gone). EndsBeyond builds each edge up in a local (6 -> 0): the
// test and the limit must not be one expression, or the text's sum comes first (24). `hint` in the anchor lines or in the last block: 141-275.
// m59x 19 -> 12, 56 builds. Tried: the limit once behind the choice of the sprite (120), the 0x9C / 0xA0
// sprites in variables (25-141: 0x9C in a variable gives the game's order there, but the two sums change places), edges behind a test of j (12-296).
// m55x 85 -> 19, 63 builds: a plain loop over kHintOrder[i]. The game's three loop values (i - 1, 10 - i,
// &kHintOrder[i]) are made by the compiler's strength reducer, and that skips a loop of more than 100 basic blocks (C2.Dll 0x1079A52A, limit
// 0x108A91C4): 111 with the searches in helpers (each `return 0;` is a block of its own in all 12 unrolled steps), 99 written out with
// `continue`. j, e and limit, unset, read the slot that holds 10, as in the game. Left are 11 rows, registers and load order only: the text sprite is in
// ESI and the other one in EDI at the 0xA0 test (ours the other way round: register keys 40 and 46), +0x9C is loaded before the text at its
// test, and the last button's x is read before the text pointer (0xD50A9, the only place in the game with that order). Tried for them: operand
// order, helpers, `text` / `edge` / `limit` variables (19-91), getters by value (263-334), a struct view with arrays (32: +0x9C first, but in ESI),
// kHintOrder[i] in place of `slot` (255). l3x: the right-edge test and the limits in small helpers that take both
// sprites (EndsBeyond, RightEdgeGap: the sprite of the test stays in ESI for the limit), j / e unset as in the game
// (older compilers only; the #else keeps 10). Older: i8w 243 -> 157: a `hint` local again for the first test and both anchors, read through
// kHintOrder[i] while `slot` comes from `ord` (two values, so the pointer dies early and EBX = slot as in the game), the
// slot's text through SlotText, the first forward search in NextHint, one local for the scaled sprite; ~380 forms. The
// loop counted from -1 (`prev`) 155, j/e unset 146. Left: the game's three loop values (i-1, 10-i, &kHintOrder[i]; ours
// i and ord), the sum order of the 0xA0 test, EDI/ESI in the limit arms. h16w 292 -> 243: the limit worked out in each arm of the right-aligned half (the
// game's merged copies), the first test in an inline helper and no hint local, so EBX holds the slot as in the game; 1150
// builds. `int e, j;` without a value gives 232 but j would be read unset (esc632). h12w 496 -> 292: VisibleHintButton reads the button slot again for its result (the
// game's `test edi,edi; jne` after the height test in every search), the slot's text sprite is re-read instead of kept
// in `mine` / `t`. Left: the loop variable (the game counts i-1 from -1 beside a 10-i trip count and &kHintOrder[i]:
// ours i, i+1, 11-j), the hint pointer (ours stays in EBX and in a stack slot, the game's dies early and EBX = slot).
// Plain kHintOrder[i] gives the game's three loop values but scores 328+; HintText(slot) inline or no `hint` local: no
// change. Older: w61a 496 kept: the game's e/j/limit are READ-BEFORE-WRITE locals taking the first IV slot's value (prologue mov [ebp-0x10],0xa; eax/edx/xmm0 loaded from it): `int e, j;` uninitialised gives that shape (488) but our slot holds `ord`, so the explicit `= 10` stays for behaviour; the loop var as k = i - 1 (k < 10, i = k + 1) 477 (contrived, not kept), index form 507, `?:` / early-return-with-reload VisibleHintButton 496 unchanged; w52j 513 -> 496 (insns 343 ours / 372 game): the outer loop walks `const int *ord = kHintOrder` (`i++, ord++`, slot = *ord), the game's [ebp-0xc] = &kHintOrder[i] induction variable (the game's unrolled backward search starts from it: `mov esi,[ebp-0xc]; add esi,-0xc`; ours still derives it from j); tried w52j, no change or worse: the button pointer re-read through `(&Raw(0x48))[slot]` / a btn[] base / `?:` returns / a bool `has` / separate sprite locals in VisibleHintButton (VC folds the second test in every spelling: 340-343 insns), `ord[j - i]` or a q-- pointer in the backward searches (359-363 insns, 515-561), i counted from -1 (`k`, 487 but contrived, not kept), a `10 - i` local (no change); w48j 966 -> 513 (insns 340 ours / 372 game, skeleton diff 118): (1) HARNESS: the driver pinned Func_D4C80 (PIN_METHOD) although the game never takes its address; a pinned function counts as externally callable, so LTCG did not treat its entry as aligned and gave it an ESP frame; unpinned it gets the game's `push ebp; mov ebp,esp; sub esp,0x58` (alignscan: `EBP frame without and esp`, entry-aligned, both callers aligned): 966 -> 865; (2) both SECOND neighbour searches (the ones after the first, x4-unrolled, search) are plain loops that work out the result AT the match and break: the left arm `limit = p48[e]->pos.x - mine->pos.x - 5` inside the loop with `if (j == 11) limit = g_fe_57132c` after it, the right arm `ref = 0.5f < scale[e] ? p48 : p1c` inside the loop (ref starts 0) then `j < 0 ? const : calc`: 855 -> 522 (the loops stop being unrolled, as the game's); (3) `pivot = CVec2(g_k3B168C[0], 0.5f)` (harness consts.nogl.cpp, 865 -> 855) and `0.5f >= g_hintScale[e]` instead of `!(0.5f < ..)` (the game compares `comiss 0.5, [scale]`): 522 -> 513. Left: the game's redundant second pointer test in every search step (`test edi,edi; je; ..; ja next; test edi,edi; jne found`: ours emits `jbe found`; VisibleHintButton as pointer, bool + ternary, `inline` instead of __forceinline, `&& Raw()` all measured: no change or worse (439 insns)), the loop's three stack induction variables ([ebp-0xc] = &kHintOrder[i], [ebp-8] = i-1, [ebp-0x10] = 10-i; ours keeps i, slot and the hint pointer in slots) and the hoisted constants (game xmm3..xmm6 = 416, 0.5, 5.0, limit const; ours hoists one more). Older: decompiled from the asm, never compared line for line: the game unrolls the neighbour searches x4 and keeps xmm3/xmm4/xmm5/xmm6 as hoisted constants; the slot-0 special case leaves the search index stale in the game; tried: first compile only; w43c, 966 unchanged, insns 372 game / 415 ours: (1) the game's neighbour searches test the button pointer TWICE (`test edi,edi; je next; comiss y; ja next; test edi,edi; jne found`, five sites, all four unrolled steps and the remainder loops): VisibleHintButton (tests the pointer again after the height check) compiles to the SAME code as HintVisible here (VC folds the second test: the loops use it now, 966, 415 insns either way), and `HintVisible(..) && Raw(0x48 + e*4)` folds too; the redundant test is what makes the game's loop bodies 9 instead of 6 instructions and is the main part of the 43-instruction gap; (2) the game has an EBP frame (`push ebp; mov ebp,esp; sub esp,0x58`, no `and`), ours is ESP-based; CONV_ALIGN_OBJ() did not give it (968); the game's CVec2 anchor/pivot are written through a stack bounce (`movss [ebp-0x28],xmm0; mov edx,[ebp-0x28]; mov [ebp-0x18],edx`) and the loop keeps three induction variables in stack slots ([ebp-0xc] = &kHintOrder[i], [ebp-8] = i-1, [ebp-0x10] = 10-i; `mov [ebp-0x10],10` is loaded into EAX, EDX and XMM0: e, j and limit start from one slot); (3) the game lays the right-aligned (size + pos) arm FIRST (`comiss 0.5,[scale]; jae left`), written `if (0.5f < scale && !(slot == 2 && flag)) {right} else {left}`: worse (991, skeleton 233 -> 285), reverted; (4) the right arm's second search computes `ref` and the limit inside the loop at the match (`goto` the limit expression), the left arm's second search computes the limit at the match too (`if (iVar4 == 0xb) limit = fVar2` after the loop): not tried)
// Squeezes each visible hint's text sprite so it doesn't run into its neighbour: for every slot in
// kHintOrder it finds the nearest visible neighbour (before it for right-aligned hints, after it for
// left-aligned ones) and, when the text is wider than the room, scales it down about its anchor.
// this=ECX (kept).
void CB3PromptsComponent::Func_D4C80()
{
    // esc632 behaviour fix: e and j start at 10 (game `mov [ebp-0x10],0xa` at 0xD4CA7, then loaded into EAX/EDX
    // (and XMM0 for limit) before the loop). j is read by `j < 11` below on a slot-0 pass that skipped the
    // search loop, so leaving it uninitialised was undefined; 10 makes that test true, as in the game.
#if defined(_M_IX86) && _MSC_VER < 1400
    int j, e;               // l3x: unset, as in the game: VC loads both from the stack slot that holds 10
#else
    int j = 10, e = 10;
#endif
    float limit;
    // m55x: the game's three loop values (i - 1, 10 - i, &kHintOrder[i]) are the compiler's own; it makes them only for a loop of
    // at most 100 basic blocks. The searches are therefore written out: `continue` past a hidden hint costs no block of its own.
    for (int i = 0; i < 11; i++) {
        int slot = kHintOrder[i];
        CFeSpriteDef *hint = Raw<CFeSpritePtr>(0x1C + kHintOrder[i] * 4);   // i8w: read again, not `slot`
        if (!hint || 416.0f > hint->pos.y)
            continue;
        CVec2 pivot, anchor;
        if (0.5f >= krHintScales[slot] || (slot == 2 && (Raw<unsigned __int64>(0x10) & 0x80))) {
            anchor = hint->pos;
            pivot = CVec2(0.0f, 0.5f);
            anchor.y = hint->size.y * 0.5f + anchor.y;
            if (slot == 0 && (Raw<unsigned __int64>(0x10) & 0x80)) {
                e = 2;
            } else {
                for (j = i + 1; j < 11; j++) {
                    e = kHintOrder[j];
                    if (Raw<CFeSpritePtr>(0x48 + e * 4) && 416.0f > Raw<CFeSpritePtr>(0x1C + e * 4)->pos.y)
                        continue;
                    if (Raw<CFeSpritePtr>(0x48 + e * 4))
                        break;
                }
            }
            // n3x: the slot's text is `hint` in the whole left arm; the compiler reads it again from the slot at each site
            if (Raw<CFeSpritePtr>(0xA4)
                && Raw<CFeSpritePtr>(0xA4)->pos.x > hint->pos.x) {
                limit = Raw<CFeSpritePtr>(0xA4)->pos.x - hint->pos.x - 5.0f;
            } else if (j < 11 && Raw<CFeSpritePtr>(0xA0) && krHintScales[e] > 0.5f
                       && Raw<CFeSpritePtr>(0xA0)->pos.x > hint->pos.x) {
                limit = Raw<CFeSpritePtr>(0xA0)->pos.x - hint->pos.x - 5.0f;
            } else {
                // the limit is worked out at the match (the game's loop is not unrolled); no visible hint
                // after this one leaves j at 11
                for (j = i + 1; j < 11; j++) {
                    e = kHintOrder[j];
                    if (Raw<CFeSpritePtr>(0x48 + e * 4) && 416.0f > Raw<CFeSpritePtr>(0x1C + e * 4)->pos.y)
                        continue;
                    if (Raw<CFeSpritePtr>(0x48 + e * 4)) {
                        limit = Raw<CFeSpritePtr>(0x48 + e * 4)->pos.x - hint->pos.x - 5.0f;
                        break;
                    }
                }
                if (j == 11)
                    limit = krMenuTotalWidth;
            }
        } else {
            anchor = CVec2(SlotText(this, slot)->size.x + SlotText(this, slot)->pos.x,
                           SlotText(this, slot)->size.y + SlotText(this, slot)->pos.y);
            pivot = CVec2(1.0f, 0.5f);
            anchor.y = hint->size.y * 0.5f + anchor.y;
            for (j = i - 1; j >= 0; j--) {
                e = kHintOrder[j];
                if (Raw<CFeSpritePtr>(0x48 + e * 4) && 416.0f > Raw<CFeSpritePtr>(0x1C + e * 4)->pos.y)
                    continue;
                if (Raw<CFeSpritePtr>(0x48 + e * 4))
                    break;
            }
            // the limit is worked out in each arm; VC merges the three copies
            if (Raw<CFeSpritePtr>(0xA0) && j >= 0 && 0.5f >= krHintScales[e]
                && EndsBeyond(hint, Raw<CFeSpritePtr>(0x9C))) {
                limit = RightEdgeGap(hint, Raw<CFeSpritePtr>(0x9C));
            } else {
                for (j = i - 1; j >= 0; j--) {
                    e = kHintOrder[j];
                    if (Raw<CFeSpritePtr>(0x48 + e * 4) && 416.0f > Raw<CFeSpritePtr>(0x1C + e * 4)->pos.y)
                        continue;
                    if (Raw<CFeSpritePtr>(0x48 + e * 4)) {
                        if (0.5f >= krHintScales[e])         // n3x: `hint`, as in the left arm
                            limit = RightEdgeGap(hint, Raw<CFeSpritePtr>(0x1C + e * 4));
                        else
                            limit = RightEdgeGap(hint, Raw<CFeSpritePtr>(0x48 + e * 4));
                        break;
                    }
                }
            }
            if (j < 0)      // no visible hint before this one
                limit = krMenuTotalWidth;
        }
        if (SlotText(this, slot)->size.x > limit) {
            CFeSpriteDef *text = SlotText(this, slot);
            text->size = text->size * (limit / text->size.x);
            SlotText(this, slot)->pos = anchor - SlotText(this, slot)->size * pivot;
        }
    }
}

// Slot0 (0xD5180) data: the help bar's rest y (g_fe_57131C + g_fe_571394 = 442.5) and slide rate, the
// notification arrow's y, its icon textures (g_feIconTextures) and the front-end sound channel.

static inline void SlideHint(CFeSpriteDef *spr, float y)
{
    CVec2 p = spr->pos;
    p.y = y - spr->size.y * 0.5f;
    spr->pos = p;
}

// FUNCTION: 0x000d5180 ?Slot0@CB3PromptsComponent@@UAEXH@Z (h3s MATCH 42 -> 0: SetImage's harness body no longer pins colour (33), the SetImage locals in the order colour, size, pivot, pos (2), g_fe_571364 / g_feUnitUV5576B0 defined in the harness (0). History: p567 harness build (was an MVP draft from the disassembly, mvploop8); esc476 1090 -> 67: both slide loops count with an unsigned __int64 (the game's add/adc + unsigned hi/lo compares; VC then unrolls the 11-loop x8 with a remainder loop and the 5-loop fully, 0x934 bytes both), SlideHint through a CVec2 copy, `lit == true` (cmp bl,1), t = 1.0 before the timer store; esc623 67 -> 42: the switch only sets a slideOut flag (AC for 2/5, true for 3/4) and the slide arms follow it as if/else (VC jump-threads case 3/4 straight into the then-arm, laid right after the AC test as in the game; the goto, case-in-if, label-after-default and duplicated-arm forms all kept the slide-in arm first); left: the SetImage locals: the game loads colour's 1.0 into xmm0 first and stores colour after the &colour push (tried: colour declared first 71, pivot split around colour 70, chained colour assignment 42; w30b: pivot, size, colour, pos 43, colour, pivot, size, pos 44; the game's load order is 0.0 (pivot.x), 1.0 (colour), 0.5 (pivot.y), 24.0 and the colour stores sink below the argument pushes))
// Per frame (dt on the stack): when the bar shows the online hints (bit 6 / bit 36), a buddy message,
// invite or game invite lights the notification icon (+0xA4) and plays the alert once per kind
// (+0xB0..+0xB2). Then, in screen phases 2-5, the bar slides in (2, 5) or out (3, 4, or +0xAC set) over
// 0.4 s: every hint sprite on the bottom row (y >= 416) and its label follow.
void CB3PromptsComponent::Slot0(int arg)
{
    float dt = *(float *)&arg;
    int parent = g_feFade.m_texDict.m_textureId;
    bool lit = false;
    int icon;
    unsigned __int64 shown = Raw<unsigned __int64>(0x10);
    if ((shown & 0x40) || (shown & 0x1000000000ui64)) {
        if (g_buddyClient.HasGameInvites()) {
            if (!Raw<bool>(0xB1)) {
                PromptsNotifyCue();
                Raw<bool>(0xB1) = true;
            }
            icon = 0x83;
            lit = true;
        }
        if (g_buddyClient.HasFriendRequests()) {
            if (!Raw<bool>(0xB2)) {
                PromptsNotifyCue();
                Raw<bool>(0xB2) = true;
            }
            if (!lit) {
                icon = 0x7D;
                lit = true;
            }
        }
        if (g_buddyClient.HasMessages()) {
            if (!Raw<bool>(0xB0)) {
                PromptsNotifyCue();
                Raw<bool>(0xB0) = true;
            }
            if (!lit) {
                icon = 0x7F;
                lit = true;
            }
        } else {
            Raw<bool>(0xB0) = false;
        }
        if (lit == true) {
            CFeSprite *spr = Raw<CFeSprite *>(0xA4);
            if (!spr) {
                spr = (CFeSprite *)g_feFade.m_texDict.Alloc(parent, m_layer);
                Raw<CFeSprite *>(0xA4) = spr;
                CVec4 colour;
                colour.x = 1.0f; colour.y = 1.0f; colour.z = 1.0f; colour.w = 1.0f;
                CVec2 size(krIconSize, krIconSize);
                CVec2 pivot(0.0f, 0.5f);
                CVec2 pos((Raw<CFeSpriteDef *>(0x58)->pos.x - krIconSize) - krIconGap, krShownOffsetY);
                spr->SetImage(&pos, &pivot, &size, &colour, (CTexture *)g_feIconTextures[icon],
                              &g_iconRects[0].uv0, &g_iconRects[0].uv1, 0);    // q3x: 0x5576B0 had a second name here, defined nowhere
                Func_D4C80();
            } else {
                *(C2DTexture **)((char *)spr + 0x30) = g_feIconTextures[icon];
                *(int *)((char *)spr + 0x34) = 0;
            }
        }
    }
    float t;
    float &timer = Raw<float>(0xA8);
    bool slideOut;
    switch (g_feFade.m_phase) {
    case 2:
    case 5:
        slideOut = Raw<bool>(0xAC);
        break;
    case 3:
    case 4:
        slideOut = true;
        break;
    default:
        return;
    }
    if (slideOut) {
        timer -= dt;
        if (0.0f >= timer) {
            timer = 0.0f;
            t = 0.0f;
        } else {
            t = timer * krInvFontScaleX;
        }
    } else {
        timer += dt;
        if (timer >= 0.4f) {
            t = 1.0f;
            timer = 0.4f;
        } else {
            t = timer * krInvFontScaleX;
        }
    }
    float y = krHelpShift * t + krHiddenRowInsetY;
    // the game's loop counters are 64-bit (add/adc, unsigned compares; the 11-loop is unrolled x8)
    for (unsigned __int64 i = 0; i < 11; i++) {
        CFeSpriteDef *hint = Raw<CFeSpritePtr>(0x1C + (int)i * 4);
        if (hint && hint->pos.y >= 416.0f) {
            SlideHint(hint, y);
            SlideHint(Raw<CFeSpritePtr>(0x48 + (int)i * 4), y);
        }
    }
    for (unsigned __int64 i = 0; i < 5; i++) {
        CFeSpriteDef *hint = Raw<CFeSpritePtr>(0x74 + (int)i * 4);
        if (hint && hint->pos.y >= 416.0f) {
            SlideHint(hint, y);
            SlideHint(Raw<CFeSpritePtr>(0x88 + (int)i * 4), y);
        }
    }
    if (Raw<CFeSpritePtr>(0x9C)) {
        SlideHint(Raw<CFeSpritePtr>(0x9C), y);
        SlideHint(Raw<CFeSpritePtr>(0xA0), y);
    }
    if (Raw<CFeSpritePtr>(0xA4))
        SlideHint(Raw<CFeSpritePtr>(0xA4), y);
}

// FUNCTION: 0x000d5ad0 ?Release@CB3PromptsComponent@@UAEXXZ (m2x 2 -> 0, MATCH: the second free's offset is written out too, behind an
// equal-arm ternary, which VC folds after it has numbered the products: that gives the lea the game's base / index order. i4w 121 -> 2: the null test in FreeSpriteAtOffset's unlink, `layer * sizeof` at the first free of each loop; left: base / index order of the second free's lea, 150 forms. i1w 123 -> 121: no offset local for the first pair
// (420 forms of the two loops and the free: none better); w49ai 179 -> 123: the layer is turned into a byte offset (`off = layer * sizeof(CFeHeapLayer)`, once per iteration inside the `if (a[i])`) and handed to FreeSpriteAtOffset, which adds it to g_feFade.m_texDict.m_layers + offsetof(blocks): the shift is shared by both frees and the +4 folds into each lea, size 0x2C2 = the game's, 249 insns both; left: a pure EBP/EDI swap (game layer=EDI, i=EBP; ours layer=EBP, i=EDI), the lea operand order ([off+base+4] vs [base+off+4]) and the entry pushes (all four at once in the game); tried w49ai: for-loop form (179), declaration order of i/layer (same), `unsigned __int64 i = 0` (132), `off + (char *)m_layers` operand order (same); older: the game keeps the layer in EDI with one shared layer<<4 temp (EDX) for both frees of an iteration and the 64-bit counter high half at [esp+0x18]; ours keeps the layer in ESI, shifts it in place and saves this at [esp+0x14]. p591: in the game `this` stays in ECX all along (never spilled) and the layer is homed at [esp+0x10] (copied `mov edx,edi; shl edx,4` per free, EDI then reused as the node temp and reloaded from the stack); 467 diff lines; tried: one natural form, m_active store before the layer load; esc413 (all 179 or worse): list as
// &m_layers[layer].blocks or &((CFeHeapLayer *)(base + layer*16))->blocks in FreeSpriteLayer (179: ours still CSEs
// layer*16+4 where the game CSEs layer<<4 in EDX and folds +4 per free with `lea esi,[edx+esi+4]`), FreeSpriteInLayer
// (list before block) 215, m_layer read at each call 305; also left: the game pushes all four callee-saved regs at
// entry, ours pushes ESI/EDI after the movsx)
// // Frees every sprite block the widget holds: two arrays of 11, two of 5 and three singles, all in
// the widget's own layer (the loop counters are 64-bit in the game).
void CB3PromptsComponent::Release()
{
    unsigned __int64 i;
    int layer = m_layer;
    m_active = false;
    CFeSpritePtr *a = &Raw < CFeSpritePtr > (0x1C);
    CFeSpritePtr *b = &Raw < CFeSpritePtr > (0x74);
    for (i = 0; i < 11; i++) {
        if (a[i]) {
            FreeSpriteAtOffset(a[i], layer * sizeof(CFeHeapLayer));
            a[i] = 0;
            // m2x: both arms are the same product (no test is left): it only sets base and index of the free's lea, as in the game.
            FreeSpriteAtOffset(a[i + 11], a ? layer * sizeof(CFeHeapLayer) : layer * sizeof(CFeHeapLayer));
            a[i + 11] = 0;
        }
    }
    i = 0;
    if (i < 5) {
        do {
            if (b[i]) {
                FreeSpriteAtOffset(b[i], layer * sizeof(CFeHeapLayer));
                b[i] = 0;
                FreeSpriteAtOffset(b[i + 5], a ? layer * sizeof(CFeHeapLayer) : layer * sizeof(CFeHeapLayer));   // m2x: as above
                b[i + 5] = 0;
            }
            i++;
        } while (i < 5);
    }
    a = &Raw < CFeSpritePtr > (0x9C);
    if (a[0]) {
        FreeSpriteAtOffset(a[0], layer * sizeof(CFeHeapLayer));
        a[0] = 0;
        FreeSpriteAtOffset(a[1], layer * sizeof(CFeHeapLayer));
        a[1] = 0;
    }
    if (a[2]) {
        FreeSpriteAtOffset(a[2], layer * sizeof(CFeHeapLayer));
        a[2] = 0;
    }
}

// FUNCTION: 0x000d5da0
void CB3PromptsComponent::Func_D5DA0(unsigned __int64 flags, int c)
{
    if (m_active)
        Release();
    Func_D4700(flags, c);
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
#include "core/vec2init.h"
extern const float g_k3A35C4 = 24.0f;                    // 0x003A35C4
// ==== end of data ====
