// The formatting state of the save flow, started by StartFormat (game/savegame.cpp) when the player agrees to format. Nothing is formatted
// here: the hard disk of the Xbox never needs it. An idle device counts as a failure, a busy one is waited for and then counts as one too.
// STEP_WORKING, the only way to SAVEFLOW_DONE, is never set. The device's error 3 is probably "not formatted" (gamemodes/savestate.h).
#include "gamemodes/savestate.h"

// FUNCTION: 0x00022520
// Polls the save device; the file size that Poll gives, which nobody wants here, goes into the message argument.
void CB3MCSlaveFormattingState::OnMessage(int msg, int context, int a, int b)
{
    int result;
    switch (msg) {
    case STATEMSG_ENTER :
        if (g_saveDevice.m_state != SAVESTATE_IDLE) {
            if (g_saveDevice.m_state != SAVESTATE_ERROR) {
                g_saveDevice.Poll(SAVEPOLL_LOOK, 0);
            }
        }
        result = g_saveDevice.Poll(SAVEPOLL_WAIT, (DWORD *) & msg);
        if (result == SAVESTATE_IDLE) {
            if (g_memCardMaster.m_current) {
                g_memCardMaster.m_current->OnMessage(STATEMSG_NOTIFY, g_memCardMaster.m_context, SAVEFLOW_FAILED, 0);
            }
            m_step = STEP_FAILED;
        } else if (SAVESTATE_ERROR == result) {
            if (3 != g_saveDevice.m_error) {
                g_memCardMaster.Notify(SAVEFLOW_FAILED, 0);
                m_step = STEP_FAILED;
            } else {
                g_memCardMaster.Notify(SAVEFLOW_FAILED, 0);
                m_step = STEP_FAILED;
            }
        } else {
            m_step = STEP_WAIT_DEVICE;
        }
        break;
    case STATEMSG_UPDATE :
        switch (m_step) {
        case STEP_WAIT_DEVICE :
            result = g_saveDevice.Poll(SAVEPOLL_WAIT, (DWORD *) & msg);
            if (result != SAVESTATE_IDLE) {
                if (result == SAVESTATE_ERROR) {
                    if (3 != g_saveDevice.m_error) {
                        g_memCardMaster.Notify(SAVEFLOW_FAILED, 0);
                        m_step = STEP_FAILED;
                    } else {
                        g_memCardMaster.Notify(SAVEFLOW_FAILED, 0);
                        m_step = STEP_FAILED;
                    }
                }
            } else {
                g_memCardMaster.Notify(SAVEFLOW_FAILED, 0);
                m_step = STEP_FAILED;
            }
            break;
        case STEP_WORKING :
            result = g_saveDevice.Poll(SAVEPOLL_WAIT, (DWORD *) & msg);
            if (result == SAVESTATE_FORMATTING) {
                break;
            }
            if (result == SAVESTATE_ERROR) {
                g_memCardMaster.Notify(SAVEFLOW_FAILED, 0);
                m_step = STEP_FAILED;
            } else if (result == SAVESTATE_IDLE) {
                g_memCardMaster.Notify(SAVEFLOW_DONE, 0);
                m_step = STEP_DONE;
            }
            break;
        }
        break;
    }
}
