// Stand-ins for 0x62EE0 CCarSlots::UpdateLoadPicture: the file device, the table fix-up and g_feRandom.
#include "frontend/randomunlock.h"
#include "core/loadqueue.h"
#include "cg1/spheretree.h"
#include "app/feloadtask.h"
#include "core/conv.h"

static void (*volatile g_lsClob2)();
static void *volatile g_lsSink2;
CFileDevice **volatile g_lsFileDeviceAddr = &g_fileDevice;

// 0x1B33A0: this=ESI, path/flags on the stack (ret 8).
CFile *g_lsOpenResult;
CFile *CFileDevice::OpenFile(const char *path, unsigned int flags)
{
    CONV_STACK(path);
    CONV_STACK(flags);
    g_lsSink2 = (void *)m_numFiles;
    g_lsClob2();
    m_deviceStatus = (int)path;
    m_status = flags;
    return g_lsOpenResult;
}
// 0x14730: table=ESI.
void FixupTextureTable(CPackedTable *table)
{
    g_lsClob2();
    g_lsSink2 = table;
    table->m_count = 0;
}
int CFileDevice::Exists(int) { return 1; }
int CFileDevice::GetStatus() { return m_deviceStatus; }
CFile *CFileDevice::GetFile(int) { return 0; }
