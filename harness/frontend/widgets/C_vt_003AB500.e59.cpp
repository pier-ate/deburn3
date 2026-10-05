// Stand-ins for 0xE59A0 (p221_fe): the net session, the lobby's score tables, 0xE5570, 0x2B3B0 and the
// game-mode slot 58 reached through g_race.current->mode.
#include "frontend/widgets/widget_standins.h"
#include "common/align.h"
#include "net/netsession_min.h"
#include "gamemodes/modec.h"
#include "gamemodes/gamemode.h"
#include "game/raceobj.h"
#include "../../gamemodes/moderules.standins.h"

extern "C" char g_netSessionStorage[0x30E00];
char g_netSessionStorage[0x30E00];
#pragma comment(linker, "/alternatename:?g_netSession@@3UCNetSession@@A=_g_netSessionStorage")
unsigned char g_playerOrder[8];
int g_playerScore[8];
bool g_fe_463D50, g_fe_463D51;
void *volatile g_e59Escape[] = { g_netSessionStorage, g_playerOrder, g_playerScore, &g_fe_463D50, &g_fe_463D51 };

// 0x0FE590: inlined into 0xE59A0 (declared inline in the original)
inline SNetSlot *CNetSession::FindSlot(int id)
{
    for (int i = 0; i < m_numSlots; i++) {
        if (id == m_slots[i].id)
            return &m_slots[i];
    }
    return 0;
}

static void (*volatile g_e59Clob)();
static volatile int g_e59Sink[4];

// 0xE5570: four stack args, ret 0x10; calls out.
void __stdcall Func_E5570(C_vt_003AB500 *w, int row, int index, int slot)
{
    CONV_STACK(w);
    CONV_STACK(row);
    CONV_STACK(index);
    CONV_STACK(slot);
    g_e59Sink[0] = (int)w + row + index + slot;
    g_e59Clob();
}

// 0x2B3B0: key/id on the stack, ret 8; returns the place.
int __stdcall Func_2B3B0(int key, int id)
{
    CONV_STACK(key);
    CONV_STACK(id);
    g_e59Sink[1] = key + id;
    g_e59Clob();
    return g_e59Sink[2];
}

// Keeps an out-of-line copy of the inline FindSlot for the linker.
SNetSlot *(CNetSession::*volatile g_e59FindPin)(int) = &CNetSession::FindSlot;
