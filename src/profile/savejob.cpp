// The save job with its three profile slots (CSaveJob): their names, their places in the save file and the start of saving one. The states of
// the save flow are in profiles.cpp. That this is a file in front of it shows in the order of the texts (0x3AADC4-0x3AADEB).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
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
#include "game/input.h"
#include "game/savegame.h"
#include "net/netsession.h"
#include "gamemodes/savestate.h"
#include "cg1/statemachine.h"
#include <xtl.h>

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
    SSaveBlock *blocks = m_blocks;      // must stay: the last two stores of block 2 go through it
    m_blocks[0].name = g_slotNames[0];
    CSaveGame *save = reinterpret_cast<CSaveGame *>(g_slotData);
    m_blocks[0].index = 0;
    m_blocks[0].data = &save->m_slots[0];
    m_blocks[0].size = kSaveSlotSize;
    m_blocks[1].name = g_slotNames[1];
    m_blocks[1].size = kSaveSlotSize;
    m_blocks[1].index = 1;
    m_blocks[1].data = &save->m_slots[1];
    m_blocks[2].name = g_slotNames[2];
    m_blocks[2].size = kSaveSlotSize;
    blocks[2].index = 2;
    blocks[2].data = &save->m_slots[2];
    m_current.name = g_slotNames[0];
    m_current.data = &save->m_slots[0];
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
    m_current.name = g_slotNames[slot];
    m_current.data = &reinterpret_cast<CSaveGame *>(g_slotData)->m_slots[slot];
    m_current.size = kSaveSlotSize;
    m_current.index = slot;
    Start(name, resetProfile, slot);
}
