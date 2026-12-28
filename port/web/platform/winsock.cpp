// deburn3 web build: the WinSock-only names (port/web/include/winsock2.h) over the target's POSIX sockets. The web
// build does not go online (no UDP in browsers: docs/research/pc-port-web.md); WSAStartup reports the network down,
// so the game's online code stops at its first check, as with the cable pulled.
#include <winsock2.h>

#include <errno.h>
#include <sys/ioctl.h>
#include <unistd.h>

extern "C" {

int WSAAPI WSAStartup(WORD, LPWSADATA data)
{
    // started: the game opens its race UDP socket at boot even offline (CXNetLink::UpInterface 0x1B5EE0) and waits for
    // it; Emscripten's sockets exist (they never reach a peer here)
    if (data) {
        memset(data, 0, sizeof *data);
        data->wVersion = data->wHighVersion = 0x0202;
    }
    return 0;
}
int WSAAPI WSACleanup(void) { return 0; }
static thread_local int t_wsaError;
int WSAAPI WSAGetLastError(void)
{
    if (t_wsaError)
        return t_wsaError;
    switch (errno) {
    case EWOULDBLOCK: return WSAEWOULDBLOCK;
    case EINPROGRESS: return WSAEINPROGRESS;
    case ENOTCONN: return WSAENOTCONN;
    case ECONNRESET: return WSAECONNRESET;
    case ECONNREFUSED: return WSAECONNREFUSED;
    default: return WSAENETDOWN;
    }
}
void WSAAPI WSASetLastError(int e) { t_wsaError = e; }
// sockets are port/web/platform/nullnet.cpp's descriptor numbers, not files
int WSAAPI closesocket(SOCKET) { return 0; }
int WSAAPI ioctlsocket(SOCKET, long, u_long *) { return 0; }

}  // extern "C"
