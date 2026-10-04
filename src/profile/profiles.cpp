// Rumble output, profiles and lock-record classes (config/tu_split.csv tu 30, 0x21B40-0x22520).
// The split notes this range may hold several TUs; 0x21B40 is an input function.
#include "game/input.h"
#include "game/savegame.h"
#include "net/netsession_min.h"

extern const char *g_slotDefaultName;   // 0x004A1C7C
extern char g_slotNameBuf[];            // 0x004A1C80
extern const char *const g_slotNames[]; // 0x003C849C
extern char *g_slotData;                // 0x003C838C

// FUNCTION: 0x00021b40
// Sends each active player's motor levels to their pad.
void CInput::OutputRumble()
{
    if (rumbleOff)
        return;
    for (unsigned p = 0; p < kNumPlayers; p++)
        SendRumble(p);
}

// FUNCTION: 0x00021be0
// Copies a name (or the default when empty) into the shared name buffer (placeholder name).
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

// FUNCTION: 0x00021ce0
// Start saving profile `slot` (placeholder name); a slot already being deleted resets the flows.
void CSaveJob::StartSlot(int slot, const unsigned short *name, int resetProfile)
{
    if (m_blocks[slot].m_10 == 2) {
        ResetSaveFlows();
        if (g_netEventSink)
            g_netEventSink->OnEvent(5, g_netEventArg, 0x34, 0);
        return;
    }
    m_current.m_00 = (int)g_slotNames[slot];
    m_current.data = g_slotData + slot * 0xEA00 + 0x1C;
    m_current.size = 0xEA00;
    m_current.index = slot;
    Start(name, resetProfile, slot);
}
