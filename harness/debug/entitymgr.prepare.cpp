// Stand-ins and globals for CB3World::Prepare (EntityMgr_LoadStep 0x1AA100), batch p485_mix.
// Each callee is shaped to the registers the original call sites load (0x1AA131..0x1AA695).
#include "core/inobject.h"
#include "debug/entitymgr.h"
#include "world/worldenv.h"
#include "world/trafficnet.h"
#include "world/worldstream.h"
#include "world/environment.h"
#include "world/trackbloom.h"
#include "hud/hudwidget.h"
#include "audio/audiogame.h"
#include "vehicle/raceresults.h"
#include "cg1/raceclock.h"
#include "cg1/unicode.h"
#include "common/conv.h"
#include "common/pin.h"
#include "core/textbank.h"

static void (*volatile g_pvFp)();
static volatile int g_pv1, g_pv2, g_pv3, g_pv4, g_pv5, g_pv6, g_pv7, g_pv8, g_pv9, g_pv10, g_pv11;

// ---- data ----
bool  g_feFlag_55927C;                  // 0x0055927C
#define g_mode4D4290 IN_OBJECT(g_game, 0x2d0f0, char (*)[0x20])  // 0x004D4290
#define g_name57C398 IN_OBJECT(g_netSession, 0x9a18, char (*)[0x40])  // 0x0057C398
char  g_name3B1268[0x10];               // 0x003B1268
#define g_racerNames4CFAD4 IN_OBJECT(g_game, 0x28934, short (*)[6 * 0x12])  // 0x004CFAD4
#define g_raceMode4D5370 IN_OBJECT(g_game, 0x2e1d0, void **)  // 0x004D5370
// esc329: re-escaped g_feFlag_55927C (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile harness_escape_prep[] = { g_mode4D4290, g_name57C398, g_name3B1268, &g_textBank,
                                         g_racerNames4CFAD4, &g_raceMode4D5370, &g_feFlag_55927C };

struct SCrashTableInit;
struct SStreamCopy;
struct CTrafficWorldView;
struct CVehicleBank;
struct CB3EffectsManager;

// 0x1B5A80: this=ECX, returns true.
bool CRaceClock::Init() { g_pv1 <<= (int)this; return true; }

// 0x18B250: this=EDI (a local with more uses takes ESI).
bool CB3GameData::Prepare()
{
    int a = g_pv2;
    g_pvFp();
    g_pv3 = a; g_pv3 = (int)this;
    g_pvFp();
    g_pv3 = a + 1; g_pv3 = a + 2;
    g_pv2 = (int)this;
    return g_pv3 != 0;
}

// 0x13EA20: this pushed, ret 4.
bool CAudioGame::Func_13EA20() { CONV_STACK_THIS(); g_pv4 = (int)this; g_pvFp(); return g_pv4 != 0; }

// 0x18E820: this=ESI.
bool CRaceResults::Init() { g_pvFp(); g_pv5 = (int)this; g_pvFp(); g_pv6 = (int)this; return true; }

// 0x1888F0: this=EBX.
static int g_pvArr2[8], g_pvArr3[8], g_pvArr4[8];
bool CEnvironment::LoadStep()   // esc77: recipe 5 (this=EBX)
{
    g_pvFp();
    g_pv7 = (int)this;
    int *p = g_pvArr2;
    for (int n = g_pv2; n; n--, p++) { g_pvFp(); *p = n; }
    g_pv7 += (int)this;
    g_pv2 = (int)this;
    return g_pv7 != 0;
}

// 0x19AE10: bloom pushed, ret 4.
bool __stdcall UpdateTrackBloom(CTrackBloom *bloom) { CONV_STACK(bloom); g_pv8 = (int)bloom; g_pvFp(); return g_pv8 != 0; }
PIN_FUNC(UpdateTrackBloom);

// 0x10C5F0: table pushed, ret 4.
bool __stdcall Func_10C5F0(SCrashTableInit *table) { CONV_STACK(table); g_pv9 = (int)table; g_pvFp(); return g_pv9 != 0; }
PIN_FUNC(Func_10C5F0);

// 0x1A13F0: traffic=EAX.
__declspec(noinline) bool CB3TrafficSystem::UpdateLoad() { g_pv10 = (int)this; g_pvFp(); return g_pv10 != 0; }

// 0x167220: no arguments.
__declspec(noinline) bool EntityMgr_LoadRaceFlow() { g_pvFp(); return g_pv10 != 0; }

// 0x19D870: this=EBX, track (64-bit) pushed, ret 8.
bool CStreamPool::Open(CgsID track)   // esc77: recipe 5 (this=EBX)
{
    CONV_STACK(track);
    g_pvFp();
    g_pv11 = (int)this;
    int *p = g_pvArr3;
    for (int n = g_pv10; n; n--, p++) { g_pvFp(); *p = n; }
    g_pv11 += (int)this;
    g_pv10 = (int)this;
    return g_pv11 != (int)track;
}

// 0x19C740: this, flag and owner all pushed, ret 0xC.
bool CWorldStream::Start(bool flag, int owner)
{
    CONV_STACK_THIS();
    CONV_STACK(flag);
    CONV_STACK(owner);
    g_pv1 = (int)this + flag + owner;
    g_pvFp();
    return g_pv1 != 0;
}

// 0x18CBC0: self=EAX.
__declspec(noinline) bool Func_18CBC0(SStreamCopy *self) { g_pv2 = (int)self; g_pvFp(); return g_pv2 != 0; }

// 0x110420: bank=EBX.
__declspec(noinline) bool ResetEntityTable(CVehicleBank *bank)   // esc77: recipe 5 (bank=EBX); returns true (esc319: mov al,1)
{
    g_pvFp();
    g_pv3 = (int)bank;
    int *p = g_pvArr4;
    for (int n = g_pv5; n; n--, p++) { g_pvFp(); *p = n; }
    g_pv3 += (int)bank;
    g_pv5 = (int)bank;
    return true;
}

// 0x52AB0: this=EBX.
// esc77: RULES stand-in recipe 5 (EBX): the loop's two locals live across g_pvFp take ESI/EDI.
static int g_pvArr[8];
bool CB3HUDManager::Setup()
{
    g_pvFp();
    g_pv4 = (int)this;
    int *p = g_pvArr;
    for (int n = g_pv1; n; n--, p++) { g_pvFp(); *p = n; }
    g_pv4 += (int)this;
    g_pv6 = (int)this;
    return g_pv4 != 0;
}

// 0x1A28B0: three pushed, ret 0xC.
void __stdcall UpdateTrafficSections(CTrafficWorldView *world, int a, int b)
{
    CONV_STACK(world); CONV_STACK(a); CONV_STACK(b);
    g_pv5 = (int)world + a + b;
    g_pvFp();
}
PIN_FUNC(UpdateTrafficSections);

// 0x17EE00: fx pushed, ret 4.
bool __stdcall FxInit17EE00(CB3EffectsManager *fx) { CONV_STACK(fx); g_pv6 = (int)fx; g_pvFp(); return g_pv6 != 0; }
PIN_FUNC(FxInit17EE00);

// 0x1674B0: flow=ESI.
__declspec(noinline) bool EntityMgr_ResetPlayerFlow(void *flow) { g_pvFp(); g_pv7 = (int)flow; g_pvFp(); g_pv8 = (int)flow; return true; }

// 0x1AB1A0 EntityMgr_ComputeBounds is real source now (p554).

// 0x1B2C60: dst=EAX, src=EDX (2nd argument of a pinned __fastcall sink), size on the stack.
static void *volatile g_prUtfEscape;
static void __fastcall PrUtf8Sink(int a, const char *src) { g_pv10 = *src + a; }
PIN_FUNC(PrUtf8Sink);
void Utf8ToUnicode(const char *src, UTF16 *dst, int size)
{
    CONV_STACK(size);
    g_prUtfEscape = dst;
    PrUtf8Sink(1, src);
    g_pvFp();
    g_pv10 = size;
}
