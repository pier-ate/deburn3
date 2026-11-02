// Stand-ins for the callees of 0x9EE60 Slot0 (p505_fe) that the TU's other stand-ins lack.
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "frontend/online/onlinefe.h"
#include "audio/sfxplayer.h"
#include "net/netsession_min.h"
#include "common/conv.h"
#include "common/pin.h"

static void (*volatile g_s0Clob)();
static volatile int g_s0Sink[4];
static volatile int g_s0Dyn = 1;

// Never-stored globals the game reads (dynamic initialisers so LTCG cannot fold them).
float g_audio4AE1FC = (float)g_s0Dyn / 60.0f;       // 0x4AE1FC
int g_fe_463B70 = g_s0Dyn;                          // 0x463B70
int g_fe_463B74 = g_s0Dyn + 1;                      // 0x463B74
bool g_fe_57BD1C = g_s0Dyn != 0;                    // 0x57BD1C

// 0x1BD870 CLobbyClient::UnlockGame: this=ESI (kept), calls out.
int CLobbyClient::UnlockGame() { g_s0Clob(); g_s0Sink[0] = m_error; g_s0Sink[1] = m_busy; return 1; }
// 0x1BB920 CLobbyClient::StartGame (slot 25): this=ECX, calls out.
struct S0Pinned { void Touch(); };
void S0Pinned::Touch() { g_s0Clob(); }
typedef void (S0Pinned::*PFN_S0Touch)();
PFN_S0Touch volatile g_s0PinTouch = &S0Pinned::Touch;
void CLobbyClient::StartGame() { ((S0Pinned *)this)->Touch(); g_s0Sink[2] = 5; }
// 0x1BC480 CLobbyClient::CreateGame (slot 43): this=ECX, params on the stack, ret 4.
static const void *volatile g_s0CreateEsc;
int CLobbyClient::CreateGame(const SLobbyCreateParams *params)
{
    CONV_STACK(params);
    ((S0Pinned *)this)->Touch();
    g_s0CreateEsc = params;
    return 1;
}
typedef void (CLobbyClient::*PFN_S0Start)();
typedef int (CLobbyClient::*PFN_S0Create)(const SLobbyCreateParams *);
PIN_METHOD(CLobbyClient, StartGame, PFN_S0Start);
PIN_METHOD(CLobbyClient, CreateGame, PFN_S0Create);
// esc359: a live static CLobbyClient (esc357's ECX lever) does not link here: 49 of its virtuals have no
// stand-in in this TU (LNK1120). Left as it was.
// esc364: not needed. With all 53 virtuals defined and a live static instance (it links), the TU scores
// identically (2810): the S0Pinned::Touch forward already gives both call sites in 0x9EE60 `mov ecx,
// 0x57BCFC` (they match); standinaudit's regs[-] only means the body never reads ECX itself.
// 0x1416D0 / 0x141610: this=EAX, calls out.
void CSfxPlayer::PlayGameStart() { g_s0Sink[2] = (int)this; g_s0Clob(); }
void CSfxPlayer::PlayGameShut() { g_s0Sink[3] = (int)this + 1; g_s0Clob(); }

// 0x63A80 FeStartScreenForward: fade=EAX, result=ECX, flag=DL; calls out (as screens_019.kb.cpp).
void FeStartScreenForward(CFeFade *fade, int result, bool flag)
{
    g_s0Sink[0] = (int)fade;
    g_s0Sink[1] = result;
    g_s0Sink[2] = flag;
    g_s0Clob();
}

// 0xFEEA0 FewerThanHalfFlagged (ctx=ECX, id=EDX): the real body, with its lobby query stood in.
#include "../../../src/net/net_016.cpp"
static void (*volatile g_s0Fp)();
static volatile int g_s0LobbySink;
void CLobbyClient::QueryPlayers(int a, int id, int b, int max, PlayerCallback cb, void *ctx)
{
    g_s0Fp();
    g_s0LobbySink = cb(ctx, a, id, b, max, 0);
}
typedef void (CLobbyClient::*PFN_S0Query)(int, int, int, int, CLobbyClient::PlayerCallback, void *);
PIN_METHOD(CLobbyClient, QueryPlayers, PFN_S0Query);
