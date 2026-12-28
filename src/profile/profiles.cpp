// Saving and loading of the three profiles: the save job with its three slots and the states of the save flow, which work
// with the memory card or hard disk step by step so that the game never waits. How a step ended is told with Notify.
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

// The states of the save flow: the hash of each one's name and its offset in CSaveFlowMasterObject below.
extern const CStateEntry g_memCardSlaveStates[7] = { { 0x93D12267889D607Fui64, 24 }, { 0x93D12267661960F7ui64, 48 }, { 0x93D1226773392A6Fui64, 80 }, { 0x93D12267C53B0B63ui64, 112 }, { 0x93D122679C8FCA23ui64, 144 }, { 0x93D1226778721623ui64, 176 }, { 0x0000000000000000ui64, 0 } }; // 0x00384F68, read by CSaveJob::Init 0x18650

extern const char *g_slotDefaultName;                    // 0x004A1C7C (records.cpp)
extern char g_slotNameBuf[32];                           // 0x004A1C80
const char *g_slotNames[3] = { "Profile 1", "Profile 2", "Profile 3" }; // 0x003C849C
extern char *g_slotData;                                 // 0x003C838C &g_saveGame (app/worldtime.cpp)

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
    m_blocks[0].size = 0xEA00;
    m_blocks[1].name = (int) g_slotNames[1];
    m_blocks[1].size = 0xEA00;
    m_blocks[1].index = 1;
    m_blocks[1].data = base + 0xEA00 + 0x1C;
    m_blocks[2].name = (int) g_slotNames[2];
    m_blocks[2].size = 0xEA00;
    c0[2].index = 2;
    c0[2].data = base + 2 * 0xEA00 + 0x1C;
    m_current.name = (int) g_slotNames[0];
    m_current.data = base + 0x1C;
    m_current.size = 0xEA00;
    m_current.index = 0;
    g_slotDefaultName = g_slotNames[0];
    Init();
    m_clustersFree = g_saveDevice.m_freeClusters;
    unsigned cluster = XGetDiskClusterSize("u:\\");
    m_clusterSize = cluster;
    m_clustersNeeded = (0xEA00 + cluster - 1) / cluster + 2;
    m_bytes = m_clustersNeeded * cluster;
}

// FUNCTION: 0x00021ce0
// Starts saving profile `slot`. If the slot's file on the disc is damaged (status 2) nothing is saved: the save flows go back to
// idle and the menu is told that saving failed (0x34).
void CSaveJob::StartSlot(int slot, const unsigned short *name, int resetProfile)
{
    if (m_blocks[slot].status == 2) {
        ResetSaveFlows();
        if (g_menuFlow.m_current)
            g_menuFlow.m_current->OnMessage(5, g_menuFlow.m_context, 0x34, 0);
        return;
    }
    m_current.name = (int)g_slotNames[slot];
    m_current.data = g_slotData + slot * 0xEA00 + 0x1C;
    m_current.size = 0xEA00;
    m_current.index = slot;
    Start(name, resetProfile, slot);
}

// FUNCTION: 0x00021d50 ?OnMessage@CNullState@@UAEXHHHH@Z
void CNullState::OnMessage(int, int, int, int)
{
}

// FUNCTION: 0x00021d60 ?OnMessage@CB3MCSlaveCheckForCardState@@UAEXHHHH@Z
// Save-flow state that polls the device (the poll's out-size reuses the message argument): the
// flow is told how a failed poll ended.
void CB3MCSlaveCheckForCardState::OnMessage(int msg, int context, int a, int b)
{
    int result;
    switch (msg) {
    case STATEMSG_ENTER:
        if (g_saveDevice.m_state != SAVESTATE_IDLE && g_saveDevice.m_state != SAVESTATE_ERROR)
            g_saveDevice.Poll(1, 0);
        g_saveDevice.Poll(0, (DWORD *)&msg);
        break;
    case STATEMSG_UPDATE:
        result = g_saveDevice.Poll(0, (DWORD *)&msg);
        if (result != SAVESTATE_IDLE) {
            if (result == SAVESTATE_ERROR) {
                switch (g_saveDevice.m_error) {
                case 1:
                    g_memCardMaster.Notify(1, 0);
                    break;
                case 2:
                    g_memCardMaster.Notify(3, 0);
                    break;
                case 3:
                    g_memCardMaster.Notify(2, 0);
                    break;
                case 9:
                    g_memCardMaster.Notify(0, 0);
                    break;
                default:
                    if (g_memCardMaster.m_current)
                        g_memCardMaster.m_current->OnMessage(STATEMSG_NOTIFY, g_memCardMaster.m_context, 4, 0);
                    break;
                }
            }
        } else {
            if (g_memCardMaster.m_current)
                g_memCardMaster.m_current->OnMessage(STATEMSG_NOTIFY, g_memCardMaster.m_context, 0, 0);
        }
        break;
    }
}

// FUNCTION: 0x00021eb0 ?OnMessage@CB3MCSlaveExistingDataSizeCheckState@@UAEXHHHH@Z
// Save-flow state that looks for the file of each profile slot and whether it has the right size: ENTER sets the job
// up over the current unit, UPDATE advances m_step (the poll's out-size reuses the message argument).
void CB3MCSlaveExistingDataSizeCheckState::OnMessage(int msg, int context, int a, int b)
{
    switch (msg) {
    case STATEMSG_ENTER:
        if (g_saveDevice.m_state != SAVESTATE_IDLE && g_saveDevice.m_state != SAVESTATE_ERROR)
            g_saveDevice.Poll(1, 0);
        g_saveJob.m_blocksEnd = &g_saveJob.m_current;
        g_saveJob.m_block = &g_saveJob.m_blocks[0];
        g_saveJob.m_maxSize = g_saveDevice.m_current->m_maxSize;
        m_step = 1;
        break;
    case STATEMSG_UPDATE:
        switch (m_step) {
        case 3:
            g_saveJob.m_block = (SSaveBlock *)g_saveJob.m_block + 1;
            if ((SSaveBlock *)g_saveJob.m_block < (SSaveBlock *)g_saveJob.m_blocksEnd) {
                m_step = 1;
        case 1:
        notFoundYet:
                g_saveDevice.m_current->m_error = 0;
                ((SSaveBlock *)g_saveJob.m_block)->status = 0;
                if (!g_saveDevice.FindSave(CopySlotName((const char **)g_saveJob.m_block))) {
        notFound:
                    ((SSaveBlock *)g_saveJob.m_block)->status = 1;
                    g_saveDevice.m_current->m_error = 0;
                    m_step = 3;
                    return;
                }
                m_step = 2;
                return;
            }
            m_step = 4;
            g_memCardMaster.Notify(5, 0);
            return;
        case 2: {
            int result = g_saveDevice.Poll(0, (DWORD *)&msg);
            switch (result) {
            case SAVESTATE_ERROR:
                if (g_saveDevice.m_error == SAVEERR_NOT_FOUND)
                    goto notFound;
                g_memCardMaster.Notify(6, 0);
                m_step = 0;
                return;
            case SAVESTATE_IDLE:
                if (msg != (int)((SSaveBlock *)g_saveJob.m_block)->size)
                    ((SSaveBlock *)g_saveJob.m_block)->status = 2;
                m_step = 3;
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
// ENTER cancels any device I/O and opens the current slot's file (CreateSave mode 2) unless the
// SetState arg says it is open (then step 4 re-creates it with mode 4 once the device is idle or
// reports error 9). UPDATE writes the block, closes the file, steps m_block to m_blocksEnd, then reloads the
// written slot into g_saveGame and notifies 0xC; any device error notifies 0xA (failed).
void CB3MCSlaveSavingState::OnMessage(int msg, int context, int a, int b)
{
    int result;
    switch (msg) {
    case STATEMSG_UPDATE:
        switch (m_step) {
        case 4:
            result = g_saveDevice.Poll(0, (DWORD *)&msg);
            if (result == 0xA)
                return;
            if (result == SAVESTATE_ERROR) {
                if (g_saveDevice.m_error != 9) {
                    g_memCardMaster.Notify(0xA, 0);
                    m_step = 5;
                    return;
                }
            } else if (result != SAVESTATE_IDLE)
                return;
            if (!g_saveDevice.CreateSave(CopySlotName((const char **)g_saveJob.m_block), 4)) {
                g_memCardMaster.Notify(0xA, 0);
                m_step = 5;
                return;
            }
            m_step = 1;
            return;
        case 1:
            result = g_saveDevice.Poll(0, (DWORD *)&msg);
            if (result == 4)
                return;
            if (result == SAVESTATE_ERROR) {
                g_memCardMaster.Notify(0xA, 0);
                m_step = 5;
                return;
            }
            if (result != SAVESTATE_IDLE)
                return;
            if (!g_saveDevice.Write(((SSaveBlock *)g_saveJob.m_block)->data, ((SSaveBlock *)g_saveJob.m_block)->size, 0)) {
                g_memCardMaster.Notify(0xA, 0);
                m_step = 5;
                return;
            }
            m_step = 2;
            return;
        case 2:
            result = g_saveDevice.Poll(0, (DWORD *)&msg);
            if (result == 8)
                return;
            if (result == SAVESTATE_ERROR) {
                g_memCardMaster.Notify(0xA, 0);
                m_step = 5;
                return;
            }
            if (result != SAVESTATE_IDLE)
                return;
            if (!g_saveDevice.Close()) {
                g_memCardMaster.Notify(0xA, 0);
                m_step = 5;
                return;
            }
            m_step = 3;
            return;
        case 3:
            result = g_saveDevice.Poll(0, (DWORD *)&msg);
            if (result == 5)
                return;
            if (result == SAVESTATE_ERROR) {
                g_memCardMaster.Notify(0xA, 0);
                m_step = 5;
                return;
            }
            if (result != SAVESTATE_IDLE)
                return;
            g_saveJob.m_block = (SSaveBlock *)g_saveJob.m_block + 1;
            if ((SSaveBlock *)g_saveJob.m_block < (SSaveBlock *)g_saveJob.m_blocksEnd)
                return;
            g_saveGame.Load(g_saveJob.m_slot);
            g_saveJob.m_loadedSlot = g_saveJob.m_slot;
            g_memCardMaster.Notify(0xC, 0);
            m_step = 6;
            return;
        }
        return;
    case STATEMSG_ENTER:
        if (g_saveDevice.m_state != SAVESTATE_IDLE && g_saveDevice.m_state != SAVESTATE_ERROR)
            g_saveDevice.Poll(1, 0);
        m_fileOpen = b;
        g_saveDevice.m_current->m_error = 0;
        g_saveDevice.Poll(0, (DWORD *)&msg);
        if (m_fileOpen) {
            CopySlotName((const char **)g_saveJob.m_block);
            m_step = 4;
            return;
        }
        if (!g_saveDevice.CreateSave(CopySlotName((const char **)g_saveJob.m_block), 2)) {
            if (g_memCardMaster.m_current)
                g_memCardMaster.m_current->OnMessage(STATEMSG_NOTIFY, g_memCardMaster.m_context, 0xA, 0);
            m_step = 5;
            return;
        }
        m_step = 1;
        return;
    }
}

static __forceinline void ClearSaveBlock(SSaveBlock *blk)
{
    memset(blk->data, 0, blk->size);
}

// FUNCTION: 0x000222c0 ?OnMessage@CB3MCSlaveLoadingState@@UAEXHHHH@Z
// ENTER cancels any device I/O and points the job at the three slot blocks; UPDATE opens each slot's
// file (status: 0 = unknown, 1 = no file, 2 = invalid), reads it into the block, closes it and validates
// it (CSaveGame::Validate 2 = invalid: the block is cleared). Notify 0x10 when all are read, 0xF on a
// device error.
void CB3MCSlaveLoadingState::OnMessage(int msg, int context, int a, int b)
{
    int result;
    switch (msg) {
    case STATEMSG_UPDATE:
        switch (m_step) {
        case 0:
            g_saveJob.m_block = (SSaveBlock *)g_saveJob.m_block + 1;
            if ((SSaveBlock *)g_saveJob.m_block < (SSaveBlock *)g_saveJob.m_blocksEnd) {
                m_step = 1;
        case 1:
                g_saveDevice.m_current->m_error = 0;
                if (((SSaveBlock *)g_saveJob.m_block)->status == 0) {
                    if (!g_saveDevice.CreateSave(CopySlotName((const char **)g_saveJob.m_block), 1))
                        ((SSaveBlock *)g_saveJob.m_block)->status = 1;
                    else
                        m_step = 2;
                }
                if (((SSaveBlock *)g_saveJob.m_block)->status == 2)
                    ClearSaveBlock((SSaveBlock *)g_saveJob.m_block);
                if (((SSaveBlock *)g_saveJob.m_block)->status != 0)
                    m_step = 0;
                return;
            }
            m_step = 6;
            g_memCardMaster.Notify(0x10, 0);
            return;
        case 2:
            result = g_saveDevice.Poll(0, (DWORD *)&msg);
            if (result == 4)
                return;
            if (result == SAVESTATE_ERROR) {
                g_memCardMaster.Notify(0xF, 0);
                m_step = 5;
                return;
            }
            if (result != SAVESTATE_IDLE)
                return;
            if (!g_saveDevice.Read(((SSaveBlock *)g_saveJob.m_block)->data, ((SSaveBlock *)g_saveJob.m_block)->size, 0)) {
                g_memCardMaster.Notify(0xF, 0);
                m_step = 5;
                return;
            }
            m_step = 3;
            return;
        case 3:
            result = g_saveDevice.Poll(0, (DWORD *)&msg);
            if (result == 7)
                return;
            if (result == SAVESTATE_ERROR) {
                g_memCardMaster.Notify(0xF, 0);
                m_step = 5;
                return;
            }
            if (result != SAVESTATE_IDLE)
                return;
            if (!g_saveDevice.Close()) {
                g_memCardMaster.Notify(0xF, 0);
                m_step = 5;
                return;
            }
            m_step = 4;
            return;
        case 4:
            result = g_saveDevice.Poll(0, (DWORD *)&msg);
            if (result == 5)
                return;
            if (result == SAVESTATE_ERROR) {
                g_memCardMaster.Notify(0xF, 0);
                m_step = 5;
                return;
            }
            if (result != SAVESTATE_IDLE)
                return;
            switch (g_saveGame.Validate(((SSaveBlock *)g_saveJob.m_block)->index)) {
            case 2:                     // invalid: forget the block
                ((SSaveBlock *)g_saveJob.m_block)->status = 2;
                ClearSaveBlock((SSaveBlock *)g_saveJob.m_block);
                break;
            }
            m_step = 0;
            return;
        }
        return;
    case STATEMSG_ENTER:
        if (g_saveDevice.m_state != SAVESTATE_IDLE && g_saveDevice.m_state != SAVESTATE_ERROR)
            g_saveDevice.Poll(1, 0);
        g_saveJob.m_blocksEnd = &g_saveJob.m_current;
        g_saveJob.m_block = &g_saveJob.m_blocks[0];
        m_step = 1;
        return;
    }
}

// The save flow's slave, g_memCardSlave, with its six states (the name "master" is wrong; g_memCardSlaveStates above holds
// their offsets). The other files declare it with a base class, so the names they use are aliases of this object.
class CSaveFlowMasterObject : public CMemCardSlaveView
{
public:
    CNullState m_idle;               // +0x18
    CB3MCSlaveCheckForCardState m_cancel;             // +0x30
    CB3MCSlaveExistingDataSizeCheckState m_find;               // +0x50
    CB3MCSlaveSavingState m_saving;             // +0x70
    CB3MCSlaveLoadingState m_load;               // +0x90
    CB3MCSlaveFormattingState m_check;              // +0xB0
};
typedef char CheckSize_CSaveFlowMasterObject[sizeof(CSaveFlowMasterObject) == 0xD0 ? 1 : -1];
CSaveFlowMasterObject g_saveFlowMasterObject;            // 0x003F9A30
#pragma comment(linker, "/alternatename:?g_memCardSlave@@3VCStateMachine@@A=?g_saveFlowMasterObject@@3VCSaveFlowMasterObject@@A")
#pragma comment(linker, "/alternatename:?g_memCardSlave@@3VCMemCardSlaveView@@A=?g_saveFlowMasterObject@@3VCSaveFlowMasterObject@@A")
