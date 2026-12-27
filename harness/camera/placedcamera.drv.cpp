// Harness driver for src/camera/placedcamera.cpp.
#include "camera/placedcamera.h"
#include "audio/sound3d.h"
#include "common/align.h"
#include "core/conv.h"

static void (*volatile g_fp)();
volatile int g_sink;

void CCameraBase::Construct() { g_sink = 0; }

// 0x166EE0: this in EAX, the return slot pushed (ret 4), an 8-aligned frame.
CMatrix CPlacement::GetMatrix() const
{
    g_sink = (int)this;
    CMatrix m;
    ALIGN_NEED();
    m.row[0].x = m_pos[0];
    m.row[3].x = m_pos[1];
    g_fp();
    return m;
}

CB3BehaviourKeyFrame g_cam;

extern "C" __declspec(dllexport) void HarnessEntry(CB3BehaviourKeyFrame *c, CCamOut *o)
{
    g_sink = c->Prepare(o);
    c->Update(o, 0);
}
