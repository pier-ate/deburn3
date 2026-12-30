// Shared stand-ins for the front-end screen harnesses (wave 4, W4B): the widget calls every
// screen makes, shaped to the original conventions (convprobe xbe, docs/research/ltcg-conventions.md).
// Include from ONE file per harness case after selecting the pieces:
//   SS_GLOBALS    g_screenMgr / g_widgetMgr as raw storage, the front-end globals, g_game, g_textBank
//   SS_FADE       0x63670 CFrontEndShared::Reset (this=EAX, calls out)
//   SS_PLAY       0x141010 CSfxPlayer::Play (channel=EAX, the rest on the stack, ret 0x18)
//   SS_OPEN       0xB9620 CB3BackgroundComponent::Open (this and mode on the stack, ret 8)
//   SS_SETTEXT    0xC9240 CB3HeadingComponent::SetText (this=ECX, style=EAX, text on the stack, ret 4)
//   SS_REFRESH    0xD3AF0 CB3PromptBarComponent::Refresh (this=EDI)
//   SS_D4700      0xD4700 CB3PromptsComponent::Prepare (this, a, b on the stack, c=EDX, ret 0xC)
//   SS_D5AD0      0xD5AD0 CB3PromptsComponent::Release (virtual slot 1, called directly: this=ECX)
//   SS_SETPROMPT  0xCBDE0 CB3MessageBoxComponent::SetPrompt (this on the stack, prompt=ESI, ret 0x10)
//   SS_PROMPTTEXTS 0xCBE40 CB3MessageBoxComponent::SetPromptTexts (this=ECX, flag=AL, 5 stack, ret 0x14)
//   SS_POLL       0xCD2A0 CB3MessageBoxComponent::Poll (this=EDI, player/accept on the stack, ret 8)
//   SS_E9DA0      0xE9DA0 CB3TabbedDisplayComponent::Setup (this and six arguments on the stack, ret 0x1C)
//   SS_F0EA0      0xF0EA0 CB3VSelectComponent::Setup (this=ESI, flag=CL, eight on the stack, ret 0x20)
//   SS_F1160      0xF1160 CB3VSelectComponent::RefreshItem (this and index on the stack, selected=CL, width=XMM5, ret 8)
//   SS_CD350      0xCD350 CB3MultiplayerWinsComponent::Setup (this=ESI, a=EAX, b=ECX)
//   SS_C4AC0      0xC4AC0 CB3EventSummaryComponent::Show (this=EAX, mode on the stack, ret 4)
//   SS_CA090      0xCA090 CB3HelpBarComponent::SetHelp (this=EAX, help=EBX, width=XMM0, 2 stack, ret 8)
//   SS_FINDVEHICLE 0x157720 FindCrashEventIndex (cdecl)
//   SS_CDDD0      0xCDDD0 CB3OnScreenKeyboardComponent::Show (this=ECX, show=AL, arg on the stack, ret 4)
//   SS_F0CB0      0xF0CB0 CB3VOptionsSelectComponent::SetItemValue (this=EDX, item=ECX, on on the stack, ret 4)
//   SS_ALLOC      0x1C6850 CFeSpritePool::Alloc (this=ECX, layer=EAX, parent on the stack, ret 4)
//   SS_SETUPRECT  0x1C18A0 CFeSpriteDef::SetupRect (this on the stack, size=ECX, pivot=EDX,
//                 anchor=ESI, colour on the stack, ret 8)
#ifndef HARNESS_SCREEN_STANDINS_H
#define HARNESS_SCREEN_STANDINS_H

#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "frontend/feicons.h"
#include "common/conv.h"
#include "common/align.h"
// SS_R7B: the stand-ins whose originals hold an 8-aligned object (SetText 0xC9240, Refresh 0xD3AF0 and
// SetHelp 0xCA090 have EBP frames without `and`; Prepare 0xD4700 by its callers' frames) count as NEED /
// aligned callees for R7b (ltcg-conventions.md). Opt-in per driver: it changes the callers' frames.
#ifdef SS_R7B
#define SS_NEED() ALIGN_NEED()
#else
#define SS_NEED() ((void)0)
#endif
#include "common/pin.h"
#include "cg1/unicode.h"
#include "common/xmmparam.h"

static void (*volatile g_ssClob)();
static void (*volatile g_ssClob2)();
static volatile int g_ssSink[64];   // esc359: 64 (CB3CarSelectPage / moviegains / p23_standins index up to 41..48)
static volatile float g_ssF[16];
static float *volatile g_ssPtr;

#if defined(SS_GLOBALS) && defined(HARNESS_SECOND)      // (q5x) a second driver file of one link: declarations only
extern "C" char g_screenMgrStorage[0xDD70];
extern "C" char g_widgetMgrStorage[];
extern float g_feFadeDuration;
#endif
#if defined(SS_GLOBALS) && !defined(HARNESS_SECOND)
extern "C" char g_screenMgrStorage[0xDD70];
#ifndef SS_OWN_WIDGETMGR_STORAGE        // esc527: a driver that lays g_carousel at +0x61C0 defines its own
extern "C" char g_widgetMgrStorage[0x7640];
#endif
char g_screenMgrStorage[0xDD70];
#ifndef SS_OWN_WIDGETMGR_STORAGE
char g_widgetMgrStorage[0x7640];
#endif
#pragma comment(linker, "/alternatename:?g_screenMgr@@3VCScreenMgr@@A=_g_screenMgrStorage")
#pragma comment(linker, "/alternatename:?g_widgetMgr@@3VCWidgetMgr@@A=_g_widgetMgrStorage")
extern "C" int __cdecl _purecall() { return 0; }
CFrontEndShared g_frontEndShared;                       // 0x00557880 (tools/partmember.py)
void *volatile harness_escape_g_feFade[] = { &g_frontEndShared };
CB3Game   g_game;
#ifdef OWN_g_textBank
CTextBank *g_textBank;
#endif
float      g_feFadeDuration;
// These globals sit inside objects whose addresses escape in the game, so LTCG may not reorder
// accesses to them (docs/RULES.md "Aliasing and escape").
void *volatile g_ssEscape[] = { &g_sfx, &g_frontEndShared.m_pad, &g_frontEndShared.m_result, &g_game, &g_frontEndShared.m_spritePool.m_layers };
#endif

#ifdef SS_ALIGNED_CALLEE
static CVec2 *volatile g_ssAlignedPtr;
#define SS_ALIGNED_FRAME() CVec2 ss_v(1.0f, 2.0f); g_ssAlignedPtr = &ss_v
#endif
// A pinned member so a stand-in can take its `this` in ECX and clobber the scratch registers
// (online_standins.h COnlPinned).
struct CSsPinned { void Touch(); };
typedef void (CSsPinned::*PFN_SsTouch)();
#ifndef HARNESS_SECOND
void CSsPinned::Touch()
{
#ifdef SS_ALIGNED_CALLEE
    CVec2 v(1.0f, 2.0f);
    g_ssAlignedPtr = &v;
#endif
    g_ssSink[31] = (int)this;
    g_ssClob();
}
PFN_SsTouch volatile g_ssPinTouch = &CSsPinned::Touch;
#else
extern PFN_SsTouch volatile g_ssPinTouch;
#endif

#ifdef SS_CDDD0
// 0xCDDD0 CB3OnScreenKeyboardComponent::Show: this=ECX, show=AL, arg on the stack, ret 4; calls out.
void CB3OnScreenKeyboardComponent::Show(bool show, int arg)
{
    CONV_STACK(arg);
#ifdef SS_CDDD0_NEED
    ALIGN_NEED();
#endif
    g_ssSink[26] = show;
    ((CSsPinned *)this)->Touch();
    g_ssSink[27] = arg;
#ifdef SS_ALIGNED_CALLEE
    CVec2 v(1.0f, 2.0f);
    g_ssAlignedPtr = &v;
#endif
}
#endif

#ifdef SS_F0CB0
// 0xF0CB0 CB3VOptionsSelectComponent::SetItemValue: this=EDX, item=ECX, on on the stack, ret 4 (a pinned __fastcall
// takes item and this first, which homes them in ECX and EDX).
static void __fastcall SsSinkFast2(int a, int b) { g_ssSink[28] = a + b; g_ssClob2(); }
PIN_FUNC(SsSinkFast2);
void CB3VOptionsSelectComponent::SetItemValue(int item, int on)
{
    CONV_STACK(on);
    SsSinkFast2(item, (int)this);
    g_ssSink[29] = on;
}
#endif


#ifdef SS_FADE
void CFrontEndShared::Reset() { char *data = (char *)this; data[0] = 0; data[1] = 0; g_ssClob(); }
#endif

#ifdef SS_PLAY
void CSfxPlayer::Play(void *bank, CgsID id, float volume, float pitch, bool loop, float fade)
{
    CONV_STACK(id);
    CONV_STACK(volume);
    CONV_STACK(pitch);
    CONV_STACK(loop);
    CONV_STACK(fade);
    g_ssSink[0] = (int)bank;
    g_ssClob2();
    g_ssSink[1] = (int)id + (int)volume + (int)pitch + loop + *(int *)&fade;
}
#endif

#ifdef SS_OPEN
bool CB3BackgroundComponent::Open(int mode)
{
    CONV_STACK_THIS();
    CONV_STACK(mode);
    g_ssClob();
    m_style = (char)mode;
}
#endif

#ifdef SS_SETTEXT
bool CB3HeadingComponent::SetText(int style, const unsigned short *text)
{
    CONV_STACK(text);
    SS_NEED();
    g_ssSink[3] = style;
    g_ssSink[4] = (int)this;
    g_ssClob();
    g_ssSink[5] = (int)text;
    return true;
}
#endif

#ifdef SS_REFRESH
bool CB3PromptBarComponent::Refresh()
{
    SS_NEED();
    volatile int *p = &g_ssSink[g_ssSink[6]];
    g_ssClob();
    p[0] = (int)m_upperPanel;
    g_ssClob();
    p[1] = (int)m_upperPanelCopy;
    return true;
}
#endif

#ifdef SS_D4700
// c=EDX: its first use is the second argument of a pinned __fastcall.
static void __fastcall SsSinkFast(int a, int b) { g_ssSink[8] = a + b; g_ssClob2(); }
PIN_FUNC(SsSinkFast);
bool CB3PromptsComponent::Prepare(unsigned __int64 ab, int c)
{
    int a = (int)ab, b = (int)(ab >> 32);
    CONV_STACK_THIS();
    CONV_STACK(ab);
    SS_NEED();
    SsSinkFast(0, c);
    g_ssSink[9] = a + b + (int)this;
    return true;
}
#endif

#ifdef SS_D5AD0
void CB3PromptsComponent::Release() { g_ssSink[15] = 1; ((CSsPinned *)this)->Touch(); }
#endif

#ifdef SS_SETPROMPT
void CB3MessageBoxComponent::SetPrompt(int prompt, const unsigned short *text, int style, bool flag)
{
    CONV_STACK_THIS();
    CONV_STACK(text);
    CONV_STACK(style);
    CONV_STACK(flag);
    g_ssClob();
    g_ssSink[10] = prompt;
    g_ssSink[11] = prompt + (int)text + style + flag;
}
#endif

#ifdef SS_PROMPTTEXTS
bool CB3MessageBoxComponent::SetPromptTexts(int prompt, const unsigned short *text, const unsigned short *button1,
                                   const unsigned short *button2, int style, bool flag)
{
    CONV_STACK(prompt);
    CONV_STACK(text);
    CONV_STACK(button1);
    CONV_STACK(button2);
    CONV_STACK(style);
    g_ssSink[12] = flag;
    g_ssSink[13] = (int)this;
    g_ssClob();
    g_ssSink[14] = prompt + (int)text + (int)button1 + (int)button2 + style;
    return true;        // esc618: the game ends `mov al,1`
}
#endif

#ifdef SS_POLL
int CB3MessageBoxComponent::Poll(char player, bool accept)
{
    // A local live across the calls takes ESI, leaving EDI to `this` (ltcg-conventions R3).
    CONV_STACK(player);
    CONV_STACK(accept);
    volatile int *p = &g_ssSink[g_ssSink[17]];
    g_ssClob();
    p[0] = (int)this + player + accept;
    g_ssClob();
    p[1] = (int)this;
    return p[2];
}
#endif

#ifdef SS_E9DA0
// 0xE9DA0 CB3TabbedDisplayComponent::Setup: this and six arguments on the stack, ret 0x1C.
bool CB3TabbedDisplayComponent::Setup(int a, int b, int c, int d, int e, int f)
{
    CONV_STACK_THIS();
    CONV_STACK(a);
    CONV_STACK(b);
    CONV_STACK(c);
    CONV_STACK(d);
    CONV_STACK(e);
    CONV_STACK(f);
    g_ssClob();
    g_ssSink[25] = a + b + c + d + e + f + (int)this;
    return true;                        // w52g: the game returns true (mov al,1)
}
#endif

#ifdef SS_F0EA0
// 0xF0EA0 CB3VSelectComponent::Setup: this=ESI, flag=CL, eight stack arguments, ret 0x20.
bool CB3VSelectComponent::Setup(float x, float y, float itemH, float gap, CFeListPos *list,
                          CMenuItem *items, bool b1C, float width, bool flag)
{
    CONV_STACK(x); CONV_STACK(y); CONV_STACK(itemH); CONV_STACK(gap);
    CONV_STACK(list); CONV_STACK(items); CONV_STACK(b1C); CONV_STACK(width);
    g_ssSink[26] = 1 << flag;           // first use as a shift count: flag in ECX
    g_ssClob();
    char *p = (char *)this;
    g_ssSink[27] = p[8] + p[9];
    g_ssSink[28] = (int)(x + y + itemH + gap + width) + (int)list + (int)items + b1C;
    return true;
}
#endif

#ifdef SS_F1160
// 0xF1160 CB3VSelectComponent::RefreshItem: this and index on the stack, selected=CL, ret 8.
void CB3VSelectComponent::RefreshItem(int index, bool selected, float width)
{
    CONV_STACK_THIS();
    CONV_STACK(index);
    // The game takes width in XMM5: its body keeps the width live across calls that clobber
    // XMM0-XMM4. XmmBusy5() reproduces that (common/xmmparam.h, esc3).
    g_ssF[10] = width;
    g_ssSink[29] = 1 << selected;       // first use as a shift count: selected in CL
    XmmBusy5();
    g_ssF[15] = width;
    g_ssClob();
    g_ssSink[30] = index + (int)this;
}
#endif

#ifdef SS_CD350
#ifdef SS_CD350_SCRATCH
// Opt-in (ddc, esc244): a and b used only before the first call, so they stay in scratch registers (EAX/ECX).
bool CB3MultiplayerWinsComponent::Setup(const CVec2f *a, const CVec2f *b)
{
    g_ssSink[31] = (int)a->x + (int)b->x + (int)a->y + (int)b->y;
    g_ssClob();
    m_active = true;
    g_ssSink[30] = (int)m_sprites[0];
    return true;
}
#else
// 0xCD350 CB3MultiplayerWinsComponent::Setup: this=ESI (kept), a and b in EAX/ECX (the game: a=ECX, b=EAX); calls out.
bool CB3MultiplayerWinsComponent::Setup(const CVec2f *a, const CVec2f *b)
{
    g_ssSink[31] = (int)a->x + (int)b->x;
    g_ssClob();
    m_active = true;
    g_ssSink[31] = (int)a->y + (int)b->y + (int)m_sprites[0];
    return true;
}
#endif // SS_CD350_SCRATCH
#endif

#ifdef SS_C4AC0
// 0xC4AC0 CB3EventSummaryComponent::Show: this=EAX, mode on the stack, ret 4; calls out.
bool CB3EventSummaryComponent::Show(int mode)
{
    CONV_STACK(mode);
    g_ssSink[0] += (int)this;
    g_ssSink[1] = mode + m_layer;       // esc297: `this` dead before the call (game this=EAX; read after it, ESI)
    g_ssClob();
    return true;
}
#endif

#ifdef SS_CA090
// 0xCA090 CB3HelpBarComponent::SetHelp: this=EAX (kept in ESI), help=EBX, width=XMM0, list and b on the
// stack, ret 8.
#ifdef SS_CA090_HELPEBX
// esc142 opt-in: `this` used first and dead, help live across the clobbers. In some drivers the body
// below gives this=EDI, help=EAX instead (screens/raceintro 0x722C0); this one keeps this=EAX, help=EBX (the
// body of rewardsmenu.drv.cpp's own stand-in).
bool CB3HelpBarComponent::SetHelp(const CFeHelpText *help, float width, CFeListPos *list, bool b)
{
    CONV_STACK(list);
    CONV_STACK(b);
    SS_NEED();
    g_ssF[11] = width;
    g_ssSink[0] = (int)this + m_layer;
    int x = g_ssSink[1] + 1;
    int y = g_ssSink[1] + 2;
    g_ssClob();
    g_ssSink[2] = x + (int)list + b;
    g_ssSink[3] = y + (int)help->text;
    g_ssClob();
    g_ssSink[4] = x + y + (int)help;
    return true;
}
#else
bool CB3HelpBarComponent::SetHelp(const CFeHelpText *help, float width, CFeListPos *list, bool b)
{
    CONV_STACK(list);
    CONV_STACK(b);
    SS_NEED();
    g_ssF[11] = width;
    g_ssClob();
    g_ssSink[2] = (int)help->text + help->list.pos + b + (int)list + (int)this + m_layer;
    g_ssClob();
    g_ssSink[3] = (int)help + (int)this;
    return true;
}
#endif // SS_CA090_HELPEBX
#endif // SS_CA090

#ifdef SS_FINDVEHICLE
// 0x157720 FindCrashEventIndex: cdecl (CgsID on the stack), caller-pop.
// esc189: the game's search is a leaf that writes nothing: LEAF_CLOBBER, no opaque call.
#include "common/leafclob.h"
int FindCrashEventIndex(CgsID id)
{
    int r = (int)id ^ (int)(id >> 32);
    LEAF_CLOBBER();
    return r;
}
PIN_FUNC(FindCrashEventIndex);
#endif

#ifdef SS_ALLOC
CFeSpriteDef *CFeSpritePool::Alloc(int parent, int layer)
{
    CONV_STACK(parent);
    g_ssSink[18] = layer;
    g_ssSink[19] = (int)m_layers;
    g_ssSink[20] = parent;
    return (CFeSpriteDef *)g_ssSink[21];
}
#endif

#ifdef SS_SETUPRECT
// size=ECX and pivot=EDX through a pinned __fastcall; anchor used twice after the call (ESI).
static CVec4 *volatile g_ssSetupRectAligned;
static void __fastcall SsSinkPair(const CVec2 *a, const CVec2 *b) { g_ssSink[22] = (int)a + (int)b; g_ssClob(); }
PIN_FUNC(SsSinkPair);
void CFeSpriteDef::SetupRect(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, const CVec4 *colour)
{
    // 0x1C18A0 is realign16 (alignscan): a named escaping CVec4 local makes it a 16-class callee.
    CVec4 av;
    av.x = 1.0f;
    g_ssSetupRectAligned = &av;
    CONV_STACK_THIS();
    CONV_STACK(colour);
    SsSinkPair(size, pivot);
    g_ssSink[23] = *(const int *)&anchor->x;
    g_ssClob();
    g_ssSink[24] = *(const int *)&anchor->y + (int)colour + (int)this;
}
#endif

#endif
