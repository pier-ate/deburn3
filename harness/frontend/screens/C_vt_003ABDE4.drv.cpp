// Harness driver for src/frontend/screens/C_vt_003ABDE4.cpp.
#include "frontend/fescreen.h"
#include "frontend/screenext.h"
#define FE_STANDIN_PLAY
#define FE_DEFINE_SCREEN_GLOBALS
#include "../fe_standins.h"

extern "C" char g_widgetMgrStorage[0x7640];
char g_widgetMgrStorage[0x7640];
#pragma comment(linker, "/alternatename:?g_widgetMgr@@3VCWidgetMgr@@A=_g_widgetMgrStorage")

// 0xCD2A0 stand-in: bar=EDI (kept), player and accept on the stack, caller-pop in the declared
// convention but the game's copy pops 8 (a member); calls out.
int __stdcall PollPromptBar(C_vt_003AB5A0 *bar, char player, bool accept)
{
    CONV_STACK(player);
    CONV_STACK(accept);
    char *p = (char *)bar;
    g_feClob1();
    for (int i = 0; i < 4; i++) {       // the loop takes ESI; bar gets EDI
        g_feClob1();
        g_feSink[5] += p[i];
    }
    if (p[10] && player)
        return p[11];
    return accept ? p[12] : 15;
}

// 0x141440 / 0x141480: this=EAX; call out.
void CSfxPlayer::Func_141440() { g_feSink[3] = m_enabled; g_feClob2(); }
void SfxFunc_141480(CSfxPlayer *sfx) { g_feSink[4] = sfx->m_started; g_feClob2(); }

void C_vt_003ABDE4::Slot1() {}          // 0x20CD0, the shared empty function
C_vt_003ABDE4 g_screenF0C;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    CScreenI12 *s = &g_screenF0C;
    s->Slot0();
}
