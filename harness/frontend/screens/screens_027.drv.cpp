// Harness driver for src/frontend/screens/screens_027.cpp.
#define SS_R7B
#define SS_GLOBALS
#define SS_FADE
#define SS_PLAY
#define SS_OPEN
#define SS_REFRESH
#define SS_D4700
#define SS_SETTEXT
#define SS_F0EA0
#define SS_ALLOC
#include "screen_standins.h"
#include "core/rdataconst.h"
extern const float g_k395D54 = 140.0f;
#define FE_STANDIN_MENUACCEPT
#include "../fe_standins.h"
#define P23_TABLES
#define P23_ICONSETUP
#define P23_FADERUPD
#define P23_HELPTEXT
#define P23_C9F50
#define P23_D5DD0
#define P23_D5DD0_EBX
#include "p23_standins.h"
#include "core/textbank.h"
#include "vehicle/netsnapshot.h"

CSnapSession *g_session;
// esc329: re-escaped g_feFlag_55927D (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
// esc312: re-escaped g_feCurrentScreen (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_027Escape[] = { &g_session, &g_textBank, &g_feFlag_55927F, &g_feScreenPhase,
                                 &g_feScreenTimer, &g_onlinePlayers, &g_onlineActivePlayer, &g_feCurrentScreen, &g_feFlag_55927D };

// 0xF1DB0 CB3VSelectComponent::Release (this=ECX): called out of line from 0x89C70.
void CB3VSelectComponent::Release() { g_ssSink[2] = 1 << (int)this; g_ssClob(); }

void C_vt_003ABE0C::Slot1() {}
void C_vt_003ABF7C::Slot1() {}
COnlinePlayerInput g_onlinePlayers[8];
signed char g_onlineActivePlayer;
C_vt_003ABE0C g_screen;
C_vt_003ABF7C g_screenBF7C;

extern "C" __declspec(dllexport) void HarnessEntry(bool flag, int mode)
{
    ChoiceViewShow((CChoiceView *)&g_screenMgr.m_s3294, mode);   // 0x6929C (esi=0x55C624)
    g_screenMgr.m_s0D1C.Func_89DC0(flag);        // 0x6ADBF / 0x6C1FA
    CScreen *s = &g_screen;
    s->Slot0();
    CScreen *c = &g_screenBF7C;
    c->Slot0();
}
