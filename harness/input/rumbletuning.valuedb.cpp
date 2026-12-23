// The ValueDB registry (cg1 valuedb.cpp, 12/12 matched) and the stand-ins its own driver uses,
// copied from harness/cg1/valuedb/valuedb.drv.cpp.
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

CValueDB  g_valueDBObj;         // instantiates the vtable
// g_valueDB: rumbletuning.vdbptr.nogl.cpp

#include "../../src/cg1/valuedb/valuedb.cpp"
