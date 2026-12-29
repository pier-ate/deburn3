#define SS_GLOBALS
#define SS_FADE
#define SS_R7B
#define SS_REFRESH
#define SS_D4700
// Harness driver for src/frontend/screens/resulttally.cpp.
#include "core/inobject.h"
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "audio/soundmgr.h"
#include "game/racers.h"
#include "gamemodes/onlinemodeglobals.h"
#include "fx/fxtypes.h"
#include "game/b3game.h"
#include "gamemodes/gamemode.h"
#include "vehicle/snapshotbuffer.h"
#include "gamemodes/moderules.standins.h"
#include "common/conv.h"
#include "common/align.h"
#include "audio/sfxplayer.h"
#include "frontend/online/lobbypage.h"
#include "app/racetask.h"
#include "race/playerflow.h"
#include "screen_standins.h"
#include "game/eventrequest.h"
#include "frontend/helpbar.h"
#include "core/textbank.h"

extern "C" char g_widgetMgrStorage[0x7640];
extern char g_widgetMgrStorage[0x7640];
#pragma comment(linker, "/alternatename:?g_widgetMgr@@3VCWidgetMgr@@A=_g_widgetMgrStorage")

static void (*volatile g_clob)();
static volatile int g_sink[16];

// Racer flags (g_raceState+0x17B0, stride 0x27E0: racer 1's at 0x73E114) and racer 1's money (0x73E118), which
// the unit reads by absolute address.
#define g_secondCrashScore IN_OBJECT(g_world, 0x12f718, int *)  // 0x0073E118 (g_secondCrashScore in the b3_frontend_widgets_C_vt_003AB500 unit)
void *volatile g_escape[] = { &g_raceState, &g_audioTime, &g_timeStep, &g_localCrashScore, &g_secondCrashScore, &g_widgetMgrStorage, &g_crashScore, &g_game, &g_session };

// 0xB69A0: this=EAX.
void CB3AftermathComponent::ResetTally()
{
    g_sink[0] = (int)this;
    g_clob();
}
// 0xB69E0: this=EAX, calls out.
static volatile int g_sinkFree;
void CB3AftermathComponent::FreeRows()
{
    g_sinkFree = (int)this;
    g_clob();
}
// 0xB5AE0 (slot 1, called directly): this=ECX.
void CB3AftermathComponent::Release() { ALIGN_NEED(); g_sink[1] = (int)this; g_clob(); }
void CB3AftermathComponent::UpdateFrame(int arg) { g_sink[2] = arg; }
// 0xB5D80: type=EAX, arg=ECX, tally=EDX, extra on the stack (ret 4). Declared (type, tally, arg, extra) as in
// widgets/crashtallysprites: the pinned __fastcall sink takes arg in ECX and tally in EDX (recipe 16), type stays EAX.
static __declspec(noinline) void __fastcall TallyStartSink(int a, int b) { g_sink[4] = a + b; g_clob(); }
void (__fastcall *volatile g_pinTallyStartSink)(int, int) = &TallyStartSink;
void __stdcall TallyStartRow(int type, CB3AftermathComponent *tally, int arg, int extra)
{
    CONV_STACK(extra);
    ALIGN_NEED();
    g_sink[3] = type;
    TallyStartSink(arg, (int)tally);
    g_sink[6] = extra;
}
// 0xCA700: this, pos, last on the stack (ret 0xC).
void CB3HelpBarComponent::SetAmount(int pos, bool last)
{
    CONV_STACK_THIS();
    CONV_STACK(pos);
    CONV_STACK(last);
    ALIGN_NEED();
    g_sink[7] = pos;
    g_clob();
    g_sink[8] = last;
}
void CB3HelpBarComponent::UpdateFrame(int arg) { g_sink[9] = arg; }
void CB3HelpBarComponent::Release() { g_clob(); }

// 0x73AE0-style session object: [g_session+0x1B8] slot 40 is called, +0x1BC compared with g_game.series.
// Globals read by 0x72CC0.
extern "C" char g_playerFlowsStorage[0xC50 * 2];
char g_playerFlowsStorage[0xC50 * 2];
#pragma comment(linker, "/alternatename:?g_playerFlows@@3PAUCB3PlayerCameraManager@@A=_g_playerFlowsStorage")
struct CB3EffectsManager { char pad[0x20]; };
CB3EffectsManager g_effectsManager;
extern CFrontEndShared g_frontEndShared;
extern void *volatile harness_escape_g_feFade[];
extern float g_feFadeDuration;
static void (*volatile g_clobS)();
// 0x167DC0: a leaf returning a flag.
bool AftermathReached() { return g_sink[13] != 0; }
// 0xB5770 (this=EDI): realigns, calls out.
bool CB3AftermathComponent::Open()
{
    ALIGN_NEED();
    int n = g_sink[12];                 // as CInput::ReleasePlayers: this reaches EDI
    g_clobS();
    g_sink[14] = ((int *)this)[2] + n;
    g_clobS();
    g_sink[15] = ((int *)this)[3] + n;
    return true;
}
// 0x141010 Play: channel=EAX, the rest on the stack, ret 0x18.
void CSfxPlayer::Play(void *bank, CgsID id, float volume, float pitch, bool loop, float fade)
{
    CONV_STACK(id);
    CONV_STACK(volume);
    CONV_STACK(pitch);
    CONV_STACK(loop);
    CONV_STACK(fade);
    g_sink[0] = (int)bank;
    g_clobS();
    g_sink[1] = (int)id + (int)volume + (int)pitch + loop + *(int *)&fade;
}
void *volatile g_escape72[] = { &g_effectsManager, &g_sfx, &g_onlineStage, g_pads, &g_padOfPlayer1, &g_frontEndShared.m_phase, &g_frontEndShared.m_result, &g_frontEndShared.m_timer, &g_feFadeDuration, &g_frontEndShared.m_startFlag, g_playerFlowsStorage };
extern CB3Game g_game;
// 0x72CC0 is the target (src/frontend/screens/resulttally.cpp).
void CB3CrashAftermathPage::Release() {}
CB3CrashAftermathPage g_screen;
CB3AftermathComponent g_dummyTally;             // keeps the vtables (and so the declared convention of Release) alive
CB3HelpBarComponent g_dummyHelp;

static __declspec(noinline) void CallSlot0(CB3CrashAftermathPage *s)
{
    s->CB3CrashAftermathPage::Update();          // 0x72CC0: no direct callers (virtual)
}

extern "C" __declspec(dllexport) bool HarnessEntry(CB3CrashAftermathPage *s, bool flag, int sel)
{
    bool r = false;
    if (sel == 9)
        CallSlot0(s);
    ALIGN_PROVIDER();                   // the callers (0x72CC0, 0x73060) have `and esp,-8` frames

    s->UpdateCrashScore();
    if (sel == 0)
        r = s->StartNextRow();            // 0x72DFE: mov esi,...
    else if (sel == 1)
        s->QueueMedalRow();                // 0x73290
    else if (sel == 2)
        s->QueueCashBonusRows();                // 0x73060 calls it with this in ESI
    else if (sel == 5)
        s->QueueRows();                // 0x72F22: mov eax,esi
    else
        s->QueueTwoPlayerRows(flag);            // 0x7321D
    return r;
}

// ---- the driver of screens_005.cpp until q2x (tools/filemerge.py) ----
bool __stdcall PrepareCrashAftermathPage(CB3CrashAftermathPage *screen);

void *volatile g_s005Esc[] = { &g_session, &g_game.splitScreenStage, &g_frontEndShared.m_loading };   // the flag is written by other screens too

static CVec4 *volatile g_s005Align16;
// 0xB9C30 / 0xBA100 CB3BackgroundComponent::Start / Update (this=ESI); Start holds a 16-aligned local.
void CB3BackgroundComponent::Start(int mode)
{
    CONV_STACK(mode);
    CVec4 v16; g_s005Align16 = &v16;
    g_ssClob();
    m_style = (char)mode;
    m_fade = 1.0f;
}
void CB3BackgroundComponent::LayPattern()
{
    SS_NEED();
    g_ssClob();
    m_fade += m_fadeTime;
    m_fadeTime = 2.0f;
}
// 0xCA3A0 CB3HelpBarComponent::CrashScorePrepare: this=EBX, two stack arguments (ret 8), holds a 16-aligned local.
bool CB3HelpBarComponent::CrashScorePrepare(const unsigned short *text, const unsigned short *text2)
{
    CONV_STACK(text);
    CONV_STACK(text2);
    CVec4 v16; g_s005Align16 = &v16;
    int x = g_ssSink[5] + 1;            // esc188: two locals across the clobbers take ESI/EDI, this=EBX
    int y = g_ssSink[5] + 2;
    g_ssClob();
    g_ssSink[3] = x + (int)this;
    g_ssClob();
    g_ssSink[4] = (int)text + (int)text2 + x + y + (int)this;
    return true;
}

char g_screenObj[0x180];

extern "C" __declspec(dllexport) bool HarnessEntry_screens_005()
{
    // 0x26050+0x71C (CB3OfflineSingleCrashLogic::Update): push 0x55A120 (g_screenMgr.m_crashAftermath) -> call
    return PrepareCrashAftermathPage(&g_screenMgr.m_crashAftermath);
}
