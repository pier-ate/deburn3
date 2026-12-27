// Harness driver for src/frontend/flow/legal.cpp (0x67880 C_vt_003AC1E0::OnMessage).
// Shaped like flow/twoplayer's driver (0x6C280 C_vt_003AC1A4::OnMessage has the same SetMode(0) + Show).
#include "frontend/flow.h"
#include "frontend/screenmgr.h"
#include "frontend/menuflow.h"
#include "audio/musicplayer.h"
#include "common/conv.h"
#include "w4a_align.h"

extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCMenuFlow@@A=_g_menuFlowStorage")
extern "C" char g_screenMgrStorage[0xDD70];
char g_screenMgrStorage[0xDD70];
#pragma comment(linker, "/alternatename:?g_screenMgr@@3VCScreenMgr@@A=_g_screenMgrStorage")
extern "C" int __cdecl _purecall() { return 0; }

static void (*volatile g_clob)();
static volatile int g_sink[16];

int g_language;

// 0x86F70 stand-in (this in ECX, textId in EAX, the rest on the stack, ret 0xC); same as flow/twoplayer's.
static void (*volatile g_clobShow)();
bool C_vt_003AC06C::Show(int textId, int style, bool arg, float value)
{
    CONV_STACK(style);
    CONV_STACK(arg);
    CONV_STACK(value);
    __declspec(align(16)) float r[4];
    g_sink[13] = (int)this;
    const float *pv = &value;
    r[0] = *pv;
    r[1] = (float)style;
    r[2] = arg ? 1.0f : 0.0f;
    r[3] = 0.0f;
    m_data[1] = (char)textId;
    m_data[5] = (char)(textId >> 8);
    m_data[6] = (char)(textId >> 16);
    g_clobShow();
    g_clobShow();
    g_sink[12] = (int)r[0];
    return true;
}

C_vt_003AC1E0 g_state508;

extern "C" __declspec(dllexport) void HarnessEntry(int msg, int b)
{
    CState *s = &g_state508;
    s->OnMessage(msg, 0, b, 0);
}
