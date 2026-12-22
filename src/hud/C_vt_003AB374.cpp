// Letterbox widget (provisional; config/tu_split.csv tu 98, 0x509B0-0x511C0, .CRT$XCU seg 92,
// vtable 0x3AB374). 0x50BB0 in the start list is not a function: it is the middle of Rebuild.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "hud/letterboxwidget.h"
#include "core/conv.h"

#include <float.h>

// TU-local data (seg 92: entries 1554-1559).
static CVec2 s_topPos(0.0f, 0.0f);                                  // 0x004A2570 (statically zero)
static CVec2 s_bottomPos(0.0f, kScreenHeight * 0.875f);             // 0x004A2580
static CVec2 s_topSize(kScreenWidth, kScreenHeight * 0.125f);       // 0x0054F7C8
static CVec2 s_bottomSize(kScreenWidth, kScreenHeight * 0.125f);    // 0x0054F7B0
static CVec2 s_promptPos(kScreenWidth - 30.0f, kScreenHeight * 0.875f - 16.0f);   // 0x0054F7A0
static CVec2 s_lineSize(kScreenWidth, 2.0f);                        // 0x003FD170

// Draw2DSprite 0x001C1930: frontend/fespritecore.h (via hud/hudwidget.h), stored through HudDrawFn.

// FUNCTION: 0x000509b0
bool CLetterboxWidget::Init(int player, int anchor, int flags)
{
    CB3HUDComponent::Init(3, player, 6, 0, anchor, flags);
    CHudView *view = &m_owner->players[m_player].view;
    CHudSprite *parent = (CHudSprite *)view->layer;
    int pool = m_poolId;
    // matching (esc580, MATCH_VOLATILE exception): the game computes the prompt pool up front and keeps it in
    // the push-ecx stack slot across the four Allocs; every plain form (local at the top/after m_progress, a
    // `const int &` helper, short pool, permuter 600 s) re-computes `lea eax,[ebx+2]` at the call instead.
    MATCH_VOLATILE int promptPool = pool + 2;
    m_progress = &g_raceState.racerPool[player].progress;
    view->pools[pool].flags = 8;
    m_topBar = view->AllocSprite(pool, parent);
    m_topLine = view->AllocSprite(pool, parent);
    m_bottomBar = view->AllocSprite(pool, parent);
    m_bottomLine = view->AllocSprite(pool, parent);
    m_prompt = view->AllocSprite(promptPool, parent);
    Rebuild(2);
    HudLetterboxFlag(m_owner) = true;
    return true;
}

// FUNCTION: 0x00050a70  (NONMATCHING w51r 102 unchanged: the bars through a `static __forceinline SetBlackBar(bar, at, size)` helper (colour a local of each expansion) or through a by-value `Rgba(r,g,b,a)` helper both give 278 = 278 insns (the bottom bar's w/x/y/z re-stores appear, the game's 4 missing rows) but score 210: the first bar's pos/size/colour/draw is then emitted as one block in source order (the game's top block interleaves the colour stores after the position stores and loads 1.0 into XMM1 before the first product), 64 stack-slot rows (the colour slots no longer share 0x40/0x50), so the named shared `col` stays; w51m 217 -> 102 (278 insns = 278): (1) the prompt arm is `CVec2 promptSize(1,1); prompt->pos = s_promptPos - promptSize * CVec2(0,0); prompt->size = promptSize;` like the bar arms (1 * 0 folds to the constant but the product's result temp [esp+0x20] stays: the game's `mov [0x38],xmm0 / mov eax,[0x38] / mov [0x20],eax / subss`; w49ab's plain `- CVec2(0,0)` folded the whole subtraction) 217 -> 164; (2) first line block stores black x,y,z,w, then col, and declares `pivot` last (the game's store order) 164 -> 155; (3) the second line block uses the two function-scope colours in swapped roles (`col` = the outer black, `black` = the blue-white centre: the game's slots there are black at 0x40, centre at 0x50, the reverse of block 1; slots follow the variable, not the role) 155 -> 102. Left: the game re-stores the bottom bar's colour (w at +0x1CD, x/y/z after the bottom product: a block-local copy at the same slot; `CVec4 col2` in the arm 198-236, duplicate col stores 114-128, a block per bar 248 are all worse), the 1.0 constant loaded into XMM1 before the first product (ours after), scheduling of the stores. w49ab 217 re-measured (265 insns vs 278): the final `prompt->pos = s_promptPos - CVec2(0, 0)` was folded to a plain copy by ours; the arms before it keep their `size * CVec2(0,0)` mulss (x*0 is not folded). w23d 348 -> 217: (1) harness: CFeBarSprite::Setup conv was DIFF because the harness _ftol2 was a /GL naked stand-in that keeps ECX, so Setup's `this` went to ECX; the game's _ftol2 clobbers it and Setup takes this=ESI, outer=EDI, ret 0x14 (the real body's frac stays on the stack too): C_vt_003AB374.ftol2.nogl.cpp (the hud_013 body) + HUD_OWN_FTOL2 in the standins file -> conv SAME, 348 -> 303; (2) the glow-line anchors are CVec2 temporaries copied out (`anchor = CVec2(s_topPos.x, s_topPos.y + s_topSize.y)`: the game stores x, y into a temp and copies through eax/ecx) 303 -> 252; (3) slot sharing: one `col` CVec4 for the bars' black and the lines' centre colour (game slot 0x40), one `black` CVec4 for the lines' outer colour and the prompt's transparent colour (slot 0x50): frame 0x64 -> 0x54, 252 -> 217. Left: the game keeps zero/1.0 in XMM1/XMM2 from the entry (ours reloads), the store order of the centre/outer/pivot floats before each Setup call, the prompt arm's `s_promptPos - CVec2(0,0)` (ours folds x - 0, the game keeps both subss through a CVec2 temp copy; a named `CVec2 origin` did not stop the fold). Older notes: constants 0.0/1.0 hoisted to the function entry instead of loaded per branch; stack layout of the colour/pivot locals; tried: separate pivot per branch, per-call colour locals, w-first black colour; esc441 422 -> 348: each mode-3 SetImage call in its own block with its own white/pivot (the game re-stores both before the second call), white stored x..w one by one, g_feTexture464658 escaped in the driver (the game re-reads it after the leaf SetImage). Left: the else arm's zero/1.0 loads (ours hoists them to the entry) and the frame (0x64 vs 0x54); CFeBarSprite::Setup is conv DIFF here (frac in XMM0, ret 0x10; game frac on the stack, ret 0x14): a driver site with a variable frac did not move it, CONV_STACK(frac) in widgets_001.cpp is untested)
void CLetterboxWidget::Rebuild(int mode)
{
    CONV_STACK_THIS();
    CHudView *view = &m_owner->players[m_player].view;
    int pool = m_poolId + 2;
    const wchar_t *text = 0;
    CVec4 col;      // the bars' black, then the edge lines' centre colour (one 16-byte slot in the game)

    if (mode == 3) {
        {
            CVec4 white;
            white.x = 1.0f;
            white.y = 1.0f;
            white.z = 1.0f;
            white.w = 1.0f;
            CVec2 pivot(0.0f, 0.0f);
            m_topBar->SetImage(&s_topPos, &pivot, &s_topSize, &white, g_feTexture464658, &g_uvTopLeft,
                               &g_uvBottomRight, 0);
        }
        {
            CVec4 white;
            white.x = 1.0f;
            white.y = 1.0f;
            white.z = 1.0f;
            white.w = 1.0f;
            CVec2 pivot(0.0f, 0.0f);
            m_bottomBar->SetImage(&s_bottomPos, &pivot, &s_bottomSize, &white, g_feTexture464658,
                                  &g_uvTopLeft, &g_uvBottomRight, 0);
        }
        int id = RaceMessageId(m_progress);
        if (id != -1)
            text = g_textBank->strings[g_messageTextIds[id]];
    } else {
        CHudSprite *top = m_topBar;
        top->pos = s_topPos - s_topSize * CVec2(0.0f, 0.0f);
        top->size = s_topSize;
        col.w = 1.0f;
        col.x = 0.0f;
        col.y = 0.0f;
        col.z = 0.0f;
        top->colour = col;
        top->draw = (HudDrawFn)Draw2DSprite;
        CHudSprite *bottom = m_bottomBar;
        bottom->pos = s_bottomPos - s_bottomSize * CVec2(0.0f, 0.0f);
        bottom->size = s_bottomSize;
        bottom->colour = col;
        bottom->draw = (HudDrawFn)Draw2DSprite;
    }

    // The glowing edge lines: a blue-white centre fading to black at the outer quarters. `black` (the outer
    // colour) is the same local as the prompt's clear colour below: the game shares one 16-byte slot.
    CVec4 black;
    {
        CVec2 anchor;
        anchor = CVec2(s_topPos.x, s_topPos.y + s_topSize.y);
        black.x = 0.0f;
        black.y = 0.0f;
        black.z = 0.0f;
        black.w = 1.0f;
        col.x = 0.47f;
        col.y = 0.72f;
        col.z = 1.0f;
        col.w = 1.0f;
        CVec2 pivot(0.0f, 0.0f);
        ((CFeBarSprite *)m_topLine)->Setup(&anchor, &pivot, &s_lineSize, &col, 0.0f, &black);
    }
    {
        CVec2 anchor;
        anchor = CVec2(s_bottomPos.x, s_bottomPos.y + s_bottomSize.y);
        col.x = 0.0f;
        col.y = 0.0f;
        col.z = 0.0f;
        col.w = 1.0f;
        black.x = 0.47f;
        black.y = 0.72f;
        black.z = 1.0f;
        black.w = 1.0f;
        CVec2 pivot(0.0f, 1.0f);
        ((CFeBarSprite *)m_bottomLine)->Setup(&anchor, &pivot, &s_lineSize, &black, 0.0f, &col);
    }

    black.x = black.y = black.z = black.w = 0.0f;       // transparent from here on
    if (text) {
        CVec2 one(1.0f, 1.0f);
        m_prompt->SetPromptText(g_hudFont, text, &s_promptPos, &one, &black, 1, 1, 0, 36.0f, 1,
                                FLT_MAX);
        view->pools[pool].flags = 0;
        return;
    }
    CHudSprite *prompt = m_prompt;
    CVec2 promptSize(1.0f, 1.0f);
    prompt->pos = s_promptPos - promptSize * CVec2(0.0f, 0.0f);
    prompt->size = promptSize;
    prompt->colour = black;
    prompt->draw = (HudDrawFn)Draw2DSprite;
    view->pools[pool].flags = 1;
}

// FUNCTION: 0x00050f60  (NONMATCHING h5h 132 -> 82: the prompt's position is one vector updated in place (pos += move; pos -= size) and
// bottomMove.y is loaded, then scaled. Left: one shared `at` for the three positions gives every slot of the game
// (+0x18 for it, +0x20 for the temporaries) but 90-93; the top bar's two subtractions finish before either store, with the shift in a
// copy of slide. No gain (~450 forms): CVec2 * t products (212+), helpers with float parameters, all orders of at / slide / drop.
// Older: register allocation; the game keeps fadeIn in EBX and spills the view pointer, here the view takes EBX and fadeIn is reloaded; tried: scalar vs CVec2-temporary maths, local copy of fadeIn, lazy view; esc428 261 -> 251: m_prompt read at every use (the game reloads [edi+0x34] for the colour store), pos stored after the colour is built; pool declared before view: no change; esc441: 231 with g_feTexture464658 escaped in the driver; esc520 231 -> 132: the bar positions as in-place `pos = s_xPos; pos -= / += move` (fadeIn now in EBX, view spilled, as the game); left: the game computes slide before topSize.y*t and finishes both top components before storing (named topAt = top - move: 165; CVec2(0,h)*t: 190))
void CLetterboxWidget::UpdateTransition(float t, bool fadeIn, int state, int prevState)
{
    CHudView *view = &m_owner->players[m_player].view;
    int pool = m_poolId + 2;
    if ((t == 1.0f && !fadeIn) || (t == 0.0f && fadeIn)) {
        if (state != prevState)
            Rebuild(state);
        SetVisible(fadeIn);
    }
    if (fadeIn)
        t = 1.0f - t;

    float slide = t * 0.0f;
    CVec2 topAt = s_topPos;
    topAt -= CVec2(slide, s_topSize.y * t);
    m_topBar->pos = topAt;
    m_topLine->pos = CVec2(s_topPos.x, topAt.y + s_topSize.y);

    CVec2 bottomMove;
    bottomMove.x = slide;
    bottomMove.y = s_bottomSize.y;
    bottomMove.y *= t;
    CVec2 bottomAt = s_bottomPos;
    bottomAt += bottomMove;     // in place: the game stores x before it computes y
    m_bottomBar->pos = bottomAt;
    m_bottomLine->pos = CVec2(s_bottomPos.x, bottomAt.y - 2.0f);
    m_bottomBar->pos = bottomAt + bottomMove;

    if (!(view->pools[pool].flags & 1)) {
        CVec2 pos = s_promptPos;
        pos += CVec2(slide, (kScreenHeight - s_promptPos.y) * t);
        pos -= m_prompt->size;
        CVec4 colour;
        colour.x = colour.y = colour.z = 1.0f;
        colour.w = 1.0f - t;
        m_prompt->pos = pos;
        m_prompt->colour = colour;
    }
}
