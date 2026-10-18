// Front-end widgets / presentation (config/tu_split.csv tu 313, 0xD3F30-0xD5DD0: headers H1 H2 H3 H5 H4 H6).
// The button-prompt widget's label builders (this=EDI) and its Func_D5DA0 wrapper.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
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

extern CVec2 g_feLayoutPos[];           // 0x00407EB0 (.data pairs: anchors of the prompt row)
extern CVec4 g_feFadeColour2;
// .data tuning floats (one declaration each: mvplink reads one address per line; with the shared line
// g_fe_57131c/g_fe_57134c were zero-filled in the MVP link and the help bar sat at y = 0, mvploop8)
extern float g_fe_57131c;               // 0x0057131C (504.0: help bar y when hidden)
extern float g_fe_571318;               // 0x00571318
extern float g_fe_57134c;               // 0x0057134C
extern float g_fe_571394;               // 0x00571394 (-61.5: help bar slide)
extern float g_fe_571348;               // 0x00571348
extern float g_fe_571368;               // 0x00571368
extern float g_fe_57132c;               // 0x0057132C (.data: width limit when no neighbour hint is visible)
extern float g_hintScale[];             // 0x00397AF8 (.rdata: default scale per hint slot)           // 0x00557950 (g_feFade+0xD0)
void DrawFeTextCB(CFeSpriteDef *spr, void *ctx);    // 0x001C51A0 (2D library text draw callback)

typedef CFeSpriteDef *CFeSpritePtr;

void BuildPromptLabelFlag(CB3PromptsComponent *w, bool flag);   // 0xD44D0
void BuildPromptLabelLeft(CB3PromptsComponent *w);              // 0xD42E0
void BuildPromptLabelAlt(CB3PromptsComponent *w);               // 0xD4080
void BuildPromptLabelRight(CB3PromptsComponent *w);             // 0xD43D0

// Prompt labels: a text sprite and a button glyph beside it, each allocated on first use in the
// layer of the widget. Only called from Func_D4700 (this=EDI).

// FUNCTION: 0x000d4080 BuildPromptLabelAlt (NONMATCHING xmm register assignment only: the game keeps the anchor x in xmm1 with a copy in xmm6 for the button anchor, we get xmm6=x and the copy in xmm0, and builds the button anchor from xmm6/xmm5 into [ebp-0x10]; tried: CVec2 anchor copy, float locals ax/ay, ay-first, x in place, -half+ax; esc11: also tried ax loaded first, x = ax; x -= half, textPos(ax - half), CVec2 anchor copy of g_feLayoutPos[6], re-reading the global for the anchor, x declared at its use; sv53: x loaded then copied to bx before x -= half gives 9 (x now in xmm1 like the game, remaining: half/0.5 in xmm1/xmm4 vs game xmm0, 1.0f in xmm1 vs xmm0); textPos copy of anchor CVec2 (73), anchor at top (21), half after loads, pointer to g_feLayoutPos[6], scoped text block, reuse pivot/textPos for button: all worse or same; suspect: half's first-use order vs x; best score 9)
void BuildPromptLabelAlt(CB3PromptsComponent *w)
{
    int layer = w->m_layer;
    int texId = g_feTexDict.m_textureId;
    float x = g_feLayoutPos[6].x;
    float y = g_feLayoutPos[6].y;
    float bx = x;
    x -= g_feButtonSizes[3].x * 0.5f + 5.0f;
    if (!w->Raw<CFeSpritePtr>(0x28))
        w->Raw<CFeSpritePtr>(0x28) = g_feTexDict.Alloc(texId, layer);
    const unsigned short *text = g_textBank->strings[0xBFA];
    CVec2 pivot(1.0f, 0.5f);
    CVec2 textPos(x, y);
    w->Raw<CFeSpritePtr>(0x28)->SetupFontText(g_font, &textPos, &pivot, &g_feFadeColour2, text,
                                              DrawFeTextCB, g_k3A35C4);
    if (!w->Raw<CFeSpritePtr>(0x54))
        w->Raw<CFeSpritePtr>(0x54) = g_feTexDict.Alloc(texId, layer);
    CVec2 btnPivot(0.5f, 0.5f);
    CVec2 anchor(bx, y);
    w->Raw<CFeSpritePtr>(0x54)->SetupButton(&anchor, &btnPivot, 3);
}

// FUNCTION: 0x000d42e0
void BuildPromptLabelLeft(CB3PromptsComponent *w)
{
    int layer = w->m_layer;
    int texId = g_feTexDict.m_textureId;
    float x = g_feButtonSizes[3].x * 0.5f + 5.0f;
    x += g_feLayoutPos[2].x;
    if (!w->Raw<CFeSpritePtr>(0x7C))
        w->Raw<CFeSpritePtr>(0x7C) = g_feTexDict.Alloc(texId, layer);
    const unsigned short *text = g_textBank->strings[0x147];
    CVec2 pivot(0.0f, 0.5f);
    CVec2 textPos(x, g_feLayoutPos[2].y);
    w->Raw<CFeSpritePtr>(0x7C)->SetupFontText(g_font, &textPos, &pivot, &g_feFade.colour, text,
                                              DrawFeTextCB, g_k3A35C4);
    if (!w->Raw<CFeSpritePtr>(0x90))
        w->Raw<CFeSpritePtr>(0x90) = g_feTexDict.Alloc(texId, layer);
    CVec2 btnPivot(0.5f, 0.5f);
    w->Raw<CFeSpritePtr>(0x90)->SetupButton(&g_feLayoutPos[2], &btnPivot, 3);
}

// FUNCTION: 0x000d43d0
void BuildPromptLabelRight(CB3PromptsComponent *w)
{
    int layer = w->m_layer;
    int texId = g_feTexDict.m_textureId;
    float x = g_feLayoutPos[4].x - (g_feButtonSizes[3].x * 0.5f + 5.0f);
    if (!w->Raw<CFeSpritePtr>(0x84))
        w->Raw<CFeSpritePtr>(0x84) = g_feTexDict.Alloc(texId, layer);
    const unsigned short *text = g_textBank->strings[0x1C7];
    CVec2 pivot(1.0f, 0.5f);
    CVec2 textPos(x, g_feLayoutPos[4].y);
    w->Raw<CFeSpritePtr>(0x84)->SetupFontText(g_font, &textPos, &pivot, &g_feFade.colour, text,
                                              DrawFeTextCB, g_k3A35C4);
    if (!w->Raw<CFeSpritePtr>(0x98))
        w->Raw<CFeSpritePtr>(0x98) = g_feTexDict.Alloc(texId, layer);
    CVec2 btnPivot(0.5f, 0.5f);
    w->Raw<CFeSpritePtr>(0x98)->SetupButton(&g_feLayoutPos[4], &btnPivot, 3);
}

// FUNCTION: 0x000d44d0
void BuildPromptLabelFlag(CB3PromptsComponent *w, bool flag)
{
    int layer = w->m_layer;
    int texId = g_feTexDict.m_textureId;
    int textId = flag ? 0x1C5 : 0x1C6;
    float x = g_feLayoutPos[3].x - (g_feButtonSizes[8].x * 0.5f + 5.0f);
    if (!w->Raw<CFeSpritePtr>(0x80))
        w->Raw<CFeSpritePtr>(0x80) = g_feTexDict.Alloc(texId, layer);
    const unsigned short *text = g_textBank->strings[textId];
    CVec2 pivot(1.0f, 0.5f);
    CVec2 textPos(x, g_feLayoutPos[3].y);
    w->Raw<CFeSpritePtr>(0x80)->SetupFontText(g_font, &textPos, &pivot, &g_feFade.colour, text,
                                              DrawFeTextCB, g_k3A35C4);
    if (!w->Raw<CFeSpritePtr>(0x94))
        w->Raw<CFeSpritePtr>(0x94) = g_feTexDict.Alloc(texId, layer);
    CVec2 btnPivot(0.5f, 0.5f);
    w->Raw<CFeSpritePtr>(0x94)->SetupButton(&g_feLayoutPos[3], &btnPivot, 8);
}

// Hint rows: a text sprite at +0x1C + slot*4 and its button glyph at +0x48 + slot*4. Opened by Func_D4700.
// FUNCTION: 0x000d3f30 ?AddHint@CB3PromptsComponent@@QAEXHHM@Z
void CB3PromptsComponent::AddHint(int textId, int slot, float scale)
{
    int layer = m_layer;
    int texId = g_feTexDict.m_textureId;
    if (scale < 0.0f)
        scale = g_hintScale[slot];
    float pivotX = 0.0f;
    float y = (g_fe_571368 - g_fe_571348) * scale + g_fe_571348;
    float x = g_fe_57131c;
    if (g_feScreenPhase == 5)
        x = g_fe_57131c + g_fe_571394;
    float textX;
    float half = 0.5f * g_feButtonSizes[slot].x + 5.0f;
    if (scale > 0.5f) {
        pivotX = 1.0f;
        textX = y - half;
    } else
        textX = half + y;
    if (!Raw < CFeSpritePtr > (0x1C + slot * 4))
        Raw < CFeSpritePtr > (0x1C + slot * 4) = g_feTexDict.Alloc(texId, layer);
    CVec2 pivot(pivotX, 0.5f);
    CVec2 textPos(textX, x);
    Raw < CFeSpritePtr > (0x1C + slot * 4)->SetupFontText(g_font, &textPos, &pivot, &g_feFadeColour2, g_textBank->strings[textId], DrawFeTextCB, g_k3A35C4);
    if (!Raw < CFeSpritePtr > (0x48 + slot * 4))
        Raw < CFeSpritePtr > (0x48 + slot * 4) = g_feTexDict.Alloc(texId, layer);
    CVec2 btnPivot(0.5f, 0.5f);
    CVec2 anchor(y, x);
    Raw < CFeSpritePtr > (0x48 + slot * 4)->SetupButton(&anchor, &btnPivot, slot);
}

// FUNCTION: 0x000d4180 ?Func_D4180@CB3PromptsComponent@@QAEX_N@Z
// (esc81: the button pivot is declared in each arm; the common stores are hoisted above the branch into the
// slot the text arms' pivot used. One pivot in a block before the `if` got a slot of its own.)
void CB3PromptsComponent::Func_D4180(bool alt)
{
    int layer = m_layer;
    int texId = g_feTexDict.m_textureId;
    if (!Raw<CFeSpritePtr>(0x78))
        Raw<CFeSpritePtr>(0x78) = g_feTexDict.Alloc(texId, layer);
    float half = g_feButtonSizes[5].x * 0.5f + 5.0f;
    if (alt) {
        const unsigned short *text = g_textBank->strings[0x14];
        CVec2 pivot(0.0f, 0.5f);
        CVec2 textPos(g_feLayoutPos[5].x + half, g_feLayoutPos[5].y);
        Raw<CFeSpritePtr>(0x78)->SetupFontText(g_font, &textPos, &pivot, &g_feFadeColour2, text,
                                               DrawFeTextCB, g_k3A35C4);
    } else {
        const unsigned short *text = g_textBank->strings[0x14];
        CVec2 pivot(0.0f, 0.5f);
        CVec2 textPos(g_feLayoutPos[1].x + half, g_feLayoutPos[1].y);
        Raw<CFeSpritePtr>(0x78)->SetupFontText(g_font, &textPos, &pivot, &g_feFade.colour, text,
                                               DrawFeTextCB, g_k3A35C4);
    }
    if (!Raw<CFeSpritePtr>(0x8C))
        Raw<CFeSpritePtr>(0x8C) = g_feTexDict.Alloc(texId, layer);
    if (alt) {
        CVec2 pivot(0.5f, 0.5f);
        Raw<CFeSpritePtr>(0x8C)->SetupButton(&g_feLayoutPos[5], &pivot, 5);
    } else {
        CVec2 pivot(0.5f, 0.5f);
        Raw<CFeSpritePtr>(0x8C)->SetupButton(&g_feLayoutPos[1], &pivot, 5);
    }
}

// FUNCTION: 0x000d45e0
void CB3PromptsComponent::Func_D45E0(int textId, bool flag)
{
    int layer = m_layer;
    int texId = g_feTexDict.m_textureId;
    float x = g_fe_571318;
    float y = g_fe_57131c;
    if (!flag)
        x = g_fe_57134c;
    if (g_feScreenPhase == 5)
        y = g_fe_571394 + g_fe_57131c;
    if (!Raw<CFeSpritePtr>(0x9C))
        Raw<CFeSpritePtr>(0x9C) = g_feTexDict.Alloc(texId, layer);
    const unsigned short *text = g_textBank->strings[textId];
    CVec2 pivot(0.0f, 0.5f);
    CVec2 textPos(x + 21.0f, y);
    Raw<CFeSpritePtr>(0x9C)->SetupFontText(g_font, &textPos, &pivot, &g_feFadeColour2, text,
                                           DrawFeTextCB, g_k3A35C4);
    if (!Raw<CFeSpritePtr>(0xA0))
        Raw<CFeSpritePtr>(0xA0) = g_feTexDict.Alloc(texId, layer);
    CVec2 boxPivot(0.5f, 0.5f);
    CVec2 anchor(x, y);
    Raw<CFeSpritePtr>(0xA0)->SetupFlagBox(&anchor, &boxPivot, Raw<int>(0x18));
}

// Hint placement order (0x397B24, .rdata): the slots in the order the layout pass visits them.
static const int kHintOrder[11] = { 5, 8, 0, 9, 6, 7, 4, 3, 10, 2, 1 };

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
static __forceinline int FindNextHint(CB3PromptsComponent *w, int i)
{
    int j = i + 1;
    while (j < 11 && !HintVisible(w, kHintOrder[j]))
        j++;
    return j;
}

// FUNCTION: 0x000d4c80 (NONMATCHING decompiled from the asm, never compared line for line: the game unrolls the neighbour searches x4 and keeps xmm3/xmm4/xmm5/xmm6 as hoisted constants; the slot-0 special case leaves the search index stale in the game; tried: first compile only)
// Squeezes each visible hint's text sprite so it doesn't run into its neighbour: for every slot in
// kHintOrder it finds the nearest visible neighbour (before it for right-aligned hints, after it for
// left-aligned ones) and, when the text is wider than the room, scales it down about its anchor.
// this=ECX (kept).
void CB3PromptsComponent::Func_D4C80()
{
    for (int i = 0; i < 11; i++) {
        int slot = kHintOrder[i];
        CFeSpriteDef *hint = Raw<CFeSpritePtr>(0x1C + slot * 4);
        if (!hint || 416.0f > hint->pos.y)
            continue;
        float anchorX, centreY, pivotX, limit;
        const float pivotY = 0.5f;
        if (0.5f >= g_hintScale[slot] || (slot == 2 && (Raw<unsigned __int64>(0x10) & 0x80))) {
            // left-aligned: anchored at the text's own position, bounded by the next visible hint
            anchorX = hint->pos.x;
            pivotX = 0.0f;
            centreY = hint->size.y * 0.5f + hint->pos.y;
            int e;
            int j = 0;
            if (slot == 0 && (Raw<unsigned __int64>(0x10) & 0x80))
                e = 2;
            else {
                j = FindNextHint(this, i);
                e = kHintOrder[j < 11 ? j : 10];
            }
            CFeSpriteDef *right = Raw<CFeSpritePtr>(0xA4);
            CFeSpriteDef *mine = Raw<CFeSpritePtr>(0x1C + slot * 4);
            if (right && right->pos.x > mine->pos.x)
                limit = right->pos.x - mine->pos.x - 5.0f;
            else if (j < 11 && Raw<CFeSpritePtr>(0xA0) && g_hintScale[e] > 0.5f &&
                     Raw<CFeSpritePtr>(0xA0)->pos.x > mine->pos.x)
                limit = Raw<CFeSpritePtr>(0xA0)->pos.x - mine->pos.x - 5.0f;
            else {
                int k = FindNextHint(this, i);
                if (k == 11)
                    limit = g_fe_57132c;
                else
                    limit = Raw<CFeSpritePtr>(0x48 + kHintOrder[k] * 4)->pos.x - mine->pos.x - 5.0f;
            }
        } else {
            // right-aligned: anchored at the text's far edge, bounded by the previous visible hint
            CFeSpriteDef *mine = Raw<CFeSpritePtr>(0x1C + slot * 4);
            anchorX = mine->size.x + mine->pos.x;
            float anchorY = mine->size.y + mine->pos.y;
            pivotX = 1.0f;
            centreY = hint->size.y * 0.5f + anchorY;
            int j = FindPrevHint(this, i);
            bool done = false;
            if (Raw<CFeSpritePtr>(0xA0) && j >= 0 && !(0.5f < g_hintScale[kHintOrder[j]])) {
                CFeSpriteDef *box = Raw<CFeSpritePtr>(0x9C);
                mine = Raw<CFeSpritePtr>(0x1C + slot * 4);
                if (mine->size.x + mine->pos.x > box->size.x + box->pos.x) {
                    limit = (mine->size.x + mine->pos.x) - (box->size.x + box->pos.x) - 5.0f;
                    done = true;
                }
            }
            if (!done) {
                int k = FindPrevHint(this, i);
                if (k < 0)
                    limit = g_fe_57132c;
                else {
                    int e = kHintOrder[k];
                    CFeSpriteDef *ref = (0.5f < g_hintScale[e]) ? Raw<CFeSpritePtr>(0x48 + e * 4)
                                                                 : Raw<CFeSpritePtr>(0x1C + e * 4);
                    mine = Raw<CFeSpritePtr>(0x1C + slot * 4);
                    limit = (mine->size.x + mine->pos.x) - (ref->size.x + ref->pos.x) - 5.0f;
                }
            }
        }
        CFeSpriteDef *t = Raw<CFeSpritePtr>(0x1C + slot * 4);
        if (t->size.x > limit) {
            float f = limit / t->size.x;
            t->size.x = t->size.x * f;
            t->size.y = t->size.y * f;
            t = Raw<CFeSpritePtr>(0x1C + slot * 4);
            t->pos.x = anchorX - t->size.x * pivotX;
            t->pos.y = centreY - t->size.y * pivotY;
        }
    }
}

// Slot0 (0xD5180) data: the help bar's rest y (g_fe_57131C + g_fe_571394 = 442.5) and slide rate, the
// notification arrow's y, its icon textures (g_feIconTextures) and the front-end sound channel.
extern float g_fe_571364;               // 0x00571364 (442.5: notification icon y)
extern float g_fe_5712F4;               // 0x005712F4 (2.5 = 1 / 0.4 s)
extern CVec2 g_feUnitUV5576B0[2];       // 0x005576B0 (uv0, uv1 of the unit rectangle)

static inline void SlideHint(CFeSpriteDef *spr, float y)
{
    spr->pos.x = spr->pos.x;
    spr->pos.y = y - spr->size.y * 0.5f;
}

// FUNCTION: 0x000d5180 ?Slot0@CB3PromptsComponent@@UAEXH@Z (NONMATCHING p567 harness build (was an MVP draft from the disassembly, mvploop8))
// Per frame (dt on the stack): when the bar shows the online hints (bit 6 / bit 36), a buddy message,
// invite or game invite lights the notification icon (+0xA4) and plays the alert once per kind
// (+0xB0..+0xB2). Then, in screen phases 2-5, the bar slides in (2, 5) or out (3, 4, or +0xAC set) over
// 0.4 s: every hint sprite on the bottom row (y >= 416) and its label follow.
void CB3PromptsComponent::Slot0(int arg)
{
    float dt = *(float *)&arg;
    int parent = g_feTexDict.m_textureId;
    bool lit = false;
    int icon;
    unsigned __int64 shown = Raw<unsigned __int64>(0x10);
    if ((shown & 0x40) || (shown & 0x1000000000ui64)) {
        if (g_buddyClient.HasGameInvites()) {
            if (!Raw<bool>(0xB1)) {
                g_sfx.Play(g_sfx.m_channelB, 0x937D5199EDFC0000ui64, 0.5f, 1.0f, false, 0.0f);
                Raw<bool>(0xB1) = true;
            }
            icon = 0x83;
            lit = true;
        }
        if (g_buddyClient.HasInvites()) {
            if (!Raw<bool>(0xB2)) {
                g_sfx.Play(g_sfx.m_channelB, 0x937D5199EDFC0000ui64, 0.5f, 1.0f, false, 0.0f);
                Raw<bool>(0xB2) = true;
            }
            if (!lit) {
                icon = 0x7D;
                lit = true;
            }
        }
        if (g_buddyClient.HasMessages()) {
            if (!Raw<bool>(0xB0)) {
                g_sfx.Play(g_sfx.m_channelB, 0x937D5199EDFC0000ui64, 0.5f, 1.0f, false, 0.0f);
                Raw<bool>(0xB0) = true;
            }
            if (!lit) {
                icon = 0x7F;
                lit = true;
            }
        } else {
            Raw<bool>(0xB0) = false;
        }
        if (lit) {
            CFeSprite *spr = Raw<CFeSprite *>(0xA4);
            if (!spr) {
                spr = (CFeSprite *)g_feTexDict.Alloc(parent, m_layer);
                Raw<CFeSprite *>(0xA4) = spr;
                CVec2 pivot(0.0f, 0.5f);
                CVec4 colour;
                colour.x = 1.0f; colour.y = 1.0f; colour.z = 1.0f; colour.w = 1.0f;
                CVec2 size(24.0f, 24.0f);
                CVec2 pos((Raw<CFeSpriteDef *>(0x58)->pos.x - 24.0f) - 3.0f, g_fe_571364);
                spr->SetImage(&pos, &pivot, &size, &colour, (CTexture *)g_feIconTextures[icon],
                              &g_feUnitUV5576B0[0], &g_feUnitUV5576B0[1], 0);
                Func_D4C80();
            } else {
                *(C2DTexture **)((char *)spr + 0x30) = g_feIconTextures[icon];
                *(int *)((char *)spr + 0x34) = 0;
            }
        }
    }
    float t;
    float &timer = Raw<float>(0xA8);
    switch (g_feScreenPhase) {
    case 2:
    case 5:
        if (!Raw<bool>(0xAC)) {
            timer += dt;
            if (timer >= 0.4f) {
                timer = 0.4f;
                t = 1.0f;
            } else {
                t = timer * g_fe_5712F4;
            }
            break;
        }
        // fall through: the bar is held hidden
    case 3:
    case 4:
        timer -= dt;
        if (0.0f >= timer) {
            timer = 0.0f;
            t = 0.0f;
        } else {
            t = timer * g_fe_5712F4;
        }
        break;
    default:
        return;
    }
    float y = g_fe_571394 * t + g_fe_57131c;
    for (int i = 0; i < 11; i++) {
        CFeSpriteDef *hint = Raw<CFeSpritePtr>(0x1C + i * 4);
        if (hint && hint->pos.y >= 416.0f) {
            SlideHint(hint, y);
            SlideHint(Raw<CFeSpritePtr>(0x48 + i * 4), y);
        }
    }
    for (int i = 0; i < 5; i++) {
        CFeSpriteDef *hint = Raw<CFeSpritePtr>(0x74 + i * 4);
        if (hint && hint->pos.y >= 416.0f) {
            SlideHint(hint, y);
            SlideHint(Raw<CFeSpritePtr>(0x88 + i * 4), y);
        }
    }
    if (Raw<CFeSpritePtr>(0x9C)) {
        SlideHint(Raw<CFeSpritePtr>(0x9C), y);
        SlideHint(Raw<CFeSpritePtr>(0xA0), y);
    }
    if (Raw<CFeSpritePtr>(0xA4))
        SlideHint(Raw<CFeSpritePtr>(0xA4), y);
}

// FUNCTION: 0x000d5da0
void CB3PromptsComponent::Func_D5DA0(unsigned __int64 flags, int c)
{
    if (m_active)
        Release();
    Func_D4700(flags, c);
}

// FUNCTION: 0x000d4700 ?Func_D4700@CB3PromptsComponent@@QAE_N_KH@Z (NONMATCHING sv62_04 best score 10: only the Func_D4C80 call differs: the game passes this in ECX (`mov ecx,ebx` before the +0xB2 store), ours in EAX, so the fix is D4C80's own convention (its body is NONMATCHING). sv62_04 fixed: `Has*() ? true : false` gives the game's test/setne; Has* stand-ins shaped like the real bodies give this=EDI. Older note: the game calls the three CBuddyClient::Has* queries with this=EDI (0x57C1CC, loaded once) and normalises each result (`test al,al / setne`) before the +0xB0..+0xB2 stores; the harness stand-ins take this on the stack and store al directly; everything before (entry, the 64-bit flag tests, xmm7 = -1.0f, the fade switch, all hint chains) matches since esc67's (unsigned __int64 flags, int c) signature. Earlier tries: {a,b} combined by shifts vs a 64-bit view of &a, fade if-chain forms)
// Opens the button-prompt overlay for the 64-bit prompt-flag mask (c is stored with it): adds a
// hint for each flag that is set. (this and flags on the stack, c in EDX, ret 0xC)
bool CB3PromptsComponent::Func_D4700(unsigned __int64 flags, int c)
{
    CONV_STACK_THIS();
    CONV_STACK(flags);
    int id;                            // left unassigned on the paths where no flag matched
    m_active = true;
    m_0B = false;
    Raw<unsigned __int64>(0x10) = flags;
    Raw<int>(0x18) = c;
    Raw<bool>(0xAC) = false;
    float fade;
    switch (g_feScreenPhase) {
    case 2: case 3: case 4:
        fade = g_fe_557A60 * 0.4f;
        break;
    case 5:
        fade = 0.4f;
        break;
    default:
        fade = 0.0f;
        break;
    }
    Raw<float>(0xA8) = fade;
    if (flags & 0x419E9003) {
        if (flags & 1)
            id = 0x13D;
        else if (flags & 2)
            id = 0x13E;
        else if (flags & 0x1000)
            id = 0x1AC;
        else if (flags & 0x8000)
            id = 0x1AD;
        else if (flags & 0x20000)
            id = 0x148;
        else if (flags & 0x800000)
            id = 0x2F2;
        else if (flags & 0x40000)
            id = 0x2ED;
        else if (flags & 0x80000)
            id = 0x258;
        else if (flags & 0x100000)
            id = 0x146;
        else if (flags & 0x1000000)
            id = 0x82;
        else if (flags & 0x40000000)
            id = 0xBFB;
        AddHint(id, 0, -1.0f);
    }
    unsigned __int64 f = Raw<unsigned __int64>(0x10);
    if (f & 0x1C00020681CULL) {
        if (f & 4)
            id = 0x13F;
        else if (f & 8)
            id = 0x140;
        else if (f & 0x10)
            id = 0x144;
        else if (f & 0x800)
            id = 0x1AB;
        else if (f & 0x4000)
            id = 0x1A9;
        else if (f & 0x2000)
            id = 0x1AD;
        else if (f & 0x200000)
            id = 0x2F1;
        else if (f & 0x4000000000ULL)
            id = 0xC3D;
        else if (f & 0x8000000000ULL)
            id = 0xBF6;
        else if (f & 0x10000000000ULL)
            id = 0xC4D;
        AddHint(id, 1, -1.0f);
    }
    if (Raw<unsigned __int64>(0x10) & 0x480) {
        float scale = -1.0f;
        if (Raw<unsigned __int64>(0x10) & 0x400)
            id = 0x396;
        else if (Raw<unsigned __int64>(0x10) & 0x80) {
            scale = 0.24f;
            id = 0x145;
        }
        AddHint(id, 2, scale);
    }
    if (Raw<unsigned __int64>(0x10) & 0x4000000)
        AddHint(0x986, 6, -1.0f);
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
        id = 0x143;
        AddHint(id, 3, -1.0f);
    }
    if (Raw<unsigned __int64>(0x10) & 0x1000000040ULL) {
        if (Raw<unsigned __int64>(0x10) & 0x40)
            id = 0x13;
        else if (Raw<unsigned __int64>(0x10) & 0x1000000000ULL)
            id = 0xBF0;
        AddHint(id, 4, -1.0f);
    }
    if (Raw<unsigned __int64>(0x10) & 0x10000)
        AddHint(0x411, 4, -1.0f);
    if (Raw<unsigned __int64>(0x10) & 0x100)
        Func_D45E0(0x141, (Raw<unsigned __int64>(0x10) & 0x80000000) != 0);
    if (Raw<unsigned __int64>(0x10) & 0x80000000)
        AddHint(0x9CF, 7, -1.0f);
    if (Raw<unsigned __int64>(0x10) & 0x100000000ULL)
        AddHint(0x28, 9, -1.0f);
    if (Raw<unsigned __int64>(0x10) & 0x200000000ULL)
        AddHint(0x29, 9, -1.0f);
    if (Raw<unsigned __int64>(0x10) & 0x400000000ULL)
        AddHint(0x20, 10, -1.0f);
    if (Raw<unsigned __int64>(0x10) & 0x800000000ULL)
        AddHint(0xBE2, 9, -1.0f);
    Raw<bool>(0xB0) = g_buddyClient.HasMessages() ? true : false;
    Raw<bool>(0xB1) = g_buddyClient.HasGameInvites() ? true : false;
    Raw<bool>(0xB2) = g_buddyClient.HasInvites() ? true : false;
    Func_D4C80();
    Slot0(0);
    return true;
}

// FUNCTION: 0x000d5ad0 ?Release@CB3PromptsComponent@@UAEXXZ (NONMATCHING register allocation: the game keeps the layer in EDI with one shared layer<<4 temp (EDX) for both frees of an iteration and the 64-bit counter high half at [esp+0x18]; ours keeps the layer in ESI, shifts it in place and saves this at [esp+0x14]. p591: in the game `this` stays in ECX all along (never spilled) and the layer is homed at [esp+0x10] (copied `mov edx,edi; shl edx,4` per free, EDI then reused as the node temp and reloaded from the stack); 467 diff lines; tried: one natural form, m_active store before the layer load)
// // Frees every sprite block the widget holds: two arrays of 11, two of 5 and three singles, all in
// the widget's own layer (the loop counters are 64-bit in the game).
void CB3PromptsComponent::Release()
{
    int layer = m_layer;
    m_active = false;
    CFeSpritePtr *a = &Raw<CFeSpritePtr>(0x1C);     // [11] at +0x1C, [11] at +0x48
    CFeSpritePtr *b = &Raw<CFeSpritePtr>(0x74);     // [5] at +0x74, [5] at +0x88
    for (unsigned __int64 i = 0; i < 11; i++) {
        if (a[i]) {
            g_feTexDict.FreeInline(a[i], layer);
            a[i] = 0;
        }
        if (a[i + 11]) {
            g_feTexDict.FreeInline(a[i + 11], layer);
            a[i + 11] = 0;
        }
    }
    for (unsigned __int64 i = 0; i < 5; i++) {
        if (b[i]) {
            g_feTexDict.FreeInline(b[i], layer);
            b[i] = 0;
        }
        if (b[i + 5]) {
            g_feTexDict.FreeInline(b[i + 5], layer);
            b[i + 5] = 0;
        }
    }
    CFeSpritePtr *c = &Raw<CFeSpritePtr>(0x9C);     // three singles
    if (c[0]) {
        g_feTexDict.FreeInline(c[0], layer);
        c[0] = 0;
    }
    if (c[1]) {
        g_feTexDict.FreeInline(c[1], layer);
        c[1] = 0;
    }
    if (c[2]) {
        g_feTexDict.FreeInline(c[2], layer);
        c[2] = 0;
    }
}
