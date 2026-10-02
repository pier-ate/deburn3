// Stand-ins for loadqueue's callees in other TUs (file device, disc error screen).
#include "core/loadqueue.h"
#include "common/conv.h"

CFileDevice *g_fileDevice;
int          g_discErrorShown;
CFile       *g_streams[4];
int          g_numStreams;

// 0x214B0 never returns (the disc-error screen loops forever), so callers push its two
// arguments and never pop them. A stand-in that never returns reproduces that.
static void (*volatile g_discErrorLoop)();
void ShowDiscError(int drive, int arg)
{
    CONV_STACK(drive);
    CONV_STACK(arg);
    g_discErrorShown = drive;
    for (;;) {
        g_discErrorLoop();
        g_discErrorShown = arg;
    }
}

// 0x1B33A0: this=ESI (used after calls, never written: arrives directly in a callee-saved
// register), name/flags on the stack (pinned), callee-pop because it's a member.
static void (*volatile g_openClobber)();
CFile *CFileDevice::OpenFile(const char *name, unsigned int flags)
{
    CONV_STACK(name);
    CONV_STACK(flags);
    g_openClobber();
    if (name[0] == 0 || m_04 == 0)
        return 0;
    g_openClobber();
    CFile *r = g_streams[(g_numStreams + flags) & 3];
    m_status = 3;                       // `this` live to the end: ESI is never reused, so it arrives in ESI
    return r;
}

// In the game 0x4AED9C lies inside the CRaceObj block (CRaceObj+0x7BFC), whose address escapes, so
// LTCG must assume stores through unknown pointers may change it: Update reloads it after retiring
// a request. Taking its address here gives the stand-in global the same property.
CFileDevice **volatile g_fileDeviceAddr = &g_fileDevice;
