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

// FUNCTION: 0x000509b0  (NONMATCHING the game computes pool+2 early and spills it to the push-ecx slot, ours rematerialises `lea eax,[ebx+2]` at the last Alloc; flag-store regs differ; tried: promptPool local, late m_progress, pools record pointer, promptPool-2 index; suspect: spill/remat heuristic, maybe a real Alloc callee body; best score 7. Driver now calls Init from an aligned provider as 0x53300 does: that removed the and-esp frame; esc123 (score 15) also tried: promptPool local at the top / after m_progress, a CHudPoolRec* for the flag store, a bar-pool copy, a `const int &` inline helper for the prompt Alloc, an array local, short pool, m_poolId re-read per call (76), the real 0x1C6850 Alloc body as the stand-in: all 15 or worse; esc156: a second aligned driver site (the game's 0x5332F and 0x53372 pass the same constants (0, 0, 6), esi = 0x3FF2C8): unchanged at 15)
bool CLetterboxWidget::Init(int player, int anchor, int flags)
{
    CB3HUDComponent::Init(3, player, 6, 0, anchor, flags);
    CHudView *view = &m_owner->players[m_player].view;
    CHudSprite *parent = (CHudSprite *)view->layer;
    int pool = m_poolId;
    m_progress = &g_raceState.racerPool[player].progress;
    view->pools[pool].flags = 8;
    m_topBar = view->AllocSprite(pool, parent);
    m_topLine = view->AllocSprite(pool, parent);
    m_bottomBar = view->AllocSprite(pool, parent);
    m_bottomLine = view->AllocSprite(pool, parent);
    m_prompt = view->AllocSprite(pool + 2, parent);
    Rebuild(2);
    HudLetterboxFlag(m_owner) = true;
    return true;
}

// FUNCTION: 0x00050a70  (NONMATCHING: constants 0.0/1.0 hoisted to the function entry instead of loaded per branch; stack layout of the colour/pivot locals; tried: separate pivot per branch, per-call colour locals, w-first black colour; esc441 422 -> 348: each mode-3 SetImage call in its own block with its own white/pivot (the game re-stores both before the second call), white stored x..w one by one, g_feTexture464658 escaped in the driver (the game re-reads it after the leaf SetImage). Left: the else arm's zero/1.0 loads (ours hoists them to the entry) and the frame (0x64 vs 0x54); CFeBarSprite::Setup is conv DIFF here (frac in XMM0, ret 0x10; game frac on the stack, ret 0x14): a driver site with a variable frac did not move it, CONV_STACK(frac) in widgets_001.cpp is untested)
void CLetterboxWidget::Rebuild(int mode)
{
    CONV_STACK_THIS();
    CHudView *view = &m_owner->players[m_player].view;
    int pool = m_poolId + 2;
    const wchar_t *text = 0;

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
        CVec4 black;
        black.w = 1.0f;
        black.x = 0.0f;
        black.y = 0.0f;
        black.z = 0.0f;
        top->colour = black;
        top->draw = (HudDrawFn)Draw2DSprite;
        CHudSprite *bottom = m_bottomBar;
        bottom->pos = s_bottomPos - s_bottomSize * CVec2(0.0f, 0.0f);
        bottom->size = s_bottomSize;
        bottom->colour = black;
        bottom->draw = (HudDrawFn)Draw2DSprite;
    }

    // The glowing edge lines: a blue-white centre fading to black at the outer quarters.
    {
        CVec2 anchor(s_topPos.x, s_topPos.y + s_topSize.y);
        CVec2 pivot(0.0f, 0.0f);
        CVec4 centre;
        centre.x = 0.47f;
        centre.y = 0.72f;
        centre.z = 1.0f;
        centre.w = 1.0f;
        CVec4 outer;
        outer.x = outer.y = outer.z = 0.0f;
        outer.w = 1.0f;
        ((CFeBarSprite *)m_topLine)->Setup(&anchor, &pivot, &s_lineSize, &centre, 0.0f, &outer);
    }
    {
        CVec2 anchor(s_bottomPos.x, s_bottomPos.y + s_bottomSize.y);
        CVec2 pivot(0.0f, 1.0f);
        CVec4 outer;
        outer.x = outer.y = outer.z = 0.0f;
        outer.w = 1.0f;
        CVec4 centre;
        centre.x = 0.47f;
        centre.y = 0.72f;
        centre.z = 1.0f;
        centre.w = 1.0f;
        ((CFeBarSprite *)m_bottomLine)->Setup(&anchor, &pivot, &s_lineSize, &centre, 0.0f, &outer);
    }

    CVec4 clear;
    clear.x = clear.y = clear.z = clear.w = 0.0f;
    if (text) {
        CVec2 one(1.0f, 1.0f);
        m_prompt->SetPromptText(g_hudFont, text, &s_promptPos, &one, &clear, 1, 1, 0, 36.0f, 1,
                                FLT_MAX);
        view->pools[pool].flags = 0;
        return;
    }
    CHudSprite *prompt = m_prompt;
    prompt->pos = s_promptPos - CVec2(0.0f, 0.0f);
    prompt->size = CVec2(1.0f, 1.0f);
    prompt->colour = clear;
    prompt->draw = (HudDrawFn)Draw2DSprite;
    view->pools[pool].flags = 1;
}

// FUNCTION: 0x00050f60  (NONMATCHING: register allocation; the game keeps fadeIn in EBX and spills the view pointer, here the view takes EBX and fadeIn is reloaded; tried: scalar vs CVec2-temporary maths, local copy of fadeIn, lazy view; esc428 261 -> 251: m_prompt read at every use (the game reloads [edi+0x34] for the colour store), pos stored after the colour is built; pool declared before view: no change; esc441: 231 with g_feTexture464658 escaped in the driver; esc520 231 -> 132: the bar positions as in-place `pos = s_xPos; pos -= / += move` (fadeIn now in EBX, view spilled, as the game); left: the game computes slide before topSize.y*t and finishes both top components before storing (named topAt = top - move: 165; CVec2(0,h)*t: 190))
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

    CVec2 bottomMove(slide, s_bottomSize.y * t);
    CVec2 bottomAt = s_bottomPos;
    bottomAt += bottomMove;     // in place: the game stores x before it computes y
    m_bottomBar->pos = bottomAt;
    m_bottomLine->pos = CVec2(s_bottomPos.x, bottomAt.y - 2.0f);
    m_bottomBar->pos = bottomAt + bottomMove;

    if (!(view->pools[pool].flags & 1)) {
        CVec2 anchor = s_promptPos;
        CVec2 pos(anchor.x + slide - m_prompt->size.x,
                  anchor.y + (kScreenHeight - s_promptPos.y) * t - m_prompt->size.y);
        CVec4 colour;
        colour.x = colour.y = colour.z = 1.0f;
        colour.w = 1.0f - t;
        m_prompt->pos = pos;
        m_prompt->colour = colour;
    }
}
