// PC-port shim for the XDK's <winsockx.h>: WinSock comes from the Windows SDK (through xtl.h); the XNet types
// keep the Xbox layouts (CXNetLink embeds them at fixed offsets). Online play is stubbed in the port.
#pragma once
#include <xtl.h>
