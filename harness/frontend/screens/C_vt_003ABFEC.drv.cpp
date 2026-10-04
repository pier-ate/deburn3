// Harness driver for src/frontend/screens/C_vt_003ABFEC.cpp.
#define SS_GLOBALS
#define SS_POLL
#define SS_PLAY
#define SS_PROMPTTEXTS
#include "screen_standins.h"
#include "net/netsession_min.h"
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "core/textbank.h"

extern "C" char g_netSessionStorage[0x30E00];
char g_netSessionStorage[0x30E00];
#pragma comment(linker, "/alternatename:?g_netSession@@3UCNetSession@@A=_g_netSessionStorage")
CPromptButtons g_promptButtons[16];
int            g_buttonTextIds[10];
COnlinePlayerInput g_onlinePlayers[8];
void *volatile g_78160Escape[] = { g_netSessionStorage, g_promptButtons, g_buttonTextIds, g_onlinePlayers, &g_textBank };

// 0x17790 CInput::MenuAccept: this=ESI (kept), player=AL; 0x17850/0x17890 MenuUp/MenuDown: this=EDX.
bool CInput::MenuAccept(char player)
{
    g_ssSink[10] = player;
    g_ssClob();
    m_b38 = (char)g_ssSink[11];
    g_ssSink[13] = (int)this + (int)pads[1].index;
    return g_ssSink[12] != 0;
}
static void __fastcall MenuSink(int a, int b) { g_ssSink[20] = a + b; g_ssClob(); }
PIN_FUNC(MenuSink);
bool CInput::MenuUp(char player) { g_ssSink[16] = player; MenuSink(2, (int)this); return g_ssSink[18] != 0; }
bool CInput::MenuDown(char player) { g_ssSink[16] = player; MenuSink(3, (int)this); return g_ssSink[19] != 0; }

void C_vt_003ABFEC::Slot1() {}
C_vt_003ABFEC g_screen;
extern "C" __declspec(dllexport) void HarnessEntry()
{
    CScreen *s = &g_screen;
    s->Slot0();
    s->Slot1();
}
