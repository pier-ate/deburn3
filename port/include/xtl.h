// PC-port shim for the XDK's <xtl.h> (docs/research/pc-port.md). Never include XDK headers from the port.
// Win32 base types and WinSock come from the Windows SDK; the Xbox-only APIs are declared in port/include/xbox/.
#pragma once

#include <winsock2.h>
#include <windows.h>
#include <math.h>   // the XDK's xtl.h reaches it through the D3D headers (render/skydome uses cosf without including it)

// Windows SDK macros that collide with game identifiers (they do not exist on the Xbox).
#undef GetFreeSpace   // winbase.h Win16 leftover; CAvoidance::GetFreeSpace (include/ai/aiavoidance.h)
#undef GetMessage     // winuser.h; CBuddyClient::GetMessage (include/cg1/buddyclient.h)

#include "xbox/xkernel.h"
#include "xbox/xd3d8.h"
#include "xbox/xdsound.h"
#ifdef __cplusplus   // RenderWare's C files use only the three above
#include "xbox/xinput.h"
#include "xbox/xnet.h"
#endif
