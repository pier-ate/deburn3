// Harness driver for src/game/game_007.cpp: a derived override handles some types itself and
// forwards the rest to the base (0x23A60: mov [esp+4],edx; jmp 0x19460).
#include "game/statustable.h"

struct CModeStatus : CStatusTable
{
    char m_pad[0x99c - sizeof(CStatusTable)];
    int  m_99c;
    char m_pad2[0x9ac - 0x9a0];
    int  m_9ac;

    virtual void SetDone(int type, int index)
    {
        switch (type) {
        case 30:
            if (mode == 2)
                m_9ac = kStatusDone;
            else
                m_99c = kStatusDone;
            return;
        }
        CStatusTable::SetDone(type, index);
    }
};

CModeStatus g_status;

extern "C" __declspec(dllexport) void HarnessEntry(CStatusTable *t, int type, int i)
{
    t->SetDone(type, i);
}
