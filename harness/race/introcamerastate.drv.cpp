// Harness driver for src/race/introcamerastate.cpp. The OnMessage targets are virtual (thiscall, ret 0x10);
// the vtables need the classes constructed somewhere. Stand-ins for the owner's callees.
#include "cg1/statemachine.h"
#include "race/playerflow.h"
#include "common/conv.h"

#define DECLARE_STATE(name) \
    class name : public CState { public: virtual void OnMessage(int msg, int context, int a, int b); }
DECLARE_STATE(CB3PlayerCameraStateIntro);
DECLARE_STATE(CB3PlayerCameraStateOutro);
DECLARE_STATE(CB3PlayerCameraStatePlayer);

CB3PlayerCameraStateIntro g_s1;
CB3PlayerCameraStateOutro g_s2;
CB3PlayerCameraStatePlayer g_s3;
bool CB3PlayerCameraManager::mbLoadedIntro;     // 0x0047A132
char *CB3PlayerCameraManager::mgpCameraBuffer;  // 0x0047A134

static void (*volatile g_fp)();
volatile int g_sink;

// 0x167CE0: this in ESI (arrives directly), what on the stack, ret 4.
void CB3PlayerCameraManager::SetActiveBehaviour(int what)
{
    CONV_STACK(what);
    g_fp();
    g_sink = m_trackSideRacer;
    g_sink = m_trackSideMode + what;
}

// 0x166F80: this in EBX (arrives directly).
void CFlowCamera::Start()
{
    int a = g_sink, b = g_sink;         // long-lived locals take ESI/EDI, leaving EBX for this
    g_fp();
    g_sink = a; g_sink = b; g_sink = a + b;
    g_sink = numKeys;
    g_sink = mode;
}

// 0x167040: this in EAX.
void CFlowCamera::Update() { g_sink = keyTable; g_fp(); }

extern "C" __declspec(dllexport) void HarnessEntry(int which, int msg, int ctx, int a, int b)
{
    CState *s = which == 0 ? (CState *)&g_s1 : which == 1 ? (CState *)&g_s2 : (CState *)&g_s3;
    s->OnMessage(msg, ctx, a, b);
}
