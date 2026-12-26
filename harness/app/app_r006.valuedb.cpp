// The harness of src/app/feloadtask.cpp, which this file was part of (q2x, tools/filesplit.py).
// The real ValueDB registry as the RegisterFloat callee of CB3FrontEnd::Reset.
// The real ValueDB registry (src/cg1/valuedb/valuedb.cpp, matched) as the callee of the
// vehicle-audio registration code, with the stand-ins its own harness uses for the file side.
#include "../../src/cg1/valuedb/valuedb.cpp"
#include "../../src/cg1/valuedb/valuedb_001.cpp"
#include "common/pin.h"
#include "common/conv.h"

static void (*volatile g_vdbLib)(int);
const void *volatile g_vdbEscape;
extern "C" int sprintf(char *buf, const char *fmt, ...) { g_vdbEscape = buf; g_vdbLib((int)fmt); return 0; }
PIN_FUNC(sprintf);

// 0x249B0: the GtComm notify hook, `ret 4`.
void CValueRegistry::Notify(CValueEntry *) {}

// filedevice.cpp 0x1B33A0: this=ESI, path/flags on the stack (ret 8).
CFile *g_vdbOpenResult;
CFile *CFileDevice::OpenFile(const char *path, unsigned int flags)
{
    CONV_STACK(path);
    CONV_STACK(flags);
    g_vdbLib(m_numFiles);
    m_status = (int)path + flags;
    return g_vdbOpenResult;
}
int CFileDevice::Slot0(int) { return 1; }
int CFileDevice::GetStatus() { return m_04; }
CFile *CFileDevice::GetFile(int) { return 0; }
CValueDB g_valueDBObj;          // instantiates the registry's vtable
// g_valueDB itself: vehicleaudio.vdbptr.nogl.cpp (i3a)
