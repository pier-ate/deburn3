// Save-flow state (provisional; config/tu_split.csv tu 31, 0x22520-0x22660, .CRT$XCU segment 25;
// header blocks H2 H1 H3 H5 H4).
#include "core/hconst/h2.h"
#include "core/hconst/h1.h"
#include "core/hconst/h3.h"
#include "core/hconst/h5.h"
#include "core/hconst/h4.h"
#include "gamemodes/savestate.h"

// FUNCTION: 0x00022520  (NONMATCHING: block layout and tail merging of the identical "failed" arms; the game inlines Notify in one arm only; esc33: the game cross-jumps case 0 IDLE and error==3 copies BACK into the case-1 ERROR copy (je 0x22565 / je 0x2256e after the pushes) and keeps the error==3 compare: the copies were IL-different in the source (identical arms in ours are merged early, compare removed, last copy kept))
// Polls the save device; the result reuses the message argument as its out-parameter.
void C_vt_003AADEC::OnMessage(int msg, int context, int a, int b)
{
    int result;
    switch (msg) {
    case STATEMSG_ENTER:
        if (g_saveDevice.m_state != SAVESTATE_IDLE && g_saveDevice.m_state != SAVESTATE_ERROR)
            g_saveDevice.Poll(1, 0);
        result = g_saveDevice.Poll(0, (DWORD *)&msg);
        if (result == SAVESTATE_IDLE) {
            if (g_saveFlow.m_current)
                g_saveFlow.m_current->OnMessage(STATEMSG_NOTIFY, g_saveFlow.m_context, SAVEFLOW_FAILED, 0);
            m_step = 2;
        } else if (result == SAVESTATE_ERROR) {
            g_saveFlow.Notify(SAVEFLOW_FAILED, 0);
            m_step = 2;
        } else {
            m_step = 0;
        }
        break;
    case STATEMSG_UPDATE:
        switch (m_step) {
        case 0:
            result = g_saveDevice.Poll(0, (DWORD *)&msg);
            if (result == SAVESTATE_IDLE) {
                g_saveFlow.Notify(SAVEFLOW_FAILED, 0);
                m_step = 2;
            } else if (result == SAVESTATE_ERROR) {
                if (g_saveDevice.m_error == 3) {
                    g_saveFlow.Notify(SAVEFLOW_FAILED, 0);
                    m_step = 2;
                } else {
                    g_saveFlow.Notify(SAVEFLOW_FAILED, 0);
                    m_step = 2;
                }
            }
            break;
        case 1:
            result = g_saveDevice.Poll(0, (DWORD *)&msg);
            if (result == SAVESTATE_NOT_FOUND)
                break;
            if (result == SAVESTATE_ERROR) {
                g_saveFlow.Notify(SAVEFLOW_FAILED, 0);
                m_step = 2;
            } else if (result == SAVESTATE_IDLE) {
                g_saveFlow.Notify(SAVEFLOW_DONE, 0);
                m_step = 3;
            }
            break;
        }
        break;
    }
}
