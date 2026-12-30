// PC port partial override of src/cg1/fs/dvddevice.cpp (docs/research/pc-port.md "Port build"; "High refresh rate":
// deterministic scripted runs).
//
// The game reads the disc on its own I/O thread (DvdIoThread 0x1B3CA0, started by CDvdDevice::Init 0x1B3D60: it
// serves the files' pending requests round robin and sleeps on the device's wake event), so a read completes
// whenever the host's thread gets to it, and two runs of one script see the loads finish on different frames (the
// boot's LoadStep, the race's streaming), which changes everything after.
//
// $B3_DVDSYNC=1 with the virtual game clock (a test aid): no I/O thread. The requests are served on the game's thread,
// all of those pending at each counted Swap (PortDvdPump, called by port/xd3d/device.cpp) and, when the game waits for
// a file (CDvdFile::Update(wait) 0x1B3800: WaitForSingleObject on the device's done event), at once inside the wait. Off (the default), the
// thread runs as in the original.
#include <xtl.h>

HANDLE WINAPI PortDvdCreateThread(LPSECURITY_ATTRIBUTES sa, SIZE_T stack, LPTHREAD_START_ROUTINE proc, LPVOID param,
                                  DWORD flags, LPDWORD id);
DWORD WINAPI PortDvdWaitForSingleObject(HANDLE h, DWORD ms);
#define CreateThread PortDvdCreateThread
#define WaitForSingleObject PortDvdWaitForSingleObject      // also in DvdIoThread, which does not run when the requests are served here
#include PORT_ORIGINAL_TU
#undef CreateThread
#undef WaitForSingleObject

#include <stdlib.h>
#include <port/window.h>   // PortFrameNumber

bool PortVirtualClock();   // port/xd3d/device.cpp (at file scope: a block-scope declaration inside the anonymous
                           // namespace below names a function of that namespace, which MSVC lets slide; clang not)

namespace {

CDvdDevice *s_devices[4];
int s_numDevices;
bool s_pumping;
CRITICAL_SECTION s_pumpLock;

// every pending request of every device, until none is left (a bound: 4096 requests)
void Pump()
{
    EnterCriticalSection(&s_pumpLock);
    if (!s_pumping) {   // not inside a Pump of this thread (a request's Service waiting on another file)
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
    LeaveCriticalSection(&s_pumpLock);
}

// A loop that polls a file without a Swap or a blocking wait never got its read served (agent 46: CB3CarAwardPage::
// Show 0x71000 spins on CSoundMgr::Service + a stream's Play while the stream's bank open is pending, the WORLD TOUR
// completion's car unlock: a hang at frame 10710 in scripted runs only). When the game's frame counter has stood
// still for 3 s, this thread serves the pending requests, as the original's I/O thread (DvdIoThread 0x1B3CA0) would
// at once. Ordinary frames never last that long, so the runs that passed before keep their timing.
DWORD WINAPI StallPump(void *)
{
    uint32_t last = PortFrameNumber();
    DWORD since = GetTickCount();
    for (;;) {
        Sleep(100);
        uint32_t f = PortFrameNumber();
        if (f != last) {
            last = f;
            since = GetTickCount();
        } else if (GetTickCount() - since >= 3000) {
            Pump();
            since = GetTickCount() - 2900;   // then every 0.1 s while the stall lasts
        }
    }
}

bool DvdSync()
{
    static int s_on = -1;
    if (s_on < 0) {
        const char *e = getenv("B3_DVDSYNC");
        s_on = e && atoi(e) && PortVirtualClock() ? 1 : 0;
        if (s_on) {
            InitializeCriticalSection(&s_pumpLock);
            CreateThread(NULL, 0, StallPump, NULL, 0, NULL);
            fprintf(stderr, "deburn3: disc reads served on the game's thread (B3_DVDSYNC)\n");
        }
    }
    return s_on != 0;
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
