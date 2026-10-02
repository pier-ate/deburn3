// Harness driver for src/frontend/widgets/C_vt_003AB488.cpp.
#include "frontend/C_vt_003AB488.h"
#include "common/conv.h"

static void (*volatile g_clob)();
static volatile int g_sk[4];

// 0xB7E60 stand-in: this=EAX, dt on the stack (ret 4); calls out and uses XMM registers.
void CFeTally::Update(float dt)
{
    CONV_STACK(dt);
    g_sk[0] = (int)this;
    g_clob();
    g_sk[1] = (int)dt;
}

void C_vt_003AB488::Release() {}
C_vt_003AB488 g_w488;

extern "C" __declspec(dllexport) void HarnessEntry(CFeWidget *w, int arg)
{
    w->Slot0(arg);
    w->Release();
}
