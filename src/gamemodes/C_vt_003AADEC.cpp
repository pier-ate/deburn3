// Save-flow state (provisional; config/tu_split.csv tu 31, 0x22520-0x22660, .CRT$XCU segment 25;
// header blocks H2 H1 H3 H5 H4).
#include "core/hconst/h2.h"
#include "core/hconst/h1.h"
#include "core/hconst/h3.h"
#include "core/hconst/h5.h"
#include "core/hconst/h4.h"
#include "gamemodes/savestate.h"

// FUNCTION: 0x00022520
// Polls the save device; the result reuses the message argument as its out-parameter.
void C_vt_003AADEC::OnMessage(int msg, int context, int a, int b)
{
    int result;
    switch (msg) {
    case STATEMSG_ENTER :
        if (g_saveDevice.m_state != SAVESTATE_IDLE) {
            if (g_saveDevice.m_state != SAVESTATE_ERROR) {
                g_saveDevice.Poll(1, 0);
            }
        }
        result = g_saveDevice.Poll(0, (DWORD *) & msg);
        if (result == SAVESTATE_IDLE) {
            if (g_saveFlow.m_current) {
                g_saveFlow.m_current->OnMessage(STATEMSG_NOTIFY, g_saveFlow.m_context, SAVEFLOW_FAILED, 0);
            }
            m_step = 2;
        } else if (SAVESTATE_ERROR == result) {
            if (3 != g_saveDevice.m_error) {
                g_saveFlow.Notify(SAVEFLOW_FAILED, 0);
                m_step = 2;
            } else {
                g_saveFlow.Notify(SAVEFLOW_FAILED, 0);
                m_step = 2;
            }
        } else {
            m_step = 0;
        }
        break;
    case STATEMSG_UPDATE :
        switch (m_step) {
        case 0 :
            result = g_saveDevice.Poll(0, (DWORD *) & msg);
            if (result != SAVESTATE_IDLE) {
                if (result == SAVESTATE_ERROR) {
                    if (3 != g_saveDevice.m_error) {
                        g_saveFlow.Notify(SAVEFLOW_FAILED, 0);
                        m_step = 2;
                    } else {
                        g_saveFlow.Notify(SAVEFLOW_FAILED, 0);
                        m_step = 2;
                    }
                }
            } else {
                g_saveFlow.Notify(SAVEFLOW_FAILED, 0);
                m_step = 2;
            }
            break;
        case 1 :
            result = g_saveDevice.Poll(0, (DWORD *) & msg);
            if (result == SAVESTATE_NOT_FOUND) {
                break;
            }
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
