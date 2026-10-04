// Harness driver for src/camera/C_vt_003A9384.cpp.
#include "camera/C_vt_003A9384.h"
#include "audio/sound3d.h"
#include "common/align.h"
#include "core/conv.h"

static void (*volatile g_fp)();
volatile int g_sink;
CRacerSlotRec g_slotCars[8];                // 0x0064B380

void C_vt_003A9384::V00() { g_sink = 0; }
void C_vt_003A9384::V01() { g_sink = 1; }
void C_vt_003A9384::V03() { g_sink = 3; }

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

C_vt_003A9384 g_cam;

extern "C" __declspec(dllexport) void HarnessEntry(C_vt_003A9384 *c, CCamOut *o)
{
    g_sink = c->Fill(o);
    c->FillPose(o, 0);
}
