// Stand-ins for loadqueue's callees in other TUs (file device, disc error screen).
#include "core/loadqueue.h"

CFileDevice *g_fileDevice;
int          g_discErrorShown;
CStream     *g_streams[4];
int          g_numStreams;

void ShowDiscError(int drive, int arg)
{
    g_discErrorShown = drive + arg;
}

CStream *CFileDevice::Open(const char *name, int flags)
{
    if (name[0] == '\0' || m_unk04 == 0)
        return 0;
    return g_streams[(g_numStreams + flags) & 3];
}
