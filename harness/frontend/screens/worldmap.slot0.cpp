// Stand-ins for the callees of CB3CrashNavPage::Update (0x74C60) beyond screen_standins.h and
// .callees.cpp, shaped to the call sites in the original (esc251: ported from decompdecomp's live
// harness, where Slot0 scores 11).
#include "frontend/widgetmgr.h"
#include "frontend/menuflow.h"
#include "app/feloader.h"
#include "audio/sfxplayer.h"
#include "audio/soundmgr.h"
#include "game/input.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/align.h"

static void (*volatile g_s0Clob)();
static void (*volatile g_s0Clob2)();
static volatile int g_s0Sink[48];

// (f42o) the music mode 0x411BE4 / flag 0x411C15 are g_soundMgr.m_musicMode / m_6905 (+0x68D4 / +0x6905)
extern "C" char g_soundMgrStorage[0x6B68];                  // 0x40B310 (has virtuals: raw storage)
char g_soundMgrStorage[0x6B68];
#pragma comment(linker, "/alternatename:?g_soundMgr@@3VCSoundMgr@@A=_g_soundMgrStorage")
extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCB3MenuFlowFSM@@A=_g_menuFlowStorage")
extern "C" char g_frontEndStorage[0x400];
char g_frontEndStorage[0x400];
#pragma comment(linker, "/alternatename:?g_frontEnd@@3UCB3FrontEnd@@A=_g_frontEndStorage")
// esc329: re-escaped g_fe_411C15 (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
// esc326: g_fe_411BE4 is g_soundMgr+0x68D4, a field of an object the game passes by address (esc310 rule): escaped
// again (the game stores m_0C before loading it: 19 -> ?).
// (f42o) the object itself escapes, under its own name (the alias target alone does not count for LTCG)
void *volatile g_s0Escape[] = { &g_soundMgr };

// 0x17790 CInput::MenuAccept: this=ESI (kept), player=AL; calls out, returns AL.
bool CInput::MenuAccept(char player)
{
    g_s0Sink[0] = player;
    g_s0Clob();
    acceptPad = (char)g_s0Sink[1];
    g_s0Sink[2] = (int)this + (int)pads[1].index;
    return g_s0Sink[3] != 0;
}
// 0x17810.. MenuBack/Up/Down/Left/Right/Pressed10: this=EDX, player=AL, returns AL.
static void __fastcall S0MenuSink(int a, int b) { g_s0Sink[4] = a + b; g_s0Clob2(); }
PIN_FUNC(S0MenuSink);
bool CInput::MenuBack(char player) { g_s0Sink[5] = player; S0MenuSink(6, (int)this); return g_s0Sink[6] != 0; }
bool CInput::MenuUp(char player) { g_s0Sink[5] = player; S0MenuSink(2, (int)this); return g_s0Sink[7] != 0; }
bool CInput::MenuDown(char player) { g_s0Sink[5] = player; S0MenuSink(3, (int)this); return g_s0Sink[8] != 0; }
bool CInput::MenuLeft(char player) { g_s0Sink[5] = player; S0MenuSink(0, (int)this); return g_s0Sink[9] != 0; }
bool CInput::MenuRight(char player) { g_s0Sink[5] = player; S0MenuSink(1, (int)this); return g_s0Sink[10] != 0; }
bool CInput::MenuPressedY(char player) { g_s0Sink[5] = player; S0MenuSink(4, (int)this); return g_s0Sink[11] != 0; }

// CSfxPlayer sounds (this=EAX), each calls out (Play).
void CSfxPlayer::PlaySelect() { g_s0Sink[12] = m_inGame; g_s0Clob(); }
void CSfxPlayer::PlayBack() { g_s0Sink[13] = m_selectStarted; g_s0Clob(); }
void CSfxPlayer::PlayGTurn() { g_s0Sink[14] = (int)this; g_s0Clob(); }
void CSfxPlayer::PlayRoadshow() { g_s0Sink[15] = (int)this + 1; g_s0Clob(); }
void CSfxPlayer::PlayIconHilite() { g_s0Sink[16] = m_busy; g_s0Clob(); }
void CSfxPlayer::PlayGSweep() { g_s0Sink[17] = (int)this + 2; g_s0Clob(); }

// 0xD5DA0 CB3PromptsComponent::SetPrompts (this=ESI, three stack args, ret 0xC).
void CB3PromptsComponent::SetPrompts(unsigned __int64 ab, int c)
{
    int a = (int)ab, b = (int)(ab >> 32);
    CONV_STACK(ab);
    CONV_STACK(c);
    g_s0Sink[18] = a + b + c;
    g_s0Clob();
    g_s0Sink[19] = ((volatile int *)this)[1];
    g_s0Sink[20] = ((volatile int *)this)[2];
}

// 0xB9xxx CB3BackgroundComponent::Close: this=EAX. Start: this=ESI, mode on the stack (ret 4).
// LayPattern: this=ESI.
void CB3BackgroundComponent::Close() { g_s0Sink[21] = m_layer; g_s0Clob(); }
void CB3BackgroundComponent::Start(int mode)
{
    CONV_STACK(mode);
    ALIGN_NEED();
    g_s0Clob();
    g_s0Sink[22] = (int)this;
    g_s0Sink[23] = mode;
    g_s0Sink[24] = (int)this;
}
void CB3BackgroundComponent::LayPattern() { ALIGN_NEED(); g_s0Clob(); g_s0Sink[25] = (int)this; g_s0Sink[26] = (int)this; }

// 0x154A0 CB3FrontEnd::CloseMovie: this=EDI. 0x152E0 StopMovieSound: this on the stack (ret 4).
// esc77 (as flow/awards's stand-in): a later-created callee-saved local takes ESI, so `this` keeps EDI.
void CB3FrontEnd::CloseMovie()
{
    int v = g_s0Sink[44];
    g_s0Clob();
    g_s0Sink[27] = (int)this;
    g_s0Sink[44] = v;
    g_s0Clob();
    g_s0Sink[28] = (int)this;
    g_s0Sink[45] = v;
}
void CB3FrontEnd::StopMovieSound() { CONV_STACK_THIS(); g_s0Sink[29] = (int)this; g_s0Clob(); }

// CB3SatNavComponent (this=EAX): 0xE0CA0, MovePrev/MoveNext.
void CB3SatNavComponent::OpenLocation() { g_s0Sink[30] = (int)this + 3; g_s0Clob(); }
bool CB3SatNavComponent::MovePrev() { g_s0Sink[31] = (int)this + 4; g_s0Clob(); return g_s0Sink[32] != 0; }
bool CB3SatNavComponent::MoveNext() { g_s0Sink[33] = (int)this + 5; g_s0Clob(); return g_s0Sink[34] != 0; }

// 0xD9xxx PrevEntry / NextEntry / LeaveLocation: this on the stack.
bool CB3SatNavComponent::PrevEntry() { CONV_STACK_THIS(); g_s0Sink[38] = (int)this + 6; g_s0Clob(); return g_s0Sink[39] != 0; }
bool CB3SatNavComponent::NextEntry() { CONV_STACK_THIS(); g_s0Sink[40] = (int)this + 7; g_s0Clob(); return g_s0Sink[41] != 0; }
// 0xE0E80 (this on the stack, ret 4; holds a CVec2, so the caller keeps esp aligned for it).
void CB3SatNavComponent::LeaveLocation() { CONV_STACK_THIS(); ALIGN_NEED(); g_s0Sink[36] = (int)this + 8; g_s0Clob(); }
// 0xC7C20 CB3GlobeComponent::TurnTo (__fastcall: this=ECX, target=EDX).
void __fastcall CB3GlobeComponent::TurnTo(int target) { g_s0Sink[42] = target + (int)this; g_s0Clob(); }
typedef void (__fastcall CB3GlobeComponent::*PFN_S0C7C20)(int);
PIN_METHOD(CB3GlobeComponent, TurnTo, PFN_S0C7C20);  // other units call it too: keeps ECX/EDX

// 0xF1FC0 CB3VSelectComponent::StartSlide: this=ESI (kept), a=AL, b=CL; with a clear, redraws
// every item (calls out in a loop).
// `this` is used more than the counter after the call, so it takes ESI and the counter EDI (the
// game saves only EDI).
void CB3VSelectComponent::StartSlide(bool a, bool b)
{
    char *p = (char *)this;
    p[0xD2] = a;
    p[0xD3] = b;
    if (!a) {
        for (int i = 0; i < *(int *)(p + 0xC); i++) {
            g_s0Sink[43] = i;
            g_s0Clob();
            g_s0Sink[46] = (int)p;
            p[0xD1] = (char)g_s0Sink[47];
        }
    }
}

// esc326: the three widget Release functions Slot0 calls directly (slot 1, this=ECX, caller-pop) had no
// definition, so /FORCE resolved all of them to one address and the diff charged 4 for the inconsistent map.
// Distinct call-out bodies (the game's are large: 0xF1DB0 0x1DF, 0xC7AF0 0x12A, 0xD9860 0x848 bytes).
static volatile int g_relSink[4];
void CB3VSelectComponent::Release() { g_relSink[0] = (int)this; g_s0Clob(); }     // 0xF1DB0
void CB3GlobeComponent::Release() { g_relSink[1] = (int)this; g_s0Clob2(); }      // 0xC7AF0
void CB3SatNavComponent::Release() { g_relSink[2] = (int)this; g_s0Clob(); g_relSink[3] = 0; }   // 0xD9860
// They are virtual (slot 1): a member pointer to them is a vcall thunk and pins nothing, so emit the three
// vtables (a static instance each) to keep this in ECX, as the game's vtable entries do.
static CB3VSelectComponent s_vtVSelect;
static CB3GlobeComponent s_vtGlobe;
static CB3SatNavComponent s_vtSatNav;
