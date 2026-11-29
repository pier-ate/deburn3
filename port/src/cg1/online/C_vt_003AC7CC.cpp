// PC port partial override of src/cg1/online/C_vt_003AC7CC.cpp (CXNetLink, the game's UDP link; pc-port.md "Port
// build": the src/ TU is included through PORT_ORIGINAL_TU unchanged).
//
// on1: the link's socket calls that carry a port go through port/online/xonline.cpp, which adds the configured
// UDP port offset ([online] port_offset, default 40000: the game's port 1000 is 41000 on the wire), so the PC
// port never binds the Xbox's port 1000 and never meets another port of this game on the same ports
// (docs/research/pc-port-online.md "Client side (on1)"). The rest of the TU is the src/ body as it is.
#include <xtl.h>            // WinSock's own declarations first; the macros below rename only the calls
#include <port/online.h>
#define bind PortNetBind
#define sendto PortNetSendTo
#define recvfrom PortNetRecvFrom
// on6: RecvFrom's select also sees the datagrams that came over ICE (port/online/nat.cpp)
#define select PortNetSelect
#include PORT_ORIGINAL_TU
#undef bind
#undef sendto
#undef recvfrom
#undef select
