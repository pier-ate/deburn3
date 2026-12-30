// Harness driver for src/frontend/screens/recordsselect.cpp.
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
extern const float g_k395D54;
#define FE_STANDIN_MENUACCEPT
#include "../fe_standins.h"
#define P23_ICONSETUP
#define P23_FADERUPD
#define P23_HELPTEXT
#define P23_C9F50
#define P23_D5DD0
#define P23_D5DD0_EBX
#include "p23_standins.h"
#include "core/textbank.h"
#include "vehicle/snapshotbuffer.h"

// esc329: re-escaped g_frontEndShared.m_loading (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
// esc312: re-escaped g_frontEndShared.m_screen (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_027Escape[] = { &g_session, &g_textBank, &g_frontEndShared.m_startFlag, &g_frontEndShared.m_phase,
                                 &g_frontEndShared.m_timer, &g_pads, &g_padOfPlayer1, &g_frontEndShared.m_screen, &g_frontEndShared.m_loading };

// 0xF1DB0 CB3VSelectComponent::Release (this=ECX): called out of line from 0x89C70.
void CB3VSelectComponent::Release() { g_ssSink[2] = 1 << (int)this; g_ssClob(); }

void CB3ReplayPage::Release() {}
void CB3RecordsSelectPage::Release() {}
CB3ReplayPage g_screen;
CB3RecordsSelectPage g_screenBF7C;

extern "C" __declspec(dllexport) void HarnessEntry(bool flag, int mode)
{
    ShowRecordsSelect(&g_screenMgr.m_recordsSelect, mode);   // 0x6929C (esi=0x55C624)
    g_screenMgr.m_replay.Prepare(flag);        // 0x6ADBF / 0x6C1FA
    CScreen *s = &g_screen;
    s->Update();
    CScreen *c = &g_screenBF7C;
    c->Update();
}
