// A camera that follows a path (config/tu_split.csv, 0x159750-0x159C00, vtable 0x3A93BC). Only slot 4
// is decompiled so far. Placeholder names.
#include "camera/C_vt_003A93BC.h"
#include <xmmintrin.h>
#include "core/conv.h"

// The game calls CMatrix::GetQuat out of line.
#pragma inline_depth(0)

// FUNCTION: 0x00159a80  (NONMATCHING: logic follows the disassembly, not matched: harness stand-ins for FlowScanEntries (dt stays on the stack instead of XMM1, rec lands in EAX not EDI), CCamPathObj::PosAt (game: this=EDX, slot=EAX) and CamLookAt (LTCG convention differs) were not settled, so the diff is dominated by call set-up; the game keeps 40.0f in XMM7 across the body and does not save EBX; tried: inline_depth(0) with natural operator= (calls out of line), raw .v row copies + const ref to the LookAt result, CVec4 raw storage so the vptr is not padded)
void C_vt_003A93BC::Update(CCamOut *out, float dt)
{
    CONV_STACK_ASM(out);
    float len = m_path->m_960 * m_t;
    if (!m_fixed) {
        int n = FlowScanEntries(m_scan, len, 40.0f);
        float target;
        if (n == 0)
            target = g_camScanSpeed0;
        else if (n > 7)
            target = g_camScanSpeedHigh;
        else
            target = g_camScanSpeedMid;
        m_speed += (target - m_speed) * 0.05f;
    }
    m_t += m_speed * dt / m_path->m_960;
    float step = 40.0f / m_path->m_960;
    if (m_t + step > m_limit)
        m_reached = true;
    if (1.0f > m_t + step) {
        CMatrix m;
        m.row[3].v = m_path->PosAt(m_t).v;
        Target().v = m_path->PosAt(m_t + step).v;
        Target().y -= 4.0f;
        const CMatrix &r = CamLookAt(&m, &Target(), &g_camUp);
        m.row[0].v = r.row[0].v;
        m.row[1].v = r.row[1].v;
        m.row[2].v = r.row[2].v;
        m.row[3].v = r.row[3].v;
        m.GetQuat(out->quat);
        out->pos.v = m.row[3].v;
    }
}
#pragma inline_depth()
