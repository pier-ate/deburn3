// Stand-ins for CB3InGameCheatPage::Activate (0x769F0): the widget calls it makes, the globals it
// reads, and the heap/screen state. Shapes copied from screen_standins.h (SS_*), which cannot be
// included next to this case's fe_standins.h.
#include "core/inobject.h"
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "frontend/feicons.h"
#include "game/racers.h"
#include "common/conv.h"
#include "common/pin.h"
#include "core/vec4.h"

static CVec4 *volatile g_actAligned;

static void (*volatile g_actClob)();
static void (*volatile g_actClob2)();
static volatile int g_actSink[32];

extern "C" char g_widgetMgrStorage[0x7640];
char g_widgetMgrStorage[0x7640];
#pragma comment(linker, "/alternatename:?g_widgetMgr@@3VCWidgetMgr@@A=_g_widgetMgrStorage")
extern "C" char g_raceStateStorage[0x1400];
char g_raceStateStorage[0x1400];
#pragma comment(linker, "/alternatename:?g_raceState@@3UCRaceState@@A=_g_raceStateStorage")

// esc312: re-escaped g_frontEndShared.m_strings.m_next (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_actEscape[] = { &g_frontEndShared.m_spritePool.m_layers, &g_frontEndShared.m_strings.m_next };

// 0x18E050 Retire: this=EAX, reason on the stack, ret 4.
void CRacer::Retire(int reason)
{
    CONV_STACK(reason);
    g_actSink[0] = (int)this;
    g_actClob();
    g_actSink[1] = reason;
}
#include "fx/fxtypes.h"
#include "gamemodes/onlinemodeglobals.h"
void *volatile g_actEscape2[] = { &g_crashScore, &g_localFinishedScore };
#define g_roadRageCanEnd IN_OBJECT(g_game, 0x2dad4, bool *)  // 0x004D4C74
extern bool g_showRacePosition, g_showLtMessages, g_showLtCrash;
// w26c: the SetCurrentScreen globals, address-taken in the game (its stores stay ahead of the item stores).
void *volatile g_actEscape3[] = { &g_frontEndShared.m_screen, &g_frontEndShared.m_startFlag, &g_frontEndShared.m_timer, &g_frontEndShared.m_phase,
                                  &g_roadRageCanEnd, &g_raceState };

// 0xC9240: this=ECX, style=EAX, text on the stack, ret 4.
struct CActPinned { void Touch(); };
void CActPinned::Touch() { g_actSink[31] = (int)this; g_actClob(); }
typedef void (CActPinned::*PFN_ActTouch)();
PFN_ActTouch volatile g_actPinTouch = &CActPinned::Touch;

// esc649: W (dead double, harness/common/align.h ALIGN_NEED): the game's SetText 0xC9240 / Refresh 0xD3AF0 are ebp8
// frames and Setup 0xF0EA0 is NEED (esc98/esc187), so Activate 0x769F0 pads for them (`push ecx`).
#define ACT_ALIGN_NEED() do { double act_align_need_ = 0.0; (void)act_align_need_; } while (0)
bool CB3HeadingComponent::SetText(int style, const unsigned short *text)
{
    CONV_STACK(text);
    ACT_ALIGN_NEED();
    g_actSink[3] = style;
    g_actSink[4] = (int)this;
    g_actClob();
    g_actSink[5] = (int)text;
    return true;
}

// 0xD3AF0: this=EDI.
bool CB3PromptBarComponent::Refresh()
{
    ACT_ALIGN_NEED();
    volatile int *p = &g_actSink[g_actSink[6]];
    g_actClob();
    p[0] = (int)m_upperPanel;
    g_actClob();
    p[1] = (int)m_upperPanelCopy;
    return true;
}

// 0xD4700: this, a, b on the stack, c=EDX, ret 0xC.
static void __fastcall ActSinkFast(int a, int b) { g_actSink[8] = a + b; g_actClob2(); }
PIN_FUNC(ActSinkFast);
bool CB3PromptsComponent::Prepare(unsigned __int64 ab, int c)
{
    int a = (int)ab, b = (int)(ab >> 32);
    CONV_STACK_THIS();
    CONV_STACK(ab);
    ACT_ALIGN_NEED();
    ActSinkFast(0, c);
    g_actSink[9] = a + b + (int)this;
    return true;
}

// 0xF0EA0: this=ESI, flag=CL, eight stack arguments, ret 0x20.
bool CB3VSelectComponent::Setup(float x, float y, float itemH, float gap, CFeListPos *list,
                          CMenuItem *items, bool b1C, float width, bool flag)
{
    CONV_STACK(x); CONV_STACK(y); CONV_STACK(itemH); CONV_STACK(gap);
    CONV_STACK(list); CONV_STACK(items); CONV_STACK(b1C); CONV_STACK(width);
    ACT_ALIGN_NEED();
    CVec4 av; av.x = 1.0f;
    g_actAligned = &av;
    g_actSink[26] = 1 << flag;
    g_actClob();
    char *p = (char *)this;
    g_actSink[27] = p[8] + p[9];
    g_actSink[28] = (int)(x + y + itemH + gap + width) + (int)list + (int)items + b1C;
    g_actSink[29] = p[10];   // esc609: `this` live to the end, ESI never reused: this=ESI direct as the game
    return true;
}
