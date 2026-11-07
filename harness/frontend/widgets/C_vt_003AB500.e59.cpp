// Stand-ins for 0xE59A0 (p221_fe): the net session, the lobby's score tables, 0xE5570, 0x2B3B0 and the
// game-mode slot 58 reached through g_game.current->mode.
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

// 0x0FE590: inlined into 0xE59A0 (declared inline in the original); `extern inline` emits the out-of-line copy
// 0xE5570 calls (esc514/esc607)
extern inline SNetSlot *CNetSession::FindSlot(int id)
{
    for (int i = 0; i < m_numSlots; i++) {
        if (id == m_slots[i].id)
            return &m_slots[i];
    }
    return 0;
}

static void (*volatile g_e59Clob)();
static volatile int g_e59Sink[4];

// 0x2B3B0: key/id on the stack, ret 8; returns the place.
int __stdcall Func_2B3B0(int key, int id)
{
    CONV_STACK(key);
    CONV_STACK(id);
    g_e59Sink[1] = key + id;
    g_e59Clob();
    return g_e59Sink[2];
}

// esc607: no longer pinned: the member-pointer pin made the copy plain thiscall (ECX + stack, ret 4); `extern
// inline` on the definition above emits the COMDAT without taking its address, so 0xE5570's out-of-line call
// (LobbyFindSlot, under inline_depth(0)) gets the game's this=ESI/id=EDI (0xE5570 370 -> 235, 0xE59A0 kept).
// esc359: the pin forces plain thiscall (ECX + stack) on the copy 0xE5570 calls (game ESI/EDI), but dropping it
// loses 0xE59A0's MATCH (0 -> 72) and leaves 0xE5570 at 404 (with plain `inline` nothing emits the body).

// 0x1B2C60 Utf8ToUnicode (for 0xE5570): dst=EAX, src=EDX (second argument of a pinned __fastcall sink), size on the stack.
#include "cg1/unicode.h"
static void __fastcall E59Utf8Sink(int a, const char *src) { g_e59Sink[3] += *src + a; }
PIN_FUNC(E59Utf8Sink);
static void *volatile g_e59Esc2[1];
void Utf8ToUnicode(const char *src, UTF16 *dst, int size)
{
    CONV_STACK(size);
    g_e59Esc2[0] = dst;
    E59Utf8Sink(1, src);
    g_e59Clob();
    g_e59Sink[3] += size;
}
