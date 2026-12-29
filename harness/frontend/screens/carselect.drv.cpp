// Harness driver for src/frontend/screens/carselect.cpp.
#define SS_R7B
#define SS_GLOBALS
#define SS_OWN_WIDGETMGR_STORAGE        // esc527: g_carousel 0x5560F0 IS g_widgetMgr 0x54FF30 + 0x61C0 (below)
#define SS_SETTEXT
#define SS_D4700
#define SS_PLAY
#include "core/inobject.h"
#include "screen_standins.h"
#include "common/pin.h"                // ASM_OPAQUE (esc41, R6d)
#include "frontend/carousel.h"
#include "core/textbank.h"
#include "cg1/wstring.h"
#include "frontend/carpictures.h"
#include "frontend/helpbar.h"
#include "camera/cartables.h"
#include "frontend/carview.h"
#include "audio/sfxplayer.h"

void FormatOneString(UTF16 *dst, const UTF16 *fmt, const UTF16 *const *arg);
void __fastcall FeSetScreenHeader(int mode, CgsID id);

#define g_gameMode IN_OBJECT(g_eventRequest, 0x4, int *)  // 0x00463AF4
#define g_twoPlayerMode IN_OBJECT(g_eventRequest, 0xc, int *)  // 0x00463AFC
extern class CEventRequest g_eventRequest;  // 0x00463AF0
#define g_fe_463C63 IN_OBJECT(g_eventRequest, 0x173, unsigned char *)  // 0x00463C63
#define g_playerNames IN_OBJECT(g_game, 0x28934, UTF16 (*)[2][18])  // 0x004CFAD4
// m18w: 0x463B20 is g_eventRequest.m_30, no global of its own (the game takes the request's address)
CEventRequest g_eventRequest;
// esc312: re-escaped g_frontEndShared.m_strings.m_next, g_fe_463C63, g_twoPlayerMode, g_gameMode (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_escapeHeader[] = { g_playerNames, &g_frontEndShared.m_strings.m_next, &g_fe_463C63, &g_twoPlayerMode, &g_gameMode, &g_eventRequest };
// esc342: the screen state sits in the front-end object 0x557880 whose address the game takes
// (escapeaudit ADDR-TAKEN); escaped per driver, not in screen_standins.h (trades between TUs).
void *volatile g_esc342Fe[] = { &g_frontEndShared.m_screen, &g_frontEndShared.m_startFlag, &g_frontEndShared.m_timer, &g_frontEndShared.m_phase };

// 0xBCEF0 FeVehicleClassTextId: page=EAX, cdecl. esc189: the matched leaf body (src/frontend/widgets/carousel.cpp)
// + LEAF_CLOBBER (it was an opaque g_ssClob call).
#include "common/leafclob.h"
int FeVehicleClassTextId(int page)
{
    int id;
    switch (page) {
    case 0: id = 0xBDA; break;
    case 1: id = 0xBDB; break;
    case 2: id = 0xBDC; break;
    case 3: id = 0xBDD; break;
    case 4: id = 0xBDE; break;
    case 6: id = 0xBDF; break;
    default: id = 0xBE0; break;
    }
    LEAF_CLOBBER();
    return id;
}

// esc527: the game's g_carousel (0x5560F0) is the same object as g_widgetMgr.m_w61C0 (0x54FF30 + 0x61C0):
// Slot0 0x71AF0 passes 0x5560F0 both as SlotCar's this and as the carousel's. Lay the storage out so
// the harness sees one address too (grouped sections concatenate in $-suffix order).
// (b6x) g_carousel is a place in g_widgetMgr now (core/inobject.h): one plain block is enough.
extern "C" __declspec(align(16)) char g_widgetMgrStorage[0x7640] = { 1 };
typedef char esc527_lobby_fits[sizeof(CB3CarouselComponent) <= 0x7640 - 0x61C0 ? 1 : -1];
const int g_carEarnedTextIds[NUM_CARS] = { 11, 12, 13 };
void *volatile g_720B0Escape[] = { &g_carousel, &g_textBank, &g_widgetMgr };

// 0xBEA70: this=ECX, slot=EAX, returns EDX:EAX.
unsigned __int64 CB3CarouselComponent::SlotCar(int slot)
{
    g_ssSink[0] = slot;
    g_ssSink[5] <<= (int)this;
    g_ssClob();
    return ((unsigned __int64)g_ssSink[1] << 32) | (unsigned)g_ssSink[6];
}
// 0x158A60: cdecl, CgsID on the stack.
int FindCarIndex(CgsID id) { g_ssSink[2] = (int)id + (int)(id >> 32); g_ssClob(); return g_ssSink[3]; }
// 0xBEAE0 IsUnlocked (this=EAX, index=EDX): a leaf.
// esc357: the game leaf's shape (state tests through this with ECX as the temporary, then index*3) for
// index=EDX (the old body took ECX); CanPageForward likewise for this=EAX (was ECX).
unsigned char CB3CarouselComponent::IsUnlocked(int index)
{
    int *p = (int *)this;
    if (p[0x234 / 4] == 4) {
        int s = p[0x238 / 4];
        if (s == 3 || s == 4)
            return ((unsigned char *)this)[index * 12 + 0x103];
    }
    return ((unsigned char *)this)[index * 12 + 0x13];
}
// 0xBDF10 CanPageForward (this=EAX): a leaf.
bool CB3CarouselComponent::CanPageForward()
{
    int *p = (int *)this;
    if (p[0x25C / 4] != 9 || p[0x238 / 4] != 0)
        return false;
    return ((char *)this)[0x265] != 0 || p[0x244 / 4] > 0;
}
// 0xBDF90.
bool CarouselCarHasColours() { ASM_OPAQUE(); return g_ssSink[30] > 1; }
// 0xCAD90 Release (virtual slot 1, called directly): this=ECX.
void CB3HelpBarComponent::Release() { g_ssSink[24] = (int)this; g_ssClob(); }
// esc357: game this=ECX (virtual, called directly); a live instance emits the vtable (ours was EAX).
static CB3HelpBarComponent g_ssHelpBarLive;
void *volatile g_ssHelpBarLiveP = &g_ssHelpBarLive;
void CB3HelpBarComponent::UpdateFrame(int arg) { g_ssSink[4] = arg; }
// 0xC9F50: this=ECX.
bool CB3HelpBarComponent::Prepare() { g_ssSink[10] <<= (int)this; g_ssClob(); return true; }
// 0xC9F10: this on the stack, text=EAX, b=CL, width=XMM0, ret 4.
void CB3HelpBarComponent::SetHelpOne(const unsigned short *text, bool b, float width)
{
    CONV_STACK_THIS();
    g_ssSink[25] = (int)text;
    g_ssSink[26] = b;
    g_ssF[5] = width;
    g_ssClob();
}

// Slot0 (0x71AF0) callees.
static void __fastcall S0MenuSink(int a, int b) { g_ssSink[12] = a + b; g_ssClob(); }
PIN_FUNC(S0MenuSink);
// 0x17750 ActivePadsConnected: this=EDX, a leaf.
bool CInput::ActivePadsConnected() { S0MenuSink(6, (int)this); return g_ssSink[14] != 0; }
// 0x17790 MenuAccept: this=ESI (kept), player=AL.
bool CInput::MenuAccept(char player)
{
    if (player < 0)
        g_ssSink[2] = 1;
    g_ssClob();
    acceptPad = padOfPlayer[0];
    return pads[1].index != 0;
}
// 0x17810.. this=EDX, player=AL.
bool CInput::MenuBack(char player) { g_ssSink[16] = player; S0MenuSink(1, (int)this); return g_ssSink[17] != 0; }
bool CInput::MenuUp(char player) { g_ssSink[16] = player; S0MenuSink(2, (int)this); return g_ssSink[18] != 0; }
bool CInput::MenuDown(char player) { g_ssSink[16] = player; S0MenuSink(3, (int)this); return g_ssSink[19] != 0; }
bool CInput::MenuLeft(char player) { g_ssSink[16] = player; S0MenuSink(0, (int)this); return g_ssSink[21] != 0; }
bool CInput::MenuRight(char player) { g_ssSink[16] = player; S0MenuSink(4, (int)this); return g_ssSink[22] != 0; }
bool CInput::MenuPressedX(char player) { g_ssSink[16] = player; S0MenuSink(5, (int)this); return g_ssSink[20] != 0; }
// 0xBDED0.. (this=EAX): leaves.
bool CB3CarouselComponent::CanStepBack() { g_ssSink[22] = (int)this; g_ssClob(); return g_ssSink[23] != 0; }
bool CB3CarouselComponent::CanStepForward() { g_ssSink[24] = (int)this; g_ssClob(); return g_ssSink[25] != 0; }
bool CB3CarouselComponent::CanPageBack() { g_ssSink[26] = (int)this; g_ssClob(); return g_ssSink[27] != 0; }
void CB3CarouselComponent::BeginStepBack() { g_ssSink[1] = (int)this; g_ssClob(); }
void CB3CarouselComponent::BeginStepForward() { g_ssSink[3] = (int)this; g_ssClob(); }
void CB3CarouselComponent::BeginPageBack() { ALIGN_NEED(); g_ssSink[6] = (int)this; g_ssClob(); }
void CB3CarouselComponent::BeginPageForward() { ALIGN_NEED(); g_ssSink[7] = (int)this; g_ssClob(); }
// 0xBEB10 SlotColour: this=ECX, slot=EAX.
// esc189: kept opaque. The matched leaf body + LEAF_CLOBBER took this=ESI, slot=EDX here (game ECX/EAX):
// 0x717B0 459->469, 0x71AF0 90->111.
int CB3CarouselComponent::SlotColour(int slot) { ALIGN_NEED(); g_ssSink[8] = slot; g_ssSink[9] <<= (int)this; g_ssClob(); return g_ssSink[28]; }
// 0xBE140 NextColour: this=ECX.
void CB3CarouselComponent::NextColour() { ALIGN_NEED(); g_ssSink[29] <<= (int)this; g_ssClob(); }
// 0xBCA70 FeVehicleIndexInClass: cdecl, three stack dwords.
// esc366 tried: CONV_STACK(id/onlyEnabled) + both id halves read: SAME (stack +4,+8,+c; ours has onlyEnabled in
// EAX), but 0x717B0 435 -> 440, 0x71AF0 46 -> 44 (total +3): reverted
// esc527: the real body is in carselect.feidx.cpp (esc510).
// 0xC0060 SetCarColour: this=EAX, v on the stack, ret 4.
void CB3CarViewComponent::SetCarColour(int v) { CONV_STACK(v); g_ssSink[10] = (int)this; g_ssClob(); g_ssSink[11] = v; }
// 0xC0020 SetSelection: this=EAX, three stack args, ret 0xC.
void CB3CarViewComponent::SetSelection(CgsID id, int c) { CONV_STACK(id); CONV_STACK(c); ALIGN_NEED(); g_ssSink[15] = (int)this; g_ssClob(); g_ssSink[0] = (int)id + c; }
// 0x141400 (this=EAX), 0x142450 (this=ESI).
void CSfxPlayer::PlayVertical() { m_inGame = false; g_ssClob(); }
void CSfxPlayer::PlayPaint() { char *p = (char *)this; g_ssClob(); g_ssSink[4] = p[1]; g_ssClob(); g_ssSink[5] = p[2]; }

// 0xC1530 / 0xBF860: this=ECX.
__declspec(noinline) void CB3CarViewComponent::Release() { g_ssSink[25] <<= (int)this; g_ssClob(); }
__declspec(noinline) void CB3CarStatsComponent::Release() { g_ssSink[26] <<= (int)this; g_ssClob(); }
CB3CarSelectPage g_slot0Screen;            // keeps the vtable (and Update) alive
CB3CarSelectPage *volatile g_pScreen = &g_slot0Screen;
extern "C" __declspec(dllexport) void HarnessEntry(const UTF16 *const *arg, const UTF16 *fmt, UTF16 *dst, int mode, CgsID id)
{
    FeSetScreenHeader(mode, id);
    g_pScreen->RefreshPrompts();
    g_pScreen->Update();
    g_pScreen->Release();
}

// 0x717B0 OpenCarShow (stdcall, called from the flow code like flow/gamelobby's call sites); its callees are
// left unresolved (/FORCE:UNRESOLVED): only the function itself is compared.
#include "frontend/flowscreens.h"
// (f42o) the music mode 0x411BE4 is g_soundMgr.m_musicMode (+0x68D4); raw storage (the class has virtuals)
extern "C" char g_soundMgrStorage[0x6B68];                  // 0x40B310
char g_soundMgrStorage[0x6B68];
#pragma comment(linker, "/alternatename:?g_soundMgr@@3VCSoundMgr@@A=_g_soundMgrStorage")
int GetVehicleClass(CgsID id) { g_ssSink[40] = (int)id + (int)(id >> 32); g_ssClob(); return g_ssSink[41]; }   // w49t: both halves (stack +4,+8)
// 0xD3AF0: this=EDI (w49t: a second value live across the call takes ESI, so this lands in EDI; filmmenu.drv.cpp form).
bool CB3PromptBarComponent::Refresh()
{
    int keep = g_ssSink[50];
    g_ssSink[42] = (int)this;
    g_ssClob();
    g_ssSink[51] = (int)m_upperPanel + keep;
    g_ssSink[50] = keep;
    return true;
}
// 0xBFCB0: this=EBX, a=AL, b=CL, caller-pop. esc366 tried the moviegains EBX recipe (esc328): this stayed on the
// stack (ret 4) and 0x717B0 unchanged (435): reverted; the caller's EBX holds its own object here
// w49t: moviegains.drv.cpp's recipe (esc328): two locals live across the calls take ESI/EDI, so `this` (used after
// every call, never written) arrives in EBX like the game.
bool CB3CarViewComponent::Prepare(bool a, char b)
{
    g_ssSink[53] = a;
    g_ssSink[54] = b;
    g_ssClob();
    int x = g_ssSink[55];
    int y = g_ssSink[56];
    g_ssClob();
    g_ssSink[43] = (int)this + x;
    g_ssClob();
    g_ssSink[57] = x * y;
    g_ssClob();
    g_ssSink[58] = x - y + (int)this;
    g_ssSink[59] = x ^ y;
    g_ssClob();
    g_ssSink[60] = x | y;
    return true;
}
// esc357 tried: the game's 0xBD5E0 convention (a=EAX, this=ESI, b..g on the stack, ret 0x18; CONV_STACK b..g,
// this read before and after the call): 0x717B0 441 -> 453 (with Open fixed), reverted. Ours: EAX/ECX/EDX + 5.
void CB3CarouselComponent::PrepareCarSelect(int a, int b, int c, int d, bool e, bool f, int g)
{
    CONV_STACK(b); CONV_STACK(c); CONV_STACK(d); CONV_STACK(e); CONV_STACK(f); CONV_STACK(g);
    ALIGN_NEED();
    m_state = 0;
    g_ssSink[44] = a;
    g_ssClob();
    m_kind = b + c + d + g;          // this live across the call: this=ESI
}
// esc355: 0xB9D10 / 0xBA1C0 this=ESI, the float on the stack, ret 4 (declarations right; the bodies made it
// this=EAX + XMM0): CB3LoadingScreenPage's form.
void CB3BackgroundComponent::FadeTo(float f) { CONV_STACK(f); ALIGN_NEED(); g_ssClob(); m_fade = f; m_fadeTime = f; }
void CB3BackgroundComponent::FadePatternTo(float f) { CONV_STACK(f); ALIGN_NEED(); g_ssClob(); m_fadeTime = f; g_ssSink[46] = (int)this; }
// esc357: 0xBEC10 this=ESI (stores at entry, used after the call), b on the stack, ret 4 (ours was EAX/ECX).
bool CB3CarStatsComponent::Open(bool b)
{
    CONV_STACK(b);
    ((char *)this)[0xA] = 1;
    ((char *)this)[0xB] = 0;
    g_ssClob();
    g_ssSink[47] = (int)this + b;
    return true;
}
void CFrontEndShared::Reset() { g_ssSink[48] = (int)this; g_ssClob(); }
extern "C" __declspec(dllexport) void HarnessEntryOpen(CB3CarSelectPage *s, int shade, CgsID owner, bool a, bool b, bool c,
                                                       CgsID car, int colour)
{
    OpenCarShow(s, shade, owner, a, b, c, car, colour);
}
