// HUD manager (provisional; config/tu_split.csv tu 102, 0x52AB0-0x53BE0): mode widget set-up and the
// per-view update / render / free loops. The set-up function at 0x52AB0 is not attempted here.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "hud/hud013widget.h"
#include "hud/distancewidget.h"
#include "hud/timerwidget.h"
#include "hud/messagewidget.h"
#include "render/graphicsmgr.h"
#include "cg1/fenode.h"
#include "core/conv.h"

extern int g_screenWidth, g_screenHeight, g_safeAreaLeft, g_safeAreaRight, g_safeAreaTop;   // 0x004D652C.. (render/eatrax.h clashes with hudwidget.h)

extern CHudWidget3AB3C8 g_hudWidget3AB3C8;      // 0x003FDFF0
extern CDistanceWidget  g_distanceWidget;       // 0x003FE410
extern CTimerWidget     g_timerWidget;          // 0x003FDFA8
extern CMessageWidget   g_messageWidgets[2];    // 0x003FE4B8, 0x003FF190

// FUNCTION: 0x00052ce0
void __stdcall HudInitModeWidgets(CHud *hud)
{
    g_hudWidget3AB3C8.Init();
    if (hud->m_174 == 9) {
        if (g_raceState.racerPool[0].progress.finished) {
            g_distanceWidget.m_active = false;
            g_distanceWidget.m_initAnchor = 7;
            g_distanceWidget.m_initFlags = 1;
            g_distanceWidget.Init();
        } else {
            g_timerWidget.Init(0, 7, 1, false);
        }
    }
}

// FUNCTION: 0x00053540
void HudInitMessageWidgets(CHud *hud)
{
    switch (hud->m_174) {
    case 2:
    case 8:
        g_messageWidgets[0].Init(1, 0, 1, 1, 5, 8);
        g_messageWidgets[0].m_racer = &g_raceState.racerPool[0];
        g_messageWidgets[0].m_info = (CMessageInfo *)((char *)&g_raceState.racerPool[0] + 0x16D0);
        g_messageWidgets[0].m_timer = -1.0f;
        g_messageWidgets[0].m_sprite = 0;
        g_messageWidgets[1].Init(1, 1, 1, 1, 5, 8);
        g_messageWidgets[1].m_racer = &g_raceState.racerPool[1];
        g_messageWidgets[1].m_info = (CMessageInfo *)((char *)&g_raceState.racerPool[1] + 0x16D0);
        g_messageWidgets[1].m_timer = -1.0f;
        g_messageWidgets[1].m_sprite = 0;
        break;
    }
}

// FUNCTION: 0x000535e0
void CHud::Update(float dt)
{
    for (int i = 0; i < layoutMode; i++)
        players[i].Update(dt);
}

// FUNCTION: 0x00053620
void __stdcall HudSetAllStates(CHud *hud)
{
    CONV_STACK(hud);
    for (int i = 0; i < hud->layoutMode; i++)
        hud->players[i].SetState(1);
}

// FUNCTION: 0x00053660
void CHud::Shutdown()
{
    for (int i = 0; i < layoutMode; i++) {
        CHudPlayer *p = &players[i];
        p->FreeSprites();
        CHudWidget *w = p->widgets;
        while (w) {
            CHudWidget *next = w->m_next;
            w->m_next = 0;
            w = next;
        }
        p->widgets = 0;
    }
    layoutMode = 0;
    m_174 = 0;
    *(int *)((char *)this + 0x178) = 0x18;
}

// FUNCTION: 0x000536c0
void CHud::Render()
{
    if (*((char *)&g_graphicsManager + 0x63)) {
        for (int i = 0; i < layoutMode; i++)
            players[i].view.Render(0, players[i].viewNumPools);
    }
}

// FUNCTION: 0x00053970
void CHudPlayer::Update(float dt)
{
    CHudWidget *w = widgets;
    if (fade != -1.0f) {
        fade -= dt;
        if (fade < 0.0f)
            fade = 0.0f;
        SetWidgetsFade(1.0f - fade * 2.5f);
        if (fade == 0.0f) {
            if (pending != 6)
                SetState(pending);
            else
                fade = -1.0f;
        }
    }
    for (; w; w = w->m_next)
        w->Update(dt);
}

// FUNCTION: 0x00053a10 (NONMATCHING the original spills maskPrev to the stack (sub esp,8) and widens `on` with xor/test/setne into EBX; mine keeps both masks in registers; tried: bool/bool, bool/int was, int/int, mask load order)
void CHudPlayer::SetWidgetsFade(float t)
{
    int maskPrev = g_hudStateMasks[prevState];
    int maskNow = g_hudStateMasks[state];
    for (CHudWidget *w = widgets; w; w = w->m_next) {
        bool on = (w->m_flags & maskNow) != 0;
        bool was = (w->m_flags & maskPrev) != 0;
        if ((int)on != (int)was || (on && t == 1.0f))
            w->SetFade(t, on, state, prevState);
    }
}

// FUNCTION: 0x00053b70
void CHudPlayer::FreeSprites()
{
    for (int i = 0; i < 18; i++)
        view.pools[i].layer = 0;
    CFeNode *node = (CFeNode *)m_64;
    if (node) {
        node->FreeChildren();
        CFeBlockList *list = &node->parent->kids;
        CFeBlock *block = (CFeBlock *)node - 1;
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
        m_64 = 0;
    }
}

// FUNCTION: 0x000538b0
// Drops the player's sprites and widgets' pools, resets the view and rescales its root node to the
// safe area (640x480 layout units), then returns to state 0 with state 5 as the previous one.
void CHudPlayer::ResetView()
{
    CFeNode *root = (CFeNode *)view.layer;
    nPools = 0;
    nSprites = 0;
    nTexts = 0;
    if (m_64)
        FreeSprites();
    view.Reset();
    CVec2 size((float)(g_screenWidth - g_safeAreaLeft - g_safeAreaRight) * (1.0f / kScreenWidth),
               (float)(g_screenHeight - 2 * g_safeAreaTop) * (1.0f / kScreenHeight));
    root->size = size;
    fade = -1.0f;
    state = 0;
    prevState = 5;
    pending = 6;
}

// FUNCTION: 0x00053aa0 (NONMATCHING only the order of the AddChild stores: the original stores parent/pos through the block pointer before `add eax,8`, mine adds first; tried: pos-before-parent, parent-first, block-relative casts, FeResetRect via n/m_64/reload)
// Allocates the player's root sprite node (CFeNode::AddChild inlined) and sets its rectangle.
void CHudPlayer::SetRoot(CVec2 *pos, CVec2 *size)
{
    CONV_STACK(pos);
    FreeSprites();
    CFeNode *parent = (CFeNode *)view.layer;
    CFeBlock *block = parent->kids.heap->freeList;
    if (block) {
        parent->kids.heap->freeList = block->next;
        if (block->next)
            block->next->prev = 0;
        CFeBlock *u = parent->kids.used;
        if (!u)
            block->next = u;
        else {
            block->next = u;
            u->prev = block;
        }
        parent->kids.used = block;
    }
    CFeNode *n = (CFeNode *)(block + 1);
    n->parent = parent;
    n->pos.x = 0.0f;
    n->pos.y = 0.0f;
    n->size.x = 1.0f;
    n->size.y = 1.0f;
    n->colour.x = 1.0f;
    n->colour.y = 1.0f;
    n->colour.z = 1.0f;
    n->colour.w = 1.0f;
    m_64 = (int)n;
    CFeNode *r = (CFeNode *)m_64;
    r->pos.x = 0.0f;        // FeResetRect (the game's own reset after the alloc)
    r->pos.y = 0.0f;
    r->size.x = 1.0f;
    r->size.y = 1.0f;
    r->colour.x = 1.0f;
    r->colour.y = 1.0f;
    r->colour.z = 1.0f;
    r->colour.w = 1.0f;
    ((CFeNode *)m_64)->pos = *pos;
    ((CFeNode *)m_64)->size = *size;
}

// ==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
// Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
// address order; .bss in predicted name-hash order (docs/research/bss-order.md).
CVec4 g_hudWhite;                                        // 0x0054fa30
float g_hudSafeBottom;                                   // 0x0054fa94
extern CHud g_hud;
CHud g_hud;                                              // 0x0054f900
float g_hudSafeRight;                                    // 0x0054fa98
CVec4 g_hudColourMid;                                    // 0x0054fa40
CVec4 g_hudTextColour;                                   // 0x0054fa10
CVec4 g_hudColourLo;                                     // 0x0054fa50
CVec4 g_hudBarColour;                                    // 0x0054fa00
CVec4 g_hudColourHi;                                     // 0x0054fa20
// ==== end datadefs ====
