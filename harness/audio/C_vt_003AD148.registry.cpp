// The harness of src/audio/audio_014.cpp, which this file was part of (q2x, tools/filesplit.py).
// The real ValueDB registry (src/cg1/valuedb/valuedb.cpp, matched) as the callee of the ambient and vehicle sound
// registrations, with stand-ins for its file side (i3a: was a stand-in for each member).
#include "../../src/cg1/valuedb/valuedb.cpp"
#include "common/conv.h"

static void (*volatile g_regFp)(int);
void CValueRegistry::Notify(CValueEntry *) {}
CFile *g_regOpenResult;
// 0x1B33A0: this=ESI, path/flags on the stack (ret 8).
CFile *CFileDevice::OpenFile(const char *path, unsigned int flags)
{
    CONV_STACK(path);
    CONV_STACK(flags);
    g_regFp(m_numFiles);
    m_status = (int)path + flags;
    return g_regOpenResult;
}
int CFileDevice::Slot0(int) { return 1; }
int CFileDevice::GetStatus() { return m_04; }
CFile *CFileDevice::GetFile(int) { return 0; }
CValueDB g_valueDBObj;          // instantiates the registry's vtable
