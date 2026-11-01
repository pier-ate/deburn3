// Stand-ins and globals for TallyStartRow 0xB5D80 (src/frontend/widgets/widgets_002.cpp): the sound cues,
// the text formatters, the pause-widget calls and the globals it reads. Conventions from the game's callees:
// Func_141F90 this=ESI ret 8; PlayCashBonus/PlayCount/PlayHBreak this=ESI; PlayCBreak/PlayMulti/PlayNMulti/
// PlaySteal this=EAX; PlayMedal medal=EAX ding=CL this=ESI; FormatMoney out=EAX value=EDX;
// FormatWithText text=EAX fmt=ECX dst on the stack (caller-pop); Func_CA700 this/pos/last on the stack (ret 0xC);
// UpdateBounds this=EAX; Is390 this=EAX.
#include "frontend/fetally.h"
#include "frontend/feicons.h"
#include "common/conv.h"
#include "common/pin.h"
#include "audio/sfxplayer.h"
#include "core/textbank.h"
#include "fx/fxtypes.h"
#include "game/raceobj.h"
#include "game/racers.h"
#include "game/eventrequest.h"
#include "vehicle/netsnapshot.h"
#include "debug/entitymgr.h"
#include "frontend/fetext.h"
#include "frontend/loadscreen.h"
#include "frontend/C_vt_003AB4C0.h"
#include "gamemodes/modec.h"

static void (*volatile g_tClob)();
static volatile int g_tSink[24];

float g_worldTime;                      // 0x0060EA20
float g_engineDuckTime;                 // 0x0040E12C
CB3Game g_game;                        // 0x004A71A0
// 0x00550C38: a class with virtuals, so raw storage aliased to the extern name (no vtable needed)
extern "C" char g_wStorage550C38[sizeof(CB3HelpBarComponent)];
char g_wStorage550C38[sizeof(CB3HelpBarComponent)];
#pragma comment(linker, "/alternatename:?g_feWidget550C38@@3VCB3HelpBarComponent@@A=_g_wStorage550C38")
extern CB3HelpBarComponent g_feWidget550C38;
CTextBank *g_textBank;                  // 0x004D532C
CBreakerState g_breakerState;           // 0x00739C60
int g_73B938;                           // 0x0073B938
unsigned short *g_feTextHeap;           // 0x00559278
CRaceState g_raceState;                 // 0x0073A184
CSnapSession *g_session;                // 0x004D5370
// esc312: re-escaped g_feTextHeap, g_engineDuckTime, g_73B938 (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_escapeTally[] = { &g_game.crashSetup2P, &g_worldTime, &g_game, &g_feWidget550C38,
                                   &g_textBank, &g_breakerState, &g_raceState,
                                   &g_session, &g_feTextHeap, &g_engineDuckTime, &g_73B938 };

// The game's bodies (0x141F90 audio_008, 0x1417E0 / 0x140FE0 C_vt_003AD188, matched): this=ESI, kept across
// Play (esc255 from ddc: a faithful callee body instead of a sink).
void CSfxPlayer::Func_141F90(float volume, float pitch)
{
    if (m_cooldown == 0) {
        if (pitch < 2.0f)
            Play(m_channelA, 0xB9A33E7654300000ui64, volume, pitch, true, 0.15f);
        else
            Play(m_channelA, 0xB9A33E7654300000ui64, volume, pitch, true, 0.0f);
        m_cooldown = 5;
    }
}
void CSfxPlayer::PlayCashBonus()
{
    if (!m_busy) {
        Play(m_channelA, 0x59515DBEAC000000ui64, 1.0f, 1.0f, false, 0.0f);   // CASH
        m_busy = 1;
    }
}
void CSfxPlayer::PlayCount()
{
    if (!m_countBusy) {
        Play(0, 0x5B5CED8476000000ui64, 0.25f, 1.0f, false, 0.0f);   // COUNT
        m_countBusy = 2;
    }
}
__declspec(noinline) void CSfxPlayer::PlayCBreak() { g_tSink[7] = (int)this; g_tClob(); }
__declspec(noinline) void CSfxPlayer::PlayMulti() { g_tSink[8] = (int)this; g_tClob(); }
__declspec(noinline) void CSfxPlayer::PlayNMulti() { g_tSink[9] = (int)this; g_tClob(); }
__declspec(noinline) void CSfxPlayer::PlaySteal() { g_tSink[10] = (int)this; g_tClob(); }
// 0x1412B0 (C_vt_003AD188, matched): medal=EAX, ding=CL, this=ESI.
void CSfxPlayer::PlayMedal(int medal, bool ding)
{
    if (ding) {
        Play(m_channelA, 0x6048D35D03000000ui64, 1.0f, 1.0f, false, 0.0f);   // DING
        return;
    }
    g_engineDuckTime = g_worldTime + 0.25f;
    if (medal == 2)
        Play(m_channelA, 0x940D6B9284900000ui64, 1.0f, 0.94387f, false, 0.0f);   // MEDAL1
    else if (medal == 1)
        Play(m_channelA, 0x940D6B9284900000ui64, 1.0f, 1.0f, false, 0.0f);
    else if (medal == 0)
        Play(m_channelA, 0x940D6B9378B40000ui64, 1.0f, 1.0f, false, 0.0f);     // MEDAL2
    else
        return;
    Play(m_channelA, 0xB9A33E7654300000ui64, 0.7f, 1.0f, true, 0.0f);         // SWOOSH
}

// 0x63F50 FormatMoney: out=EAX, value=EDX (value forwarded to a pinned __fastcall's EDX).
static void __fastcall TallyFast(int a, int b) { g_tSink[21] = a + b; g_tClob(); }
PIN_FUNC(TallyFast);
void FormatMoney(UTF16 *out, int value)
{
    *out = 0;
    g_tSink[15] = value;
    TallyFast(0, value);
    g_tSink[22] = 1;
}
// FormatWithText: text=EAX, fmt=ECX, dst on the stack, caller-pop.
void FormatWithText(const UTF16 *const *text, const UTF16 *fmt, UTF16 *dst)
{
    CONV_STACK(dst);
    g_tSink[16] = (int)text;            // the C_vt_003ABE7C harness's shape: text=EAX, fmt=ECX
    g_tSink[23] = (int)fmt;
    g_tClob();
    g_tSink[23] += (int)dst;
}

// The real 0xCA700 realigns (`and esp,-16`, CVec4 locals): a dead CVec4 gives the stand-in the same class.
void CB3HelpBarComponent::Func_CA700(int pos, bool last)
{
    CONV_STACK_THIS(); CONV_STACK(pos); CONV_STACK(last);
    CONV_ALIGN16_OBJ();
    g_tSink[17] = (int)this + pos + last;
    g_tClob();
}
__declspec(noinline) void CB3HelpBarComponent::UpdateBounds() { g_tSink[18] = (int)this; g_tClob(); }
__declspec(noinline) bool CB3Game::Is390() { g_tSink[19] = (int)this; g_tClob(); return g_tSink[20] != 0; }
