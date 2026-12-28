// Saving and loading of the three profiles: the save job with its three slots and the states of the save flow, which work with
// the save device one step per update. The game does wait: a step whose reading or writing still goes on stands still until it
// is done (SAVEPOLL_WAIT). How a step ended is told with Notify.
#include "core/consts/barrier.h"
#include "core/consts/frametime.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "game/input.h"
#include "game/savegame.h"
#include "net/netsession_min.h"
#include "gamemodes/savestate.h"
#include "cg1/statemachine.h"
#include <xtl.h>

// The states of the save flow: the hash of each one's name and its offset in CSaveFlowSlaveObject below.
extern const CStateEntry g_memCardSlaveStates[7] = { { MCSTATE_SLAVE_IDLE, 24 }, { MCSTATE_SLAVE_CARD_CHECK, 48 }, { MCSTATE_SLAVE_DATA_SIZE_CHECK, 80 }, { MCSTATE_SLAVE_SAVING, 112 }, { MCSTATE_SLAVE_LOADING, 144 }, { MCSTATE_SLAVE_FORMATTING, 176 }, { 0x0000000000000000ui64, 0 } }; // 0x00384F68, read by CSaveJob::Init 0x18650

extern const char *g_slotDefaultName;                    // 0x004A1C7C (records.cpp)
extern char g_slotNameBuf[32];                           // 0x004A1C80
const char *g_slotNames[3] = { "Profile 1", "Profile 2", "Profile 3" }; // 0x003C849C
extern char *g_slotData;                                 // 0x003C838C &g_saveGame (app/oneplayerstage.cpp)

#include <string.h>

// FUNCTION: 0x00021be0
// Copies a name (or the default when empty) into the shared name buffer.
char *CopySlotName(const char **name)
{
    const char *s = *name;
    if (*s == 0) {
        char *d = g_slotNameBuf;
        const char *q = g_slotDefaultName;
        char c;
        int off = d - q;
        do {
            c = *q;
            *(char *)(q + off) = c;
            q++;
        } while (c);
        return g_slotNameBuf;
    }
    char c;
    char *d = g_slotNameBuf;
    do {
        c = *s;
        s++;
        *d = c;
        d++;
    } while (c);
    return g_slotNameBuf;
}

// FUNCTION: 0x00021c20
// Lay out the three profile slots in the save file, size the file in whole disk clusters.
void CSaveJob::Setup()
{
    SSaveBlock *c0 = m_blocks;
    m_blocks[0].name = (int) g_slotNames[0];
    char *base = g_slotData;
    m_blocks[0].index = 0;
    m_blocks[0].data = base + 0x1C;
    m_blocks[0].size = kSaveSlotSize;
    m_blocks[1].name = (int) g_slotNames[1];
    m_blocks[1].size = kSaveSlotSize;
    m_blocks[1].index = 1;
    m_blocks[1].data = base + kSaveSlotSize + 0x1C;
    m_blocks[2].name = (int) g_slotNames[2];
    m_blocks[2].size = kSaveSlotSize;
    c0[2].index = 2;
    c0[2].data = base + 2 * kSaveSlotSize + 0x1C;
    m_current.name = (int) g_slotNames[0];
    m_current.data = base + 0x1C;
    m_current.size = kSaveSlotSize;
    m_current.index = 0;
    g_slotDefaultName = g_slotNames[0];
    Init();
    m_clustersFree = g_saveDevice.m_freeClusters;
    unsigned cluster = XGetDiskClusterSize("u:\\");
    m_clusterSize = cluster;
    m_clustersNeeded = (kSaveSlotSize + cluster - 1) / cluster + 2;
    m_bytes = m_clustersNeeded * cluster;
}

// FUNCTION: 0x00021ce0
// Starts saving profile `slot`. If the slot's file is damaged nothing is saved: the save flows go back to idle and the menu is
// told that saving failed.
void CSaveJob::StartSlot(int slot, const unsigned short *name, int resetProfile)
{
    if (m_blocks[slot].status == SLOTSTATUS_DAMAGED) {
        ResetSaveFlows();
        if (g_menuFlow.m_current)
            g_menuFlow.m_current->OnMessage(STATEMSG_NOTIFY, g_menuFlow.m_context, SAVEEVENT_SAVE_FAILED, 0);
        return;
    }
    m_current.name = (int)g_slotNames[slot];
    m_current.data = g_slotData + slot * kSaveSlotSize + 0x1C;
    m_current.size = kSaveSlotSize;
    m_current.index = slot;
    Start(name, resetProfile, slot);
}

// FUNCTION: 0x00021d50 ?OnMessage@CNullState@@UAEXHHHH@Z
void CNullState::OnMessage(int, int, int, int)
{
}

// FUNCTION: 0x00021d60 ?OnMessage@CB3MCSlaveCheckForCardState@@UAEXHHHH@Z
// Asks the save device until it answers, and tells the save flow whether it is ready, missing or broken. "Not found" means ready
// too: the device is there, only the file is not. (The poll's out-size reuses the message argument.)
void CB3MCSlaveCheckForCardState::OnMessage(int msg, int context, int a, int b)
{
    int result;
    switch (msg) {
    case STATEMSG_ENTER:
        if (g_saveDevice.m_state != SAVESTATE_IDLE && g_saveDevice.m_state != SAVESTATE_ERROR)
            g_saveDevice.Poll(SAVEPOLL_LOOK, 0);
        g_saveDevice.Poll(SAVEPOLL_WAIT, (DWORD *)&msg);
        break;
    case STATEMSG_UPDATE:
        result = g_saveDevice.Poll(SAVEPOLL_WAIT, (DWORD *)&msg);
        if (result != SAVESTATE_IDLE) {
            if (result == SAVESTATE_ERROR) {
                switch (g_saveDevice.m_error) {
                case SAVEERR_NO_DEVICE:
                    g_memCardMaster.Notify(SAVEFLOW_NO_DEVICE, 0);
                    break;
                case 2:
                    g_memCardMaster.Notify(3, 0);
                    break;
                case 3:
                    g_memCardMaster.Notify(2, 0);
                    break;
                case SAVEERR_NOT_FOUND:
                    g_memCardMaster.Notify(SAVEFLOW_DEVICE_READY, 0);
                    break;
                default:
                    if (g_memCardMaster.m_current)
                        g_memCardMaster.m_current->OnMessage(STATEMSG_NOTIFY, g_memCardMaster.m_context, SAVEFLOW_DEVICE_ERROR, 0);
                    break;
                }
            }
        } else {
            if (g_memCardMaster.m_current)
                g_memCardMaster.m_current->OnMessage(STATEMSG_NOTIFY, g_memCardMaster.m_context, SAVEFLOW_DEVICE_READY, 0);
        }
        break;
    }
}

// FUNCTION: 0x00021eb0 ?OnMessage@CB3MCSlaveExistingDataSizeCheckState@@UAEXHHHH@Z
// Save-flow state that looks for the file of each profile slot and whether it has the right size: ENTER sets the job
// up over the current unit, UPDATE advances m_step (the poll's out-size reuses the message argument).
// The gotos must stay: the next slot and a slot without a file go on in the arm of another step.
void CB3MCSlaveExistingDataSizeCheckState::OnMessage(int msg, int context, int a, int b)
{
    switch (msg) {
    case STATEMSG_ENTER:
        if (g_saveDevice.m_state != SAVESTATE_IDLE && g_saveDevice.m_state != SAVESTATE_ERROR)
            g_saveDevice.Poll(SAVEPOLL_LOOK, 0);
        g_saveJob.m_blocksEnd = &g_saveJob.m_current;
        g_saveJob.m_block = &g_saveJob.m_blocks[0];
        g_saveJob.m_maxSize = g_saveDevice.m_current->m_maxSize;
        m_step = STEP_LOOK;
        break;
    case STATEMSG_UPDATE:
        switch (m_step) {
        case STEP_NEXT:
            g_saveJob.m_block = (SSaveBlock *)g_saveJob.m_block + 1;
            if ((SSaveBlock *)g_saveJob.m_block < (SSaveBlock *)g_saveJob.m_blocksEnd) {
                m_step = STEP_LOOK;
        case STEP_LOOK:
        notFoundYet:
                g_saveDevice.m_current->m_error = 0;
                ((SSaveBlock *)g_saveJob.m_block)->status = SLOTSTATUS_OK;
                if (!g_saveDevice.FindSave(CopySlotName((const char **)g_saveJob.m_block))) {
        notFound:
                    ((SSaveBlock *)g_saveJob.m_block)->status = SLOTSTATUS_NO_FILE;
                    g_saveDevice.m_current->m_error = 0;
                    m_step = STEP_NEXT;
                    return;
                }
                m_step = STEP_ANSWER;
                return;
            }
            m_step = STEP_DONE;
            g_memCardMaster.Notify(SAVEFLOW_SLOTS_CHECKED, 0);
            return;
        case STEP_ANSWER: {
            int result = g_saveDevice.Poll(SAVEPOLL_WAIT, (DWORD *)&msg);
            switch (result) {
            case SAVESTATE_ERROR:
                if (g_saveDevice.m_error == SAVEERR_NOT_FOUND)
                    goto notFound;
                g_memCardMaster.Notify(SAVEFLOW_CHECK_FAILED, 0);
                m_step = STEP_FAILED;
                return;
            case SAVESTATE_IDLE:
                if (msg != (int)((SSaveBlock *)g_saveJob.m_block)->size)
                    ((SSaveBlock *)g_saveJob.m_block)->status = SLOTSTATUS_DAMAGED;
                m_step = STEP_NEXT;
                return;
            case SAVESTATE_FOUND:
                return;
            }
            break;
        }
        }
        break;
    }
}
// FUNCTION: 0x00022040 ?OnMessage@CB3MCSlaveSavingState@@UAEXHHHH@Z
// Writes the current profile slot, one step per update. ENTER waits until the device has finished what it was doing. With SetState's
// argument, which every caller sets, the next update makes the slot's file anew; without it ENTER opens the file as it is. Then the
// block is written, the file closed, and the slot loaded into the game. Any error of the device ends the save: SAVEFLOW_SAVE_FAILED.
void CB3MCSlaveSavingState::OnMessage(int msg, int context, int a, int b)
{
    int result;
    switch (msg) {
    case STATEMSG_UPDATE:
        switch (m_step) {
        case STEP_RECREATE:
            result = g_saveDevice.Poll(SAVEPOLL_WAIT, (DWORD *)&msg);
            if (result == 0xA)          // no such state is known
                return;
            if (result == SAVESTATE_ERROR) {
                if (g_saveDevice.m_error != SAVEERR_NOT_FOUND) {
                    g_memCardMaster.Notify(SAVEFLOW_SAVE_FAILED, 0);
                    m_step = STEP_FAILED;
                    return;
                }
            } else if (result != SAVESTATE_IDLE)
                return;
            if (!g_saveDevice.CreateSave(CopySlotName((const char **)g_saveJob.m_block), SAVEMODE_RECREATE)) {
                g_memCardMaster.Notify(SAVEFLOW_SAVE_FAILED, 0);
                m_step = STEP_FAILED;
                return;
            }
            m_step = STEP_WRITE;
            return;
        case STEP_WRITE:
            result = g_saveDevice.Poll(SAVEPOLL_WAIT, (DWORD *)&msg);
            if (result == SAVESTATE_OPEN)
                return;
            if (result == SAVESTATE_ERROR) {
                g_memCardMaster.Notify(SAVEFLOW_SAVE_FAILED, 0);
                m_step = STEP_FAILED;
                return;
            }
            if (result != SAVESTATE_IDLE)
                return;
            if (!g_saveDevice.Write(((SSaveBlock *)g_saveJob.m_block)->data, ((SSaveBlock *)g_saveJob.m_block)->size, 0)) {
                g_memCardMaster.Notify(SAVEFLOW_SAVE_FAILED, 0);
                m_step = STEP_FAILED;
                return;
            }
            m_step = STEP_CLOSE;
            return;
        case STEP_CLOSE:
            result = g_saveDevice.Poll(SAVEPOLL_WAIT, (DWORD *)&msg);
            if (result == SAVESTATE_WRITING)
                return;
            if (result == SAVESTATE_ERROR) {
                g_memCardMaster.Notify(SAVEFLOW_SAVE_FAILED, 0);
                m_step = STEP_FAILED;
                return;
            }
            if (result != SAVESTATE_IDLE)
                return;
            if (!g_saveDevice.Close()) {
                g_memCardMaster.Notify(SAVEFLOW_SAVE_FAILED, 0);
                m_step = STEP_FAILED;
                return;
            }
            m_step = STEP_NEXT;
            return;
        case STEP_NEXT:
            result = g_saveDevice.Poll(SAVEPOLL_WAIT, (DWORD *)&msg);
            if (result == SAVESTATE_CLOSED)
                return;
            if (result == SAVESTATE_ERROR) {
                g_memCardMaster.Notify(SAVEFLOW_SAVE_FAILED, 0);
                m_step = STEP_FAILED;
                return;
            }
            if (result != SAVESTATE_IDLE)
                return;
            g_saveJob.m_block = (SSaveBlock *)g_saveJob.m_block + 1;
            if ((SSaveBlock *)g_saveJob.m_block < (SSaveBlock *)g_saveJob.m_blocksEnd)
                return;
            g_saveGame.Load(g_saveJob.m_slot);
            g_saveJob.m_loadedSlot = g_saveJob.m_slot;
            g_memCardMaster.Notify(SAVEFLOW_SAVED, 0);
            m_step = STEP_DONE;
            return;
        }
        return;
    case STATEMSG_ENTER:
        if (g_saveDevice.m_state != SAVESTATE_IDLE && g_saveDevice.m_state != SAVESTATE_ERROR)
            g_saveDevice.Poll(SAVEPOLL_LOOK, 0);
        m_recreateFile = b;
        g_saveDevice.m_current->m_error = 0;
        g_saveDevice.Poll(SAVEPOLL_WAIT, (DWORD *)&msg);
        if (m_recreateFile) {
            CopySlotName((const char **)g_saveJob.m_block);
            m_step = STEP_RECREATE;
            return;
        }
        if (!g_saveDevice.CreateSave(CopySlotName((const char **)g_saveJob.m_block), SAVEMODE_WRITE)) {
            if (g_memCardMaster.m_current)
                g_memCardMaster.m_current->OnMessage(STATEMSG_NOTIFY, g_memCardMaster.m_context, SAVEFLOW_SAVE_FAILED, 0);
            m_step = STEP_FAILED;
            return;
        }
        m_step = STEP_WRITE;
        return;
    }
}

static __forceinline void ClearSaveBlock(SSaveBlock *blk)
{
    memset(blk->data, 0, blk->size);
}

// FUNCTION: 0x000222c0 ?OnMessage@CB3MCSlaveLoadingState@@UAEXHHHH@Z
// Reads the three profile slots, one step per update: opens a slot's file, reads it into the block, closes it and checks it; a
// damaged one is cleared. SAVEFLOW_SLOTS_READ when all are through, SAVEFLOW_LOAD_FAILED on an error of the device.
void CB3MCSlaveLoadingState::OnMessage(int msg, int context, int a, int b)
{
    int result;
    switch (msg) {
    case STATEMSG_UPDATE:
        switch (m_step) {
        case STEP_NEXT:
            g_saveJob.m_block = (SSaveBlock *)g_saveJob.m_block + 1;
            if ((SSaveBlock *)g_saveJob.m_block < (SSaveBlock *)g_saveJob.m_blocksEnd) {
                m_step = STEP_OPEN;
        case STEP_OPEN:
                g_saveDevice.m_current->m_error = 0;
                if (((SSaveBlock *)g_saveJob.m_block)->status == SLOTSTATUS_OK) {
                    if (!g_saveDevice.CreateSave(CopySlotName((const char **)g_saveJob.m_block), SAVEMODE_READ))
                        ((SSaveBlock *)g_saveJob.m_block)->status = SLOTSTATUS_NO_FILE;
                    else
                        m_step = STEP_READ;
                }
                if (((SSaveBlock *)g_saveJob.m_block)->status == SLOTSTATUS_DAMAGED)
                    ClearSaveBlock((SSaveBlock *)g_saveJob.m_block);
                if (((SSaveBlock *)g_saveJob.m_block)->status != SLOTSTATUS_OK)
                    m_step = STEP_NEXT;
                return;
            }
            m_step = STEP_DONE;
            g_memCardMaster.Notify(SAVEFLOW_SLOTS_READ, 0);
            return;
        case STEP_READ:
            result = g_saveDevice.Poll(SAVEPOLL_WAIT, (DWORD *)&msg);
            if (result == SAVESTATE_OPEN)
                return;
            if (result == SAVESTATE_ERROR) {
                g_memCardMaster.Notify(SAVEFLOW_LOAD_FAILED, 0);
                m_step = STEP_FAILED;
                return;
            }
            if (result != SAVESTATE_IDLE)
                return;
            if (!g_saveDevice.Read(((SSaveBlock *)g_saveJob.m_block)->data, ((SSaveBlock *)g_saveJob.m_block)->size, 0)) {
                g_memCardMaster.Notify(SAVEFLOW_LOAD_FAILED, 0);
                m_step = STEP_FAILED;
                return;
            }
            m_step = STEP_CLOSE;
            return;
        case STEP_CLOSE:
            result = g_saveDevice.Poll(SAVEPOLL_WAIT, (DWORD *)&msg);
            if (result == SAVESTATE_READING)
                return;
            if (result == SAVESTATE_ERROR) {
                g_memCardMaster.Notify(SAVEFLOW_LOAD_FAILED, 0);
                m_step = STEP_FAILED;
                return;
            }
            if (result != SAVESTATE_IDLE)
                return;
            if (!g_saveDevice.Close()) {
                g_memCardMaster.Notify(SAVEFLOW_LOAD_FAILED, 0);
                m_step = STEP_FAILED;
                return;
            }
            m_step = STEP_VALIDATE;
            return;
        case STEP_VALIDATE:
            result = g_saveDevice.Poll(SAVEPOLL_WAIT, (DWORD *)&msg);
            if (result == SAVESTATE_CLOSED)
                return;
            if (result == SAVESTATE_ERROR) {
                g_memCardMaster.Notify(SAVEFLOW_LOAD_FAILED, 0);
                m_step = STEP_FAILED;
                return;
            }
            if (result != SAVESTATE_IDLE)
                return;
            switch (g_saveGame.Validate(((SSaveBlock *)g_saveJob.m_block)->index)) {
            case SLOTCHECK_DAMAGED:
                ((SSaveBlock *)g_saveJob.m_block)->status = SLOTSTATUS_DAMAGED;
                ClearSaveBlock((SSaveBlock *)g_saveJob.m_block);
                break;
            }
            m_step = STEP_NEXT;
            return;
        }
        return;
    case STATEMSG_ENTER:
        if (g_saveDevice.m_state != SAVESTATE_IDLE && g_saveDevice.m_state != SAVESTATE_ERROR)
            g_saveDevice.Poll(SAVEPOLL_LOOK, 0);
        g_saveJob.m_blocksEnd = &g_saveJob.m_current;
        g_saveJob.m_block = &g_saveJob.m_blocks[0];
        m_step = STEP_OPEN;
        return;
    }
}

// The save flow's slave, g_memCardSlave, with its six states (g_memCardSlaveStates above holds their offsets). The other files declare it with a base class, so the names they use are aliases of this object.
class CSaveFlowSlaveObject : public CB3MemCardSlaveFSM
{
public:
    CNullState m_idle;               // +0x18
    CB3MCSlaveCheckForCardState m_checkForCard;             // +0x30
    CB3MCSlaveExistingDataSizeCheckState m_existingSizeCheck;               // +0x50
    CB3MCSlaveSavingState m_saving;             // +0x70
    CB3MCSlaveLoadingState m_loading;               // +0x90
    CB3MCSlaveFormattingState m_formatting;              // +0xB0
};
typedef char CheckSize_CSaveFlowSlaveObject[sizeof(CSaveFlowSlaveObject) == 0xD0 ? 1 : -1];
CSaveFlowSlaveObject g_saveFlowSlaveObject;            // 0x003F9A30
#pragma comment(linker, "/alternatename:?g_memCardSlave@@3VCStateMachine@@A=?g_saveFlowSlaveObject@@3VCSaveFlowSlaveObject@@A")