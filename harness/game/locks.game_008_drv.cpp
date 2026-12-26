// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/game/game_008.cpp: a derived override handles types 4..32 itself and
// forwards the rest to the base (0x23B68: mov [esp+4],edx; jmp 0x196F0).
#include "game/statustable.h"

struct CModeStatus : CStatusTable
{
    char m_pad[0x994 - sizeof(CStatusTable)];
    int  m_994;
    char m_pad2[0x9a4 - 0x998];
    int  m_9a4;
    char m_pad3[0x9b4 - 0x9a8];
    int  m_9b4;
    char m_pad4[0x9c4 - 0x9b8];
    int  m_9c4, m_9c8[3], m_9d4, m_9d8[3], m_9e4;

    virtual int GetValue(int type)
    {
        switch (type) {
        case 4:  return m_994;
        case 10: return m_9c4;
        case 20: return m_9d4;
        case 32: return m_9e4;
        case 25:
            if (mode == 0)
                return m_9b4;
            if (mode == 2)
                return m_9b4;
            return m_9a4;
        }
        return CStatusTable::GetValue(type);
    }
};
extern CModeStatus g_status;

extern "C" __declspec(dllexport) int HarnessEntry_game_008(CStatusTable *t, int type)
{
    return t->GetValue(type);
}
