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
#include "frontend/barsprites.h"
#include "vehicle/snapshotbuffer.h"
#include "app/feloader.h"

// The file's own constants, in the game's order. The names of the derived ones must stay: they decide the order in memory.
// krResumePlace is the place of "Resume" along the bar and krBarMiddle the middle of it; krHiddenRowInsetY is the height of
// the bar while it is hidden and krHelpShift the way from there to its place; krLabelCentre is where the direction pad goes
// when "Change Names" stands in the bar too.
const float krBarWidth64      = 64.0f;
const float krBarHeight32     = 32.0f;
const float krButtonWidth      = 30.0f;
const float krButtonHeight = 31.0f;
const float krPromptTextSize  = 24.0f;
const float krButtonGap       = 5.0f;
const float krBarMiddle       = 0.5f;
const float krIconGap         = 3.0f;
extern const float krHintPlaces[11] = { 0.0f, 1.0f, 0.84f, 0.75f, 0.25f, 0.0f, 0.24f, 0.24f, 0.0f, 0.17f, 0.8f }; // 0x00397AF8: default place of each slot along the bar (0 = left end, 1 = right end)
// The slots from the left end of the bar to the right (0x397B24, .rdata), the order in which FitTexts visits them.
extern const int kHintOrder[11] = { 5, 8, 0, 9, 6, 7, 4, 3, 10, 2, 1 };
const float krResumePlace     = 0.24f;

const float krIconWidth = krButtonWidth;                                 // 0x00571354 30
const float krButtonRise = krButtonHeight;                           // 0x00571328 31
const float krShownOffsetY = krLayoutBottomEdge - krButtonRise * 0.5f;  // 0x00571364 442.5
extern const float krLeftBaseX = krIconWidth * 0.5f + 30.0f;            // 0x00571348 45
extern const float krRightLeft = krMenuPageRightEdge - krIconWidth * 0.5f; // 0x00571368 595
const float krMiddleHintMiddle = (krRightLeft - krLeftBaseX) * 0.5f + krLeftBaseX; // 0x0057134C 320
extern const float krLabelCentre = krRightLeft * 0.65f;                 // 0x00571318 386.75
const float krHiddenRowInsetY = (float)knMenuHeight + krPromptTextSize; // 0x0057131C 504
extern const float krHelpShift = krShownOffsetY - krHiddenRowInsetY;    // 0x00571394 -61.5
const CVec2 kNoticeAnchor(41.25f, 400.0f);                              // 0x00407EB0 no reader known
const CVec2 kFlagAnchor(64.0f, 368.0f);                                 // 0x00407EB8 "CHANGE VOICE OUTPUT" above the bar
const CVec2 kBackAnchor(64.0f, 336.0f);                                 // 0x00407EC0 "SWITCH TEAMS"
const CVec2 kUpperRightAnchor(krRightLeft - 7.0f, 91.0f);               // 0x00407EC8 588 the play order
const CVec2 kLowerRightAnchor(krRightLeft - 7.0f, 119.0f);              // 0x00407ED0 588 "NEXT SOUNDTRACK"
const CVec2 kSlideAnchor(280.5f, krHiddenRowInsetY + krHelpShift);      // 0x00407ED8 442.5 "CHANGE VOICE OUTPUT" in the bar (the order of the sum must stay, 0x2AD860)
const CVec2 kAltAnchor(krRightLeft, 104.0f);                            // 0x00407EE0 595 "Chat"

// Never called: it only keeps constants in the file that the game's file has too.
inline float UnplacedConstants312(float r) { return r * krIconTextSize + r * krBarWidth64 + r * krBarHeight32 + r * krButtonGap + r * krListTop; }

// FUNCTION: 0x000d3ea0
// Registers the widget and clears its sprite pointers.
void CB3PromptsComponent::Init()
{
    Register(1);
    CFeSpriteDef **a = m_texts;
    CFeSpriteDef **b = m_buttons;
    for (unsigned __int64 i = 0; i < 11; i++) {
        a[i] = 0;
        b[i] = 0;
    }
    CFeSpriteDef **c = m_upperTexts;
    CFeSpriteDef **d = m_upperButtons;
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
    m_flagBoxText = 0;
    m_flagBox = 0;
}

// FUNCTION: 0x000d3f30 ?AddHint@CB3PromptsComponent@@QAEXHHM@Z
// Adds a button hint to the prompts bar: a button sprite plus its text label for the given slot. `place` is where
// along the bar, 0 = left end, 1 = right end (negative = the slot's default); the label goes to the right of the button,
// in the right half of the bar to its left.
void CB3PromptsComponent::AddHint(int textId, int slot, float place)
{
    int layer = m_layer;
    int texId = g_frontEndShared.m_spritePool.m_rootNode;
    if (place < 0.0f)
        place = krHintPlaces[slot];
    float pivotX = 0.0f;
    float buttonX = (krRightLeft - krLeftBaseX) * place + krLeftBaseX;
    float posY = krHiddenRowInsetY;
    if (g_frontEndShared.m_phase == CFrontEndShared::PHASE_SHOWN)
        posY = krHiddenRowInsetY + krHelpShift;
    float textX;
    float halfWidth = 0.5f * g_feButtonSizes[slot].x + 5.0f;
    if (place > krBarMiddle) {
        pivotX = 1.0f;
        textX = buttonX - halfWidth;
    } else
        textX = halfWidth + buttonX;
    if (!m_texts[slot])
        m_texts[slot] = g_frontEndShared.m_spritePool.Alloc(texId, layer);
    CVec2 textPivot(pivotX, 0.5f);
    CVec2 textPos(textX, posY);
    m_texts[slot]->SetupFontText(kTwentyFour, g_graphicsManager.m_font, &textPos, &textPivot, &g_frontEndShared.m_promptColour, g_textBank->strings[textId], (PFN_FeSpriteDraw)Draw2DTextB);
    if (!m_buttons[slot])
        m_buttons[slot] = g_frontEndShared.m_spritePool.Alloc(texId, layer);
    CVec2 buttonPivot(0.5f, 0.5f);
    CVec2 buttonPos(buttonX, posY);
    m_buttons[slot]->SetupButton(&buttonPos, &buttonPivot, slot);
}

// FeFree with the layer table g_frontEndShared.m_spritePool.m_layers (0x557A4C) indexed by byte offset.
static __forceinline void FreeSpriteLayer(void *mem, int layer)
{
    CFeBlock *block = (CFeBlock *)mem - 1;
    CFeBlockList *list = (CFeBlockList *)((char *)&g_frontEndShared.m_spritePool.m_layers->blocks + layer * sizeof(CFeHeapLayer));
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
    CFeBlockList *list = (CFeBlockList *)((char *)g_frontEndShared.m_spritePool.m_layers + off + offsetof(CFeHeapLayer, blocks));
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
    CFeBlockList *list = &g_frontEndShared.m_spritePool.m_layers[layer].blocks;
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

void BuildPlayOrderPrompt(CB3PromptsComponent *w, bool randomly);   // 0xD44D0
void BuildSwitchTeamsPrompt(CB3PromptsComponent *w);              // 0xD42E0
void BuildChatPrompt(CB3PromptsComponent *w);               // 0xD4080
void BuildNextSoundtrackPrompt(CB3PromptsComponent *w);             // 0xD43D0

// Prompt labels: a text sprite and a button glyph beside it, each allocated on first use in the
// layer of the widget. Only called from Prepare.

// "Chat" (text 0xBFA) with button 3, at the upper right of the screen. It takes slot 3 of the bar, where "Profile" would be.
// FUNCTION: 0x000d4080 BuildChatPrompt
void BuildChatPrompt(CB3PromptsComponent *w)
{
    int layer = w->m_layer;
    int texId = g_frontEndShared.m_spritePool.m_rootNode;
    float x = kAltAnchor.x;
    float y = kAltAnchor.y;
    float bx = x;
    // ONLY-MATCHING: equal arms
    float half = w ? g_feButtonSizes[3].x : g_feButtonSizes[3].x;
    half = half * 0.5f + 5.0f;
    x -= half;
    if (!w->m_texts[3])
        w->m_texts[3] = g_frontEndShared.m_spritePool.Alloc(texId, layer);
    CVec2 pivot(1.0f, 0.5f);
    const unsigned short *text = g_textBank->strings[TEXT_CHAT_PROMPT];
    CVec2 textPos(x, y);
    w->m_texts[3]->SetupFontText(kTwentyFour, g_graphicsManager.m_font, &textPos, &pivot, &g_frontEndShared.m_promptColour, text, (PFN_FeSpriteDraw)Draw2DTextB);
    if (!w->m_buttons[3])
        w->m_buttons[3] = g_frontEndShared.m_spritePool.Alloc(texId, layer);
    CVec2 btnPivot(0.5f, 0.5f);
    CVec2 anchor(bx, y);
    w->m_buttons[3]->SetupButton(&anchor, &btnPivot, 3);
}

// FUNCTION: 0x000d4180 ?CreateTalkPrompt@CB3PromptsComponent@@QAEX_N@Z
// The prompt "CHANGE VOICE OUTPUT" (text 0x14) beside button 5: in the bar (`inBar`) or at the left above it.
// The pivots must be declared in each arm.
void CB3PromptsComponent::CreateTalkPrompt(bool inBar)
{
    int layer = m_layer;
    int texId = g_frontEndShared.m_spritePool.m_rootNode;
    if (!m_upperTexts[1])
        m_upperTexts[1] = g_frontEndShared.m_spritePool.Alloc(texId, layer);
    float textOffsetX = g_feButtonSizes[5].x * 0.5f + 5.0f;
    if (inBar) {
        const unsigned short *label = g_textBank->strings[TEXT_CHANGE_VOICE_OUTPUT];
        CVec2 textPivot(0.0f, 0.5f);
        CVec2 textPos(kSlideAnchor.x + textOffsetX, kSlideAnchor.y);
        m_upperTexts[1]->SetupFontText(kTwentyFour, g_graphicsManager.m_font, &textPos, &textPivot, &g_frontEndShared.m_promptColour, label, (PFN_FeSpriteDraw)Draw2DTextB);
    } else {
        const unsigned short *label = g_textBank->strings[TEXT_CHANGE_VOICE_OUTPUT];
        CVec2 textPivot(0.0f, 0.5f);
        CVec2 textPos(kFlagAnchor.x + textOffsetX, kFlagAnchor.y);
        m_upperTexts[1]->SetupFontText(kTwentyFour, g_graphicsManager.m_font, &textPos, &textPivot, &g_frontEndShared.colour, label, (PFN_FeSpriteDraw)Draw2DTextB);
    }
    if (!m_upperButtons[1])
        m_upperButtons[1] = g_frontEndShared.m_spritePool.Alloc(texId, layer);
    if (inBar) {
        CVec2 buttonPivot(0.5f, 0.5f);
        m_upperButtons[1]->SetupButton(&kSlideAnchor, &buttonPivot, 5);
    } else {
        CVec2 buttonPivot(0.5f, 0.5f);
        m_upperButtons[1]->SetupButton(&kFlagAnchor, &buttonPivot, 5);
    }
}

// "SWITCH TEAMS" (text 0x147) with button 3, at the left above the bar.
// FUNCTION: 0x000d42e0
void BuildSwitchTeamsPrompt(CB3PromptsComponent *w)
{
    int layer = w->m_layer;
    int texId = g_frontEndShared.m_spritePool.m_rootNode;
    float x = g_feButtonSizes[3].x * 0.5f + 5.0f;
    x += kBackAnchor.x;
    if (!w->m_upperTexts[2])
        w->m_upperTexts[2] = g_frontEndShared.m_spritePool.Alloc(texId, layer);
    const unsigned short *text = g_textBank->strings[TEXT_SWITCH_TEAMS];
    CVec2 pivot(0.0f, 0.5f);
    CVec2 textPos(x, kBackAnchor.y);
    w->m_upperTexts[2]->SetupFontText(kTwentyFour, g_graphicsManager.m_font, &textPos, &pivot, &g_frontEndShared.colour, text, (PFN_FeSpriteDraw)Draw2DTextB);
    if (!w->m_upperButtons[2])
        w->m_upperButtons[2] = g_frontEndShared.m_spritePool.Alloc(texId, layer);
    CVec2 btnPivot(0.5f, 0.5f);
    w->m_upperButtons[2]->SetupButton(&kBackAnchor, &btnPivot, 3);
}

// FUNCTION: 0x000d43d0
// The lower of the two prompts at the upper right of the screen: "NEXT SOUNDTRACK" (text 0x1C7) with button 3.
void BuildNextSoundtrackPrompt(CB3PromptsComponent *prompts)
{
    int layer = prompts->m_layer;
    int texId = g_frontEndShared.m_spritePool.m_rootNode;
    float labelX = kLowerRightAnchor.x - (g_feButtonSizes[3].x * 0.5f + 5.0f);
    if (!prompts->m_upperTexts[4])
        prompts->m_upperTexts[4] = g_frontEndShared.m_spritePool.Alloc(texId, layer);
    const unsigned short *labelText = g_textBank->strings[TEXT_NEXT_SOUNDTRACK];
    CVec2 labelPivot(1.0f, 0.5f);
    CVec2 labelPos(labelX, kLowerRightAnchor.y);
    prompts->m_upperTexts[4]->SetupFontText(kTwentyFour, g_graphicsManager.m_font, &labelPos, &labelPivot, &g_frontEndShared.colour, labelText, (PFN_FeSpriteDraw)Draw2DTextB);
    if (!prompts->m_upperButtons[4])
        prompts->m_upperButtons[4] = g_frontEndShared.m_spritePool.Alloc(texId, layer);
    CVec2 buttonPivot(0.5f, 0.5f);
    prompts->m_upperButtons[4]->SetupButton(&kLowerRightAnchor, &buttonPivot, 3);
}

// FUNCTION: 0x000d44d0
// The upper of the two: "PLAY TRACKS RANDOMLY" or "PLAY TRACKS SEQUENTIALLY" with button 8.
void BuildPlayOrderPrompt(CB3PromptsComponent *prompts, bool randomly)
{
    int layer = prompts->m_layer;
    int texDictId = g_frontEndShared.m_spritePool.m_rootNode;
    int stringId = randomly ? TEXT_PLAY_TRACKS_RANDOMLY : TEXT_PLAY_TRACKS_IN_ORDER;
    float labelX = kUpperRightAnchor.x - (g_feButtonSizes[8].x * 0.5f + 5.0f);
    if (!prompts->m_upperTexts[3])
        prompts->m_upperTexts[3] = g_frontEndShared.m_spritePool.Alloc(texDictId, layer);
    const unsigned short *text = g_textBank->strings[stringId];
    CVec2 labelPivot(1.0f, 0.5f);
    CVec2 labelPos(labelX, kUpperRightAnchor.y);
    prompts->m_upperTexts[3]->SetupFontText(kTwentyFour, g_graphicsManager.m_font, &labelPos, &labelPivot, &g_frontEndShared.colour, text, (PFN_FeSpriteDraw)Draw2DTextB);
    if (!prompts->m_upperButtons[3])
        prompts->m_upperButtons[3] = g_frontEndShared.m_spritePool.Alloc(texDictId, layer);
    CVec2 buttonPivot(0.5f, 0.5f);
    prompts->m_upperButtons[3]->SetupButton(&kUpperRightAnchor, &buttonPivot, 8);
}

// FUNCTION: 0x000d45e0
// Adds the prompt with the direction pad: four small arrows (the bits of m_flagBoxFlags, PADARROW_, say which light
// up) and the text 21 to the right of their middle. They stand in the middle of the bar or, with `rightOfMiddle`, beside it.
void CB3PromptsComponent::AddFlagBoxHint(int textId, bool rightOfMiddle)
{
    int layer = m_layer;
    int texDictId = g_frontEndShared.m_spritePool.m_rootNode;
    float anchorX = krLabelCentre;
    float anchorY = krHiddenRowInsetY;
    if (!rightOfMiddle)
        anchorX = krMiddleHintMiddle;
    if (g_frontEndShared.m_phase == CFrontEndShared::PHASE_SHOWN)
        anchorY = krHelpShift + krHiddenRowInsetY;
    if (!m_flagBoxText)
        m_flagBoxText = g_frontEndShared.m_spritePool.Alloc(texDictId, layer);
    const unsigned short *text = g_textBank->strings[textId];
    CVec2 textPivot(0.0f, 0.5f);
    CVec2 textPos(anchorX + 21.0f, anchorY);
    m_flagBoxText->SetupFontText(kTwentyFour, g_graphicsManager.m_font, &textPos, &textPivot, &g_frontEndShared.m_promptColour, text, (PFN_FeSpriteDraw)Draw2DTextB);
    if (!m_flagBox)
        m_flagBox = g_frontEndShared.m_spritePool.Alloc(texDictId, layer);
    CVec2 boxPivot(0.5f, 0.5f);
    CVec2 boxAnchor(anchorX, anchorY);
    m_flagBox->SetupFlagBox(&boxAnchor, &boxPivot, m_flagBoxFlags);
}

// Must stay wrappers: direct calls from Prepare change the registers of AddHint (0xD3F30) and AddFlagBoxHint (0xD45E0).
static __forceinline void PromptsAddHint(CB3PromptsComponent *w, int textId, int slot, float place)
{
    w->AddHint(textId, slot, place);
}
static __forceinline void PromptsFlagBox(CB3PromptsComponent *w, int textId, bool rightOfMiddle)
{
    w->AddFlagBoxHint(textId, rightOfMiddle);
}

// FUNCTION: 0x000d4700 ?Prepare@CB3PromptsComponent@@QAE_N_KH@Z
// Opens the bar for the 64-bit prompt mask (HINT_, and the bits without a name below). A slot takes one text, that of the
// first bit in the order of the tests. `arrows` says which arrows of the direction pad light (PADARROW_). `? true : false`
// on the three questions at the end must stay.
bool CB3PromptsComponent::Prepare(unsigned __int64 promptFlags, int arrows)
{
    CONV_STACK_THIS();
    CONV_STACK(promptFlags);
    int stringId;                      // left unassigned on the paths where no flag matched
    m_active = true;
    m_0B = false;
    m_prompts = promptFlags;
    m_flagBoxFlags = arrows;
    m_hidden = false;
    float fadeAlpha;
    switch (g_frontEndShared.m_phase) {
    case CFrontEndShared::PHASE_FADE_IN: case CFrontEndShared::PHASE_FORWARD: case CFrontEndShared::PHASE_BACK:
        fadeAlpha = g_frontEndShared.m_progress * 0.4f;
        break;
    case CFrontEndShared::PHASE_SHOWN:
        fadeAlpha = 0.4f;
        break;
    default:
        fadeAlpha = 0.0f;
        break;
    }
    m_slideTime = fadeAlpha;
    // The numbers are the texts that the HINT_ names are named after; both masks hold all the bits tested below them.
    // slot 0, at the left end: back and its like
    if (promptFlags & 0x419E9003) {
        if (promptFlags & HINT_BACK)
            stringId = 0x13D;
        else if (promptFlags & HINT_CANCEL)
            stringId = TEXT_PROMPT_CANCEL;
        else if (promptFlags & HINT_NO)
            stringId = TEXT_BOX_NO;
        else if (promptFlags & HINT_BACK_RETRY)
            stringId = TEXT_BOX_RETRY;
        else if (promptFlags & HINT_QUIT)
            stringId = 0x148;
        else if (promptFlags & HINT_QUIT_TO_LOBBY)
            stringId = 0x2F2;
        else if (promptFlags & HINT_REPLAY)
            stringId = 0x2ED;
        else if (promptFlags & HINT_WINNING_REPLAY)
            stringId = 0x258;
        else if (promptFlags & HINT_LEAVE_GAME)
            stringId = 0x146;
        else if (promptFlags & HINT_SIGN_OUT)
            stringId = 0x82;
        else if (promptFlags & HINT_CLOSE)
            stringId = 0xBFB;
        PromptsAddHint(this,stringId, 0, -1.0f);
    }
    // slot 1, at the right end: select and its like
    unsigned __int64 flags = m_prompts;
    if (flags & 0x1C00020681CULL) {
        if (flags & HINT_SELECT)
            stringId = 0x13F;
        else if (flags & HINT_CONFIRM)
            stringId = 0x140;
        else if (flags & HINT_CONTINUE)
            stringId = 0x144;
        else if (flags & HINT_YES)
            stringId = TEXT_BOX_YES;
        else if (flags & HINT_OK)
            stringId = TEXT_BOX_OK;
        else if (flags & HINT_RETRY)
            stringId = TEXT_BOX_RETRY;
        else if (flags & HINT_CONTINUE_TO_LOBBY)
            stringId = TEXT_CONTINUE_TO_LOBBY;
        else if (flags & 0x4000000000ULL)
            stringId = 0xC3D;           // "Create Game"
        else if (flags & 0x8000000000ULL)
            stringId = 0xBF6;           // "Next Round"
        else if (flags & 0x10000000000ULL)
            stringId = 0xC4D;           // "OptiMatch"
        PromptsAddHint(this,stringId, 1, -1.0f);
    }
    // slot 2, the START button
    if (m_prompts & (HINT_RESUME | HINT_START_GAME)) {
        float place = -1.0f;
        if (m_prompts & HINT_START_GAME)
            stringId = 0x396;
        else if (m_prompts & HINT_RESUME) {
            place = krResumePlace;
            stringId = 0x145;
        }
        PromptsAddHint(this,stringId, 2, place);
    }
    // the prompts above the bar, and "Color" and "CHANGE VOICE OUTPUT" in it
    if (m_prompts & HINT_COLOUR)
        PromptsAddHint(this,0x986, 6, -1.0f);
    if (m_prompts & 0x200)
        CreateTalkPrompt(0);
    if (m_prompts & 0x400000)
        CreateTalkPrompt(1);
    if (m_prompts & HINT_SWITCH_TEAMS)
        BuildSwitchTeamsPrompt(this);
    if (m_prompts & 0x2000000000ULL)
        BuildChatPrompt(this);
    if (m_prompts & HINT_NEXT_SOUNDTRACK)
        BuildNextSoundtrackPrompt(this);
    if (m_prompts & (HINT_PLAYS_IN_ORDER | HINT_PLAYS_RANDOMLY))
        BuildPlayOrderPrompt(this, (m_prompts & HINT_PLAYS_RANDOMLY) == HINT_PLAYS_RANDOMLY);
    // the other slots of the bar
    if (m_prompts & HINT_PROFILE) {
        stringId = 0x143;
        PromptsAddHint(this,stringId, 3, -1.0f);
    }
    if (m_prompts & 0x1000000040ULL) {
        if (m_prompts & HINT_FRIENDS)
            stringId = 0x13;
        else if (m_prompts & 0x1000000000ULL)
            stringId = 0xBF0;           // "Options"
        PromptsAddHint(this,stringId, 4, -1.0f);
    }
    if (m_prompts & HINT_DELETE)
        PromptsAddHint(this,0x411, 4, -1.0f);
    if (m_prompts & HINT_CHANGE)
        PromptsFlagBox(this, TEXT_PROMPT_CHANGE,(m_prompts & 0x80000000) != 0);
    if (m_prompts & 0x80000000)
        PromptsAddHint(this,0x9CF, 7, -1.0f);       // "Change Names"
    if (m_prompts & 0x100000000ULL)
        PromptsAddHint(this,0x28, 9, -1.0f);        // "Appear Offline"
    if (m_prompts & 0x200000000ULL)
        PromptsAddHint(this,0x29, 9, -1.0f);        // "Appear Online"
    if (m_prompts & 0x400000000ULL)
        PromptsAddHint(this,0x20, 10, -1.0f);       // "Search"
    if (m_prompts & 0x800000000ULL)
        PromptsAddHint(this,0xBE2, 9, -1.0f);       // "Driver Details"
    // what is there already makes no sound
    m_messageCued = g_buddyClient.HasMessages() ? true : false;
    m_inviteCued = g_buddyClient.HasGameInvites() ? true : false;
    m_requestCued = g_buddyClient.HasFriendRequests() ? true : false;
    FitTexts();
    UpdateFrame(0);
    return true;
}


// A hint slot takes part in the layout when it has a button sprite and its text sprite is not above 416.
static __forceinline bool HintVisible(CB3PromptsComponent *w, int slot)
{
    if (!w->m_buttons[slot])
        return false;
    return !(416.0f > w->m_texts[slot]->pos.y);
}
static __forceinline int FindPrevHint(CB3PromptsComponent *w, int i)
{
    int j = i - 1;
    while (j >= 0 && !HintVisible(w, kHintOrder[j]))
        j--;
    return j;
}
// The sound of a new message, invitation or friend request. Must stay a wrapper: a direct call from UpdateFrame (0xD5180)
// changes the registers of FindSound (0x1C9E50).
static __forceinline void PromptsNotifyCue()
{
    g_sfx.Play(g_sfx.m_frontEndBank, SOUND_MAILGOT, 0.5f, 1.0f, false, 0.0f);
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
    return w->m_texts[slot];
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
        CFeSpriteDef *hint = m_texts[kHintOrder[i]];   // must not use `slot`
        if (!hint || 416.0f > hint->pos.y)
            continue;
        CVec2 pivot, anchor;
        if (0.5f >= krHintPlaces[slot] || (slot == 2 && (m_prompts & HINT_RESUME))) {
            anchor = hint->pos;
            pivot = CVec2(0.0f, 0.5f);
            anchor.y = hint->size.y * 0.5f + anchor.y;
            if (slot == 0 && (m_prompts & HINT_RESUME)) {
                e = 2;                  // "Resume" stands next to it then
            } else {
                for (j = i + 1; j < 11; j++) {
                    e = kHintOrder[j];
                    if (m_buttons[e] && 416.0f > m_texts[e]->pos.y)
                        continue;
                    if (m_buttons[e])
                        break;
                }
            }
            // the room ends at the notification icon, at the prompt in the middle, or at the next prompt
            if (m_notifyIcon
                && m_notifyIcon->pos.x > hint->pos.x) {
                limit = m_notifyIcon->pos.x - hint->pos.x - 5.0f;
            } else if (j < 11 && m_flagBox && krHintPlaces[e] > 0.5f
                       && m_flagBox->pos.x > hint->pos.x) {
                limit = m_flagBox->pos.x - hint->pos.x - 5.0f;
            } else {
                // no visible hint after this one leaves j at 11
                for (j = i + 1; j < 11; j++) {
                    e = kHintOrder[j];
                    if (m_buttons[e] && 416.0f > m_texts[e]->pos.y)
                        continue;
                    if (m_buttons[e]) {
                        limit = m_buttons[e]->pos.x - hint->pos.x - 5.0f;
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
                if (m_buttons[e] && 416.0f > m_texts[e]->pos.y)
                    continue;
                if (m_buttons[e])
                    break;
            }
            // the limit must be worked out in each arm
            if (m_flagBox && j >= 0 && 0.5f >= krHintPlaces[e]
                && EndsBeyond(hint, m_flagBoxText)) {
                limit = RightEdgeGap(hint, m_flagBoxText);
            } else {
                for (j = i - 1; j >= 0; j--) {
                    e = kHintOrder[j];
                    if (m_buttons[e] && 416.0f > m_texts[e]->pos.y)
                        continue;
                    if (m_buttons[e]) {
                        if (0.5f >= krHintPlaces[e])
                            limit = RightEdgeGap(hint, m_texts[e]);
                        else
                            limit = RightEdgeGap(hint, m_buttons[e]);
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
// Per frame: when the bar shows "Friends" or "Options" (0x1000000000), a game invitation, a friend request or a
// message (in this order) lights the notification icon and plays the alert once per kind; for messages again after there
// were none. Then the bar slides in, or out while the screen closes or with m_hidden, over 0.4 s: every text on the bottom
// row (y >= 416), its button, the direction pad and the icon follow.
void CB3PromptsComponent::UpdateFrame(int arg)
{
    float dt = *(float *)&arg;
    int parent = g_frontEndShared.m_spritePool.m_rootNode;
    bool lit = false;
    int icon;
    unsigned __int64 shown = m_prompts;
    if ((shown & HINT_FRIENDS) || (shown & 0x1000000000ui64)) {
        if (g_buddyClient.HasGameInvites()) {
            if (!m_inviteCued) {
                PromptsNotifyCue();
                m_inviteCued = true;
            }
            icon = 0x83;
            lit = true;
        }
        if (g_buddyClient.HasFriendRequests()) {
            if (!m_requestCued) {
                PromptsNotifyCue();
                m_requestCued = true;
            }
            if (!lit) {
                icon = 0x7D;
                lit = true;
            }
        }
        if (g_buddyClient.HasMessages()) {
            if (!m_messageCued) {
                PromptsNotifyCue();
                m_messageCued = true;
            }
            if (!lit) {
                icon = 0x7F;
                lit = true;
            }
        } else {
            m_messageCued = false;
        }
        if (lit == true) {
            CFeSprite *spr = (CFeSprite *)m_notifyIcon;
            if (!spr) {
                spr = (CFeSprite *)g_frontEndShared.m_spritePool.Alloc(parent, m_layer);
                m_notifyIcon = (CFeSpriteDef *)spr;
                CVec4 colour;
                colour.x = 1.0f; colour.y = 1.0f; colour.z = 1.0f; colour.w = 1.0f;
                CVec2 size(krIconSize, krIconSize);
                CVec2 pivot(0.0f, 0.5f);
                CVec2 pos((m_buttons[4]->pos.x - krIconSize) - krIconGap, krShownOffsetY);
                spr->SetImage(&pos, &pivot, &size, &colour, (CTexture *)g_feIconTextures[icon],
                              &g_iconRects[0].uv0, &g_iconRects[0].uv1, 0);    // 0x5576B0
                FitTexts();
            } else {
                // the texture and the flags, as SetImage sets them
                CFeTextScale *image = &((CFeSpriteDef *)spr)->textScale;
                *(C2DTexture **)&image->x = g_feIconTextures[icon];
                *(int *)&image->y = 0;
            }
        }
    }
    float t;
    float &timer = m_slideTime;
    bool slideOut;
    switch (g_frontEndShared.m_phase) {
    case CFrontEndShared::PHASE_FADE_IN:
    case CFrontEndShared::PHASE_SHOWN:
        slideOut = m_hidden;
        break;
    case CFrontEndShared::PHASE_FORWARD:
    case CFrontEndShared::PHASE_BACK:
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
        CFeSpriteDef *hint = m_texts[(int)i];
        if (hint && hint->pos.y >= 416.0f) {
            SlideHint(hint, y);
            SlideHint(m_buttons[(int)i], y);
        }
    }
    for (unsigned __int64 i = 0; i < 5; i++) {
        CFeSpriteDef *hint = m_upperTexts[(int)i];
        if (hint && hint->pos.y >= 416.0f) {
            SlideHint(hint, y);
            SlideHint(m_upperButtons[(int)i], y);
        }
    }
    if (m_flagBoxText) {
        SlideHint(m_flagBoxText, y);
        SlideHint(m_flagBox, y);
    }
    if (m_notifyIcon)
        SlideHint(m_notifyIcon, y);
}

// FUNCTION: 0x000d5ad0 ?Release@CB3PromptsComponent@@UAEXXZ
// Slot 1: closes the bar: frees every sprite of it, two arrays of 11, two of 5 and three single ones, all in
// the widget's own layer. The 64-bit counter and the two loop forms must stay.
void CB3PromptsComponent::Release()
{
    unsigned __int64 i;
    int layer = m_layer;
    m_active = false;
    CFeSpriteDef **a = m_texts;                 // m_buttons is behind it
    CFeSpriteDef **b = m_upperTexts;            // m_upperButtons is behind it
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
    a = &m_flagBoxText;                         // then m_flagBox and m_notifyIcon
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
void CB3PromptsComponent::SetPrompts(unsigned __int64 flags, int arrows)
{
    if (m_active)
        Release();
    Prepare(flags, arrows);
}
