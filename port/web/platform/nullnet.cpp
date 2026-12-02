// deburn3 web build: a network with nobody on it. The game opens its race UDP socket at boot even offline
// (CXNetLink::OpenSocket 0x1B6460) and polls it; Emscripten's own sockets would need WebSockets (Node's `ws`
// module). These definitions replace the libc's: a socket is a descriptor number of its own, binds and sends succeed
// and go nowhere, nothing ever arrives (EWOULDBLOCK), select reports nothing ready. That is what the native build sees
// offline (a bound socket no peer sends to). Online play is out of the web build's scope (docs/research/pc-port-web.md).
#include <errno.h>
#include <netinet/in.h>
#include <string.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <time.h>

namespace {
int s_next = 0x4000;   // far above the file descriptors the file system hands out
}

extern "C" {

int socket(int, int, int) { return __atomic_fetch_add(&s_next, 1, __ATOMIC_SEQ_CST); }
int bind(int, const struct sockaddr *, socklen_t) { return 0; }
int connect(int, const struct sockaddr *, socklen_t) { errno = ENETUNREACH; return -1; }
int listen(int, int) { return 0; }
int accept(int, struct sockaddr *, socklen_t *) { errno = EWOULDBLOCK; return -1; }
int accept4(int, struct sockaddr *, socklen_t *, int) { errno = EWOULDBLOCK; return -1; }
ssize_t sendto(int, const void *, size_t len, int, const struct sockaddr *, socklen_t) { return (ssize_t)len; }
ssize_t send(int, const void *, size_t len, int) { return (ssize_t)len; }
ssize_t recvfrom(int, void *, size_t, int, struct sockaddr *, socklen_t *) { errno = EWOULDBLOCK; return -1; }
ssize_t recv(int, void *, size_t, int) { errno = EWOULDBLOCK; return -1; }
int getsockname(int, struct sockaddr *addr, socklen_t *len)
{
    if (addr && len && *len >= (socklen_t)sizeof(sockaddr_in)) {
        sockaddr_in a;
        memset(&a, 0, sizeof a);
        a.sin_family = AF_INET;
        a.sin_port = htons(49152);
        memcpy(addr, &a, sizeof a);
        *len = sizeof a;
    }
    return 0;
}
int getpeername(int, struct sockaddr *, socklen_t *) { errno = ENOTCONN; return -1; }
int setsockopt(int, int, int, const void *, socklen_t) { return 0; }
int getsockopt(int, int, int, void *val, socklen_t *len)
{
    if (val && len && *len >= (socklen_t)sizeof(int))
        memset(val, 0, sizeof(int));
    return 0;
}
int shutdown(int, int) { return 0; }
int select(int, fd_set *r, fd_set *w, fd_set *e, struct timeval *tv)
{
    if (r) FD_ZERO(r);
    if (w) FD_ZERO(w);
    if (e) FD_ZERO(e);
    if (tv && (tv->tv_sec || tv->tv_usec)) {
        timespec ts = {tv->tv_sec, tv->tv_usec * 1000};
        nanosleep(&ts, NULL);
    }
    return 0;
}

}  // extern "C"
