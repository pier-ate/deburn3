/* The Linux build: Winsock. A SOCKET is Linux' descriptor; constants that differ are translated, sockaddr_in is the same in both. */
#include "w32.h"

#include <errno.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <unistd.h>

typedef uint64_t Sock;
static __thread int t_wsa;

static int fault(void)
{
    static const struct { int here, there; } map[] = {
        {EINTR, 10004}, {EBADF, 10009}, {EACCES, 10013}, {EFAULT, 10014}, {EINVAL, 10022}, {EMFILE, 10024}, {EWOULDBLOCK, 10035},
        {EINPROGRESS, 10035} /* of connect() */, {EALREADY, 10037}, {ENOTSOCK, 10038}, {EMSGSIZE, 10040}, {EADDRINUSE, 10048},
        {EADDRNOTAVAIL, 10049}, {ENETDOWN, 10050}, {ENETUNREACH, 10051}, {ECONNABORTED, 10053}, {ECONNRESET, 10054}, {EPIPE, 10054},
        {ENOBUFS, 10055}, {EISCONN, 10056}, {ENOTCONN, 10057}, {ETIMEDOUT, 10060}, {ECONNREFUSED, 10061}, {EHOSTUNREACH, 10065}};
    t_wsa = 10022;
    for (size_t i = 0; i < sizeof map / sizeof *map; i++)
        if (map[i].here == errno)
            t_wsa = map[i].there;
    return -1;
}
static int done(ssize_t r) { return r < 0 ? fault() : (int)r; }

W int w32_WSAStartup(uint16_t version, void *data)
{
    memset(data, 0, 4);
    memcpy(data, &version, 2);
    return 0;
}
W int w32_WSAGetLastError(void) { return t_wsa; }
W uint16_t w32_htons(uint16_t v) { return __builtin_bswap16(v); }
W uint16_t w32_ntohs(uint16_t v) { return __builtin_bswap16(v); }
W uint32_t w32_htonl(uint32_t v) { return __builtin_bswap32(v); }
W uint32_t w32_ntohl(uint32_t v) { return __builtin_bswap32(v); }

W Sock w32_socket(int family, int type, int proto)
{
    int s = socket(family, type | SOCK_CLOEXEC, proto);
    return s < 0 ? (Sock)fault() : (Sock)s;
}
W int w32_closesocket(Sock s) { return done(close((int)s)); }
W int w32_shutdown(Sock s, int how) { return done(shutdown((int)s, how)); }
W int w32_bind(Sock s, const struct sockaddr *a, int n) { return done(bind((int)s, a, (socklen_t)n)); }
W int w32_connect(Sock s, const struct sockaddr *a, int n) { return done(connect((int)s, a, (socklen_t)n)); }
W Sock w32_accept(Sock s, struct sockaddr *a, int *n)
{
    int r = accept4((int)s, a, (socklen_t *)n, SOCK_CLOEXEC);
    return r < 0 ? (Sock)fault() : (Sock)r;
}
W int w32_getsockname(Sock s, struct sockaddr *a, int *n) { return done(getsockname((int)s, a, (socklen_t *)n)); }
W int w32_getpeername(Sock s, struct sockaddr *a, int *n) { return done(getpeername((int)s, a, (socklen_t *)n)); }
W int w32_send(Sock s, const void *b, int n, int flags) { return done(send((int)s, b, (size_t)n, (flags & 7) | MSG_NOSIGNAL)); }
W int w32_sendto(Sock s, const void *b, int n, int flags, const struct sockaddr *to, int size)
{
    return done(sendto((int)s, b, (size_t)n, (flags & 7) | MSG_NOSIGNAL, to, (socklen_t)size));
}
W int w32_recv(Sock s, void *b, int n, int flags) { return done(recv((int)s, b, (size_t)n, flags & 3)); }
W int w32_recvfrom(Sock s, void *b, int n, int flags, struct sockaddr *from, int *size)
{
    return done(recvfrom((int)s, b, (size_t)n, flags & 3, from, (socklen_t *)size));
}
W int w32_ioctlsocket(Sock s, int32_t cmd, uint32_t *arg)
{
    int v = (int)*arg, r;
    if ((uint32_t)cmd == 0x8004667E)            /* FIONBIO */
        return done(ioctl((int)s, FIONBIO, &v));
    if ((uint32_t)cmd == 0x4004667F) {          /* FIONREAD */
        r = done(ioctl((int)s, FIONREAD, &v));
        *arg = (uint32_t)v;
        return r;
    }
    errno = EINVAL;
    return fault();
}
W int w32_setsockopt(Sock s, int level, int opt, const char *value, int n)
{
    if (level == 0xFFFF) {                      /* SOL_SOCKET */
        static const struct { int there, here; } map[] = {
            {0x0004, SO_REUSEADDR}, {0x0008, SO_KEEPALIVE}, {0x0020, SO_BROADCAST}, {0x1001, SO_SNDBUF}, {0x1002, SO_RCVBUF}};
        if (opt == 0x0080) {                    /* SO_LINGER: two 2-byte numbers */
            struct linger l = {((const uint16_t *)value)[0], ((const uint16_t *)value)[1]};
            return done(setsockopt((int)s, SOL_SOCKET, SO_LINGER, &l, sizeof l));
        }
        if (opt == 0x1005 || opt == 0x1006) {   /* SO_SNDTIMEO, SO_RCVTIMEO: milliseconds */
            uint32_t ms = *(const uint32_t *)value;
            struct timeval t = {ms / 1000, ms % 1000 * 1000};
            return done(setsockopt((int)s, SOL_SOCKET, opt == 0x1005 ? SO_SNDTIMEO : SO_RCVTIMEO, &t, sizeof t));
        }
        for (size_t i = 0; i < sizeof map / sizeof *map; i++)
            if (map[i].there == opt)
                return done(setsockopt((int)s, SOL_SOCKET, map[i].here, value, (socklen_t)n));
        errno = EINVAL;
        return fault();
    }
    return done(setsockopt((int)s, level, opt, value, (socklen_t)n));       /* IPPROTO_TCP, TCP_NODELAY: the same numbers */
}

typedef struct {
    uint32_t count, pad;
    Sock s[64];
} Set;
W int w32___WSAFDIsSet(Sock s, const Set *set)
{
    for (uint32_t i = 0; i < set->count; i++)
        if (set->s[i] == s)
            return 1;
    return 0;
}
W int w32_select(int n, Set *rd, Set *wr, Set *ex, const int32_t *time)
{
    (void)n;
    Set *set[3] = {rd, wr, ex};
    static const short want[3] = {POLLIN, POLLOUT, POLLPRI};
    struct pollfd p[192];
    nfds_t k = 0;
    for (int i = 0; i < 3; i++)
        for (uint32_t j = 0; set[i] && j < set[i]->count; j++)
            p[k++] = (struct pollfd){(int)set[i]->s[j], want[i], 0};
    int r = poll(p, k, time ? time[0] * 1000 + (time[1] + 999) / 1000 : -1);
    if (r < 0)
        return fault();
    int all = 0;
    k = 0;
    for (int i = 0; i < 3; i++) {
        uint32_t kept = 0;
        for (uint32_t j = 0; set[i] && j < set[i]->count; j++, k++) {
            short e = p[k].revents;
            /* a connection that failed is an exception on Windows, not "ready for writing" */
            int yes = i == 0 ? e & (POLLIN | POLLHUP | POLLERR) : i == 1 ? (e & POLLOUT) && !(e & (POLLERR | POLLHUP)) : e & (POLLPRI | POLLERR);
            if (yes)
                set[i]->s[kept++] = set[i]->s[j];
        }
        if (set[i])
            set[i]->count = kept;
        all += (int)kept;
    }
    return all;
}

/* Windows' addrinfo has its members in another order. IPv4 only, as all of the port. In low memory: converted code reads it. */
typedef struct {
    int flags, family, type, proto;
    size_t size;
    uint64_t name, address, next;
    struct sockaddr_in a;
} Info;
W int w32_getaddrinfo(const char *host, const char *port, const Info *hint, void *out)
{
    struct addrinfo h = {.ai_family = AF_INET, .ai_socktype = hint ? hint->type : 0, .ai_protocol = hint ? hint->proto : 0}, *r;
    *(uint32_t *)out = 0;
    if (getaddrinfo(host, port, &h, &r))
        return 11001;                           /* WSAHOST_NOT_FOUND */
    Info *i = b3_low_alloc(sizeof *i);
    memset(i, 0, sizeof *i);
    i->family = r->ai_family;
    i->type = r->ai_socktype;
    i->proto = r->ai_protocol;
    i->size = sizeof i->a;
    memcpy(&i->a, r->ai_addr, sizeof i->a);
    i->address = (uintptr_t)&i->a;
    freeaddrinfo(r);
    *(uint32_t *)out = (uint32_t)(uintptr_t)i;
    return 0;
}
W void w32_freeaddrinfo(Info *i) { b3_low_free(i); }
