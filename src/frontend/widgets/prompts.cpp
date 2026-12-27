// CB3PromptsComponent: the bar at the bottom of the front-end screens that says what each button does ("Select",
// "Back" ...). A 64-bit mask says which prompts a screen wants; the bar slides in and out with the screens.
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
#include "frontend/scrollbar.h"

#include "core/vec2init.h"
#include "render/graphicsmgr.h"
#include "frontend/fesprite.h"          // Draw2DTextB 0x001C51A0 (2D library text draw callback)
#include "cg1/fenode.h"
#include "net/fesprites.h"
#include "vehicle/netsnapshot.h"
#include "app/feloader.h"

// The file's own constants, in the game's order. The names of the derived ones must stay: they decide the order in memory.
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
const CVec2 kSlideAnchor(280.5f, krHiddenRowInsetY + krHelpShift);      // 0x00407ED8 442.5 (the order of the sum must stay, 0x2AD860)
const CVec2 kAltAnchor(krRightLeft, 104.0f);                            // 0x00407EE0 595

// Never called: it only keeps constants in the file that the game's file has too.
inline float UnplacedConstants312(float r) { return r * krIconTextSize + r * krBarWidth64 + r * krBarHeight32 + r * krButtonGap + r * krListTop; }

// FUNCTION: 0x000d3ea0
// Registers the widget and clears its sprite pointers.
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

typedef CFeSpriteDef *CFeSpritePtr;

// Hint rows: a text sprite at +0x1C + slot*4 and its button glyph at +0x48 + slot*4. Opened by Prepare.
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

// The free with the layer given as a byte offset into the layer table. Release needs this form.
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
        list->used = block->next ? block->next : 0;     // ONLY-MATCHING: the test changes nothing
    }
    block->next = list->heap->freeList;
    if (block->next)
        block->next->prev = block;
    list->heap->freeList = block;
}

// The same free with the layer's list formed before the block.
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
// layer of the widget. Only called from Prepare.

// FUNCTION: 0x000d4080 BuildPromptLabelAlt
void BuildPromptLabelAlt(CB3PromptsComponent *w)
{
    int layer = w->m_layer;
    int texId = g_feFade.m_texDict.m_textureId;
    float x = kAltAnchor.x;
    float y = kAltAnchor.y;
    float bx = x;
    // ONLY-MATCHING: equal arms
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
// The prompt with text 0x14 beside button 5: in the bar (`useAltLayout`) or at the left above it.
// The pivots must be declared in each arm.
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
// The lower of the two prompts at the upper right of the screen: text and button icon.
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
// The upper of the two: text 0x1C5 or 0x1C6 by `flag`, and its button icon.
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
void CB3PromptsComponent::AddFlagBoxHint(int textId, bool flag)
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

// Must stay wrappers: direct calls from Prepare change the registers of AddHint (0xD3F30) and AddFlagBoxHint (0xD45E0).
static __forceinline void PromptsAddHint(CB3PromptsComponent *w, int textId, int slot, float scale)
{
    w->AddHint(textId, slot, scale);
}
static __forceinline void PromptsFlagBox(CB3PromptsComponent *w, int textId, bool flag)
{
    w->AddFlagBoxHint(textId, flag);
}

// FUNCTION: 0x000d4700 ?Prepare@CB3PromptsComponent@@QAE_N_KH@Z
// Opens the bar for the 64-bit prompt mask: adds a prompt for each bit that is set. `extra` goes to SetupFlagBox
// (AddFlagBoxHint). `? true : false` on the three questions at the end must stay.
bool CB3PromptsComponent::Prepare(unsigned __int64 promptFlags, int extra)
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
    FitTexts();
    UpdateFrame(0);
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
// The sound of a new message or invitation. Must stay a wrapper: a direct call from UpdateFrame (0xD5180) changes the
// registers of FindSound (0x1C9E50).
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

// The slot's text sprite, read from the slot again at each use (FitTexts).
static __forceinline CFeSpriteDef *SlotText(CB3PromptsComponent *w, int slot)
{
    return w->Raw<CFeSpritePtr>(0x1C + slot * 4);
}
// The x of a sprite's right edge.
static __forceinline float RightEdge(const CFeSpriteDef *s)
{
    return s->size.x + s->pos.x;
}
// Compares the right edges. Must be written out like this, without RightEdge.
static __forceinline bool EndsBeyond(const CFeSpriteDef *text, const CFeSpriteDef *other)
{
    float otherEnd = other->size.x;
    otherEnd += other->pos.x;
    float textEnd = text->size.x;
    textEnd += text->pos.x;
    return otherEnd < textEnd;
}
// Room between two right edges, less a margin of 5.
static __forceinline float RightEdgeGap(const CFeSpriteDef *text, const CFeSpriteDef *other)
{
    return RightEdge(text) - RightEdge(other) - 5.0f;
}

// FUNCTION: 0x000d4c80
// Squeezes each visible hint's text sprite so it doesn't run into its neighbour: for every slot in
// kHintOrder it finds the nearest visible neighbour (before it for right-aligned hints, after it for
// left-aligned ones) and, when the text is wider than the room, scales it down about its anchor.
void CB3PromptsComponent::FitTexts()
{
    // `j` is read below in the pass for slot 0, which skips the search that sets it. In the game it is unset too and
    // happens to hold 10 (0xD4CA7), which makes `j < 11` true.
#if defined(_M_IX86) && _MSC_VER < 1400
    int j, e;
#else
    int j = 10, e = 10;
#endif
    float limit;
    // The searches must stay written out: the compiler treats a loop with more than 100 basic blocks differently.
    for (int i = 0; i < 11; i++) {
        int slot = kHintOrder[i];
        CFeSpriteDef *hint = Raw<CFeSpritePtr>(0x1C + kHintOrder[i] * 4);   // must not use `slot`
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
            // the room ends at the notification icon, at the prompt in the middle, or at the next prompt
            if (Raw<CFeSpritePtr>(0xA4)
                && Raw<CFeSpritePtr>(0xA4)->pos.x > hint->pos.x) {
                limit = Raw<CFeSpritePtr>(0xA4)->pos.x - hint->pos.x - 5.0f;
            } else if (j < 11 && Raw<CFeSpritePtr>(0xA0) && krHintScales[e] > 0.5f
                       && Raw<CFeSpritePtr>(0xA0)->pos.x > hint->pos.x) {
                limit = Raw<CFeSpritePtr>(0xA0)->pos.x - hint->pos.x - 5.0f;
            } else {
                // no visible hint after this one leaves j at 11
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
            // the limit must be worked out in each arm
            if (Raw<CFeSpritePtr>(0xA0) && j >= 0 && 0.5f >= krHintScales[e]
                && EndsBeyond(hint, Raw<CFeSpritePtr>(0x9C))) {
                limit = RightEdgeGap(hint, Raw<CFeSpritePtr>(0x9C));
            } else {
                for (j = i - 1; j >= 0; j--) {
                    e = kHintOrder[j];
                    if (Raw<CFeSpritePtr>(0x48 + e * 4) && 416.0f > Raw<CFeSpritePtr>(0x1C + e * 4)->pos.y)
                        continue;
                    if (Raw<CFeSpritePtr>(0x48 + e * 4)) {
                        if (0.5f >= krHintScales[e])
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

// Puts the middle of a sprite at the height `y`.
static inline void SlideHint(CFeSpriteDef *spr, float y)
{
    CVec2 p = spr->pos;
    p.y = y - spr->size.y * 0.5f;
    spr->pos = p;
}

// FUNCTION: 0x000d5180 ?UpdateFrame@CB3PromptsComponent@@UAEXH@Z
// Per frame: when the bar shows the online hints (bit 6 / bit 36), a buddy message,
// invite or game invite lights the notification icon (+0xA4) and plays the alert once per kind
// (+0xB0..+0xB2). Then, in screen phases 2-5, the bar slides in (2, 5) or out (3, 4, or +0xAC set) over
// 0.4 s: every hint sprite on the bottom row (y >= 416) and its label follow.
void CB3PromptsComponent::UpdateFrame(int arg)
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
                              &g_iconRects[0].uv0, &g_iconRects[0].uv1, 0);    // 0x5576B0
                FitTexts();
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
    // the counters must be 64-bit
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

// FUNCTION: 0x000d5ad0 ?Release@CB3PromptsComponent@@UAEXXZ
// Slot 1: closes the bar: frees every sprite of it, two arrays of 11, two of 5 and three single ones, all in
// the widget's own layer. The 64-bit counter and the two loop forms must stay.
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
            // ONLY-MATCHING: equal arms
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
                FreeSpriteAtOffset(b[i + 5], a ? layer * sizeof(CFeHeapLayer) : layer * sizeof(CFeHeapLayer));   // as above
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
// Changes the prompts of the bar: closes it if it is open and opens it with the new mask.
void CB3PromptsComponent::SetPrompts(unsigned __int64 flags, int c)
{
    if (m_active)
        Release();
    Prepare(flags, c);
}
