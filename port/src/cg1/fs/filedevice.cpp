// PC port partial override of src/cg1/fs/filedevice.cpp (docs/research/pc-port.md "Port build"; "High refresh rate":
// deterministic scripted runs): the wait for a file (CDvdFile::Update(wait) 0x1B3800: WaitForSingleObject on the
// device's done event) serves the pending disc requests itself when $B3_DVDSYNC runs without the I/O thread.
// The rest of it is in port/src/cg1/fs/dvddevice.cpp.
#include <xtl.h>

DWORD WINAPI PortDvdWaitForSingleObject(HANDLE h, DWORD ms);    // port/src/cg1/fs/dvddevice.cpp
#define WaitForSingleObject PortDvdWaitForSingleObject
#include PORT_ORIGINAL_TU
#undef WaitForSingleObject
