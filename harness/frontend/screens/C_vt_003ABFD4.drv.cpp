// Harness driver for src/frontend/screens/C_vt_003ABFD4.cpp.
#define SS_GLOBALS
#define SS_R7B
#define SS_FADE
#define SS_OPEN
#define SS_SETTEXT
#define SS_REFRESH
#define SS_D4700
#include "screen_standins.h"
#define P23_EF170
#include "p23_standins.h"
#include "game/savegame.h"
#include "app/feloadtask.h"
#include "audio/sfxplayer.h"
#include "game/eventrequest.h"
#include "vehicle/netsnapshot.h"
#include "app/racetask.h"

SGameOptions g_options;
signed char g_audioVolumeA, g_audioVolumeB;
float g_fe_572104[8];
CSnapSession *g_session;
CRaceSetup g_crashSetup2P;
bool g_fe_5A3759;
void *volatile g_FD4Escape[] = { &g_options, &g_audioVolumeA, &g_audioVolumeB, g_fe_572104, &g_session,
                                 &g_crashSetup2P, &g_fe_5A3759, &g_feCurrentScreen, &g_feFlag_55927F,
                                 &g_feScreenTimer, &g_feScreenPhase, &g_feFlag_55927D, &g_textBank };

// 0x17310 CRaceObj::IsShowingReplay (this=EAX, ret AL).
bool CRaceObj::IsShowingReplay() { g_ssClob(); return g_ssSink[0] != 0; }
// 0x141B00 / 0x141D20 CSfxPlayer::StartSpeakerTest / StartEffectsTest (this on the stack, ret 4).
void CSfxPlayer::StartSpeakerTest() { CONV_STACK_THIS(); g_ssClob(); }
void CSfxPlayer::StartEffectsTest() { CONV_STACK_THIS(); g_ssClob2(); }

void C_vt_003ABFD4::Slot0() { g_ssClob(); }
C_vt_003ABFD4 g_screen;
extern "C" __declspec(dllexport) void HarnessEntry()
{
    CScreen *s = &g_screen;
    s->Slot0();
    s->Slot1();
    g_screen.Func_82F30((int)g_fe_572104[0]);
    ALIGN_UNTRUSTED_CALL(g_screen.Func_828F0(g_fe_5A3759));
}
