// PC port partial override of src/cg1/fs/filedevice.cpp (docs/research/pc-port.md "Port build"; "High refresh rate":
// deterministic scripted runs).
//
// The game reads the disc on its own I/O thread (DvdIoThread 0x1B3CA0, started by CDvdDevice's init 0x1B3D60: it
// serves the files' pending requests round robin and sleeps on the device's wake event), so a read completes
// whenever the host's thread gets to it, and two runs of one script see the loads finish on different frames (the
// boot's LoadStep, the race's streaming), which changes everything after.
//
// $B3_DVDSYNC=1 with the virtual game clock (a test aid): no I/O thread. The requests are served on the game's thread,
// all of those pending at each counted Swap (PortDvdPump, called by port/xd3d/device.cpp) and, when the game waits for
// a file (CDvdFile::Update(wait): WaitForSingleObject on the done event), at once inside the wait. Off (the default),
// the thread runs as in the original.
#include <xtl.h>

HANDLE WINAPI PortDvdCreateThread(LPSECURITY_ATTRIBUTES sa, SIZE_T stack, LPTHREAD_START_ROUTINE proc, LPVOID param,
                                  DWORD flags, LPDWORD id);
DWORD WINAPI PortDvdWaitForSingleObject(HANDLE h, DWORD ms);
#define CreateThread PortDvdCreateThread
#define WaitForSingleObject PortDvdWaitForSingleObject
#include PORT_ORIGINAL_TU
#undef CreateThread
#undef WaitForSingleObject

#include <stdlib.h>

namespace {

bool DvdSync()
{
    static int s_on = -1;
    if (s_on < 0) {
        bool PortVirtualClock();   // port/xd3d/device.cpp
        const char *e = getenv("B3_DVDSYNC");
        s_on = e && atoi(e) && PortVirtualClock() ? 1 : 0;
        if (s_on)
            fprintf(stderr, "deburn3: disc reads served on the game's thread (B3_DVDSYNC)\n");
    }
    return s_on != 0;
}

CDvdDevice *s_devices[4];
int s_numDevices;
bool s_pumping;

// every pending request of every device, until none is left (a bound: 4096 requests)
void Pump()
{
    if (s_pumping)
        return;
    s_pumping = true;
    for (int n = 0; n < 4096; n++) {
        CDvdFile *file = NULL;
        for (int d = 0; d < s_numDevices && !file; d++)
            file = s_devices[d]->NextRequest();
        if (!file)
            break;
        file->Service();
    }
    s_pumping = false;
}

}  // namespace

HANDLE WINAPI PortDvdCreateThread(LPSECURITY_ATTRIBUTES sa, SIZE_T stack, LPTHREAD_START_ROUTINE proc, LPVOID param,
                                  DWORD flags, LPDWORD id)
{
    if (proc == DvdIoThread && DvdSync() && s_numDevices < 4) {
        s_devices[s_numDevices++] = (CDvdDevice *)param;
        return CreateEventA(NULL, FALSE, FALSE, NULL);   // not a thread: the init's SetThreadPriority on it fails
    }
    return CreateThread(sa, stack, proc, param, flags, id);
}

DWORD WINAPI PortDvdWaitForSingleObject(HANDLE h, DWORD ms)
{
    if (s_numDevices) {   // a wait for a file (CDvdFile::Update): serve the requests now
        Pump();
        return WAIT_OBJECT_0;
    }
    return WaitForSingleObject(h, ms);
}

// port/xd3d/device.cpp, after each counted Swap
void PortDvdPump()
{
    if (s_numDevices)
        Pump();
}
