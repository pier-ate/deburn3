// The hint on the loading screen (CB3TipComponent): a title and two lines of text, each with a bar behind it.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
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
#include "frontend/feicons.h"
#include "frontend/fesprite.h"
#include "frontend/scrollbar.h"
#include "frontend/tip.h"
#include "frontend/randomunlock.h"      // g_feRandom
#include "core/textbank.h"
#include "hud/hudwidget.h"              // g_hudTextures
#include "track/texdict.h"
#include "core/conv.h"
#include "render/graphicsmgr.h"
#include "frontend/feheaploop.h"        // FreeInLoop

// The file's own constants, in the game's order.
const float krHintBarWidth    = 110.0f;
const float krHintTextHeight  = 27.0f;
const float krHintRowStep     = 33.0f;
const float krHintTitleHeight = 36.0f;
const float krHintTitleWidth  = 400.0f;
const float krHintBarHeight   = 28.0f;
const float krHintCapWidth    = 500.0f;

const CVec2 kHintTitlePosition(556.0f, 107.0f);                         // 0x004087B0
const CVec2 kHintTitleBarPosition(krMenuTotalWidth - krHintCapWidth, 107.0f); // 0x004087B8 140
const CVec2 kHintTextPosition(120.0f, 140.0f);                          // 0x004087C0
const CVec2 kHintTextStep(-30.0f, 33.0f);                               // 0x004087C8
const CVec2 kHintBarPosition(krMenuTotalWidth - krHintCapWidth, 140.0f); // 0x004087D0 140
const CVec2 kHintBarStep(0.0f, 33.0f);                                  // 0x004087D8
const CVec2 kHintPromptPosition(krMenuPageRightEdge - 40.0f, 360.0f);   // 0x004087E0 570 no reader known, as the next
const CVec2 kHintPromptBarPosition(krMenuTotalWidth, 360.0f);           // 0x004087E8 640
const CVec2 kHintTitleUV0(0.0f, 0.1640625f);                            // 0x004087F0
const CVec2 kHintTitleUV1(0.6484375f, 0.3984375f);                      // 0x004087F8
const CVec2 kHintRowUVs[4] = { CVec2(0.0f, 0.4296875f), CVec2(0.6484375f, 0.65625f), CVec2(0.0f, 0.6875f), CVec2(0.6484375f, 0.9140625f) }; // 0x00408800
const CVec2 kHintCapUV0(0.6640625f, 0.1640625f);                        // 0x00408820
const CVec2 kHintCapUV1(1.0f, 0.3984375f);                              // 0x00408828

// Never called: it only keeps constants in the file that the game's file has too. Two of them stand as plain numbers in the
// code below (27.0f, 28.0f) and must stay so.
inline float UnplacedConstants323(float r) { return r * krHintTextHeight + r * krHintRowStep + r * krHintBarHeight; }

// FUNCTION: 0x000eddc0
// Shows a hint, `kind` = TIP_. A hint is three texts in a row in the text bank: the title and two lines.
// A line that would run past the right edge is made smaller.
bool __stdcall ShowHintPanel(CB3TipComponent *w, int kind, int textId)
{
    static const float kHintTitleSpacing = 1.5f;
    enum { TITLE_FLAGS = FETEXT_OUTLINE | FETEXT_SHADOW | FETEXT_ITALIC | FETEXT_NARROW };
    // A read without effect; it must stay, because it changes the order of the factors in the loop below.
    { float z = kHintTextStep.x; }
    int root = g_frontEndShared.m_spritePool.m_rootNode;
    CTexDict *hud = g_hudTextures;
    int layer = w->m_layer;
    int textLayer = layer + 1;
    CTexture *bars = hud->Find("loading_bars");
    w->m_active = true;
    w->m_0B = false;
    CFeSprite *head = (CFeSprite *)g_frontEndShared.m_spritePool.Alloc(root, textLayer);
    w->m_title = head;
    if (kind == TIP_TITLE_ONLY) {
        CVec2 pivot(1.0f, 0.5f);
        head->SetText(&kHintTitlePosition, &pivot, &g_frontEndShared.m_text, &g_frontEndShared.m_text2, krHintTitleHeight, kHintTitleSpacing, g_textBank->strings[textId], TITLE_FLAGS, krHintTitleWidth);
        return true;
    }
    // The last hint of each list never comes: there are 15 from 0x8D6 on (0x900) and 11 from 0x904 on (0x922).
    int base;
    if (kind == TIP_PLAYED)
        base = (g_feRandom.Int() % 14 + 0x2F2) * 3;     // from text 0x8D6 on
    else if (kind == TIP_TRIED)
        base = g_feRandom.Int() % 10 * 3 + 0x904;
    else
        base = textId;
    // the two lines, each with its bar and the end of the bar
    // (float)i must be written out at each use, and the order of the sums must stay.
    for (int i = 0; i < 2; i++) {
        CFeSpriteDef *text = g_frontEndShared.m_spritePool.Alloc(root, textLayer);
        ((void **)&w->m_lines)[i] = text;
        CVec2 textPivot(0.0f, 0.5f);
        CVec2 anchor = kHintTextStep * (float)i + kHintTextPosition;
        text->SetupFontText(27.0f, g_graphicsManager.m_font, &anchor, &textPivot, &g_frontEndShared.m_white, g_textBank->strings[base + 1 + i], g_2dTextDraw[2]);
        *(CVec2 *)&text->textScale = CVec2(1.2f / text->size.x, 1.2f / text->size.y);

        CFeSprite *bar = (CFeSprite *)g_frontEndShared.m_spritePool.Alloc(root, layer);
        w->m_pairs[i].first = bar;
        CVec2 imgPos = kHintBarPosition + kHintBarStep * (float)i;
        CVec2 imgSize(krHintBarWidth, 28.0f);
        CVec2 imgPivot(1.0f, 0.5f);
        bar->SetImage(&imgPos, &imgPivot, &imgSize, &g_frontEndShared.m_white, bars,
                      &kHintRowUVs[i * 2], &kHintRowUVs[i * 2 + 1], 0);

        CFeSprite *cap = (CFeSprite *)g_frontEndShared.m_spritePool.Alloc(root, layer);
        w->m_pairs[i].second = cap;
        CVec2 capPos = kHintBarStep * (float)i + kHintBarPosition;
        CVec2 capSize(krHintCapWidth, 28.0f);
        CVec2 capPivot(0.0f, 0.5f);
        cap->SetImage(&capPos, &capPivot, &capSize, &g_frontEndShared.m_white, bars,
                      &kHintCapUV0, &kHintCapUV1, 0);

        // The line may not run past the panel's right edge: shrink it to fit and place it again.
        CFeSpriteDef *&line = ((CFeSpriteDef **)&w->m_lines)[i];   // must be a reference
        CVec2 sz = line->size;
        CVec2 at = line->pos;
        if (sz.x + at.x > krMenuPageRightEdge) {
            float k = (krMenuPageRightEdge - at.x) / sz.x;
            sz.x = sz.x * k;
            sz.y = sz.y * k;
            line->size = sz;
            line->pos = kHintTextStep * (float)i + kHintTextPosition - sz * CVec2(0.0f, 0.5f);
        }
    }
    CVec2 headPivot(1.0f, 0.5f);
    ((CFeSprite *)w->m_title)->SetText(&kHintTitlePosition, &headPivot, &g_frontEndShared.m_text, &g_frontEndShared.m_text2, krHintTitleHeight, kHintTitleSpacing, g_textBank->strings[base], TITLE_FLAGS, krHintTitleWidth);

    CFeSprite *hdrImg = (CFeSprite *)g_frontEndShared.m_spritePool.Alloc(root, layer);
    w->m_bar = hdrImg;
    CVec2 hdrSize(krHintBarWidth, 28.0f);
    CVec2 hdrPivot(1.0f, 0.5f);
    hdrImg->SetImage(&kHintTitleBarPosition, &hdrPivot, &hdrSize, &g_frontEndShared.m_white, bars,
                     &kHintTitleUV0, &kHintTitleUV1, 0);

    CFeSprite *endImg = (CFeSprite *)g_frontEndShared.m_spritePool.Alloc(root, layer);
    w->m_cap = endImg;
    CVec2 endSize(krHintCapWidth, 28.0f);
    CVec2 endPivot(0.0f, 0.5f);
    endImg->SetImage(&kHintTitleBarPosition, &endPivot, &endSize, &g_frontEndShared.m_white, bars,
                     &kHintCapUV0, &kHintCapUV1, 0);
    return true;
}

#include "core/startvalue.h"

// CFeSpritePool::Free (0x1C68C0), inline.
static __forceinline void ReleaseFree(CFeSpritePool *dict, int layer, void *mem)
{
    CFeBlock *block = (CFeBlock *)mem - 1;
    CFeBlockList *list = &dict->m_layers[layer].blocks;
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

// Frees both sprites of a pair. Must stay a function of its own.
static __forceinline void FreePair(CFeBlockPair *pair, int layer)
{
    ReleaseFree(&g_frontEndShared.m_spritePool, layer, pair->first);
    pair->first = 0;
    ReleaseFree(&g_frontEndShared.m_spritePool, layer, pair->second);
    pair->second = 0;
}

// FUNCTION: 0x000ee490
// Slot 1: takes the hint off the screen. The loop must use FreeInLoop and the single sprites ReleaseFree.
void CB3TipComponent::Release()
{
    int layer = m_layer;
    int upper = layer + 1;
    m_active = false;
    if (m_lines.first)
        FreePair(&m_lines, upper);
    CFeBlockPair *pr = m_pairs;
    for (int n = 2; n != 0; n--, pr++) {
        if (pr->first) {
            FreeInLoop(layer, pr->first);
            pr->first = 0;
            FreeInLoop(layer, pr->second);
            pr->second = 0;
        }
    }
    if (m_title) {
        ReleaseFree(&g_frontEndShared.m_spritePool, upper, m_title);
        m_title = 0;
    }
    if (m_cap) {
        ReleaseFree(&g_frontEndShared.m_spritePool,layer, m_cap);
        m_cap = 0;
    }
    if (m_bar) {
        ReleaseFree(&g_frontEndShared.m_spritePool,layer, m_bar);
        m_bar = 0;
    }
}
