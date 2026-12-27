// Harness driver for src/frontend/flow/rankings.cpp.
#include "frontend/onlineflowscreens.h"
#include "common/conv.h"
#include "w4a_align.h"
#include "net/netsession_min.h"

extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCB3MenuFlowFSM@@A=_g_menuFlowStorage")
extern "C" char g_screenMgrStorage[0xDD70];
char g_screenMgrStorage[0xDD70];
#pragma comment(linker, "/alternatename:?g_screenMgr@@3VCScreenMgr@@A=_g_screenMgrStorage")
extern "C" char g_netSessionStorage[0x30E00];
char g_netSessionStorage[0x30E00];
#pragma comment(linker, "/alternatename:?g_netSession@@3UCNetSession@@A=_g_netSessionStorage")
extern "C" int __cdecl _purecall() { return 0; }

void *volatile g_flowEscape[] = { &g_screenMgr, &g_menuFlow, &g_netSession };

static void (*volatile g_clob)();
static volatile int g_sink[16];

// 0xADFE0: both on the stack (ret 8).
bool __stdcall OnlineListOpenOn(void *list, const char *settings)
{
    CONV_STACK(list);
    CONV_STACK(settings);
    g_sink[0] = (int)list + (int)settings;
    W4A_NEEDS_ALIGNED();
    g_clob();
    return true;
}

// 0x75DB0: this and titleId on the stack, prompt=EAX, messageId=EBX (ret 8); calls out.
bool CB3ErrorPage::Show(int titleId, int messageId, int prompt)
{
    CONV_STACK(titleId);
    CONV_STACK_THIS();
    int x = g_sink[10], y = g_sink[11];
    g_sink[8] = prompt;
    g_clob();
    g_sink[9] = messageId;
    g_sink[13] = x;
    g_sink[14] = y;
    g_clob();
    g_sink[12] = messageId;
    g_sink[15] = y;
    g_clob();
    g_sink[3] = x;
    g_sink[4] = y;
    return true;
}

// 0x1BD0A0: this=ESI, product on the stack (ret 4).
bool CLobbyClient::OpenRankQuery(const char *product)
{
    CONV_STACK(product);
    g_sink[0] = (int)product;
    W4A_NEEDS_ALIGNED();
    g_clob();
    g_sink[1] = (int)this;
    g_clob();
    CLobbyClient *p = (CLobbyClient *)((char *)this + g_sink[2]);
    g_sink[2] = (int)p;
    return g_sink[3] != 0;
}

// 0x1BD0E0: this=ESI (caller-pop).
bool CLobbyClient::CloseRankQuery()
{
    g_sink[4] = (int)this;
    W4A_NEEDS_ALIGNED();
    g_clob();
    CLobbyClient *p = (CLobbyClient *)((char *)this + g_sink[5]);
    g_sink[5] = (int)p;
    return g_sink[6] != 0;
}

// 0xAF4D0: this on the stack (ret 4).
bool CB3OnlineRankingsMenuPage::Activate()
{
    CONV_STACK_THIS();
    g_sink[1] = (int)this;
    W4A_NEEDS_ALIGNED();
    g_clob();
    return true;
}

// 0x967D0: this=EAX, vehicle on the stack (ret 8).
bool CB3OnlineCrashRecordsMenuPage::Activate(CgsID vehicle)
{
    g_sink[2] = (int)this;
    g_sink[3] = (int)vehicle;
    W4A_NEEDS_ALIGNED();
    g_clob();
    return true;
}

// 0xB4650: this=EAX, vehicle on the stack (ret 8).
bool CB3OnlineTrackRecordsMenuPage::Open(CgsID vehicle)
{
    g_sink[4] = (int)this;
    g_sink[5] = (int)vehicle;
    W4A_NEEDS_ALIGNED();
    g_clob();
    return true;
}

// 0xB0460: all on the stack (ret 0x10).
bool __stdcall PrepareRecordsDisplayPage(void *screen, int mode, CgsID vehicle)
{
    CONV_STACK(screen);
    CONV_STACK(mode);
    CONV_STACK(vehicle);
    W4A_NEEDS_ALIGNED();
    g_sink[6] = (int)screen + mode + (int)vehicle;
    g_clob();
    return true;
}

// 0xB2520: this=ESI (kept), calls out.
bool COnlineScreenSelection::Prepare()
{
    W4A_NEEDS_ALIGNED();
    g_clob();
    g_sink[7] = m_kind;
    g_clob();
    g_sink[8] = m_kind + 1;
    return true;
}

void COnlineScreenSelection::Update() {}
void COnlineScreenSelection::Release() {}
void CB3OnlineTrackRecordsMenuPage::Update() {}
void CB3OnlineTrackRecordsMenuPage::Release() {}
void CB3OnlineCrashRecordsMenuPage::Update() {}
void CB3OnlineCrashRecordsMenuPage::Release() {}
void CB3OnlineRankingsMenuPage::Update() {}
void CB3OnlineRankingsMenuPage::Release() {}

CB3OnlineRankingsState g_state6D8;

bool RankingsErrorResult(int result);
bool RankingsTableResult(int result, CB3OnlineRankingsState *state);
bool RankingsTrackTableResult(int result, CB3OnlineRankingsState *state);
bool RankingsCrashTableResult(int result, CB3OnlineRankingsState *state);
bool RankingsChoiceResult(CB3OnlineRankingsState *state, int result);
bool RankingsTrackMenuResult(int result, CB3OnlineRankingsState *state);
bool RankingsMenuResult(int result, CB3OnlineRankingsState *state);
bool RankingsCrashMenuResult(int result, CB3OnlineRankingsState *state);
bool RankingsStatsResult(int result, CB3OnlineRankingsState *state);

static __declspec(noinline) void ExtraCallerA(int b)
{
    CgsID v = g_sink[b];
    OnlineListOpenOn((void *)&g_sink[b], (const char *)&g_sink[b + 1]);
    reinterpret_cast<CB3OnlineRankingsMenuPage *>(&g_screenMgr.m_onlineRankingsMenu)->Activate();
    reinterpret_cast<CB3OnlineCrashRecordsMenuPage *>(&g_screenMgr.m_onlineTrackRecordsMenu)->Activate(v);
    reinterpret_cast<CB3OnlineTrackRecordsMenuPage *>(&g_screenMgr.m_onlineCrashRecordsMenu)->Open(v + 1);
    PrepareRecordsDisplayPage(&g_screenMgr.m_onlineRecordsDisplayMenu, b, v + 2);
    reinterpret_cast<COnlineScreenSelection *>(&g_screenMgr.m_onlineSelectTrack)->Prepare();
}
static __declspec(noinline) void ExtraCallerB(int b)
{
    CgsID v = g_sink[b + 2];
    reinterpret_cast<COnlineScreenSelection *>(&g_screenMgr.m_onlineSelectTrack)->Prepare();
    PrepareRecordsDisplayPage(&g_screenMgr.m_onlineRecordsDisplayMenu, b + 1, v);
    reinterpret_cast<CB3OnlineTrackRecordsMenuPage *>(&g_screenMgr.m_onlineCrashRecordsMenu)->Open(v + 3);
    reinterpret_cast<CB3OnlineCrashRecordsMenuPage *>(&g_screenMgr.m_onlineTrackRecordsMenu)->Activate(v + 4);
    reinterpret_cast<CB3OnlineRankingsMenuPage *>(&g_screenMgr.m_onlineRankingsMenu)->Activate();
    OnlineListOpenOn((void *)&g_sink[b + 3], (const char *)&g_sink[b + 4]);
}

extern "C" __declspec(dllexport) int HarnessEntry(int sel, int b)
{
    CB3OnlineRankingsState *s = &g_state6D8;
    switch (sel) {
    case 0: return RankingsErrorResult(b);
    case 1: return RankingsTableResult(b, s);
    case 2: return RankingsTrackTableResult(b, s);
    case 3: return RankingsCrashTableResult(b, s);
    case 4: return RankingsChoiceResult(s, b);
    case 5: return RankingsTrackMenuResult(b, s);
    case 8: return RankingsMenuResult(b, s);
    case 9: return RankingsCrashMenuResult(b, s);
    case 10: return RankingsStatsResult(b, s);
    case 6: ExtraCallerA(b); break;
    case 7: ExtraCallerB(b); break;
    }
    return 0;
}
#include "noticechoice.state.cpp"
