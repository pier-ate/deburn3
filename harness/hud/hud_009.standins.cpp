// Stand-in callees for src/hud/hud_009.cpp (shared definitions in hud_standins.h).
#define HUD_REAL_WIDGET_BASE
#include "hud_standins.h"
#include "hud/hud013widget.h"
#include "hud/distancewidget.h"
#include "hud/timerwidget.h"
#include "hud/messagewidget.h"
#include "cg1/fenode.h"
#include "hud/letterboxwidget.h"
#include "hud/buttonwidget.h"
#include "hud/crashbreakerwidget.h"
#include "hud/hud3ab32cwidget.h"
#include "hud/strikeout.h"
#include "hud/countdownwidget.h"
#include "hud/barwidget.h"
#include "hud/speedwidget.h"
#include "hud/positionwidget.h"
#include "hud/lapwidget.h"
#include "hud/timewidget.h"
#include "hud/awardswidget.h"
#include "render/boostwidget.h"
#include "core/conv.h"
#include "common/pin.h"

static void (*volatile g_clobber)();
static volatile int g_sink[8];
static CVec2 *volatile g_aligned;
#define ALIGNED_FRAME() CVec2 al_v(1.0f, 2.0f); g_aligned = &al_v

// 0x53D20 CB3HUD::SetState: this=EDI, state=EAX (caller-pops).
void CB3HUD::SetState(int newState)
{
    g_sink[0] = newState;
    int t = g_sink[1] + newState;
    g_clobber();
    state = t;
    prevState = t + 1;
    pending = t + 2;
    fade = (float)t;
}

// 0x1C67D0 CSpriteView::Render: first=EAX, this=ECX, count on the stack, ret 4.
struct CViewTouch { int n; void Touch(CHudView *v); };
void CViewTouch::Touch(CHudView *v) { n += (int)v; g_clobber(); }
typedef void (CViewTouch::*PFN_Touch)(CHudView *);
PIN_METHOD(CViewTouch, Touch, PFN_Touch);

void CSpriteView::Render(int firstPool, int count)  // esc230: CHudView::Render is a view of this
{
    CONV_STACK(count);
    g_sink[2] = firstPool;
    ((CViewTouch *)this)->Touch((CHudView *)this);
    g_sink[3] = count;
    ALIGNED_FRAME();
}

// 0x1C1740 CGt2dFrame::FreeChildren (real body, this=ECX).
void CGt2dFrame::FreeChildren()
{
    for (CFeBlock *k = kids.used; k; k = k->next)
        ((CGt2dFrame *)(k + 1))->FreeChildren();
    CFeBlock *head = kids.used;
    if (head) {
        CFeBlock *last = head;
        while (last->next)
            last = last->next;
        last->next = kids.heap->freeList;
        if (last->next)
            last->next->prev = last;
        kids.heap->freeList = head;
        kids.used = 0;
    }
}

// Widget Inits. 0x58AD0: this=ESI. 0x50200: this=ESI. 0x5A3F0: this=ESI, 3 args in regs, 1 on the stack.
void CB3HUDScoreList::Init()
{
    ALIGNED_FRAME();
    g_sink[4] = (int)this;
    g_clobber();
    g_sink[5] = m_flags;
}
void CB3HUDScoreList::Update(float dt) { g_sink[6] = (int)dt; }

void CB3HUDEscapeDistance::Init()
{
    ALIGNED_FRAME();
    g_sink[4] = (int)this;
    g_clobber();
    g_sink[5] = m_initFlags;
}
void CB3HUDEscapeDistance::Update(float dt) { g_sink[6] = (int)dt + 1; }

bool CB3HUDTimer::Init(int player, int anchor, int flags, bool blink)
{
    CONV_STACK(blink);
    g_sink[6] = flags;
    g_sink[5] = anchor;
    g_sink[4] = player;
    ALIGNED_FRAME();
    g_clobber();
    m_blink = blink;
    m_shown = 0.0f;
    return true;
}
void CB3HUDTimer::Update(float dt) { g_sink[6] = (int)dt + 2; }
void CMessageWidget::Update(float dt) { g_sink[6] = (int)dt + 3; }

// 0x4E100 CB3HUDComponent::Init: this on the stack, player=EAX, nPools=ECX, 4 ints on the stack (ret 0x14).
// A leaf that only touches XMM0, like the real one (its callees are inlined stand-in calls there).
static volatile float g_initF;
static volatile int g_initI, g_initP;
bool CB3HUDComponent::Init(int nPools, int player, int nSprites, int nTexts, int anchor, int flags)
{
    CONV_STACK_THIS();
    CONV_STACK(nSprites);
    CONV_STACK(nTexts);
    CONV_STACK(anchor);
    CONV_STACK(flags);
    g_initI <<= nPools;
    m_flags = flags;
    m_anchor = anchor;
    m_nPools = nPools;
    m_player = player;
    Register(player, m_owner, nPools, nSprites, nTexts + 1);
    g_initF = 1.0f;
    ALIGNED_FRAME();
    return true;
}
void CB3HUDComponent::UpdateTransition(float t, bool fadeIn, int a, int b) { g_initF = t; }
void CB3HUDComponent::Slot2(bool on, int state, int prevState) {}

// 0x1C66F0 CSpriteView::Reset: this=EAX, caller-pops.
void CSpriteView::Reset()
{
    g_sink[4] = (int)this;
    g_clobber();
}

// ---- widget Inits called by 0x53300 / 0x53420 (conventions read off the original)
#define ALIGNED16_FRAME() CVec4 al_w; al_w.x = 1.0f; al_w.y = 2.0f; al_w.z = 3.0f; al_w.w = 4.0f; g_aligned4 = &al_w
static CVec4 *volatile g_aligned4;

// 0x509B0: this=ESI, flags=EAX, anchor=ECX, player on the stack (ret 4).
bool CLetterboxWidget::Init(int player, int anchor, int flags)
{
    CONV_STACK(player);
    g_sink[6] = flags;
    g_sink[5] = anchor;
    g_clobber();
    m_topBar = 0;
    m_topLine = 0;
    return true;
}
void CLetterboxWidget::UpdateTransition(float t, bool fadeIn, int state, int prevState) { g_sink[6] = (int)t + 4; }

// 0x511C0: this=EDI, flags=EAX, anchor=ECX, player on the stack (ret 4).
bool CB3HUDLap::Init(int player, int anchor, int flags)
{
    CONV_STACK(player);
    g_sink[6] = flags;
    g_sink[5] = anchor;
    int n = g_sink[1];
    g_clobber();
    m_sprites[0] = (CHudSprite *)n;
    m_sprites[1] = (CHudSprite *)(n + 1);
    g_sink[2] = n;
    g_sink[3] = n;
    return true;
}
void CB3HUDLap::Update(float dt) { g_sink[6] = (int)dt + 5; }

// 0x4F020: this on the stack, flags=EAX, anchor=ECX, player=EDX (ret 4); realigns the stack to 16.
bool CB3HUDCrashStyle::Init(int player, int anchor, int flags)
{
    CONV_STACK_THIS();
    g_sink[6] = flags;
    g_sink[5] = anchor;
    g_sink[4] = player;
    ALIGNED16_FRAME();
    g_clobber();
    m_label = 0;
    return true;
}
void CB3HUDCrashStyle::Update(float dt) { g_sink[6] = (int)dt + 6; }

// 0x4EDC0: as 0x4F020 with an 8-aligned frame.
bool CB3HUDCrashCombo::Init(int player, int anchor, int flags)
{
    CONV_STACK_THIS();
    g_sink[6] = flags;
    g_sink[5] = anchor;
    g_sink[4] = player;
    ALIGNED_FRAME();
    g_clobber();
    m_bar = 0;
    return true;
}
void CB3HUDCrashCombo::Update(float dt) { g_sink[6] = (int)dt + 7; }
void CB3HUDCrashCombo::UpdateTransition(float t, bool fadeIn, int state, int prevState) { g_sink[6] = (int)t + 8; }

// 0x54630: this=ESI, flags=EAX, anchor=ECX, player=EDX, arg on the stack (ret 4); 8-aligned frame.
bool CB3HUDPrimaryMessage::Init(int player, int anchor, int flags, int arg)
{
    CONV_STACK(arg);
    g_sink[6] = flags;
    g_sink[5] = anchor;
    g_sink[4] = player;
    ALIGNED_FRAME();
    g_clobber();
    m_arg = 0;
    m_award = 0;
    return true;
}
void CB3HUDPrimaryMessage::Update(float dt) { g_sink[6] = (int)dt + 9; }
void CB3HUDPrimaryMessage::UpdateTransition(float t, bool fadeIn, int a, int b) { g_sink[6] = (int)t + 10; }
void CB3HUDPrimaryMessage::Slot2(bool on, int state, int prevState) { g_sink[6] = state + 11; }

// 0x4F990: this=ESI, player=EDI, flags=EAX, anchor=ECX, allRacers on the stack (ret 4).
bool CB3HUDCrashTimer::Init(int player, int anchor, int flags, bool allRacers)
{
    CONV_STACK(allRacers);
    g_sink[6] = flags;
    g_sink[5] = anchor;
    g_clobber();
    g_sink[4] = player;
    m_slot = 0;
    m_racer = player;
    m_sprite = 0;
    return true;
}
void CB3HUDCrashTimer::Update(float dt) { g_sink[6] = (int)dt + 12; }

// ---- widget Inits called by 0x52D50 CB3HUDManager::PrepareNormalComponents (conventions read off the original)
// 0x56DB0: this=ESI, flags=EAX, anchor=ECX, mask=EDX, player on the stack (ret 4).
bool CB3HUDScore::Prepare(int anchor, int flags, int player, int mask)
{
    CONV_STACK(player);
    g_sink[6] = flags;
    g_sink[5] = anchor;
    g_sink[4] = mask;
    g_clobber();
    m_20 = player;
    m_24 = (int)this;
    return true;
}
void CB3HUDScore::Update(float dt) { g_sink[6] = (int)dt + 20; }
// 0x59850: this=EBX, flags=EAX, anchor=ECX, player on the stack (ret 4).
bool CB3HUDSpeedo::Init(int player, int anchor, int flags)
{
    CONV_STACK(player);
    g_sink[6] = flags;
    g_sink[5] = anchor;
    int a = g_sink[1], b = g_sink[2];
    g_clobber();
    m_text[0] = (wchar_t)(a + b + player);
    m_text[1] = (wchar_t)(a + b);
    m_text[2] = (wchar_t)(a - b);
    return true;
}
void CB3HUDSpeedo::Update(float dt) { ASM_OPAQUE(); g_sink[6] = (int)dt + 13; }
// 0x53ED0: this=EBX, flags=EAX, anchor=ECX, four ints on the stack (ret 0x10).
bool CB3HUDPos::Init(int player, int anchor, int flags, bool flashLead, bool useSlot, bool compact)
{
    CONV_STACK(player);
    CONV_STACK(flashLead);
    CONV_STACK(useSlot);
    CONV_STACK(compact);
    g_sink[6] = flags;
    g_sink[5] = anchor;
    int a = g_sink[1], b = g_sink[2];
    g_clobber();
    m_shownPos = a + b + player;
    m_shownCount = a + b + flashLead;
    m_pulse = (float)(a - b + useSlot + compact);
    return true;
}
void CB3HUDPos::Update(float dt) { g_sink[6] = (int)dt + 14; }
// 0x4BFC0: this=EBX, flags=EAX, anchor=ECX, four values on the stack (ret 0x10).
bool CB3HUDBoostBar::Init(int anchor, int flags, int player, bool glow, bool b2, CB3HUDComponent *partner)
{
    CONV_STACK(player);
    CONV_STACK(glow);
    CONV_STACK(b2);
    CONV_STACK(partner);
    g_sink[6] = flags;
    g_sink[5] = anchor;
    int a = g_sink[1], b = g_sink[2];
    g_clobber();
    g_sink[3] = a + b + player;
    g_sink[2] = a - b + glow + b2;
    g_sink[1] = a * b;
    m_baseY = (float)(a + b);
    m_partner = partner;
    return true;
}
void CB3HUDBoostBar::Update(float dt) { g_sink[6] = (int)dt + 15; }
void CB3HUDBoostBar::UpdateTransition(float t, bool fadeIn, int a, int b) { g_sink[6] = (int)t + 16; }
// 0x51650: this on the stack, flags=EAX, anchor=ECX, player=EDX, compact on the stack (ret 8).
bool CB3HUDLapTimer::Init(int player, int anchor, int flags, bool compact)
{
    CONV_STACK_THIS();
    CONV_STACK(compact);
    g_sink[6] = flags;
    g_sink[5] = anchor;
    g_sink[4] = player;
    ALIGNED_FRAME();
    g_clobber();
    m_compact = compact;
    return true;
}
void CB3HUDLapTimer::Update(float dt) { g_sink[6] = (int)dt + 17; }
// 0x51C70: this=ESI, flags=EAX, anchor=ECX, player=EDX, two bools on the stack (ret 8).
bool CTimeWidget::Init(int player, int anchor, int flags, bool hasBar, bool b)
{
    CONV_STACK(hasBar);
    CONV_STACK(b);
    g_sink[6] = flags;
    g_sink[5] = anchor;
    g_sink[4] = player;
    ALIGNED_FRAME();
    g_clobber();
    m_cc = hasBar;
    m_cd = b;
    return true;
}
void CTimeWidget::Update(float dt) { g_sink[6] = (int)dt + 18; }
// 0x59D20: this=ESI, flags=EAX, anchor=ECX, player=EDX, alt on the stack (ret 4).
bool CB3HUDTakedowns::Init(int player, int anchor, int flags, bool alt)
{
    CONV_STACK(alt);
    g_sink[6] = flags;
    g_sink[5] = anchor;
    g_sink[4] = player;
    ALIGNED_FRAME();
    g_clobber();
    m_alt = alt;
    m_icons = false;
    return true;
}
void CB3HUDTakedowns::Update(float dt) { g_sink[6] = (int)dt + 19; }
// 0x5A390: this=ESI, flags=EAX, anchor=ECX, player on the stack (ret 4).
bool CBlankWidget::Init(int anchor, int flags, int player)
{
    CONV_STACK(player);
    g_sink[6] = flags;
    g_sink[5] = anchor;
    g_clobber();
    m_50 = player;
    m_54 = (int)this;
    return true;
}
// 0x17370 CB3Game::Is370 (this=ECX, leaf).
bool CB3Game::Is370()
{
    if (current && current->owner == reinterpret_cast<CTask *>(&series))
        return true;
    return false;
}
