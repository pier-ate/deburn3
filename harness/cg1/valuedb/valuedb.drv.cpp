// Harness driver for src/cg1/valuedb/valuedb.cpp.
#include <stdio.h>
#include "core/valuedb.h"
#include "cg1/hddfile.h"
#include "common/pin.h"
#include "common/conv.h"

static void (*volatile g_lib)(int);
const void *volatile g_escape;
extern "C" int sprintf(char *buf, const char *fmt, ...) { g_escape = buf; g_lib((int)fmt); return 0; }
PIN_FUNC(sprintf);

const int g_valueDBCrcTable[256] = { 1, 2, 3 };

// 0x249B0: the GtComm notify hook, `ret 4`.
void CValueRegistry::Notify(CValueEntry *) {}

// filedevice.cpp 0x1B33A0: this=ESI, path/flags on the stack (ret 8).
CFile *g_openResult;
CFile *CFileDevice::OpenFile(const char *path, unsigned int flags)
{
    CONV_STACK(path);
    CONV_STACK(flags);
    g_lib(m_numFiles);
    m_status = (int)path + flags;
    return g_openResult;
}
int CFileDevice::Slot0(int) { return 1; }
int CFileDevice::GetStatus() { return m_04; }
CFile *CFileDevice::GetFile(int) { return 0; }

struct CGameStub { char m_pad[0x7BFC]; CFileDevice *m_device; char m_pad2[0x83E0 - 0x7C00]; CValueDB m_vdb; };
CValueDB  g_valueDBObj;         // instantiates the vtable
CValueDB *g_valueDB = &g_valueDBObj;
float g_tune[4];
float g_min, g_max;
CValueEntry *g_entry;
bool g_ok;

extern "C" __declspec(dllexport) void HarnessEntry(int which, CGameStub *game, const char *s)
{
    CValueRegistry *r = &g_valueDB->m_registry;
    switch (which) {
    case 0:
        g_ok = game->m_vdb.Load(game->m_device, "Data/vdb.xml");                // 0x1652E
        break;
    case 1:
        g_entry = r->Register("Rumble", "Input/Rumble", s, 0);                   // 0x1F7E2
        g_entry->var = g_tune;
        g_entry->type = VALUE_INT;
        break;
    case 2:
        r->RegisterFloat("Name", "Group", &g_tune[1], s, g_min, g_max, 0, 0);   // 0x147B6
        break;
    case 3: {
        CValueEntry *e = r->Find(&g_tune[2]);                                   // 0x201AF
        if (e)
            r->Remove(e);
        break;
    }
    case 4:
        g_entry = r->Register("A", "B", s, 1);
        r->Apply(g_entry);
        break;
    }
}
