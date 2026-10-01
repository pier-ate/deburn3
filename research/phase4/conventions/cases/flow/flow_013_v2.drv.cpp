#include "../../conv.h"
// Harness driver for src/frontend/flow/flow_013.cpp.
#include "frontend/flow.h"

// g_menuFlow and g_screenMgr are owned by menuflow.cpp / screenmgr.cpp. Only their addresses
// matter here, so alias them to raw storage instead of pulling in their constructors.
extern "C" char g_menuFlowStorage[0x970];
extern "C" char g_screenMgrStorage[0xDD70];
char g_menuFlowStorage[0x970];
char g_screenMgrStorage[0xDD70];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCMenuFlow@@A=_g_menuFlowStorage")
#pragma comment(linker, "/alternatename:?g_screenMgr@@3VCScreenMgr@@A=_g_screenMgrStorage")

extern "C" int __cdecl _purecall() { return 0; }

CFlowMessage g_flowMessage;
int          g_language;
void        *g_currentScreen;           // 0x557A70

// 0x85440 stand-in: this in EAX in the game; makes itself the current screen.
void C_vt_003ABFE4::Activate()
{
    if (g_currentScreen == this)
        m_data[0] = 0;
    g_currentScreen = this;
    m_data[4] = (char)m_selection;
}

static void (*volatile g_resetClobber2)();
// 0x86F70 stand-in: this in ECX, textId in EAX, the rest on the stack (ret 0xC).
struct CScreenFade { int a, b, c; void Reset(); };   // 0x63670-like helper (this in EAX)
CScreenFade g_screenFade;
void SetRect(float *r);
int  g_screenFadeState;

// 0x86F70 stand-in (this in ECX, textId in EAX, the rest on the stack, ret 0xC). The original
// has a 16-byte-aligned EBP frame; this mimics it with an aligned local.
void C_vt_003AC06C::Show(int textId, int style, bool arg, float value)
{
    CONV_STACK(style);
    CONV_STACK(arg);
    CONV_STACK(value);
    __declspec(align(16)) float r[4];
    if (g_currentScreen == (void *)0x1234)
        g_screenFade.Reset();
    g_currentScreen = this;
    const float *pv = &value;           // the original reads value from its stack slot
    r[0] = *pv;
    r[1] = (float)style;
    r[2] = arg ? 1.0f : 0.0f;
    r[3] = 0.0f;
    m_data[1] = (char)textId;
    SetRect(r);
    m_data[5] = (char)(textId >> 8);
    SetRect(r);
    m_data[6] = (char)(textId >> 16);
    // Reuse EBX/ESI/EDI after this/textId die, like the real 0x86F70 (which saves all three):
    // a parameter only arrives directly in a callee-saved register the callee never writes.
    for (int i = 0, j = g_screenFadeState; i < j; i++) { g_resetClobber2(); g_screenFadeState = i + j; }
}
static void (*volatile g_resetClobber)();
void CScreenFade::Reset() { a = 0; b = c; c = 0; g_resetClobber(); }   // the real 0x63670 makes virtual calls: clobbers EAX/ECX/EDX
void SetRect(float *r) { g_flowMessage.value = r[0] + r[1]; }



// Instances so the states' vtables (and so their standard convention) exist.
C_vt_003AC158 g_state478;
C_vt_003AC140 g_state490;

// Other SetState callers, as in the game (270 sites, various owners and args).
extern "C" __declspec(dllexport) void OtherCaller1(CStateMachine *sm, int arg)
{
    sm->SetState(kState_138, arg);
}
extern "C" __declspec(dllexport) void OtherCaller2(CStateMachine **psm)
{
    psm[1]->SetState(kState_0C0, 1);
    psm[2]->SetState(kState_490, 0);
}

extern "C" __declspec(dllexport) void HarnessEntry(int msg, int b)
{
    CState *s = &g_state478;
    s->OnMessage(msg, 0, b, 0);
    s = &g_state490;
    s->OnMessage(msg, 0, b, 0);
}
