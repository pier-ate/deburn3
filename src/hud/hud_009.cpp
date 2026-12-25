// HUD manager (provisional; config/tu_split.csv tu 102, 0x52AB0-0x53BE0): mode widget set-up and the
// per-view update / render / free loops. The set-up function at 0x52AB0 is not attempted here.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/rdataconst.h"
#include "hud/hud013widget.h"
#include "hud/distancewidget.h"
#include "hud/timerwidget.h"
#include "hud/messagewidget.h"
#include "hud/letterboxwidget.h"
#include "hud/buttonwidget.h"
#include "hud/crashbreakerwidget.h"
#include "hud/hud3ab32cwidget.h"
#include "hud/strikeout.h"
#include "hud/countdownwidget.h"
#include "hud/awardswidget.h"
#include "hud/barwidget.h"
#include "hud/speedwidget.h"
#include "hud/positionwidget.h"
#include "hud/lapwidget.h"
#include "hud/timewidget.h"
#include "render/boostwidget.h"
#include "render/graphicsmgr.h"
#include "cg1/fenode.h"
#include "core/conv.h"

extern int g_screenWidth, g_screenHeight, g_safeAreaLeft, g_safeAreaRight, g_safeAreaTop;   // 0x004D652C.. (render/eatrax.h clashes with hudwidget.h)

extern CB3HUDScoreList g_hudWidget3AB3C8;      // 0x003FDFF0
extern CB3HUDEscapeDistance  g_distanceWidget;       // 0x003FE410
extern CB3HUDTimer     g_timerWidget;          // 0x003FDFA8
// The two-player pairs are separate globals, NOT arrays: the instances are not sizeof apart (dataaudit1: arr[1] landed
// inside the neighbouring widgets, e.g. g_messageWidgets[1] on the player-1 position widget 0x3FE5F0).
extern CMessageWidget   g_messageWidget0;       // 0x003FE4B8
extern CMessageWidget   g_messageWidget1;       // 0x003FF190
extern CLetterboxWidget g_letterbox;            // 0x003FF2C8
extern CB3HUDCrashCombo g_popupBarWidget;       // 0x003FF338
extern CB3HUDLap    g_buttonWidget;         // 0x003FF304
extern CB3HUDCrashStyle g_crashBreaker0;     // 0x003FDF10
extern CB3HUDCrashStyle g_crashBreaker1;     // 0x003FEF88
extern CB3HUDCrashTimer g_countdownWidget;      // 0x003FDF70
extern CB3HUDPrimaryMessage    g_strikeWidget0;        // 0x003FE268
extern CB3HUDPrimaryMessage    g_strikeWidget1;        // 0x003FEFE8
// The strike widgets' Init `arg` is the bar widget of the same player (vtable 0x3AB380 = g_barWidget0/1 below).
// The widgets CB3HUDManager::PrepareNormalComponents sets up (one per local player where listed twice).
extern CB3HUDScore       g_barWidget0;           // 0x003FDC00
extern CB3HUDScore       g_barWidget1;           // 0x003FED50
extern CB3HUDSpeedo     g_speedWidget0;         // 0x003FDD48
extern CB3HUDSpeedo     g_speedWidget1;         // 0x003FEE98
extern CB3HUDPos  g_positionWidget0;      // 0x003FD4A0
extern CB3HUDPos  g_positionWidget1;      // 0x003FE5F0
extern CB3HUDBoostBar  g_boostWidget0;         // 0x003FD550
extern CB3HUDBoostBar  g_boostWidget1;         // 0x003FE6A0
extern CB3HUDLapTimer       g_lapWidget0;           // 0x003FD4F8
extern CB3HUDLapTimer       g_lapWidget1;           // 0x003FE648
extern CB3HUDTakedowns    g_awardsWidget0;        // 0x003FDE70
extern CB3HUDTakedowns    g_awardsWidget1;        // 0x003FEEE8
extern CBlankWidget     g_blankWidget;          // 0x003FE460
extern CTimeWidget      g_timeWidget;           // 0x003FDD98
// b3x: 0x54FA88 / 0x54F8F0 are this file's own copies of core/hconst/h5.h (0x52B3E and 0x5390F read the same address);
// a second pair of globals would be two more objects in the final link.
#define g_hudViewWidth  kScreenWidth
#define g_hudViewHeight kScreenHeight

extern void HudInitLayoutWidgetsA(CB3HUDManager *hud);
extern void HudInitLayoutWidgetsB(CB3HUDManager *hud);
extern void HudInitMessageWidgets(CB3HUDManager *hud);

// FUNCTION: 0x00052ce0
void __stdcall HudInitModeWidgets(CB3HUDManager *hud)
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

// FUNCTION: 0x00052d50
// Sets up the components every HUD layout shows (score bar, boost bar, speedometer, position, lap
// counter, time, awards, timer), chosen by the game mode's layout id (m_174, 1..15).
void CB3HUDManager::PrepareNormalComponents()
{
    switch (m_174) {
    case 3:
        g_blankWidget.Init(5, 1, 0);
        // fall through
    case 1:
        g_barWidget0.Prepare(0, 1, 0, 0xEF);
        g_speedWidget0.Init(0, 5, 1);
        g_positionWidget0.Init(0, 1, 1, false, false, false);
        g_boostWidget0.Init(3, 1, 0, true, false, &g_letterbox);
        if (!g_raceState.pointToPoint)
            g_lapWidget0.Init(0, 7, 1, false);
        break;
    case 6:
        g_barWidget0.Prepare(0, 1, 0, 0xEF);
        g_speedWidget0.Init(0, 5, 1);
        g_positionWidget0.Init(0, 1, 1, true, false, false);
        g_lapWidget0.Init(0, 7, 1, false);
        g_boostWidget0.Init(3, 1, 0, true, false, &g_letterbox);
        break;
    case 7:
        g_barWidget0.Prepare(0, 1, 0, 1);
        g_speedWidget0.Init(0, 5, 1);
        g_awardsWidget0.Init(0, 1, 1, false);
        g_boostWidget0.Init(3, 1, 0, true, false, &g_letterbox);
        if (g_game.Is370())
            g_timerWidget.Init(0, 7, 1, false);
        break;
    case 9:
        g_barWidget0.Prepare(0, 1, 0, 0);
        g_hudWidget3AB3C8.m_ready = false;     // (b7x) members of the score list at +0x260, not an object of their own
        g_hudWidget3AB3C8.m_anchor0 = 1;
        g_hudWidget3AB3C8.m_flags0 = 1;
        g_boostWidget0.Init(3, 1, 0, true, false, &g_letterbox);
        g_speedWidget0.Init(0, 5, 1);
        g_blankWidget.Init(5, 1, 0);
        break;
    case 4:
    case 5:
        g_boostWidget0.Init(3, 1, 0, true, false, &g_letterbox);
        g_speedWidget0.Init(0, 5, 1);
        g_timeWidget.Init(0, 1, 1, true, g_game.Is370());
        if (m_174 == 4) {
            g_barWidget0.Prepare(0, 1, 0, 0xEF);
            g_lapWidget0.Init(0, 7, 1, false);
        } else {
            g_barWidget0.Prepare(0, 1, 0, 0xEF);
        }
        break;
    case 11:
    case 13:
    case 15:
        g_blankWidget.Init(5, 1, 0);
        // fall through
    case 10:
    case 12:
        g_boostWidget0.Init(3, 1, 0, false, false, &g_letterbox);
        g_speedWidget0.Init(0, 5, 1);
        break;
    case 14:
        g_boostWidget0.Init(3, 1, 0, false, true, &g_letterbox);
        g_speedWidget0.Init(0, 5, 1);
        g_boostWidget1.Init(3, 1, 1, false, true, &g_letterbox);
        g_speedWidget1.Init(1, 5, 1);
        break;
    case 2:
        g_barWidget0.Prepare(0, 1, 0, 0x1E);
        g_boostWidget0.Init(3, 1, 0, false, true, &g_letterbox);
        g_speedWidget0.Init(0, 5, 1);
        g_positionWidget0.Init(0, 1, 1, false, false, true);
        if (!g_raceState.pointToPoint)
            g_lapWidget0.Init(0, 7, 1, true);
        g_barWidget1.Prepare(0, 1, 1, 0x1E);
        g_boostWidget1.Init(3, 1, 1, false, true, &g_letterbox);
        g_speedWidget1.Init(1, 5, 1);
        g_positionWidget1.Init(1, 1, 1, false, false, true);
        if (!g_raceState.pointToPoint)
            g_lapWidget1.Init(1, 7, 1, true);
        break;
    case 8:
        g_barWidget0.Prepare(0, 1, 0, 0x10);
        g_boostWidget0.Init(3, 1, 0, false, true, &g_letterbox);
        g_speedWidget0.Init(0, 5, 1);
        g_awardsWidget0.Init(0, 1, 1, false);
        g_barWidget1.Prepare(0, 1, 1, 0x10);
        g_boostWidget1.Init(3, 1, 1, false, true, &g_letterbox);
        g_speedWidget1.Init(1, 5, 1);
        g_awardsWidget1.Init(1, 1, 1, false);
        break;
    }
}

// FUNCTION: 0x00053300
// Creates the widgets of the single-player HUD layouts (CB3HUDManager::m_174 1..15; the layout id selects a
// letterbox / pop-up bar / button / crash breaker combination).
void HudInitLayoutWidgetsA(CB3HUDManager *hud)
{
    switch (hud->m_174) {
    case 1:
    case 4:
    case 5:
    case 6:
    case 7:
        g_letterbox.Init(0, 0, 6);
        g_popupBarWidget.Init(0, 8, 2);
        g_buttonWidget.Init(0, 7, 2);
        break;
    case 3:
    case 9:
        g_letterbox.Init(0, 0, 6);
        g_popupBarWidget.Init(0, 8, 2);
        break;
    case 10:
    case 11:
    case 12:
        g_buttonWidget.Init(0, 7, 2);
        g_crashBreaker0.Init(0, 3, 2);
        break;
    case 13:
    case 15:
        g_crashBreaker0.Init(0, 3, 2);
        break;
    case 14:
        g_crashBreaker0.Init(0, 3, 2);
        g_crashBreaker1.Init(1, 3, 2);
        break;
    }
}

// FUNCTION: 0x00053420
// The strike-out / countdown widgets of the same layouts.
void HudInitLayoutWidgetsB(CB3HUDManager *hud)
{
    switch (hud->m_174) {
    case 2:
    case 8:
        g_strikeWidget0.Init(0, 8, 7, 0);
        g_strikeWidget1.Init(1, 8, 7, 0);
        break;
    case 10:
    case 11:
    case 12:
    case 13:
    case 15:
        g_countdownWidget.Init(0, 0, 3, false);
        g_strikeWidget0.Init(0, 8, 3, (int)&g_barWidget0);
        break;
    case 14:
        g_countdownWidget.Init(0, 0, 3, true);
        g_strikeWidget0.Init(0, 8, 3, (int)&g_barWidget0);
        g_strikeWidget1.Init(1, 8, 3, (int)&g_barWidget1);
        break;
    case 1:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 9:
        g_strikeWidget0.Init(0, 8, 7, (int)&g_barWidget0);
        break;
    }
}

// FUNCTION: 0x00053540
void HudInitMessageWidgets(CB3HUDManager *hud)
{
    switch (hud->m_174) {
    case 2:
    case 8:
        g_messageWidget0.Init(1, 0, 1, 1, 5, 8);
        g_messageWidget0.m_racer = &g_raceState.racerPool[0];
        g_messageWidget0.m_info = (CMessageInfo *)((char *)&g_raceState.racerPool[0] + 0x16D0);
        g_messageWidget0.m_timer = -1.0f;
        g_messageWidget0.m_sprite = 0;
        g_messageWidget1.Init(1, 1, 1, 1, 5, 8);
        g_messageWidget1.m_racer = &g_raceState.racerPool[1];
        g_messageWidget1.m_info = (CMessageInfo *)((char *)&g_raceState.racerPool[1] + 0x16D0);
        g_messageWidget1.m_timer = -1.0f;
        g_messageWidget1.m_sprite = 0;
        break;
    }
}

// FUNCTION: 0x000535e0
void CB3HUDManager::Update(float dt)
{
    for (int i = 0; i < layoutMode; i++)
        players[i].Update(dt);
}

// FUNCTION: 0x00053620
void __stdcall HudSetAllStates(CB3HUDManager *hud)
{
    CONV_STACK(hud);
    for (int i = 0; i < hud->layoutMode; i++)
        hud->players[i].SetState(1);
}

// FUNCTION: 0x00053660
void CB3HUDManager::Shutdown()
{
    for (int i = 0; i < layoutMode; i++) {
        CB3HUD *p = &players[i];
        p->FreeSprites();
        CB3HUDComponent *w = p->widgets;
        while (w) {
            CB3HUDComponent *next = w->m_next;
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
void CB3HUDManager::Render()
{
    if (*((char *)&g_graphicsManager + 0x63)) {
        for (int i = 0; i < layoutMode; i++)
            ((CSpriteView *)&players[i].view)->Render(0, players[i].viewNumPools);
    }
}

// FUNCTION: 0x00053700
// esc107 (50 -> 0): in split screen each player's rect is written through its own pointers (a/b per player,
// then &a->rectMin / &a->rectMax for player 0): the game keeps the stores in source order per base pointer,
// so rectMin (30, 22) is stored before the computed rectMax. players[n].x stores straight off `this` let the
// scheduler sink the constant stores (50); a/b player pointers alone gave 23.
void CB3HUDManager::SetViews(int count)
{
    layoutMode = count;
    if (count == 2) {
        if (g_hudWideBar) {
            static float halfWidth = g_hudViewWidth * 0.5f;
            CB3HUD *a = &players[0];
            CVec2 *amin = &a->rectMin;
            amin->x = 30.0f;
            amin->y = 22.0f;
            CVec2 *amax = &a->rectMax;
            amax->x = halfWidth - 30.0f;
            amax->y = g_hudSafeBottom;
            CB3HUD *b = &players[1];
            b->rectMin.x = halfWidth + 30.0f;
            b->rectMin.y = 22.0f;
            b->rectMax.y = g_hudSafeBottom;
            b->rectMax.x = g_hudSafeRight;
        } else {
            static float halfHeight = g_hudViewHeight * 0.5f;
            CB3HUD *a = &players[0];
            CVec2 *amin = &a->rectMin;
            amin->x = 30.0f;
            amin->y = 22.0f;
            CVec2 *amax = &a->rectMax;
            amax->x = g_hudSafeRight;
            amax->y = halfHeight - 22.0f;
            CB3HUD *b = &players[1];
            b->rectMin.y = halfHeight + 22.0f;
            b->rectMin.x = 30.0f;
            b->rectMax.x = g_hudSafeRight;
            b->rectMax.y = g_hudSafeBottom;
        }
    } else {
        players[0].rectMin.x = 30.0f;
        players[0].rectMin.y = 22.0f;
        players[0].rectMax.x = g_hudSafeRight;
        players[0].rectMax.y = g_hudSafeBottom;
        players[1].rectMin.x = 0.0f;
        players[1].rectMin.y = 0.0f;
        players[1].rectMax.y = 0.0f;
        players[1].rectMax.x = 0.0f;
    }
}

// FUNCTION: 0x00053970
void CB3HUD::Update(float dt)
{
    CB3HUDComponent *w = widgets;
    if (fade != -1.0f) {
        fade -= dt;
        if (fade < 0.0f)
            fade = 0.0f;
        SetWidgetsFade(1.0f - fade * g_k3A2D50);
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

// FUNCTION: 0x00053a10
// Steps every widget's fade transition: widgets whose visibility differs between the current and the previous
// HUD state, and (at t == 1) the ones visible in the current state. The compare keeps the full
// `(flags & maskNow) != 0` beside `on` (the game computes setne twice), and the two UpdateTransition calls are
// separate call sites (matching: one call under `a || (on && t == 1)` swaps the mask spill slots).
void CB3HUD::SetWidgetsFade(float t)
{
    unsigned int maskNow = g_hudStateMasks[state];
    unsigned int maskPrev = g_hudStateMasks[prevState];
    for (CB3HUDComponent *w = widgets; w; w = w->m_next) {
        bool on = (w->m_flags & maskNow) != 0;
        if (((w->m_flags & maskNow) != 0) != ((w->m_flags & maskPrev) != 0))
            w->UpdateTransition(t, on, state, prevState);
        else if (on && t == 1.0f)
            w->UpdateTransition(t, on, state, prevState);
    }
}

// FUNCTION: 0x00053b70
void CB3HUD::FreeSprites()
{
    for (int i = 0; i < 18; i++)
        view.pools[i].layer = 0;
    CGt2dFrame *node = (CGt2dFrame *)m_64;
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
void CB3HUD::ResetView()
{
    CGt2dFrame *root = (CGt2dFrame *)view.layer;
    nPools = 0;
    nSprites = 0;
    nTexts = 0;
    if (m_64)
        FreeSprites();
    view.Reset();
    // A temporary stored straight into the member, not a named local (esc30/esc75): ResetView is then not "W",
    // so CB3HUDManager::Setup does not align for it, and the live slot makes it realign itself (`and esp,-8`), as the game.
    root->size = CVec2((float)(g_screenWidth - g_safeAreaLeft - g_safeAreaRight) * (1.0f / kScreenWidth),
                       (float)(g_screenHeight - 2 * g_safeAreaTop) * (1.0f / kScreenHeight));
    fade = -1.0f;
    state = 0;
    prevState = 5;
    pending = 6;
}

// CGt2dFrame::AddChild (0x1C1530) expanded here.
static __forceinline CGt2dFrame *HudAddChild(CGt2dFrame *parent)
{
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
    CGt2dFrame *n = (CGt2dFrame *)(block + 1);
    // parent and pos through n, then the block pointer advanced past the header and n re-formed from it for size
    // and colour (C_vt_003AB4C0's FeAddChildInlineG form, esc291): the game's block-relative parent/pos stores
    // before `add eax,8` (esc612; a typed block struct {hdr, pos, .., parent} swaps ECX/EAX instead: 17, sv82_09)
    n->parent = parent;
    n->pos.x = 0.0f;
    n->pos.y = 0.0f;
    block++;
    n = (CGt2dFrame *)block;
    n->size.x = 1.0f;
    n->size.y = 1.0f;
    n->colour.x = 1.0f;
    n->colour.y = 1.0f;
    n->colour.z = 1.0f;
    n->colour.w = 1.0f;
    return n;
}

// FUNCTION: 0x00053aa0
// esc612 MATCH (10 -> 0): HudAddChild in the `block++; n = block` form (see there). History: (NONMATCHING only where `add eax,8` is scheduled among the AddChild stores: the original does parent/pos stores block-relative before the add; tried: pos-before-parent, parent-first, block-relative casts, FeResetRect via n/m_64/reload, AddChild as a __forceinline helper with 0x1C1530's store order (12 -> 10); sv82_09: block-relative char* stores of parent/pos before `n = block+8` give the game's exact instruction order but swap parent/block registers (ECX/EAX) and `lea eax,[ecx+8]` for `add eax,8`, score 17; block++ reuse no change; suspect: scheduler, the IL shape of the inlined AddChild; esc612: the parent through a named slot first, 9 (the parent store now sits before the add like the game's; the pos zeros still go after it); pos/size through CVec2 pointers 9; best score 9)
// Allocates the player's root sprite node (CGt2dFrame::AddChild inlined) and sets its rectangle.
// esc326 class: scheduling (`add eax,8` placed after the parent/pos stores); a reference-local node in HudAddChild: 10.
void CB3HUD::SetRoot(CVec2 *pos, CVec2 *size)
{
    CONV_STACK(pos);
    FreeSprites();
    m_64 = (int)HudAddChild((CGt2dFrame *)view.layer);
    CGt2dFrame *r = (CGt2dFrame *)m_64;
    r->pos.x = 0.0f;        // FeResetRect (the game's own reset after the alloc)
    r->pos.y = 0.0f;
    r->size.x = 1.0f;
    r->size.y = 1.0f;
    r->colour.x = 1.0f;
    r->colour.y = 1.0f;
    r->colour.z = 1.0f;
    r->colour.w = 1.0f;
    ((CGt2dFrame *)m_64)->pos = *pos;
    ((CGt2dFrame *)m_64)->size = *size;
}

// ==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
// Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
// address order; .bss in predicted name-hash order (docs/research/bss-order.md).
float g_hudSafeBottom = 458.0f;                          // 0x0054fa94 (XCU sets 458.0; mvploop62)
extern CB3HUDManager g_hudManager;
CB3HUDManager g_hudManager;                                              // 0x0054f900
float g_hudSafeRight = 610.0f;                           // 0x0054fa98 (initialiser 0x266D80)
// ==== end datadefs ====

// CB3HUDManager::Setup 0x52AB0: promoted out of B3_MVP by esc75. Two alignment causes cost its neighbours when it was
// compiled: (1) its SetRoot CVec2s in its own body made it "W", so the layout widget Inits below 0x53300/0x53420
// took `player` on the stack (game EDX): the CVec2s now sit in the forceinline HudSetRootRect (m10, RULES esc44);
// (2) ResetView 0x538B0 held a *named* CVec2 local, which makes it W, so Setup aligned for it and it lost its own
// `and esp,-8`; the game stores a temporary straight into the member (RULES esc30), which realigns itself only.
// Detaches every widget of the player's list (clears the links) and empties the list.
static __forceinline void HudDropWidgets(CB3HUD *p)
{
    CB3HUDComponent *w = p->widgets;
    if (w) {
        CB3HUDComponent *next;
        do {
            next = w->m_next;
            w->m_next = 0;
            w = next;
        } while (next);
    }
    p->widgets = 0;
}

// Sets a player's root rectangle. Forceinline (m10/esc75, RULES esc44): Setup's pre-inlining body then holds
// no CVec2, so it is not "W" and does not change the alignment context of the layout widget Inits below it.
static __forceinline void HudSetRootRect(CB3HUD *p, float x, float y, float w, float h)
{
    CVec2 size(w, h);
    CVec2 pos(x, y);
    p->SetRoot(&pos, &size);
}

// FUNCTION: 0x00052ab0 ?Setup@CB3HUDManager@@QAE_NXZ
// The ResetView loop has its own block-scoped index (`players[j]`): a shared `i` / walked pointer merged the
// loop's zero with the function-wide zero constant and swapped ESI/EDI (sv74_09).
// Builds the HUD for the current layout: drops the widgets of the first two views when re-entered
// (m_178 == 0x17), resets the views, splits the screen for two players (side by side with the wide
// bar, otherwise top / bottom), then creates the layout widgets and fades every view in.
bool CB3HUDManager::Setup()
{
    int i;
    if (m_178 == 0x17) {
        for (i = 0; i < 2; i++)
            HudDropWidgets(&players[i]);
    }
    for (int j = 0; j < layoutMode; j++)
        players[j].ResetView();
    if (layoutMode == 2) {
        if (g_hudWideBar) {
            static float halfWidth = g_hudViewWidth * 0.5f;
            HudSetRootRect(&players[0], 0.0f, 0.0f, halfWidth, g_hudViewHeight);
            HudSetRootRect(&players[1], halfWidth, 0.0f, halfWidth, g_hudViewHeight);
        } else {
            static float halfHeight = g_hudViewHeight * 0.5f;
            HudSetRootRect(&players[0], 0.0f, 0.0f, g_hudViewWidth, halfHeight);
            HudSetRootRect(&players[1], 0.0f, halfHeight, g_hudViewWidth, halfHeight);
        }
    } else {
        players[0].FreeSprites();
        players[1].FreeSprites();
    }
    *((char *)this + 0xE0) = 0;
    PrepareNormalComponents();
    HudInitLayoutWidgetsA(this);
    HudInitLayoutWidgetsB(this);
    HudInitMessageWidgets(this);
    for (i = 0; i < layoutMode; i++) {
        CB3HUD *p = &players[i];
        p->state = 0;
        p->prevState = 5;
        p->SetWidgetsFade(1.0f);
        p->prevState = 0;
        p->state = 0;
    }
    m_178 = 0x17;
    return true;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
extern const int g_hudStateMasks[7] = { 0, 1, 2, 4, 8, 15, 0 }; // 0x00388F78
CB3HUDPos g_positionWidget0;                             // 0x003FD4A0
CB3HUDLapTimer g_lapWidget0;                             // 0x003FD4F8
CB3HUDBoostBar g_boostWidget0;                           // 0x003FD550
CB3HUDScore g_barWidget0;                                // 0x003FDC00
CB3HUDSpeedo g_speedWidget0;                             // 0x003FDD48
CTimeWidget g_timeWidget;                                // 0x003FDD98
CB3HUDTakedowns g_awardsWidget0;                         // 0x003FDE70
CB3HUDCrashStyle g_crashBreaker0;                        // 0x003FDF10
CB3HUDCrashTimer g_countdownWidget;                      // 0x003FDF70
CB3HUDTimer g_timerWidget;                               // 0x003FDFA8
CB3HUDScoreList g_hudWidget3AB3C8;                       // 0x003FDFF0
CB3HUDPrimaryMessage g_strikeWidget0;                    // 0x003FE268
CB3HUDEscapeDistance g_distanceWidget;                   // 0x003FE410
CBlankWidget g_blankWidget;                              // 0x003FE460
CMessageWidget g_messageWidget0;                         // 0x003FE4B8
CB3HUDPos g_positionWidget1;                             // 0x003FE5F0
CB3HUDLapTimer g_lapWidget1;                             // 0x003FE648
CB3HUDBoostBar g_boostWidget1;                           // 0x003FE6A0
CB3HUDScore g_barWidget1;                                // 0x003FED50
CB3HUDSpeedo g_speedWidget1;                             // 0x003FEE98
CB3HUDTakedowns g_awardsWidget1;                         // 0x003FEEE8
CB3HUDCrashStyle g_crashBreaker1;                        // 0x003FEF88
CB3HUDPrimaryMessage g_strikeWidget1;                    // 0x003FEFE8
CMessageWidget g_messageWidget1;                         // 0x003FF190
CLetterboxWidget g_letterbox;                            // 0x003FF2C8
CB3HUDLap g_buttonWidget;                                // 0x003FF304
CB3HUDCrashCombo g_popupBarWidget;                       // 0x003FF338
// ==== end of data ====
