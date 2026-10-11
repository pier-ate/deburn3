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

CRaceSetup g_crashSetup2P;              // 0x004D4798
float g_worldTime;                      // 0x0060EA20
float g_engineDuckTime;                 // 0x0040E12C
CRaceObj g_race;                        // 0x004A71A0
// 0x00550C38: a class with virtuals, so raw storage aliased to the extern name (no vtable needed)
extern "C" char g_wStorage550C38[sizeof(C_vt_003AB4C0)];
char g_wStorage550C38[sizeof(C_vt_003AB4C0)];
#pragma comment(linker, "/alternatename:?g_feWidget550C38@@3VC_vt_003AB4C0@@A=_g_wStorage550C38")
extern C_vt_003AB4C0 g_feWidget550C38;
CTextBank *g_textBank;                  // 0x004D532C
CBreakerState g_breakerState;           // 0x00739C60
int g_73B938;                           // 0x0073B938
unsigned short *g_feTextHeap;           // 0x00559278
CRaceState g_raceState;                 // 0x0073A184
CSnapSession *g_session;                // 0x004D5370
void *volatile g_escapeTally[] = { &g_crashSetup2P, &g_worldTime, &g_engineDuckTime, &g_race, &g_feWidget550C38,
                                   &g_textBank, &g_breakerState, &g_73B938, &g_feTextHeap, &g_raceState,
                                   &g_session };

void CSfxPlayer::Func_141F90(float volume, float pitch)
{
    CONV_STACK(volume); CONV_STACK(pitch);
    g_tClob();
    g_tSink[0] = (int)this;
    g_tSink[1] = (int)this + 1;
    g_tSink[2] = (int)volume + (int)pitch;
}
void CSfxPlayer::PlayCashBonus() { g_tClob(); g_tSink[3] = (int)this; g_tSink[4] = (int)this + 1; }
void CSfxPlayer::PlayCount() { g_tClob(); g_tSink[5] = (int)this; g_tSink[6] = (int)this + 1; }
__declspec(noinline) void CSfxPlayer::PlayCBreak() { g_tSink[7] = (int)this; g_tClob(); }
__declspec(noinline) void CSfxPlayer::PlayMulti() { g_tSink[8] = (int)this; g_tClob(); }
__declspec(noinline) void CSfxPlayer::PlayNMulti() { g_tSink[9] = (int)this; g_tClob(); }
__declspec(noinline) void CSfxPlayer::PlaySteal() { g_tSink[10] = (int)this; g_tClob(); }
void CSfxPlayer::PlayMedal(int medal, bool ding)
{
    g_tSink[11] = medal;
    g_tSink[12] = ding;
    g_tClob();
    g_tSink[13] = (int)this;
    g_tSink[14] = (int)this + 1;
}

void FormatMoney(UTF16 *out, int value)
{
    g_tSink[15] = (int)out + value;
    *out = 0;
    g_tClob();
}
void FormatWithText(const UTF16 *const *text, const UTF16 *fmt, UTF16 *dst)
{
    CONV_STACK(dst);
    g_tSink[16] = (int)*text + (int)fmt;
    *dst = 0;
    g_tClob();
}

void C_vt_003AB4C0::Func_CA700(int pos, bool last)
{
    CONV_STACK_THIS(); CONV_STACK(pos); CONV_STACK(last);
    g_tSink[17] = (int)this + pos + last;
    g_tClob();
}
__declspec(noinline) void C_vt_003AB4C0::UpdateBounds() { g_tSink[18] = (int)this; g_tClob(); }
__declspec(noinline) bool CRaceObj::Is390() { g_tSink[19] = (int)this; g_tClob(); return g_tSink[20] != 0; }
