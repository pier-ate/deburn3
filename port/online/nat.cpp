// PC port: NAT traversal for the game's race datagrams with libjuice (ICE / STUN / TURN; on6,
// docs/research/pc-port-online.md "NAT traversal (on6)").
//
// The game sends its race traffic to <peer's virtual address>:1000 through PortNetSendTo (port/online/xonline.cpp).
// With `[online] nat = auto` (the default) every remote player gets one libjuice agent here, and once its ICE
// connection is up the datagrams travel over it instead of the plain socket; received ones are queued and handed to
// the game's own recvfrom / select (PortNetRecvFrom / PortNetSelect) as coming from <virtual>:1000. Until a peer's
// ICE connection is up, and for good if it fails, `auto` keeps on5's plain socket path (a LAN, one PC).
// `nat = relay` (tests and diagnostics) signals only relay candidates and never uses the plain path, so the race
// works only through the lobby server's TURN relay. `nat = off` is on5 exactly: this file does nothing.
//
// Signalling: a TCP connection of our own to the lobby server (deburn3-lobby; the EA client's connection is not
// touched). Its first packet 'dbnh' presents the token the server's 'auth' reply carried (DBNAT, read by
// port/src/eaonline/lobbyapi.cpp); the reply gives our virtual address and the STUN / TURN settings. 'dbsg' records
// carry the ICE descriptions and candidates to and from each player, addressed by the virtual addresses: TO / FROM,
// T = offer | answer | cand | done, SID = the ICE session, D = the SDP text in hex. Aries framing (12-byte header),
// tagged-text payload. The connection outlives the lobby connection, which the game closes when the race starts.
//
// Roles: the player with the lower virtual address offers; the other answers. An offer that is not connected after
// a few seconds is made again with a new SID (the answerer replaces its agent when a new SID arrives).
//
// Threads: one signalling thread (this file) owns the TCP connection and creates / destroys the agents; libjuice
// runs its own thread and calls back (candidates, state, datagrams). Two locks: s_mx guards this file's tables and is
// never held while calling libjuice; s_life is held around every libjuice call made outside a callback (callbacks
// take only s_mx), so an agent is never destroyed while the main thread sends through it.
#include <port/online.h>

#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>

#include <juice/juice.h>
#ifndef JUICE_CALLBACK      // the Linux build's copy of juice.h defines it: the library's calling convention is another one there
#define JUICE_CALLBACK
#endif

#include <atomic>
#include <deque>
#include <mutex>
#include <string>
#include <thread>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace {

struct Ctx {                        // a libjuice agent's user pointer (freed after juice_destroy)
    uint32_t vip;
    int sid;
    std::atomic<int> state;
};

struct Peer {
    uint32_t vip = 0;
    char name[16] = {};
    bool wanted = false;            // registered by the lobby records (PortNatPeer); false = destroy the agent
    juice_agent_t *agent = nullptr;
    Ctx *ctx = nullptr;
    int sid = 0;
    bool offerer = false;
    int loggedState = -1;
    double retryAt = 0;             // offerer: when to offer again if not connected
    int tries = 0;
    bool usedIce = false;
};

std::mutex s_mx;                    // the tables below
std::mutex s_life;                  // around libjuice calls outside callbacks
Peer s_peers[16];
std::deque<std::pair<uint32_t, std::string>> s_rx;    // received datagrams: (virtual address, data)
std::deque<std::string> s_tx;       // signalling packets to send
std::string s_token;                // the 'auth' reply's DBNAT (newest)
int s_tokenSerial = 0;
bool s_started, s_dead;
int s_mode = -1;                    // PortOnlineConfig::nat
uint32_t s_selfVip;                 // our virtual address (the 'dbnh' reply's ADDR)
bool s_ready;                       // the 'dbnh' reply arrived
int s_stunPort;
bool s_turn;
std::string s_turnUser, s_turnPass;
std::atomic<unsigned> s_iceSent, s_iceRecv, s_rxDropped;
int s_sid = 1;

double Now() { return GetTickCount64() / 1000.0; }

const char *Ip(uint32_t a, char *buf)
{
    snprintf(buf, 16, "%u.%u.%u.%u", a >> 24, (a >> 16) & 255, (a >> 8) & 255, a & 255);
    return buf;
}

Peer *FindPeer(uint32_t vip)
{
    for (Peer &p : s_peers)
        if (p.vip == vip && (p.wanted || p.agent))
            return &p;
    return nullptr;
}

Peer *NewPeer(uint32_t vip)
{
    for (Peer &p : s_peers)
        if (!p.wanted && !p.agent) {
            p = Peer();
            p.vip = vip;
            return &p;
        }
    return nullptr;
}

// ---- the signalling records ----

std::string Hex(const char *s)
{
    static const char hex[] = "0123456789abcdef";
    std::string out;
    for (; *s; s++) {
        out.push_back(hex[(unsigned char)*s >> 4]);
        out.push_back(hex[(unsigned char)*s & 15]);
    }
    return out;
}

int HexVal(char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; }

std::string Unhex(const std::string &h)
{
    std::string out;
    for (size_t i = 0; i + 1 < h.size(); i += 2) {
        int a = HexVal(h[i]), b = HexVal(h[i + 1]);
        if (a < 0 || b < 0)
            break;
        out.push_back((char)(a << 4 | b));
    }
    return out;
}

// a field of a tagged record (fields separated by whitespace / control characters; values unquoted, as the
// server writes the NAT records: digits, dotted addresses, hex, its own names)
std::string Field(const std::string &rec, const char *name)
{
    size_t n = strlen(name);
    for (size_t i = 0; i < rec.size(); i++) {
        if ((i == 0 || (unsigned char)rec[i - 1] <= ' ') && !_strnicmp(rec.c_str() + i, name, n) && rec[i + n] == '=') {
            size_t a = i + n + 1, b = a;
            while (b < rec.size() && (unsigned char)rec[b] >= ' ')
                b++;
            std::string v = rec.substr(a, b - a);
            if (v.size() >= 2 && v[0] == '"' && v.back() == '"')
                v = v.substr(1, v.size() - 2);
            return v;
        }
    }
    return std::string();
}

uint32_t ParseIp(const std::string &s)
{
    unsigned a, b, c, d;
    return sscanf(s.c_str(), "%u.%u.%u.%u", &a, &b, &c, &d) == 4 ? a << 24 | b << 16 | c << 8 | d : 0;
}

std::string Packet(const char kind[5], const std::string &text)
{
    std::string out(12, '\0');
    memcpy(&out[0], kind, 4);
    uint32_t size = (uint32_t)(12 + text.size() + 1);
    out[8] = (char)(size >> 24);
    out[9] = (char)(size >> 16);
    out[10] = (char)(size >> 8);
    out[11] = (char)size;
    out += text;
    out.push_back('\0');
    return out;
}

// queued under s_mx (callbacks) or by the thread
void QueueSignal(uint32_t to, const char *type, int sid, const char *sdp)
{
    char ip[16];
    std::string text = std::string("TO=") + Ip(to, ip) + "\nT=" + type + "\nSID=" + std::to_string(sid) + "\nD=" +
                       (sdp ? Hex(sdp) : std::string()) + "\n";
    s_tx.push_back(Packet("dbsg", text));
}

bool RelayOnly() { return s_mode == 2; }

// ---- libjuice callbacks (its thread: s_mx only) ----

void JUICE_CALLBACK OnState(juice_agent_t *, juice_state_t state, void *user)
{
    ((Ctx *)user)->state = (int)state;
}

void JUICE_CALLBACK OnCandidate(juice_agent_t *, const char *sdp, void *user)
{
    Ctx *c = (Ctx *)user;
    if (RelayOnly() && !strstr(sdp, " typ relay"))
        return;
    std::lock_guard<std::mutex> g(s_mx);
    QueueSignal(c->vip, "cand", c->sid, sdp);
}

void JUICE_CALLBACK OnGatheringDone(juice_agent_t *, void *user)
{
    Ctx *c = (Ctx *)user;
    std::lock_guard<std::mutex> g(s_mx);
    QueueSignal(c->vip, "done", c->sid, "");
}

void JUICE_CALLBACK OnRecv(juice_agent_t *, const char *data, size_t size, void *user)
{
    Ctx *c = (Ctx *)user;
    std::lock_guard<std::mutex> g(s_mx);
    if (s_rx.size() >= 1024) {
        s_rxDropped++;
        return;
    }
    s_rx.emplace_back(c->vip, std::string(data, size));
}

void JUICE_CALLBACK OnLog(juice_log_level_t level, const char *message)
{
    static const char *names[] = {"verbose", "debug", "info", "warn", "error", "fatal", "none"};
    fprintf(stderr, "deburn3: online: juice %s: %s\n", names[level < 7 ? level : 6], message);
}

// ---- agents (the signalling thread, s_life held, s_mx not) ----

void DestroyAgent(juice_agent_t *agent, Ctx *ctx)
{
    if (agent)
        juice_destroy(agent);
    delete ctx;
}

// creates an agent for vip with session sid; returns it with its local description in desc
juice_agent_t *CreateAgent(uint32_t vip, int sid, Ctx **pctx, char *desc, size_t descSize)
{
    const PortOnlineConfig &c = PortOnlineGet();
    char server[16];
    Ip(c.serverIp, server);
    juice_turn_server_t ts = {};
    juice_config_t cfg = {};
    cfg.concurrency_mode = JUICE_CONCURRENCY_MODE_POLL;
    // $B3_ONLINE_NAT_BIND: the agents' local address (tests: tools/onlinetest.py --nat relay gives each instance its
    // own loopback address, 127.0.0.11, .12, ..., so the TURN server's permissions, which are per IP address, tell
    // the instances on one PC apart and only the relayed path passes)
    cfg.bind_address = getenv("B3_ONLINE_NAT_BIND");
    if (s_stunPort > 0 && !RelayOnly()) {
        cfg.stun_server_host = server;
        cfg.stun_server_port = (uint16_t)s_stunPort;
    }
    if (s_turn && s_stunPort > 0) {
        ts.host = server;
        ts.port = (uint16_t)s_stunPort;
        ts.username = s_turnUser.c_str();
        ts.password = s_turnPass.c_str();
        cfg.turn_servers = &ts;
        cfg.turn_servers_count = 1;
    }
    Ctx *ctx = new Ctx();
    ctx->vip = vip;
    ctx->sid = sid;
    ctx->state = JUICE_STATE_DISCONNECTED;
    cfg.cb_state_changed = OnState;
    cfg.cb_candidate = OnCandidate;
    cfg.cb_gathering_done = OnGatheringDone;
    cfg.cb_recv = OnRecv;
    cfg.user_ptr = ctx;
    juice_agent_t *a = juice_create(&cfg);
    if (!a) {
        delete ctx;
        return nullptr;
    }
    if (desc)
        juice_get_local_description(a, desc, descSize);
    *pctx = ctx;
    return a;
}

// ---- the signalling connection ----

SOCKET s_sock = INVALID_SOCKET;
std::string s_rbuf;
int s_helloSerial = -1;
double s_lastTx;

void CloseSock()
{
    if (s_sock != INVALID_SOCKET)
        closesocket(s_sock);
    s_sock = INVALID_SOCKET;
    s_rbuf.clear();
    s_helloSerial = -1;
}

bool Connect()
{
    const PortOnlineConfig &c = PortOnlineGet();
    SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s == INVALID_SOCKET)
        return false;
    sockaddr_in a = {};
    a.sin_family = AF_INET;
    a.sin_port = htons((unsigned short)c.serverPort);
    a.sin_addr.s_addr = htonl(c.serverIp);
    if (connect(s, (sockaddr *)&a, sizeof a) != 0) {
        closesocket(s);
        return false;
    }
    u_long on = 1;
    ioctlsocket(s, FIONBIO, &on);
    BOOL nd = TRUE;
    setsockopt(s, IPPROTO_TCP, TCP_NODELAY, (const char *)&nd, sizeof nd);
    s_sock = s;
    return true;
}

void SendRaw(const std::string &pkt)
{
    size_t off = 0;
    for (int spins = 0; off < pkt.size() && spins < 200; spins++) {
        int n = send(s_sock, pkt.data() + off, (int)(pkt.size() - off), 0);
        if (n > 0) {
            off += n;
            continue;
        }
        if (WSAGetLastError() != WSAEWOULDBLOCK) {
            CloseSock();
            return;
        }
        Sleep(5);
    }
    s_lastTx = Now();
}

void OnSignal(const std::string &rec)
{
    uint32_t from = ParseIp(Field(rec, "FROM"));
    std::string type = Field(rec, "T");
    int sid = atoi(Field(rec, "SID").c_str());
    std::string sdp = Unhex(Field(rec, "D"));
    char ip[16];
    if (!from)
        return;
    if (type == "offer") {
        juice_agent_t *old = nullptr;
        Ctx *oldCtx = nullptr;
        {
            std::lock_guard<std::mutex> g(s_mx);
            Peer *p = FindPeer(from);
            if (!p && !(p = NewPeer(from)))
                return;
            if (p->agent && p->sid == sid)
                return;
            old = p->agent;
            oldCtx = p->ctx;
            p->agent = nullptr;
            p->ctx = nullptr;
            p->offerer = false;
            p->sid = sid;
            p->loggedState = -1;
            if (!p->wanted && !p->name[0])
                snprintf(p->name, sizeof p->name, "?");
            p->wanted = true;      // a player offering is a peer (its lobby record may come a moment later)
        }
        std::lock_guard<std::mutex> l(s_life);
        DestroyAgent(old, oldCtx);
        char desc[JUICE_MAX_SDP_STRING_LEN];
        Ctx *ctx = nullptr;
        juice_agent_t *a = CreateAgent(from, sid, &ctx, nullptr, 0);
        if (!a)
            return;
        juice_set_remote_description(a, sdp.c_str());
        juice_get_local_description(a, desc, sizeof desc);
        {
            std::lock_guard<std::mutex> g(s_mx);
            Peer *p = FindPeer(from);
            if (!p || p->sid != sid) {
                DestroyAgent(a, ctx);
                return;
            }
            p->agent = a;
            p->ctx = ctx;
            QueueSignal(from, "answer", sid, desc);
        }
        fprintf(stderr, "deburn3: online: nat: offer from %s (session %d): answering\n", Ip(from, ip), sid);
        juice_gather_candidates(a);
        return;
    }
    juice_agent_t *a = nullptr;
    {
        std::lock_guard<std::mutex> g(s_mx);
        Peer *p = FindPeer(from);
        if (p && p->sid == sid)
            a = p->agent;
    }
    if (!a)
        return;
    std::lock_guard<std::mutex> l(s_life);   // only this thread replaces agents: `a` is still the peer's
    if (type == "answer")
        juice_set_remote_description(a, sdp.c_str());
    else if (type == "cand") {
        if (!RelayOnly() || strstr(sdp.c_str(), " typ relay"))
            juice_add_remote_candidate(a, sdp.c_str());
    } else if (type == "done")
        juice_set_remote_gathering_done(a);
}

void OnPacket(const char *kind, uint32_t type, const std::string &rec)
{
    char ip[16];
    if (!memcmp(kind, "dbnh", 4)) {
        if (type != 0) {
            fprintf(stderr, "deburn3: online: nat: the lobby server refused the NAT channel: plain UDP only\n");
            s_dead = true;
            return;
        }
        std::lock_guard<std::mutex> g(s_mx);
        s_selfVip = ParseIp(Field(rec, "ADDR"));
        s_stunPort = atoi(Field(rec, "STUN").c_str());
        s_turn = atoi(Field(rec, "TURN").c_str()) != 0;
        s_turnUser = Field(rec, "TURNUSER");
        s_turnPass = Field(rec, "TURNPASS");
        s_ready = s_selfVip != 0;
        fprintf(stderr, "deburn3: online: nat: channel up: we are %s, STUN %s%d, TURN relay %s%s\n", Ip(s_selfVip, ip),
                s_stunPort ? "on UDP " : "off", s_stunPort, s_turn ? "on" : "off",
                RelayOnly() ? " (nat = relay: relay candidates only)" : "");
        if (RelayOnly() && !s_turn)
            fprintf(stderr, "deburn3: online: nat: nat = relay but the server offers no TURN relay (deburn3-lobby "
                            "--turn 1): no race traffic will pass\n");
        return;
    }
    if (!memcmp(kind, "dbsg", 4)) {
        if (type == 0) {
            OnSignal(rec);
            return;
        }
        // 'nopr': that player has no NAT channel (yet): the offer is made again soon
        uint32_t to = ParseIp(Field(rec, "TO"));
        std::lock_guard<std::mutex> g(s_mx);
        Peer *p = FindPeer(to);
        if (p && p->offerer && p->sid == atoi(Field(rec, "SID").c_str()))
            p->retryAt = Now() + 1.0;
    }
}

void Pump()
{
    if (s_sock == INVALID_SOCKET)
        return;
    fd_set rd;
    FD_ZERO(&rd);
    FD_SET(s_sock, &rd);
    timeval tv = {0, 50000};
    if (select(0, &rd, nullptr, nullptr, &tv) == 1) {
        char buf[8192];
        int n = recv(s_sock, buf, sizeof buf, 0);
        if (n <= 0) {
            if (n == 0 || WSAGetLastError() != WSAEWOULDBLOCK) {
                fprintf(stderr, "deburn3: online: nat: the signalling connection closed\n");
                CloseSock();
                std::lock_guard<std::mutex> g(s_mx);
                s_ready = false;
            }
            return;
        }
        s_rbuf.append(buf, n);
        while (s_rbuf.size() >= 12) {
            const unsigned char *h = (const unsigned char *)s_rbuf.data();
            uint32_t type = (uint32_t)h[4] << 24 | h[5] << 16 | h[6] << 8 | h[7];
            uint32_t size = (uint32_t)h[8] << 24 | h[9] << 16 | h[10] << 8 | h[11];
            if (size < 12 || size > 0x8000) {
                CloseSock();
                return;
            }
            if (s_rbuf.size() < size)
                break;
            char kind[4];
            memcpy(kind, h, 4);
            std::string rec = s_rbuf.substr(12, size - 12);
            s_rbuf.erase(0, size);
            OnPacket(kind, type, rec.c_str());
            if (s_sock == INVALID_SOCKET)
                return;
        }
    } else
        Sleep(0);
}

// offers, retries and state logs (the signalling thread)
void ManagePeers()
{
    double now = Now();
    for (int i = 0; i < 16; i++) {
        juice_agent_t *old = nullptr;
        Ctx *oldCtx = nullptr;
        bool offer = false;
        uint32_t vip = 0;
        int sid = 0, state = -1;
        char name[16];
        juice_agent_t *logAgent = nullptr;
        {
            std::lock_guard<std::mutex> g(s_mx);
            Peer &p = s_peers[i];
            if (!p.wanted && p.agent) {
                old = p.agent;
                oldCtx = p.ctx;
                p.agent = nullptr;
                p.ctx = nullptr;
            } else if (p.wanted && s_ready) {
                p.offerer = s_selfVip < p.vip;
                state = p.ctx ? p.ctx->state.load() : -1;
                bool up = state == JUICE_STATE_CONNECTED || state == JUICE_STATE_COMPLETED;
                if (p.offerer && !up && now >= p.retryAt) {
                    old = p.agent;
                    oldCtx = p.ctx;
                    p.agent = nullptr;
                    p.ctx = nullptr;
                    p.sid = s_sid++;
                    p.tries++;
                    p.retryAt = now + (p.tries < 6 ? 8.0 : 30.0);
                    p.loggedState = -1;
                    offer = true;
                } else if (p.offerer && state == JUICE_STATE_FAILED && p.retryAt > now + 2.0)
                    p.retryAt = now + 2.0;
                if (p.agent && state != p.loggedState) {
                    p.loggedState = state;
                    logAgent = p.agent;
                }
            }
            vip = p.vip;
            sid = p.sid;
            snprintf(name, sizeof name, "%s", p.name);
        }
        if (!old && !offer && !logAgent)
            continue;
        char ip[16];
        std::lock_guard<std::mutex> l(s_life);
        DestroyAgent(old, oldCtx);
        if (logAgent) {
            if (state == JUICE_STATE_CONNECTED || state == JUICE_STATE_COMPLETED) {
                char local[JUICE_MAX_CANDIDATE_SDP_STRING_LEN] = "?", remote[JUICE_MAX_CANDIDATE_SDP_STRING_LEN] = "?";
                juice_get_selected_candidates(logAgent, local, sizeof local, remote, sizeof remote);
                fprintf(stderr, "deburn3: online: nat: peer '%s' (%s) %s over ICE: local %s / remote %s\n", name,
                        Ip(vip, ip), state == JUICE_STATE_COMPLETED ? "completed" : "connected", local, remote);
            } else
                fprintf(stderr, "deburn3: online: nat: peer '%s' (%s): ICE %s\n", name, Ip(vip, ip),
                        juice_state_to_string((juice_state_t)state));
        }
        if (offer) {
            char desc[JUICE_MAX_SDP_STRING_LEN];
            Ctx *ctx = nullptr;
            juice_agent_t *a = CreateAgent(vip, sid, &ctx, desc, sizeof desc);
            if (!a)
                continue;
            {
                std::lock_guard<std::mutex> g(s_mx);
                Peer &p = s_peers[i];
                if (!p.wanted || p.vip != vip || p.sid != sid) {
                    DestroyAgent(a, ctx);
                    continue;
                }
                p.agent = a;
                p.ctx = ctx;
                QueueSignal(vip, "offer", sid, desc);
            }
            fprintf(stderr, "deburn3: online: nat: offering ICE to '%s' (%s, session %d)\n", name, Ip(vip, ip), sid);
            juice_gather_candidates(a);
        }
    }
}

void Thread()
{
    int lastSerial = -1;
    double nextConnect = 0;
    for (;;) {
        std::string token;
        int serial;
        {
            std::lock_guard<std::mutex> g(s_mx);
            token = s_token;
            serial = s_tokenSerial;
        }
        if (s_dead) {
            CloseSock();
            Sleep(500);
            continue;
        }
        // a new sign-in (PortNatSignedIn already forgot the old peers: their agents go in ManagePeers)
        lastSerial = serial;
        if (s_sock == INVALID_SOCKET && Now() >= nextConnect) {
            if (!Connect()) {
                nextConnect = Now() + 3.0;
                Sleep(50);
                continue;
            }
        }
        if (s_sock != INVALID_SOCKET && s_helloSerial != serial) {
            s_helloSerial = serial;
            SendRaw(Packet("dbnh", "TOKEN=" + token + "\n"));
        }
        if (s_sock == INVALID_SOCKET) {
            Sleep(50);
            continue;
        }
        Pump();
        ManagePeers();
        std::deque<std::string> out;
        {
            std::lock_guard<std::mutex> g(s_mx);
            if (s_ready)
                out.swap(s_tx);
        }
        for (auto &pkt : out)
            if (s_sock != INVALID_SOCKET)
                SendRaw(pkt);
        if (s_sock != INVALID_SOCKET && Now() - s_lastTx > 20.0)
            SendRaw(Packet("dbpg", ""));
    }
}

bool Enabled()
{
    if (s_mode < 0) {
        s_mode = PortOnlineGet().enabled ? PortOnlineGet().nat : 0;
        if (s_mode) {
            if (!LoadLibraryA("juice.dll")) {
                fprintf(stderr, "deburn3: online: nat: juice.dll did not load: plain UDP only\n");
                s_mode = 0;
            } else {
                const char *lv = getenv("B3_ONLINE_NATLOG");
                juice_set_log_handler(OnLog);
                juice_set_log_level(lv && atoi(lv) > 1 ? JUICE_LOG_LEVEL_VERBOSE
                                    : lv && atoi(lv) > 0 ? JUICE_LOG_LEVEL_DEBUG : JUICE_LOG_LEVEL_WARN);
            }
        }
    }
    return s_mode > 0;
}

} // namespace

extern "C" {

void PortNatSignedIn(const char *token)
{
    if (!token || !token[0] || !Enabled())
        return;
    {
        std::lock_guard<std::mutex> g(s_mx);
        if (s_token == token)
            return;
        s_token = token;
        s_tokenSerial++;
        // a new sign-in: new players with new virtual addresses; the old ones' agents are destroyed by the thread
        for (Peer &p : s_peers)
            p.wanted = false;
        s_ready = false;           // until the 'dbnh' reply for this token
        s_rx.clear();
        s_tx.clear();
    }
    if (!s_started) {
        s_started = true;
        std::thread(Thread).detach();
        fprintf(stderr, "deburn3: online: nat: ICE for the race traffic (nat = %s)\n", s_mode == 2 ? "relay" : "auto");
    }
}

void PortNatPeer(uint32_t vip, const char *name)
{
    if (!Enabled() || !s_started)
        return;
    std::lock_guard<std::mutex> g(s_mx);
    Peer *p = FindPeer(vip);
    if (!p && !(p = NewPeer(vip)))
        return;
    p->wanted = true;
    snprintf(p->name, sizeof p->name, "%s", name ? name : "");
}

void PortNatForget(uint32_t vip)
{
    if (!Enabled())
        return;
    std::lock_guard<std::mutex> g(s_mx);
    if (Peer *p = FindPeer(vip))
        p->wanted = false;
}

int PortNatSend(uint32_t vip, const char *buf, int len)
{
    if (!Enabled() || !s_started)
        return 0;
    std::lock_guard<std::mutex> l(s_life);
    juice_agent_t *a = nullptr;
    bool known = false;
    {
        std::lock_guard<std::mutex> g(s_mx);
        Peer *p = FindPeer(vip);
        if (p && p->ctx) {
            known = true;
            int st = p->ctx->state.load();
            if (st == JUICE_STATE_CONNECTED || st == JUICE_STATE_COMPLETED)
                a = p->agent;
        }
        if (p && a && !p->usedIce) {
            p->usedIce = true;
            char ip[16];
            fprintf(stderr, "deburn3: online: nat: race datagrams to '%s' (%s) now go over ICE\n", p->name,
                    Ip(vip, ip));
        }
    }
    if (a) {
        if (juice_send(a, buf, (size_t)len) == 0) {
            unsigned n = ++s_iceSent;
            if (n == 1 || n == 10 || n == 100 || n % 1000 == 0)
                fprintf(stderr, "deburn3: online: nat: sent %u datagrams over ICE\n", n);
            return 1;
        }
        return RelayOnly() ? -1 : 0;
    }
    (void)known;
    return RelayOnly() ? -1 : 0;
}

int PortNatPending(void)
{
    if (!s_started)
        return 0;
    std::lock_guard<std::mutex> g(s_mx);
    return !s_rx.empty();
}

int PortNatRecv(char *buf, int len, uint32_t *vip)
{
    if (!s_started)
        return -1;
    std::pair<uint32_t, std::string> d;
    {
        std::lock_guard<std::mutex> g(s_mx);
        if (s_rx.empty())
            return -1;
        d = std::move(s_rx.front());
        s_rx.pop_front();
    }
    int n = (int)d.second.size() < len ? (int)d.second.size() : len;
    memcpy(buf, d.second.data(), n);
    *vip = d.first;
    unsigned c = ++s_iceRecv;
    if (c == 1 || c == 10 || c == 100 || c % 1000 == 0)
        fprintf(stderr, "deburn3: online: nat: received %u datagrams over ICE\n", c);
    return n;
}

}
