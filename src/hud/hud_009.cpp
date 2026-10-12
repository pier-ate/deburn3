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

extern CHudWidget3AB3C8 g_hudWidget3AB3C8;      // 0x003FDFF0
extern CDistanceWidget  g_distanceWidget;       // 0x003FE410
extern CTimerWidget     g_timerWidget;          // 0x003FDFA8
// The two-player pairs are separate globals, NOT arrays: the instances are not sizeof apart (dataaudit1: arr[1] landed
// inside the neighbouring widgets, e.g. g_messageWidgets[1] on the player-1 position widget 0x3FE5F0).
extern CMessageWidget   g_messageWidget0;       // 0x003FE4B8
extern CMessageWidget   g_messageWidget1;       // 0x003FF190
extern CLetterboxWidget g_letterbox;            // 0x003FF2C8
extern CHudWidget3AB32C g_popupBarWidget;       // 0x003FF338
extern CButtonWidget    g_buttonWidget;         // 0x003FF304
extern CCrashBreakerWidget g_crashBreaker0;     // 0x003FDF10
extern CCrashBreakerWidget g_crashBreaker1;     // 0x003FEF88
extern CCountdownWidget g_countdownWidget;      // 0x003FDF70
extern CStrikeWidget    g_strikeWidget0;        // 0x003FE268
extern CStrikeWidget    g_strikeWidget1;        // 0x003FEFE8
// The strike widgets' Init `arg` is the bar widget of the same player (vtable 0x3AB380 = g_barWidget0/1 below).
// The widgets CHud::PrepareNormalComponents sets up (one per local player where listed twice).
extern CBarWidget       g_barWidget0;           // 0x003FDC00
extern CBarWidget       g_barWidget1;           // 0x003FED50
extern CSpeedWidget     g_speedWidget0;         // 0x003FDD48
extern CSpeedWidget     g_speedWidget1;         // 0x003FEE98
extern CPositionWidget  g_positionWidget0;      // 0x003FD4A0
extern CPositionWidget  g_positionWidget1;      // 0x003FE5F0
extern CBoostBarWidget  g_boostWidget0;         // 0x003FD550
extern CBoostBarWidget  g_boostWidget1;         // 0x003FE6A0
extern CLapWidget       g_lapWidget0;           // 0x003FD4F8
extern CLapWidget       g_lapWidget1;           // 0x003FE648
extern CAwardsWidget    g_awardsWidget0;        // 0x003FDE70
extern CAwardsWidget    g_awardsWidget1;        // 0x003FEEE8
extern CBlankWidget     g_blankWidget;          // 0x003FE460
extern CTimeWidget      g_timeWidget;           // 0x003FDD98
// 0x003FE250: three fields cleared / set by layout 9 (a byte, then dwords at +4 and +8).
struct SHud3FE250 { char m_00; char pad01[3]; int m_04; int m_08; };
extern SHud3FE250       g_hud3FE250;            // 0x003FE250
extern float            g_hudViewWidth;         // 0x0054FA88
extern float            g_hudViewHeight;        // 0x0054F8F0

extern void HudInitLayoutWidgetsA(CHud *hud);
extern void HudInitLayoutWidgetsB(CHud *hud);
extern void HudInitMessageWidgets(CHud *hud);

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

// FUNCTION: 0x00052d50
// Sets up the components every HUD layout shows (score bar, boost bar, speedometer, position, lap
// counter, time, awards, timer), chosen by the game mode's layout id (m_174, 1..15).
void CHud::PrepareNormalComponents()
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
        if (g_race.Is370())
            g_timerWidget.Init(0, 7, 1, false);
        break;
    case 9:
        g_barWidget0.Prepare(0, 1, 0, 0);
        g_hud3FE250.m_00 = 0;
        g_hud3FE250.m_04 = 1;
        g_hud3FE250.m_08 = 1;
        g_boostWidget0.Init(3, 1, 0, true, false, &g_letterbox);
        g_speedWidget0.Init(0, 5, 1);
        g_blankWidget.Init(5, 1, 0);
        break;
    case 4:
    case 5:
        g_boostWidget0.Init(3, 1, 0, true, false, &g_letterbox);
        g_speedWidget0.Init(0, 5, 1);
        g_timeWidget.Init(0, 1, 1, true, g_race.Is370());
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
// Creates the widgets of the single-player HUD layouts (CHud::m_174 1..15; the layout id selects a
// letterbox / pop-up bar / button / crash breaker combination).
void HudInitLayoutWidgetsA(CHud *hud)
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
void HudInitLayoutWidgetsB(CHud *hud)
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
void HudInitMessageWidgets(CHud *hud)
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

// FUNCTION: 0x00053700 (NONMATCHING instruction set and branches match; only the store/XMM scheduling differs: the game stores rectMin (30, 22) before the computed halves and shares one load of g_hudSafeBottom/Right, ours sinks the constant stores and keeps 22 in another XMM; tried: per-field stores, CVec2 assignments (worse: stack temporaries), left/top locals, escaping the safe-area globals in the driver, bottom/right locals)
// Lays out one or two player views: split screen divides the safe area down the middle (wide bar)
// or across it. The halves are cached in function statics.
void CHud::SetViews(int count)
{
    layoutMode = count;
    if (count == 2) {
        if (g_hudWideBar) {
            static float halfWidth = g_hudViewWidth * 0.5f;
            players[0].rectMin.x = 30.0f;
            players[0].rectMin.y = 22.0f;
            players[0].rectMax.x = halfWidth - 30.0f;
            players[0].rectMax.y = g_hudSafeBottom;
            players[1].rectMin.x = halfWidth + 30.0f;
            players[1].rectMin.y = 22.0f;
            players[1].rectMax.y = g_hudSafeBottom;
            players[1].rectMax.x = g_hudSafeRight;
        } else {
            static float halfHeight = g_hudViewHeight * 0.5f;
            players[0].rectMin.x = 30.0f;
            players[0].rectMin.y = 22.0f;
            players[0].rectMax.x = g_hudSafeRight;
            players[0].rectMax.y = halfHeight - 22.0f;
            players[1].rectMin.y = halfHeight + 22.0f;
            players[1].rectMin.x = 30.0f;
            players[1].rectMax.x = g_hudSafeRight;
            players[1].rectMax.y = g_hudSafeBottom;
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
void CHudPlayer::Update(float dt)
{
    CHudWidget *w = widgets;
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
float g_hudSafeBottom = 458.0f;                          // 0x0054fa94 (XCU sets 458.0; mvploop62)
extern CHud g_hud;
CHud g_hud;                                              // 0x0054f900
float g_hudSafeRight;                                    // 0x0054fa98
CVec4 g_hudColourMid;                                    // 0x0054fa40
CVec4 g_hudTextColour;                                   // 0x0054fa10
CVec4 g_hudColourLo;                                     // 0x0054fa50
CVec4 g_hudBarColour;                                    // 0x0054fa00
CVec4 g_hudColourHi;                                     // 0x0054fa20
// ==== end datadefs ====

#if defined(B3_MVP) || defined(B3_FINAL_DRAFTS)   // (was #if 0; on in the MVP build only) CHud::Setup 0x52AB0 (NONMATCHING): disabled because, as the caller of HudInitLayoutWidgetsA/B and ResetView, it moves the alignment/convention context of the existing harness stand-ins and regresses 0x53300, 0x53420, 0x538B0 (needs ALIGN_NEED work in hud_009.standins.cpp)
// m10: the 0x53300/0x53420 cost goes away when the SetRoot CVec2s sit in static (force)inline helpers (Setup's
// pre-inlining body then holds no aligned object, RULES esc44), but 0x538B0 ResetView still loses its own
// `and esp,-8` once Setup calls it directly (game: Setup is AE and ResetView realigns anyway), so it stays MVP-only.
// esc28: still disabled. The body itself is near (harness with CallSetup(){ALIGN_PROVIDER(); g_hud.Setup();}: only the ESI/EDI swap of the note below). What costs 0x53300/0x53420 is ANY CVec2 local in Setup, even with Setup uncalled (dead): a W caller of HudInitLayoutWidgetsA/B makes LTCG pass `player` of the CHudWidget3AB32C/CCrashBreakerWidget/CStrikeWidget::Init stand-ins on the stack (game: EDX), even for the realign16 stand-in; removing only the LayoutA/B calls from Setup restores them. So the fix is in the stand-ins/driver alignment model, not in Setup (build/reports/esc28.txt).
// Detaches every widget of the player's list (clears the links) and empties the list.
static __forceinline void HudDropWidgets(CHudPlayer *p)
{
    CHudWidget *w = p->widgets;
    if (w) {
        CHudWidget *next;
        do {
            next = w->m_next;
            w->m_next = 0;
            w = next;
        } while (next);
    }
    p->widgets = 0;
}

// FUNCTION: 0x00052ab0 ?Setup@CHud@@QAE_NXZ (NONMATCHING all code and stack layout match; only register homes differ: the original keeps the loop counter in EDI and the zero constant in ESI across the whole function (xor esi,esi after each branch, final loop guard cmp [this+0x170],esi), mine swaps EDI/ESI in the first loops and tests eax; tried: pointer/index loops, forceinline list-clear helper, shared/separate counters, 4 vs 2 CVec2 locals then scoped blocks)
// Builds the HUD for the current layout: drops the widgets of the first two views when re-entered
// (m_178 == 0x17), resets the views, splits the screen for two players (side by side with the wide
// bar, otherwise top / bottom), then creates the layout widgets and fades every view in.
bool CHud::Setup()
{
    int i;
    if (m_178 == 0x17) {
        for (i = 0; i < 2; i++)
            HudDropWidgets(&players[i]);
    }
    CHudPlayer *q = players;
    for (i = 0; i < layoutMode; i++, q++)
        q->ResetView();
    if (layoutMode == 2) {
        if (g_hudWideBar) {
            static float halfWidth = g_hudViewWidth * 0.5f;
            {
                CVec2 size(halfWidth, g_hudViewHeight);
                CVec2 pos(0.0f, 0.0f);
                players[0].SetRoot(&pos, &size);
            }
            {
                CVec2 pos;
                CVec2 size(halfWidth, g_hudViewHeight);
                pos.x = halfWidth;
                pos.y = 0.0f;
                players[1].SetRoot(&pos, &size);
            }
        } else {
            static float halfHeight = g_hudViewHeight * 0.5f;
            {
                CVec2 size(g_hudViewWidth, halfHeight);
                CVec2 pos(0.0f, 0.0f);
                players[0].SetRoot(&pos, &size);
            }
            {
                CVec2 pos;
                CVec2 size(g_hudViewWidth, halfHeight);
                pos.x = 0.0f;
                pos.y = halfHeight;
                players[1].SetRoot(&pos, &size);
            }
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
        CHudPlayer *p = &players[i];
        p->state = 0;
        p->prevState = 5;
        p->SetWidgetsFade(1.0f);
        p->prevState = 0;
        p->state = 0;
    }
    m_178 = 0x17;
    return true;
}
#endif
