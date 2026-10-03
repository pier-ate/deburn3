// Front-end widget C_vt_003AB4E0 (config/tu_split.csv tu 288, 0xBCA70-0xBEB10, .CRT$XCU segment
// 273: headers H1 H2 H3 H5 H4 H6). 29 functions; only slot 0 is decompiled so far.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/C_vt_003AB4E0.h"
#include "frontend/screenmgr.h"         // g_feScreenPhase

// FUNCTION: 0x000bd9a0
// NONMATCHING: harness artefact only. The code is identical (`mov eax,ecx; cmp; jne; jmp Update; ret 4`), but tools/harness.py reads the tail jump as an internal branch when the stand-in lies after the target in our image, because the `jne` over it extends the function (wave3-frontend-2.md, friction).
// Slot 0: update only while the screen is idle (tail call).
void C_vt_003AB4E0::Slot0(int arg)
{
    if (g_feScreenPhase == 5)
        Update(arg);
}

// FUNCTION: 0x000bded0
// True when idle and not on the last entry.
bool C_vt_003AB4E0::CanStepForward()
{
    if (m_state != 0)
        return false;
    if (m_pos < m_count - 1)
        return true;
    return false;
}

// FUNCTION: 0x000bdef0
// True when idle and not on the first entry.
bool C_vt_003AB4E0::CanStepBack()
{
    if (m_state != 0)
        return false;
    if (m_pos > 0)
        return true;
    return false;
}

// FUNCTION: 0x000bdf60
// True in paged mode (9), idle, and past the first page.
bool C_vt_003AB4E0::CanPageBack()
{
    if (m_mode != 9)
        return false;
    if (m_state != 0)
        return false;
    if (m_page > 0)
        return true;
    return false;
}

// FUNCTION: 0x000be030
// Start stepping back one entry (state 1) when idle and not on the first entry.
void C_vt_003AB4E0::BeginStepBack()
{
    if (m_state == 0 && m_pos > 0) {
        m_prevPos = m_pos;
        m_state = 1;
        m_stateTime = 0.0f;
        m_pos = m_pos - 1;
    }
}

// FUNCTION: 0x000beae0
unsigned char C_vt_003AB4E0::EntryFlag(int index)
{
    if (m_234 == 4 && (m_state == 3 || m_state == 4))
        return m_entriesB[index].flag;
    return m_entriesA[index].flag;
}
