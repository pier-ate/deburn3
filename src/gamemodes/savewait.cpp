// A state of the save flow that waits for the save device to finish.
#include "gamemodes/savestate.h"

// FUNCTION: 0x00022520
// Polls the save device; the result reuses the message argument as its out-parameter.
void CB3MCSlaveFormattingState::OnMessage(int msg, int context, int a, int b)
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
            if (g_memCardMaster.m_current) {
                g_memCardMaster.m_current->OnMessage(STATEMSG_NOTIFY, g_memCardMaster.m_context, SAVEFLOW_FAILED, 0);
            }
            m_step = 2;
        } else if (SAVESTATE_ERROR == result) {
            if (3 != g_saveDevice.m_error) {
                g_memCardMaster.Notify(SAVEFLOW_FAILED, 0);
                m_step = 2;
            } else {
                g_memCardMaster.Notify(SAVEFLOW_FAILED, 0);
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
                        g_memCardMaster.Notify(SAVEFLOW_FAILED, 0);
                        m_step = 2;
                    } else {
                        g_memCardMaster.Notify(SAVEFLOW_FAILED, 0);
                        m_step = 2;
                    }
                }
            } else {
                g_memCardMaster.Notify(SAVEFLOW_FAILED, 0);
                m_step = 2;
            }
            break;
        case 1 :
            result = g_saveDevice.Poll(0, (DWORD *) & msg);
            if (result == SAVESTATE_NOT_FOUND) {
                break;
            }
            if (result == SAVESTATE_ERROR) {
                g_memCardMaster.Notify(SAVEFLOW_FAILED, 0);
                m_step = 2;
            } else if (result == SAVESTATE_IDLE) {
                g_memCardMaster.Notify(SAVEFLOW_DONE, 0);
                m_step = 3;
            }
            break;
        }
        break;
    }
}
