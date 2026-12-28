// deburn3-lobby: our own lobby server for deburn3's online play (on2, 2026-11-29).
//
// It speaks the EA "Aries" lobby protocol the game's decompiled client sends (src/eaonline/lobbyapi.cpp,
// lobbysession.cpp, protoaries.cpp and the game's CLobbyClient in src/cg1/online/lobbyclient.cpp), as written up
// in docs/research/pc-port-online.md "Lobby protocol (on2)". No accounts: any name logs in, unique per server.
// Rooms, user lists, games (create / search / join / start / leave / delete) with every player's address handed to
// the others (the game then races peer to peer over UDP), chat, and empty rank / stats answers. Plain TCP (the
// client's SSL and packet cipher are only used when the server asks for them, and this one never does).
//
// Portable C++17 with only the platform's sockets: Winsock on Windows, BSD sockets elsewhere. One thread, select().
// Build: python port/lobbyserver/build.py (VS 2022's cl on Windows, c++ / g++ / clang++ elsewhere).
#ifdef _WIN32
#ifndef FD_SETSIZE
#define FD_SETSIZE 512
#endif
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <winsock2.h>
#include <ws2tcpip.h>
typedef SOCKET sock_t;
static const sock_t kBadSock = INVALID_SOCKET;
static int sock_close(sock_t s) { return closesocket(s); }
static bool sock_would_block() { int e = WSAGetLastError(); return e == WSAEWOULDBLOCK || e == WSAEINTR; }
static void sock_nonblock(sock_t s) { u_long on = 1; ioctlsocket(s, FIONBIO, &on); }
#else
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
typedef int sock_t;
static const sock_t kBadSock = -1;
static int sock_close(sock_t s) { return close(s); }
static bool sock_would_block() { return errno == EWOULDBLOCK || errno == EAGAIN || errno == EINTR; }
static void sock_nonblock(sock_t s) { fcntl(s, F_SETFL, fcntl(s, F_GETFL, 0) | O_NONBLOCK); }
#endif

#include <algorithm>
#include <chrono>
#include <csignal>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <fstream>
#include <map>
#include <memory>
#include <random>
#include <set>
#include <string>
#include <vector>

#include "aries.h"
#include "tagfield.h"

// on6: libjuice's STUN / TURN server (juice_server), compiled in by build.py (DEBURN_LOBBY_JUICE; MPL 2.0 sources
// from tools/portdeps.py's pin). Without it the server has the NAT signalling channel but answers no STUN.
#ifdef DEBURN_LOBBY_JUICE
#include <juice/juice.h>
#endif

using aries::fourcc;
using tagfield::Record;

static const char kServerVersion[] = "deburn3-lobby 1 (on6)";

// ---- logging -----------------------------------------------------------------------------------------------------

enum LogLevel { LOG_ERROR, LOG_WARN, LOG_INFO, LOG_DEBUG };
static int g_logLevel = LOG_INFO;

static void logf(int level, const char *fmt, ...)
{
    if (level > g_logLevel) return;
    static const char *names[] = {"error", "warn", "info", "debug"};
    char when[32];
    std::time_t t = std::time(nullptr);
    std::tm tmv;
#ifdef _WIN32
    localtime_s(&tmv, &t);
#else
    localtime_r(&t, &tmv);
#endif
    std::strftime(when, sizeof(when), "%Y-%m-%d %H:%M:%S", &tmv);
    std::fprintf(stdout, "%s [%s] ", when, names[level]);
    va_list ap;
    va_start(ap, fmt);
    std::vfprintf(stdout, fmt, ap);
    va_end(ap);
    std::fputc('\n', stdout);
    std::fflush(stdout);
}

// a record on one line for the log ('\n' -> " | ")
static std::string oneline(const std::string &text)
{
    std::string out;
    for (char c : text) {
        if (c == '\n') out += " | ";
        else if ((unsigned char)c < 0x20) out += '?';
        else out.push_back(c);
    }
    return out;
}

// ---- configuration -----------------------------------------------------------------------------------------------

struct Config
{
    std::string bind = "0.0.0.0";
    int port = 0x5532;                  // 21810: the port the game's OpenSession uses (src/frontend/online/connecting.cpp)
    std::string publicAddr;             // '@dir' ADDR; empty = the address the client reached us at
    std::string tag = "DEBURN=1";       // version tag NAME=VALUE every client must send (empty = off): on1's
                                        // PORT_LOBBY_PROTOCOL (port/include/port/online.h)
    int maxSessions = 64;
    int maxGames = 32;
    int maxPlayers = 8;                 // the game's own maximum (8 opponents in LobbyApiGameT, 8 net players)
    int idleTimeout = 120;              // seconds without a packet before a session is dropped
    int pingInterval = 20;              // seconds between '~png' (the client drops the link after 60 s of silence)
    std::string rooms = "Room 1,Room 2,Room 3";
    int roomLimit = 100;                // users per room
    std::string logLevel = "info";
    int virtualAddrs = 1;               // on5: a virtual address per player in the game's records (game_addr)
    int awayTimeout = 900;              // on5: seconds a started game whose players are all away (racing) is kept
    int resumeGames = 0;                // on5: 1 = a player signing in again after the race gets its game back
                                        // ('+who' G); 0 = it leaves the game, as the game itself expects (the
                                        // results lead to SELECT GAMERTAG with the session torn down)
    // on6 (pc-port-online.md "NAT traversal (on6)"): STUN (and TURN) on UDP for the clients' ICE agents
    int stunPort = -1;                  // -1 = the TCP port's number, 0 = no STUN / TURN
    int turn = 0;                       // 1 = relay through this server (TURN) for peers with no direct path
    std::string turnPorts;              // "A-B": the relay ports (default: any)
    int turnQuota = 8;                  // TURN allocations per signed-in player (one per peer it relays to)
};

static bool set_option(Config &c, const std::string &key0, const std::string &value)
{
    std::string key = key0;
    std::replace(key.begin(), key.end(), '-', '_');
    auto num = [&](int &dst) { dst = std::atoi(value.c_str()); return true; };
    if (key == "bind") { c.bind = value; return true; }
    if (key == "port") return num(c.port);
    if (key == "public_addr") { c.publicAddr = value; return true; }
    if (key == "tag") { c.tag = value; return true; }
    if (key == "max_sessions") return num(c.maxSessions);
    if (key == "max_games") return num(c.maxGames);
    if (key == "max_players") return num(c.maxPlayers);
    if (key == "idle_timeout") return num(c.idleTimeout);
    if (key == "ping_interval") return num(c.pingInterval);
    if (key == "rooms") { c.rooms = value; return true; }
    if (key == "room_limit") return num(c.roomLimit);
    if (key == "log_level") { c.logLevel = value; return true; }
    if (key == "virtual_addrs") return num(c.virtualAddrs);
    if (key == "away_timeout") return num(c.awayTimeout);
    if (key == "resume_games") return num(c.resumeGames);
    if (key == "stun_port") return num(c.stunPort);
    if (key == "turn") return num(c.turn);
    if (key == "turn_ports") { c.turnPorts = value; return true; }
    if (key == "turn_quota") return num(c.turnQuota);
    return false;
}

static std::string trim(const std::string &s)
{
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return std::string();
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

static bool load_config(Config &c, const std::string &path)
{
    std::ifstream in(path);
    if (!in) { std::fprintf(stderr, "cannot read %s\n", path.c_str()); return false; }
    std::string line;
    int n = 0;
    while (std::getline(in, line)) {
        ++n;
        line = trim(line);
        if (line.empty() || line[0] == '#' || line[0] == ';' || line[0] == '[') continue;
        size_t eq = line.find('=');
        if (eq == std::string::npos) { std::fprintf(stderr, "%s:%d: no '='\n", path.c_str(), n); return false; }
        std::string key = trim(line.substr(0, eq)), value = trim(line.substr(eq + 1));
        if (!set_option(c, key, value)) { std::fprintf(stderr, "%s:%d: unknown key %s\n", path.c_str(), n, key.c_str()); return false; }
    }
    return true;
}

static void usage()
{
    std::printf(
        "%s: lobby server for deburn3 online play\n"
        "usage: deburn3-lobby [--config FILE] [--KEY VALUE ...]\n"
        "  --bind ADDR          listen address (default 0.0.0.0)\n"
        "  --port N             TCP port (default 21810; 0 = any free port, printed at start)\n"
        "  --public-addr ADDR   address handed to clients for the lobby connection (default: the one they used)\n"
        "  --tag NAME=VALUE     version tag clients must send in their first record (default DEBURN=1; \"\" = off)\n"
        "  --max-sessions N     connections (default 64)\n"
        "  --max-games N        games at once (default 32)\n"
        "  --max-players N      players per game, at most 8 (default 8)\n"
        "  --idle-timeout S     drop a silent session after S seconds (default 120)\n"
        "  --ping-interval S    seconds between server pings (default 20)\n"
        "  --rooms A,B,C        room names (default \"Room 1,Room 2,Room 3\")\n"
        "  --room-limit N       users per room (default 100)\n"
        "  --log-level L        error, warn, info or debug (debug logs every packet)\n"
        "  --virtual-addrs 0|1  a virtual address per player in the game's records, real address and race port\n"
        "                       beside it (default 1: any number of players on one address; 0 = one per address)\n"
        "  --away-timeout S     keep a started game whose players are all away racing S seconds (default 900)\n"
        "  --stun-port N        UDP port of the STUN / TURN server for NAT traversal (default: the TCP port's\n"
        "                       number; 0 = none: clients then use host candidates only)\n"
        "  --turn 0|1           relay race traffic for peers with no direct path (TURN; default 0: every\n"
        "                       relayed datagram passes through this server, which costs its bandwidth)\n"
        "  --turn-ports A-B     UDP ports for the relayed addresses (default: any free port)\n"
        "  --turn-quota N       relay allocations per signed-in player (default 8)\n"
        "The config file holds the same keys as KEY = VALUE lines (dashes or underscores).\n",
        kServerVersion);
}

// ---- model -------------------------------------------------------------------------------------------------------

namespace sysflag {
constexpr unsigned kLocked = 0x1000;    // LOBBYGAME_SYSFLAG_LOCKED (src/cg1/online/lobbyservices.cpp LockGame)
constexpr unsigned kRanked = 0x10000;   // ranked (LobbyOnlineInfoCallback 0x1BBD90; game list flag 2)
// on4: the race has started. The server sets it on 'gsta'. A joiner's lobby page launches on it:
// CB3OnlineLobbyPage::UpdateLaunchGame 0xA1560 sees bit 19 in its game record and goes to state 0xB, which
// launches. Game list flag 1 (CLobbyClient::ListGames 0x1BB370); the host clears it with 'gset' after the race
// (CLobbyClient slot 27 0x1BB980, src's "ClearGameRanked", and slot 26 0x1BB970 "IsGameRanked" tests it).
constexpr unsigned kStarted = 0x80000;
}

namespace userflag {
constexpr unsigned kSelf = 0x200000;    // F bit 21 ('U'): this '+usr' row / '+msg' is our own (lobbyapi.cpp)
constexpr unsigned kMsgInGame = 0x80;   // 'mesg' ATTR bit 7: sent from inside a game (CLobbyClient::SendChat)
}

struct Room
{
    int id = 0;
    std::string name;
    unsigned flags = 0x8;               // F bit 3 ('C'): the room list's filter keeps only these (LobbyRoomHasFlag8)
    std::set<int> users;                // user idents
};

struct Member
{
    int user = 0;
    std::string params;                 // USERPARAMS ("a,b,c,"): OPPARAMn
    // on3: a member of a started game whose lobby connection closed stays in the game (the game closes its lobby
    // connection when the race starts; the race itself runs peer to peer), listed from this copy of its record
    bool away = false;
    std::string name;
    uint32_t addr = 0, lanAddr = 0;
    int udpPort = 0;
};

struct Game
{
    int id = 0;
    std::string name, pass, host, params;
    int room = 0;
    int minSize = 2, maxSize = 8;
    unsigned sysFlags = 0, custFlags = 0;
    int seed = 0;
    uint32_t when = 0;
    bool started = false;
    std::vector<Member> members;        // members[0] is the host while the game lives
    // on5: when the last present member went away (the race; every member away = deleted after --away-timeout)
    std::chrono::steady_clock::time_point allAwaySince;
};

// Signal (on6): deburn3's own NAT signalling connection ('dbnh' first), opened by port code beside the EA client's
enum class ConnKind { Unknown, Redirector, Lobby, Signal };

struct Session
{
    int id = 0;
    sock_t sock = kBadSock;
    uint32_t peerAddr = 0;              // host order
    int peerPort = 0;
    uint32_t localAddr = 0;             // our end of the TCP connection (host order)
    std::string rbuf, wbuf;
    ConnKind kind = ConnKind::Unknown;
    bool closing = false;
    std::chrono::steady_clock::time_point lastRx, lastPing, closeAt;
    // lobby state
    int user = 0;                       // user ident once 'auth' succeeded (0 = not logged in)
    bool persona = false;               // 'pers' answered: '+who' was sent
    std::string name;
    uint32_t lanAddr = 0;               // 'addr' ADDR (the client's own idea of its address)
    int lanPort = 0;
    int udpPort = 0;                    // VERS DBUDP: the client's race socket port (on3; 0 = not sent)
    bool keptAway = false;              // on3: its connection closed while its game was started: kept in the game
    int room = 0;
    int game = 0;
    int natUser = 0;                    // on6: a signalling connection's player (user ident, from its 'dbnh' TOKEN)
    bool selRooms = true, selUsers = true, selGames = true, selStats = true, selMesgs = true;
};

static std::string lower(std::string s)
{
    for (auto &c : s) if (c >= 'A' && c <= 'Z') c = (char)(c + 32);
    return s;
}

// ---- the server --------------------------------------------------------------------------------------------------

class Server
{
public:
    explicit Server(const Config &cfg) : m_cfg(cfg), m_rng(std::random_device{}())
    {
        size_t eq = cfg.tag.find('=');
        if (!cfg.tag.empty() && eq != std::string::npos) {
            m_tagName = cfg.tag.substr(0, eq);
            m_tagValue = cfg.tag.substr(eq + 1);
        }
        int id = 1;
        size_t pos = 0;
        while (pos <= cfg.rooms.size()) {
            size_t comma = cfg.rooms.find(',', pos);
            std::string name = trim(cfg.rooms.substr(pos, comma == std::string::npos ? std::string::npos : comma - pos));
            if (!name.empty()) {
                Room r;
                r.id = id++;
                r.name = name.substr(0, 0x23);
                m_rooms[r.id] = r;
            }
            if (comma == std::string::npos) break;
            pos = comma + 1;
        }
    }

    bool start()
    {
        m_listen = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (m_listen == kBadSock) { logf(LOG_ERROR, "socket() failed"); return false; }
        int on = 1;
        setsockopt(m_listen, SOL_SOCKET, SO_REUSEADDR, (const char *)&on, sizeof(on));
        sockaddr_in sa{};
        sa.sin_family = AF_INET;
        sa.sin_port = htons((unsigned short)m_cfg.port);
        if (inet_pton(AF_INET, m_cfg.bind.c_str(), &sa.sin_addr) != 1) {
            logf(LOG_ERROR, "bad bind address %s", m_cfg.bind.c_str());
            return false;
        }
        if (bind(m_listen, (sockaddr *)&sa, sizeof(sa)) != 0 || listen(m_listen, 16) != 0) {
            logf(LOG_ERROR, "cannot listen on %s:%d", m_cfg.bind.c_str(), m_cfg.port);
            return false;
        }
        socklen_t len = sizeof(sa);
        getsockname(m_listen, (sockaddr *)&sa, &len);
        m_port = ntohs(sa.sin_port);
        sock_nonblock(m_listen);
        if (!m_cfg.publicAddr.empty()) {
            in_addr ia{};
            if (inet_pton(AF_INET, m_cfg.publicAddr.c_str(), &ia) != 1) {
                logf(LOG_ERROR, "bad public address %s", m_cfg.publicAddr.c_str());
                return false;
            }
            m_publicAddr = ntohl(ia.s_addr);
        }
        logf(LOG_INFO, "%s listening on %s:%d (tag %s, %d rooms, max %d sessions / %d games / %d players)",
             kServerVersion, m_cfg.bind.c_str(), m_port, m_cfg.tag.empty() ? "off" : m_cfg.tag.c_str(),
             (int)m_rooms.size(), m_cfg.maxSessions, m_cfg.maxGames, m_cfg.maxPlayers);
        start_stun();
        return true;
    }

    ~Server()
    {
#ifdef DEBURN_LOBBY_JUICE
        if (m_juice) juice_server_destroy(m_juice);
#endif
    }

    // on6: the STUN / TURN server (libjuice's juice_server, its own thread) on UDP --stun-port (default the TCP
    // port's number, so one port number serves the lobby, STUN and TURN). TURN needs credentials at creation: an
    // internal random one; each signed-in player gets its own temporary credentials in the 'dbnh' reply.
    void start_stun()
    {
#ifdef DEBURN_LOBBY_JUICE
        if (m_cfg.stunPort == 0) { logf(LOG_INFO, "STUN / TURN off (--stun-port 0)"); return; }
        juice_set_log_level(g_logLevel >= LOG_DEBUG ? JUICE_LOG_LEVEL_INFO : JUICE_LOG_LEVEL_WARN);
        std::string pass = random_hex(16);
        juice_server_credentials_t cred{};
        cred.username = "deburn3-internal";
        cred.password = pass.c_str();
        cred.allocations_quota = 1;
        juice_server_config_t sc{};
        sc.credentials = m_cfg.turn ? &cred : nullptr;
        sc.credentials_count = m_cfg.turn ? 1 : 0;
        sc.max_allocations = std::max(8, m_cfg.maxSessions * std::max(1, m_cfg.turnQuota));
        sc.max_peers = 16;
        sc.bind_address = m_cfg.bind == "0.0.0.0" ? nullptr : m_cfg.bind.c_str();
        sc.external_address = m_cfg.publicAddr.empty() ? nullptr : m_cfg.publicAddr.c_str();
        sc.realm = "deburn3";
        size_t dash = m_cfg.turnPorts.find('-');
        int a = std::atoi(m_cfg.turnPorts.c_str());
        int b = dash == std::string::npos ? 0 : std::atoi(m_cfg.turnPorts.c_str() + dash + 1);
        if (a > 0 && b >= a && b <= 0xFFFF) {
            sc.relay_port_range_begin = (uint16_t)a;
            sc.relay_port_range_end = (uint16_t)b;
        }
        sc.port = (uint16_t)(m_cfg.stunPort < 0 ? m_port : m_cfg.stunPort);
        m_juice = juice_server_create(&sc);
        if (!m_juice && m_cfg.stunPort < 0) {
            logf(LOG_WARN, "UDP port %d is taken: STUN / TURN on a free port", (int)sc.port);
            sc.port = 0;
            m_juice = juice_server_create(&sc);
        }
        if (!m_juice) { logf(LOG_ERROR, "STUN / TURN server did not start: clients use host candidates only"); return; }
        m_stunPort = juice_server_get_port(m_juice);
        logf(LOG_INFO, "STUN%s on UDP port %d", m_cfg.turn ? " and TURN relay" : " (TURN relay off: --turn 1)",
             m_stunPort);
#else
        logf(LOG_INFO, "built without libjuice: no STUN / TURN (NAT signalling only)");
#endif
    }

    void run(volatile std::sig_atomic_t *stop)
    {
        while (!*stop) {
            fd_set rd, wr;
            FD_ZERO(&rd);
            FD_ZERO(&wr);
            FD_SET(m_listen, &rd);
            sock_t top = m_listen;
            for (auto &kv : m_sessions) {
                Session &s = *kv.second;
                FD_SET(s.sock, &rd);
                if (!s.wbuf.empty()) FD_SET(s.sock, &wr);
                top = std::max(top, s.sock);
            }
            timeval tv{0, 200000};
            int n = select((int)top + 1, &rd, &wr, nullptr, &tv);
            if (n < 0 && !sock_would_block()) { logf(LOG_ERROR, "select() failed"); break; }
            if (n > 0) {
                if (FD_ISSET(m_listen, &rd)) accept_all();
                std::vector<int> ids;
                for (auto &kv : m_sessions) ids.push_back(kv.first);
                for (int id : ids) {
                    auto it = m_sessions.find(id);
                    if (it == m_sessions.end()) continue;
                    Session &s = *it->second;
                    if (FD_ISSET(s.sock, &rd)) read_from(s);
                    if (m_sessions.count(id) && FD_ISSET(s.sock, &wr)) flush(s);
                }
            }
            timers();
            reap();
        }
        logf(LOG_INFO, "stopping");
        for (auto &kv : m_sessions) sock_close(kv.second->sock);
        sock_close(m_listen);
    }

private:
    using Clock = std::chrono::steady_clock;

    // ---- connections ---------------------------------------------------------------------------------------------

    void accept_all()
    {
        for (;;) {
            sockaddr_in sa{};
            socklen_t len = sizeof(sa);
            sock_t c = accept(m_listen, (sockaddr *)&sa, &len);
            if (c == kBadSock) return;
            if ((int)m_sessions.size() >= m_cfg.maxSessions || (int)m_sessions.size() >= FD_SETSIZE - 2) {
                logf(LOG_WARN, "session limit (%d) reached: refusing %s", m_cfg.maxSessions,
                     tagfield::addr_text(ntohl(sa.sin_addr.s_addr)).c_str());
                sock_close(c);
                continue;
            }
            sock_nonblock(c);
            int on = 1;
            setsockopt(c, IPPROTO_TCP, TCP_NODELAY, (const char *)&on, sizeof(on));
            auto s = std::make_unique<Session>();
            s->id = ++m_nextSession;
            s->sock = c;
            s->peerAddr = ntohl(sa.sin_addr.s_addr);
            s->peerPort = ntohs(sa.sin_port);
            sockaddr_in la{};
            socklen_t llen = sizeof(la);
            getsockname(c, (sockaddr *)&la, &llen);
            s->localAddr = ntohl(la.sin_addr.s_addr);
            s->lastRx = s->lastPing = Clock::now();
            logf(LOG_INFO, "#%d connected from %s:%d", s->id, tagfield::addr_text(s->peerAddr).c_str(), s->peerPort);
            m_sessions[s->id] = std::move(s);
        }
    }

    void read_from(Session &s)
    {
        char buf[8192];
        int n = (int)recv(s.sock, buf, sizeof(buf), 0);
        if (n == 0) { drop(s, "closed by the client"); return; }
        if (n < 0) {
            if (!sock_would_block()) drop(s, "connection lost");
            return;
        }
        s.rbuf.append(buf, n);
        aries::Packet pkt;
        for (;;) {
            int r = aries::decode(s.rbuf, pkt);
            if (r == 0) break;
            if (r < 0) { drop(s, "bad packet size"); return; }
            s.lastRx = Clock::now();
            if (!s.closing) handle(s, pkt);
            if (!m_sessions.count(s.id)) return;
        }
    }

    void flush(Session &s)
    {
        while (!s.wbuf.empty()) {
            int n = (int)::send(s.sock, s.wbuf.data(), (int)std::min<size_t>(s.wbuf.size(), 65536), 0);
            if (n <= 0) {
                if (n < 0 && sock_would_block()) return;
                drop(s, "send error");
                return;
            }
            s.wbuf.erase(0, n);
        }
    }

    // marks a session for removal (the model is cleaned up at once, the socket in reap())
    void drop(Session &s, const char *why)
    {
        if (m_dead.count(s.id)) return;
        if (s.name.empty()) logf(LOG_INFO, "#%d: %s", s.id, why);
        else logf(LOG_INFO, "#%d (%s): %s", s.id, s.name.c_str(), why);
        logout(s);
        m_dead.insert(s.id);
    }

    void reap()
    {
        auto now = Clock::now();
        for (auto &kv : m_sessions) {
            Session &s = *kv.second;
            if (s.closing && (s.wbuf.empty() || now >= s.closeAt) && !m_dead.count(s.id)) drop(s, "closed by the server");
        }
        for (int id : m_dead) {
            auto it = m_sessions.find(id);
            if (it == m_sessions.end()) continue;
            sock_close(it->second->sock);
            m_sessions.erase(it);
        }
        m_dead.clear();
    }

    void close_after_flush(Session &s)
    {
        s.closing = true;
        s.closeAt = Clock::now() + std::chrono::seconds(5);
    }

    void timers()
    {
        auto now = Clock::now();
        for (auto &kv : m_sessions) {
            Session &s = *kv.second;
            if (m_dead.count(s.id)) continue;
            auto idle = std::chrono::duration_cast<std::chrono::seconds>(now - s.lastRx).count();
            int limit = s.kind == ConnKind::Lobby || s.kind == ConnKind::Signal ? m_cfg.idleTimeout : 30;
            if (idle > limit) { drop(s, "idle timeout"); continue; }
            if (s.kind == ConnKind::Lobby && !s.closing &&
                std::chrono::duration_cast<std::chrono::seconds>(now - s.lastPing).count() >= m_cfg.pingInterval) {
                s.lastPing = now;
                // '~png': the client echoes it (with TIME = its own ping result) and sets its clock from REF
                send(s, fourcc("~png"), 0, Record().num("REF", (long long)std::time(nullptr)));
            }
        }
        // on5: a started game whose players are all away (racing) waits --away-timeout seconds for them to come back
        std::vector<int> gone;
        for (auto &kv : m_games) {
            const Game &g = kv.second;
            bool allAway = !g.members.empty() &&
                           std::all_of(g.members.begin(), g.members.end(), [](const Member &m) { return m.away; });
            if (allAway && std::chrono::duration_cast<std::chrono::seconds>(now - g.allAwaySince).count() >
                               m_cfg.awayTimeout)
                gone.push_back(g.id);
        }
        for (int id : gone) delete_game(id, "no player came back after the race");
    }

    // ---- sending -------------------------------------------------------------------------------------------------

    void send(Session &s, uint32_t kind, uint32_t type, const Record &rec) { send_text(s, kind, type, rec.text()); }

    void send_text(Session &s, uint32_t kind, uint32_t type, const std::string &text)
    {
        if (m_dead.count(s.id) || (s.closing && s.wbuf.empty() && s.closeAt <= Clock::now())) return;
        if (text.size() + aries::kHeader + 1 > (size_t)aries::kMaxPacket) {
            logf(LOG_WARN, "#%d %s record too long (%d bytes): not sent", s.id, aries::fourcc_text(kind).c_str(),
                 (int)text.size());
            return;
        }
        logf(LOG_DEBUG, "#%d -> %s %s %s", s.id, aries::fourcc_text(kind).c_str(), type_text(type).c_str(),
             oneline(text).c_str());
        s.wbuf += aries::encode(kind, type, text);
        if (s.wbuf.size() > (1u << 20)) {
            // a client that stopped reading: dropped in reap(), never in the middle of a model change
            logf(LOG_WARN, "#%d send buffer overflow", s.id);
            s.wbuf.clear();
            s.closing = true;
            s.closeAt = Clock::now();
        }
    }

    void reply(Session &s, const aries::Packet &req, const Record &rec) { send(s, req.kind, 0, rec); }
    void fail(Session &s, const aries::Packet &req, const char (&code)[5])
    {
        logf(LOG_DEBUG, "#%d %s refused: %s", s.id, aries::fourcc_text(req.kind).c_str(), code);
        send_text(s, req.kind, fourcc(code), std::string());
    }

    static std::string type_text(uint32_t type)
    {
        if (type == 0) return "0";
        return "'" + aries::fourcc_text(type) + "'";
    }

    // ---- lookups -------------------------------------------------------------------------------------------------

    Session *user_session(int user)
    {
        auto it = m_users.find(user);
        if (it == m_users.end()) return nullptr;
        auto st = m_sessions.find(it->second);
        return st == m_sessions.end() ? nullptr : st->second.get();
    }

    Session *find_user(const std::string &name)
    {
        std::string key = lower(name);
        for (auto &kv : m_sessions) {
            Session &s = *kv.second;
            if (s.user != 0 && !m_dead.count(s.id) && lower(s.name) == key) return &s;
        }
        return nullptr;
    }

    Game *find_game(const std::string &name)
    {
        std::string key = lower(name);
        for (auto &kv : m_games)
            if (lower(kv.second.name) == key) return &kv.second;
        return nullptr;
    }

    Game *game_of(Session &s)
    {
        auto it = m_games.find(s.game);
        return it == m_games.end() ? nullptr : &it->second;
    }

    Room *room_of(int id)
    {
        auto it = m_rooms.find(id);
        return it == m_rooms.end() ? nullptr : &it->second;
    }

    uint32_t lobby_addr(const Session &s) const { return m_publicAddr ? m_publicAddr : s.localAddr; }

    bool tagged(const char *rec) const
    {
        if (m_tagName.empty()) return true;
        return tagfield::has(rec, m_tagName.c_str()) && tagfield::get_string(rec, m_tagName.c_str()) == m_tagValue;
    }

    void add_tag(Record &r) const
    {
        if (!m_tagName.empty()) r.str(m_tagName, m_tagValue);
    }

    // ---- records -------------------------------------------------------------------------------------------------

    // '+rom' row (LobbyApiUpdate: I N H D F A T L; no N = removed)
    Record room_record(const Room &r) const
    {
        Record rec;
        rec.num("I", r.id).str("N", r.name).str("H", "").str("D", r.name).flags("F", r.flags);
        rec.num("T", (int)r.users.size()).num("L", m_cfg.roomLimit);
        return rec;
    }

    // on5: the address a player has in the records the game reads. The game keys its race peers by IPv4 alone
    // (CNetSession::ReceiveMessages), so instances on one address (one PC, or behind one NAT) need addresses of their
    // own: 127.219.x.y from the user ident, the same in every record (also the player's own '+who'). The real
    // address and race port go beside it (DBADDR / DBUDP, DBADDRn / DBUDPn), and deburn3's port layer maps one to the
    // other (port/online/xonline.cpp PortNetSetPeer). --virtual-addrs 0 hands out the real addresses (on3).
    uint32_t game_addr(int user, uint32_t real) const
    {
        return m_cfg.virtualAddrs ? (0x7FDB0000u | ((unsigned)user & 0xFFFFu)) : real;
    }

    // '+who' (our own record) / '+usr' (a user of our room); LobbyApiUserDecode's fields
    Record user_record(const Session &u, bool self) const
    {
        Record rec;
        rec.num("I", u.user).str("N", u.name).flags("F", self ? userflag::kSelf : 0)
            .addr("A", game_addr(u.user, u.peerAddr));
        rec.addr("LA", u.lanAddr).num("R", u.room).num("G", u.game).str("P", u.name);
        if (m_cfg.virtualAddrs) rec.addr("DBADDR", u.peerAddr);
        if (u.udpPort) rec.num("DBUDP", u.udpPort);
        return rec;
    }

    Record who_record(Session &s)
    {
        Record rec = user_record(s, false);
        Room *r = room_of(s.room);
        rec.num("RI", s.room).num("RT", r ? (int)r->users.size() : 0).str("RM", r ? r->name : "");
        rec.flags("RF", r ? r->flags : 0);
        return rec;
    }

    // a game (LobbyApiGameDecode: '+agm', '+gam', '+ses', the 'gget' reply)
    Record game_record(const Game &g)
    {
        Record rec;
        rec.num("IDENT", g.id).str("NAME", g.name).str("HOST", g.host).str("PARAMS", g.params).num("ROOM", g.room);
        rec.num("CUSTFLAGS", g.custFlags).num("SYSFLAGS", g.sysFlags).num("COUNT", (int)g.members.size());
        rec.num("MINSIZE", g.minSize).num("MAXSIZE", g.maxSize).num("NUMPART", 0).num("SEED", g.seed);
        rec.num("WHEN", g.when);
        for (size_t i = 0; i < g.members.size(); ++i) {
            const Member &m = g.members[i];
            Session *u = m.away ? nullptr : user_session(m.user);
            std::string n = std::to_string(i);
            rec.num("OPID" + n, m.user).str("OPPO" + n, u ? u->name : m.name);
            uint32_t real = u ? u->peerAddr : m.addr;
            rec.addr("ADDR" + n, game_addr(m.user, real)).addr("LADDR" + n, u ? u->lanAddr : m.lanAddr);
            // on3: the player's race socket port, which the game itself does not carry (it addresses every
            // peer on port 1000); deburn3 clients map ADDRn:1000 to DBADDRn:DBUDPn (on5: ADDRn virtual)
            if (m_cfg.virtualAddrs) rec.addr("DBADDR" + n, real);
            int udp = u ? u->udpPort : m.udpPort;
            if (udp) rec.num("DBUDP" + n, udp);
            rec.num("OPPART" + n, 0).str("OPPARAM" + n, m.params).num("OPFLAG" + n, 0);
        }
        return rec;
    }

    Record pop_record()
    {
        std::string z;
        for (auto &kv : m_rooms) {
            if (!z.empty()) z += ",";
            z += std::to_string(kv.first) + "," + std::to_string(kv.second.users.size());
        }
        return Record().str("Z", z);
    }

    Record stats_record()
    {
        int users = 0, inRooms = 0, inGames = 0, started = 0;
        for (auto &kv : m_sessions) {
            const Session &s = *kv.second;
            if (s.user == 0 || m_dead.count(s.id)) continue;
            ++users;
            if (s.room) ++inRooms;
            if (s.game) ++inGames;
        }
        for (auto &kv : m_games) if (kv.second.started) ++started;
        return Record().num("UIL", users).num("UIR", inRooms).num("UIG", inGames).num("GIP", started)
            .num("GCR", (int)m_games.size()).num("GCM", m_cfg.maxGames);
    }

    // the 'conf' record (the 'news' NAME=7 reply, kept by LobbyApiConfigCb)
    Record conf_record() const
    {
        Record rec;
        // an empty XBOX_REMAP keeps LobbyRemapInit (src/eaonline/lobbysession.cpp) from installing EA's default
        // address remap list; no BUDDY_SERVER / TOSAC_URL / NEWS_URL: buddies and news stay offline
        rec.raw("XBOX_REMAP", "");
        rec.str("SERVER", kServerVersion);
        add_tag(rec);
        return rec;
    }

    // ---- pushes --------------------------------------------------------------------------------------------------

    std::vector<Session *> room_users(int room)
    {
        std::vector<Session *> out;
        Room *r = room_of(room);
        if (!r) return out;
        for (int u : r->users)
            if (Session *s = user_session(u)) out.push_back(s);
        return out;
    }

    // users who see game g in their list slot 5 ('+agm'): its room and its members
    std::vector<Session *> game_watchers(const Game &g)
    {
        std::vector<Session *> out = room_users(g.room);
        for (const Member &m : g.members) {
            Session *s = user_session(m.user);
            if (s && std::find(out.begin(), out.end(), s) == out.end()) out.push_back(s);
        }
        return out;
    }

    void push_who(Session &s)
    {
        if (s.persona) send(s, fourcc("+who"), 0, who_record(s));
    }

    void push_user_to_room(Session &u)
    {
        for (Session *o : room_users(u.room)) {
            if (!o->selUsers) continue;
            Record rec = user_record(u, o == &u);
            rec.num("T", (int)room_of(u.room)->users.size());
            send(*o, fourcc("+usr"), 0, rec);
        }
    }

    void push_game(Game &g)
    {
        Record rec = game_record(g);
        for (Session *o : game_watchers(g)) send(*o, fourcc("+agm"), 0, rec);
    }

    void push_game_gone(const Game &g, const std::vector<Session *> &to)
    {
        for (Session *o : to) send(*o, fourcc("+agm"), 0, Record().num("IDENT", g.id));
    }

    void push_pop()
    {
        Record rec = pop_record();
        for (auto &kv : m_sessions) {
            Session &s = *kv.second;
            if (s.user && s.selRooms && !m_dead.count(s.id)) send(s, fourcc("+pop"), 0, rec);
        }
    }

    // ---- model changes -------------------------------------------------------------------------------------------

    void leave_room(Session &s)
    {
        Room *r = room_of(s.room);
        int old = s.room;
        s.room = 0;
        if (!r) return;
        r->users.erase(s.user);
        for (Session *o : room_users(old))
            if (o->selUsers) send(*o, fourcc("+usr"), 0, Record().num("I", s.user).num("T", (int)r->users.size()));
    }

    void delete_game(int id, const char *why)
    {
        auto it = m_games.find(id);
        if (it == m_games.end()) return;
        Game g = it->second;
        std::vector<Session *> watchers = game_watchers(g);
        m_games.erase(it);
        logf(LOG_INFO, "game %d \"%s\" deleted (%s)", g.id, g.name.c_str(), why);
        push_game_gone(g, watchers);
        for (const Member &m : g.members) {
            Session *u = user_session(m.user);
            if (!u) continue;
            u->game = 0;
            push_who(*u);
            if (u->room) push_user_to_room(*u);
        }
    }

    // takes s out of its game. The last player leaving deletes it; the host leaving hands HOST to the next member:
    // the game itself migrates the race host (CNetSession::UpdateHostKeepAlive), and a vanished game would make every
    // client leave (CheckSelfListed); a host who quits on purpose sends 'gdel'
    void leave_game(Session &s, const char *why)
    {
        Game *g = game_of(s);
        if (!g) { s.game = 0; return; }
        // on3: the game closes its lobby connection when the race starts (the host right after 'gsta'); in a started
        // game a lost connection leaves the player in the game, away, so the other players' sessions (which follow
        // the game record: CheckSelfListed / the lobby player listener) keep it and the race goes on
        if (g->started && std::strcmp(why, "disconnected") == 0) {
            int present = 0;
            for (Member &m : g->members) {
                if (m.user == s.user) {
                    m.away = true;
                    m.name = s.name;
                    m.addr = s.peerAddr;
                    m.lanAddr = s.lanAddr;
                    m.udpPort = s.udpPort;
                } else if (!m.away) {
                    ++present;
                }
            }
            s.game = 0;
            // on5: every player closes its lobby connection for the race, and they all come back after it (signing
            // in again: auth_back): a game whose members are all away is kept for --away-timeout seconds
            if (present == 0) g->allAwaySince = Clock::now();
            logf(LOG_INFO, "%s's lobby connection closed during game %d \"%s\": kept in the game%s", s.name.c_str(),
                 g->id, g->name.c_str(), present == 0 ? " (every player is away now)" : "");
            s.keptAway = true;
            return;
        }
        if (g->members.size() <= 1) {
            delete_game(g->id, why);
            return;
        }
        std::vector<Session *> watchers = game_watchers(*g);
        bool wasHost = g->members[0].user == s.user;
        g->members.erase(std::remove_if(g->members.begin(), g->members.end(),
                                        [&](const Member &m) { return m.user == s.user; }),
                         g->members.end());
        s.game = 0;
        logf(LOG_INFO, "%s left game %d \"%s\" (%s)", s.name.c_str(), g->id, g->name.c_str(), why);
        if (std::all_of(g->members.begin(), g->members.end(), [](const Member &m) { return m.away; })) {
            delete_game(g->id, "only players away are left");
            push_who(s);
            if (s.room) push_user_to_room(s);
            return;
        }
        if (wasHost) {
            Session *next = user_session(g->members[0].user);
            g->host = next ? next->name : std::string();
            logf(LOG_INFO, "game %d \"%s\": %s is the host now", g->id, g->name.c_str(), g->host.c_str());
        }
        Record rec = game_record(*g);
        for (Session *o : watchers) send(*o, fourcc("+agm"), 0, rec);    // s keeps a copy without its name
        push_who(s);
        if (s.room) push_user_to_room(s);
    }

    void logout(Session &s)
    {
        if (s.user == 0) return;
        leave_game(s, "disconnected");
        int room = s.room;
        if (s.keptAway) {
            // on3: a player kept in a started game stays listed in its room for the others: their lobby player
            // listeners (and the peer lookups, CLobbyClient::GetMachineAddress) read the room's user list
            if (Room *r = room_of(s.room)) r->users.erase(s.user);
            s.room = 0;
            room = 0;
        } else {
            leave_room(s);
        }
        m_users.erase(s.user);
        if (s.udpPort) m_recentNames[instance_key(s.peerAddr, s.udpPort)] = s.name;   // on5: remembered_name
        logf(LOG_INFO, "%s logged out", s.name.c_str());
        s.user = 0;
        if (room) push_pop();
    }

    // ---- request handling ----------------------------------------------------------------------------------------

    void handle(Session &s, const aries::Packet &p)
    {
        const char *rec = p.payload.c_str();
        logf(LOG_DEBUG, "#%d <- %s %s %s", s.id, aries::fourcc_text(p.kind).c_str(), type_text(p.type).c_str(),
             oneline(p.payload).c_str());
        const uint32_t k = p.kind;

        // the redirector half ('@tic' and '@dir' come first on a fresh connection to the configured host/port)
        if (k == fourcc("@tic")) { s.kind = ConnKind::Redirector; return; }   // "RC4+MD5-V2": no ticket = plain
        if (k == fourcc("@dir")) { on_dir(s, p, rec); return; }
        if (k == fourcc("~png")) return;                                       // the client's echo of our ping
        // on6: deburn3's NAT signalling connection (port code beside the EA client; never on a lobby connection)
        if (k == fourcc("dbnh") && s.kind != ConnKind::Lobby && s.kind != ConnKind::Redirector) {
            on_nat_hello(s, p, rec);
            return;
        }
        if (s.kind == ConnKind::Signal) {
            if (k == fourcc("dbsg")) on_nat_signal(s, p, rec);
            else if (k == fourcc("dbnh")) on_nat_hello(s, p, rec);   // signed in again: a new token
            // 'dbpg': the client's keep-alive, nothing to answer
            return;
        }

        if (s.kind != ConnKind::Lobby) {
            s.kind = ConnKind::Lobby;
            s.lastPing = Clock::now();
        }
        if (k == fourcc("addr")) {
            // no reply: the client sends it without a request record
            s.lanAddr = tagfield::get_address(rec, "ADDR", 0);
            s.lanPort = tagfield::get_number(rec, "PORT", 0);
            return;
        }
        if (k == fourcc("skey")) { reply(s, p, Record()); return; }           // no SKEY: plain PASS, no RC4 key
        if (k == fourcc("news")) { on_news(s, p, rec); return; }
        if (k == fourcc("sele")) { on_sele(s, p, rec); return; }
        if (k == fourcc("auth")) { on_auth(s, p, rec); return; }
        if (k == fourcc("acct")) {
            // accounts-free: an account "registration" always succeeds
            if (!tagged(rec)) { fail(s, p, "auth"); close_after_flush(s); return; }
            reply(s, p, Record().str("NAME", tagfield::get_string(rec, "NAME")));
            return;
        }
        if (k == fourcc("pass")) { reply(s, p, Record()); return; }

        if (s.user == 0) {
            // a reply typed 'auth' makes the client log out (LobbyApiUpdate)
            fail(s, p, "auth");
            return;
        }
        if (k == fourcc("pers")) { on_pers(s, p, rec); return; }
        if (k == fourcc("move") || k == fourcc("room")) { on_move(s, p, rec); return; }
        if (k == fourcc("gcre")) { on_gcre(s, p, rec); return; }
        if (k == fourcc("gjoi")) { on_gjoi(s, p, rec); return; }
        if (k == fourcc("gset")) { on_gset(s, p, rec); return; }
        if (k == fourcc("gsta")) { on_gsta(s, p, rec); return; }
        if (k == fourcc("glea")) { on_glea(s, p, rec); return; }
        if (k == fourcc("gdel")) { on_gdel(s, p, rec); return; }
        if (k == fourcc("gget")) { on_gget(s, p, rec); return; }
        if (k == fourcc("gsea")) { on_gsea(s, p, rec); return; }
        if (k == fourcc("mesg")) { on_mesg(s, p, rec); return; }
        if (k == fourcc("onln")) { on_onln(s, p, rec); return; }
        if (k == fourcc("lost")) {
            Session *u = find_user(tagfield::get_string(rec, "NAME"));
            if (u) reply(s, p, Record().str("NAME", u->name));
            else fail(s, p, "uusr");
            return;
        }
        // rank and stats stay offline: answered, empty
        if (k == fourcc("sviw")) { reply(s, p, Record().num("N", 0)); return; }        // LobbyTrackerOnView: no columns
        if (k == fourcc("sdta") || k == fourcc("cate")) { fail(s, p, "uviw"); return; } // unknown view
        if (k == fourcc("snap")) {
            reply(s, p, Record().num("CHAN", tagfield::get_number(rec, "CHAN", 6))
                            .num("SEQN", tagfield::get_number(rec, "SEQN", 0)).num("RANGE", 0).num("CC", 0).num("FC", 0));
            return;
        }
        if (k == fourcc("rank")) {
            logf(LOG_INFO, "%s reported a ranked result (discarded)", s.name.c_str());
            reply(s, p, Record());
            return;
        }
        if (k == fourcc("rept")) {
            logf(LOG_INFO, "%s reported %s: %s", s.name.c_str(), tagfield::get_string(rec, "PERS").c_str(),
                 tagfield::get_string(rec, "TYPE").c_str());
            reply(s, p, Record());
            return;
        }
        // every request must be answered, in order: the client pairs a reply with its OLDEST pending request of
        // the same kind and logs out when one waits more than 30 s (LobbyApiReqPop, LobbyApiUpdate)
        logf(LOG_WARN, "#%d unknown request %s", s.id, aries::fourcc_text(k).c_str());
        fail(s, p, "bogu");
    }

    void on_dir(Session &s, const aries::Packet &p, const char *rec)
    {
        s.kind = ConnKind::Redirector;
        Record r;
        if (!tagged(rec)) {
            // no ADDR: the client raises 'disc' 'down' with this text (LobbyApiUpdate, state 'rdir')
            logf(LOG_INFO, "#%d refused: no version tag %s (VERS %s)", s.id, m_cfg.tag.c_str(),
                 tagfield::get_string(rec, "VERS").c_str());
            r.str("DOWN", "This server needs a deburn3 build with protocol " + m_tagValue);
            add_tag(r);
            reply(s, p, r);
            close_after_flush(s);
            return;
        }
        std::uniform_int_distribution<int> d(1, 0x7FFFFFFF);
        unsigned char mask[8];
        for (auto &b : mask) b = (unsigned char)d(m_rng);
        r.addr("ADDR", lobby_addr(s)).num("PORT", m_port).num("SESS", d(m_rng));
        r.raw("MASK", tagfield::hex_text(mask, sizeof(mask)).substr(1));
        add_tag(r);
        reply(s, p, r);
    }

    void on_news(Session &s, const aries::Packet &p, const char *rec)
    {
        int n = tagfield::get_number(rec, "NAME", -1);
        if (n < 0 || n > 9) { fail(s, p, "nfnd"); return; }
        // the reply's type is 'new0' + NAME: LobbyApiConfigCb wants 'new7', LobbyNewCallback 'new0' + id
        send(s, p.kind, fourcc("new0") + (uint32_t)n, n == 7 ? conf_record() : Record());
    }

    void on_sele(Session &s, const aries::Packet &p, const char *rec)
    {
        s.selRooms = tagfield::get_number(rec, "ROOMS", 0) != 0;
        s.selUsers = tagfield::get_number(rec, "USERS", 0) != 0;
        s.selGames = tagfield::get_number(rec, "GAMES", 0) != 0;
        s.selStats = tagfield::get_number(rec, "STATS", 0) != 0;
        s.selMesgs = tagfield::get_number(rec, "MESGS", 0) != 0;
        reply(s, p, Record().num("MORE", 0).num("SLOTS", 0).num("STATS", s.selStats ? 1 : 0));
        if (s.selRooms)
            for (auto &kv : m_rooms) send(s, fourcc("+rom"), 0, room_record(kv.second));
        if (s.selStats) send(s, fourcc("+sst"), 0, stats_record());
    }

    static bool valid_name(const std::string &n)
    {
        if (n.empty() || n.size() > 15) return false;
        for (unsigned char c : n)
            if (c < 0x20 || c == 0x7F) return false;
        return true;
    }

    // on5: is `name` in use by someone other than s? A live session's name, or the name of a player kept away in a
    // started game (it comes back after the race) unless that player is s's own instance (address + race port)
    bool name_taken(const std::string &name, const Session &s)
    {
        std::string key = lower(name);
        for (auto &kv : m_sessions) {
            const Session &o = *kv.second;
            if (&o != &s && o.user != 0 && !m_dead.count(o.id) && lower(o.name) == key) return true;
        }
        for (auto &kv : m_games)
            for (const Member &m : kv.second.members)
                if (m.away && lower(m.name) == key && !(m.addr == s.peerAddr && m.udpPort == s.udpPort && s.udpPort))
                    return true;
        return false;
    }

    // on5 (pc-port-online.md "The online name (on5)"): the name s signs in as. Every profile starts as "BURNOUT",
    // so a name in use gets a number appended: BURNOUT, BURNOUT2, BURNOUT3, ... The name is cut so that the number
    // fits in the 15 characters of a user name. "" when no number up to 99 is free.
    std::string free_name(const std::string &asked, const Session &s)
    {
        if (!name_taken(asked, s)) return asked;
        for (int n = 2; n <= 99; ++n) {
            std::string num = std::to_string(n);
            std::string base = asked.substr(0, 15 - num.size());
            while (!base.empty() && base.back() == ' ') base.pop_back();
            std::string name = base + num;
            if (!name_taken(name, s)) return name;
        }
        return std::string();
    }

    // on5: the name this instance (address + race port) last had, if it is free and still fits what it asks for (the
    // asked name, or the asked name with a number): a player keeps BURNOUT2 when it signs in again after a race,
    // whoever comes back first
    std::string remembered_name(const std::string &asked, const Session &s)
    {
        if (!s.udpPort) return std::string();
        auto it = m_recentNames.find(instance_key(s.peerAddr, s.udpPort));
        if (it == m_recentNames.end()) return std::string();
        std::string r = lower(it->second), a = lower(asked);
        bool fits = r == a;
        if (!fits) {
            // a numbered form of the asked name (cut to make room for the number, as free_name does)
            std::string base = r;
            while (!base.empty() && base.back() >= '0' && base.back() <= '9') base.pop_back();
            if (!base.empty() && base.size() < r.size())
                fits = base == a || (r.size() == 15 && a.size() > base.size() && a.compare(0, base.size(), base) == 0);
        }
        return fits && !name_taken(it->second, s) ? it->second : std::string();
    }

    static uint64_t instance_key(uint32_t addr, int udpPort) { return (uint64_t)addr << 16 | (unsigned)udpPort; }

    // on5: a player kept away in a started game (it closed its lobby connection for the race) signs in again: the
    // race is over for it, and the game drops it. The game sends it to SELECT GAMERTAG after the results (its session
    // torn down: FlowState170_Mode4 0x6E370 -> CNetSession::Release), so it never comes back into this game; a
    // '+who' G naming the old game made a joiner's CNetSession crash (RegisterNATMessageTypes 0x1B6BF0 on a torn-down session).
    // The last one out deletes the game.
    void drop_away_member(Game &g, int user, const std::string &name)
    {
        g.members.erase(std::remove_if(g.members.begin(), g.members.end(),
                                       [&](const Member &m) { return m.user == user; }),
                        g.members.end());
        logf(LOG_INFO, "%s is back from game %d \"%s\": out of the game", name.c_str(), g.id, g.name.c_str());
        if (g.members.empty()) {
            delete_game(g.id, "every player is back from the race");
            return;
        }
        // HOST is the first member's name (members[0] is the host while the game lives)
        Session *first = g.members[0].away ? nullptr : user_session(g.members[0].user);
        g.host = first ? first->name : g.members[0].name;
        push_game(g);
    }

    void on_auth(Session &s, const aries::Packet &p, const char *rec)
    {
        if (!tagged(rec)) {
            logf(LOG_INFO, "#%d login refused: no version tag %s", s.id, m_cfg.tag.c_str());
            fail(s, p, "auth");
            close_after_flush(s);
            return;
        }
        std::string asked = tagfield::get_string(rec, "GTAG");
        if (asked.empty()) asked = tagfield::get_string(rec, "NAME");
        if (!valid_name(asked)) { fail(s, p, "inam"); return; }
        s.udpPort = tagfield::get_number(rec, "DBUDP", 0);
        if (s.udpPort < 0 || s.udpPort > 0xFFFF) s.udpPort = 0;
        // on5: the same instance signing in again (same address and race port, its old connection not yet seen
        // closed) takes its name back; anyone else gets the name with a number appended
        Session *other = find_user(asked);
        if (other && other != &s && other->udpPort != 0 && other->udpPort == s.udpPort &&
            other->peerAddr == s.peerAddr) {
            logf(LOG_INFO, "#%d: %s signs in again from the same instance: #%d dropped", s.id, asked.c_str(), other->id);
            drop(*other, "replaced by a new sign-in of the same instance");
        }
        // on5: a player of a started game coming back after the race (its lobby connection closed at the start, its
        // member kept away) is recognised by its instance (address + race port). It gets its name, user ident and
        // game back: '+who' G = the game, so the client asks for it ('gget') and moves into its room
        // (ProcessLoginState 0x1B9C80)
        Game *back = nullptr;
        Member *bm = nullptr;
        if (s.user == 0 && s.udpPort != 0)
            for (auto &kv : m_games)
                for (Member &m : kv.second.members)
                    if (m.away && m.addr == s.peerAddr && m.udpPort == s.udpPort && !m_users.count(m.user)) {
                        back = &kv.second;
                        bm = &m;
                    }
        std::string name = back && !name_taken(bm->name, s) ? bm->name : remembered_name(asked, s);
        if (name.empty()) name = free_name(asked, s);
        if (name.empty()) {
            logf(LOG_INFO, "#%d login refused: %s and every numbered form are taken", s.id, asked.c_str());
            fail(s, p, "logn");
            return;
        }
        if (s.user == 0) {
            if (back && lower(bm->name) == lower(name) && m_cfg.resumeGames) {
                s.user = bm->user;
                s.game = back->id;
                bm->away = false;
                logf(LOG_INFO, "#%d: %s is back in game %d \"%s\"", s.id, name.c_str(), back->id, back->name.c_str());
            } else {
                if (back) drop_away_member(*back, bm->user, name);
                s.user = ++m_nextUser;
            }
            m_users[s.user] = s.id;
        }
        s.name = name;
        if (name != asked)
            logf(LOG_INFO, "#%d: %s is taken: signed in as %s", s.id, asked.c_str(), name.c_str());
        logf(LOG_INFO, "#%d logged in as %s (user %d, %s, race UDP port %d)", s.id, name.c_str(), s.user,
             tagfield::addr_text(s.peerAddr).c_str(), s.udpPort);
        Record r;
        r.str("NAME", name).addr("ADDR", s.peerAddr).str("PERSONAS", name);
        // on6: the token of the player's NAT signalling connection (port/online/nat.cpp; the SDK ignores the field)
        r.raw("DBNAT", nat_token(s.user));
        add_tag(r);
        reply(s, p, r);
    }

    void on_pers(Session &s, const aries::Packet &p, const char *rec)
    {
        (void)rec;
        unsigned char key[8];
        std::uniform_int_distribution<int> d(0, 255);
        for (auto &b : key) b = (unsigned char)d(m_rng);
        reply(s, p, Record().str("PERS", s.name).str("NAME", s.name).raw("LKEY", tagfield::hex_text(key, 8).substr(1)));
        s.persona = true;
        push_who(s);    // ProcessLoginState waits for a 'self' record with I != 0
    }

    void on_move(Session &s, const aries::Packet &p, const char *rec)
    {
        int to = tagfield::get_number(rec, "IDENT", 0);
        if (to == 0 && tagfield::has(rec, "NAME")) {
            std::string want = lower(tagfield::get_string(rec, "NAME"));
            for (auto &kv : m_rooms)
                if (lower(kv.second.name) == want) to = kv.first;
        }
        Room *dst = room_of(to);
        if (to != 0 && !dst) { fail(s, p, "urom"); return; }
        if (dst && to != s.room && (int)dst->users.size() >= m_cfg.roomLimit) { fail(s, p, "full"); return; }
        int from = s.room;
        Record r;
        if (to != from) {
            Room *src = room_of(from);
            leave_room(s);
            if (src) r.num("LIDENT", from).num("LCOUNT", (int)src->users.size());
            if (dst) {
                dst->users.insert(s.user);
                s.room = to;
            }
        }
        r.num("IDENT", to).num("COUNT", dst ? (int)dst->users.size() : 0).str("NAME", dst ? dst->name : "");
        r.flags("FLAGS", dst ? dst->flags : 0);
        reply(s, p, r);
        if (to == from) return;
        logf(LOG_INFO, "%s moved to room %d", s.name.c_str(), to);
        push_who(s);
        if (dst) {
            // the mover's lists 1 and 5 were cleared (LobbyApiMoved): every user of the room, then the games it sees
            if (s.selUsers)
                for (Session *o : room_users(to)) {
                    Record u = user_record(*o, o == &s);
                    u.num("T", (int)dst->users.size());
                    send(s, fourcc("+usr"), 0, u);
                }
            for (Session *o : room_users(to))
                if (o != &s && o->selUsers) {
                    Record u = user_record(s, false);
                    u.num("T", (int)dst->users.size());
                    send(*o, fourcc("+usr"), 0, u);
                }
        }
        for (auto &kv : m_games) {
            Game &g = kv.second;
            if ((dst && g.room == to) || g.id == s.game) send(s, fourcc("+agm"), 0, game_record(g));
        }
        push_pop();
    }

    static int clamp(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

    void on_gcre(Session &s, const aries::Packet &p, const char *rec)
    {
        std::string name = tagfield::get_string(rec, "NAME");
        if (s.game) { fail(s, p, "ingm"); return; }
        if (name.empty() || name.size() > 0x23) { fail(s, p, "inam"); return; }
        if (Game *old = find_game(name)) {
            // on5: the host creating its game again after the race, while players still racing keep the old one
            // (all away): the old one goes
            bool stale = old->started && std::all_of(old->members.begin(), old->members.end(),
                                                     [](const Member &m) { return m.away; });
            if (!stale) { fail(s, p, "dupl"); return; }
            delete_game(old->id, "its name is taken by a new game");
        }
        if ((int)m_games.size() >= m_cfg.maxGames) { fail(s, p, "many"); return; }
        Game g;
        g.id = ++m_nextGame;
        g.name = name;
        g.pass = tagfield::get_string(rec, "PASS");
        g.params = tagfield::get_string(rec, "PARAMS");
        g.host = s.name;
        g.room = tagfield::get_number(rec, "ROOM", s.room);
        if (!room_of(g.room)) g.room = s.room;
        int maxPlayers = clamp(m_cfg.maxPlayers, 2, 8);
        g.maxSize = clamp(tagfield::get_number(rec, "MAXSIZE", maxPlayers), 2, maxPlayers);
        g.minSize = clamp(tagfield::get_number(rec, "MINSIZE", 2), 1, g.maxSize);
        g.sysFlags = (unsigned)tagfield::get_number(rec, "SYSFLAGS", 0);
        g.custFlags = (unsigned)tagfield::get_number(rec, "CUSTFLAGS", 0);
        g.seed = std::uniform_int_distribution<int>(1, 0x7FFFFFFF)(m_rng);
        g.when = (uint32_t)std::time(nullptr);
        Member host;
        host.user = s.user;
        host.params = tagfield::get_string(rec, "USERPARAMS");
        g.members.push_back(host);
        m_games[g.id] = g;
        s.game = g.id;
        logf(LOG_INFO, "%s created game %d \"%s\" in room %d (max %d)", s.name.c_str(), g.id, g.name.c_str(), g.room,
             g.maxSize);
        // LobbyIdentCallback: IDENT is the game the client then waits for in its list slot 5
        reply(s, p, Record().num("IDENT", g.id).str("NAME", g.name));
        push_who(s);
        push_game(m_games[g.id]);
        if (s.room) push_user_to_room(s);
    }

    void on_gjoi(Session &s, const aries::Packet &p, const char *rec)
    {
        Game *g = find_game(tagfield::get_string(rec, "NAME"));
        if (!g) { fail(s, p, "ugam"); return; }
        if (s.game == g->id) { reply(s, p, Record().str("NAME", g->name).num("IDENT", g->id)); return; }
        if (s.game) { fail(s, p, "ingm"); return; }
        if (!g->pass.empty() && tagfield::get_string(rec, "PASS") != g->pass) { fail(s, p, "pass"); return; }
        if ((g->sysFlags & sysflag::kLocked) || g->started) { fail(s, p, "lock"); return; }
        if ((int)g->members.size() >= g->maxSize) { fail(s, p, "full"); return; }
        Member m;
        m.user = s.user;
        m.params = tagfield::get_string(rec, "USERPARAMS");
        g->members.push_back(m);
        s.game = g->id;
        logf(LOG_INFO, "%s joined game %d \"%s\" (%d/%d)", s.name.c_str(), g->id, g->name.c_str(),
             (int)g->members.size(), g->maxSize);
        reply(s, p, Record().str("NAME", g->name).num("IDENT", g->id));
        push_who(s);
        push_game(*g);
        if (s.room) push_user_to_room(s);
    }

    Game *named_game(Session &s, const char *rec)
    {
        Game *g = tagfield::has(rec, "NAME") ? find_game(tagfield::get_string(rec, "NAME")) : game_of(s);
        if (!g || g->id != s.game) return nullptr;     // only the sender's own game
        return g;
    }

    void on_gset(Session &s, const aries::Packet &p, const char *rec)
    {
        Game *g = named_game(s, rec);
        if (!g) { fail(s, p, "ugam"); return; }
        bool owner = g->members[0].user == s.user;
        std::vector<Session *> watchers = game_watchers(*g);
        if (tagfield::has(rec, "USERPARAMS"))
            for (Member &m : g->members)
                if (m.user == s.user) m.params = tagfield::get_string(rec, "USERPARAMS");
        Session *kicked = nullptr;
        if (owner) {
            if (tagfield::has(rec, "SYSFLAGS")) {
                g->sysFlags = (unsigned)tagfield::get_number(rec, "SYSFLAGS", 0);
                // the host's own unlock after the race (UnlockGame) opens a started game for joins again
                if (!(g->sysFlags & sysflag::kLocked) && g->started) {
                    g->started = false;
                    g->sysFlags &= ~sysflag::kStarted;   // on4: else a new joiner's page would launch at once
                    logf(LOG_INFO, "game %d \"%s\" is open again", g->id, g->name.c_str());
                }
            }
            if (tagfield::has(rec, "CUSTFLAGS")) g->custFlags = (unsigned)tagfield::get_number(rec, "CUSTFLAGS", 0);
            if (tagfield::has(rec, "PARAMS")) g->params = tagfield::get_string(rec, "PARAMS");
            if (tagfield::has(rec, "PASS")) g->pass = tagfield::get_string(rec, "PASS");
            int maxPlayers = clamp(m_cfg.maxPlayers, 2, 8);
            if (tagfield::has(rec, "MAXSIZE"))
                g->maxSize = clamp(tagfield::get_number(rec, "MAXSIZE", g->maxSize), std::max(2, (int)g->members.size()),
                                   maxPlayers);
            if (tagfield::has(rec, "MINSIZE")) g->minSize = clamp(tagfield::get_number(rec, "MINSIZE", 2), 1, g->maxSize);
            if (tagfield::has(rec, "KICK")) {
                Session *u = find_user(tagfield::get_string(rec, "KICK"));
                if (u && u != &s && u->game == g->id) {
                    g->members.erase(std::remove_if(g->members.begin(), g->members.end(),
                                                    [&](const Member &m) { return m.user == u->user; }),
                                     g->members.end());
                    u->game = 0;
                    kicked = u;
                    logf(LOG_INFO, "%s kicked %s from game %d", s.name.c_str(), u->name.c_str(), g->id);
                }
            }
        }
        reply(s, p, Record());
        Record r = game_record(*g);
        for (Session *o : watchers) send(*o, fourcc("+agm"), 0, r);   // the kicked player sees itself gone
        if (kicked) {
            push_who(*kicked);
            if (kicked->room) push_user_to_room(*kicked);
        }
    }

    void on_gsta(Session &s, const aries::Packet &p, const char *rec)
    {
        Game *g = named_game(s, rec);
        if (!g) { fail(s, p, "ugam"); return; }
        if (g->members[0].user != s.user) { fail(s, p, "nown"); return; }
        g->started = true;
        g->when = (uint32_t)std::time(nullptr);
        // on3: the started game is no longer LOCKED in its record. The host's lobby page (CB3OnlineLobbyPage::Update
        // 0x9EE60) launches the race from state 0xB only while its game record is not locked: with the lock bit
        // still set it takes the record for a lock left over and unlocks the game (state 0xC), and the race never
        // starts. Joins stay refused ('lock') through `started`.
        g->sysFlags &= ~sysflag::kLocked;
        // on4: and STARTED (bit 19), which launches the joiners (UpdateLaunchGame 0xA1560 -> state 0xB)
        g->sysFlags |= sysflag::kStarted;
        logf(LOG_INFO, "%s started game %d \"%s\" with %d players", s.name.c_str(), g->id, g->name.c_str(),
             (int)g->members.size());
        push_game(*g);
        reply(s, p, Record());
        Record r = game_record(*g);
        for (const Member &m : g->members)
            if (Session *u = user_session(m.user)) send(*u, fourcc("+ses"), 0, r);   // kind-4 'play' event
    }

    void on_glea(Session &s, const aries::Packet &p, const char *rec)
    {
        Game *g = named_game(s, rec);
        if (!g) { fail(s, p, "ugam"); return; }       // LobbyGameCallback takes 'ugam' as done
        reply(s, p, Record());
        leave_game(s, "left");
    }

    void on_gdel(Session &s, const aries::Packet &p, const char *rec)
    {
        Game *g = named_game(s, rec);
        if (!g) { fail(s, p, "ugam"); return; }
        if (g->members[0].user != s.user) { fail(s, p, "nown"); return; }
        reply(s, p, Record());
        delete_game(g->id, "deleted by the host");
    }

    void on_gget(Session &s, const aries::Packet &p, const char *rec)
    {
        auto it = m_games.find(tagfield::get_number(rec, "IDENT", -1));
        if (it == m_games.end()) { fail(s, p, "ugam"); return; }
        reply(s, p, game_record(it->second));
    }

    void on_gsea(Session &s, const aries::Packet &p, const char *rec)
    {
        int start = std::max(0, tagfield::get_number(rec, "START", 0));
        int count = tagfield::get_number(rec, "COUNT", 100);
        int room = tagfield::get_number(rec, "ROOM", -1);
        std::vector<Game *> found;
        for (auto &kv : m_games)
            if (room == -1 || kv.second.room == room) found.push_back(&kv.second);
        std::vector<Game *> page;
        for (int i = start; i < (int)found.size() && (int)page.size() < count; ++i) page.push_back(found[i]);
        // the reply's COUNT first, then the rows: DispatchListDone waits until list slot 4 holds COUNT games
        reply(s, p, Record().num("COUNT", (int)page.size()));
        for (Game *g : page) send(s, fourcc("+gam"), 0, game_record(*g));
    }

    void on_mesg(Session &s, const aries::Packet &p, const char *rec)
    {
        reply(s, p, Record());
        std::string text = tagfield::get_string(rec, "TEXT");
        unsigned attr = tagfield::get_flags(rec, "ATTR", 0);
        std::string priv = tagfield::get_string(rec, "PRIV");
        std::vector<Session *> to;
        if (!priv.empty()) {
            if (Session *u = find_user(priv)) to.push_back(u);
        } else if (attr & userflag::kMsgInGame) {
            if (Game *g = game_of(s))
                for (const Member &m : g->members)
                    if (Session *u = user_session(m.user)) to.push_back(u);
        } else {
            to = room_users(s.room);
        }
        if (priv.empty() && std::find(to.begin(), to.end(), &s) == to.end()) to.push_back(&s);
        logf(LOG_DEBUG, "%s says (%s) to %d: %s", s.name.c_str(), tagfield::flags_text(attr).c_str(), (int)to.size(),
             text.c_str());
        for (Session *u : to) {
            if (!u->selMesgs) continue;
            // the sender's own copy carries F bit 21: the game queues byte messages only when it is clear
            unsigned f = attr | (u == &s ? userflag::kSelf : 0);
            send(*u, fourcc("+msg"), 0, Record().str("N", s.name).str("T", text).flags("F", f));
        }
    }

    void on_onln(Session &s, const aries::Packet &p, const char *rec)
    {
        Session *u = find_user(tagfield::get_string(rec, "PERS"));
        if (!u) { fail(s, p, "uusr"); return; }
        Room *r = room_of(u->room);
        reply(s, p, Record().str("PERS", u->name).num("G", u->game).num("RI", u->room).str("RM", r ? r->name : ""));
    }

    // ---- on6: NAT traversal signalling (pc-port-online.md "NAT traversal (on6)") ----------------------------------
    //
    // deburn3's port code (port/online/nat.cpp) opens a second TCP connection to this port, beside the EA client's
    // lobby connection, and never touches the client's: its first packet is 'dbnh' with the TOKEN the 'auth' reply
    // handed out (DBNAT). The connection then carries 'dbsg' records between players, addressed by the virtual
    // address the game knows each player by (game_addr): TO on the way in, FROM on the way out, T (offer / answer /
    // cand / done), SID (the ICE session) and D (the SDP text in hex) forwarded as they are. It outlives the lobby
    // connection, which the game closes when the race starts.

    std::string random_hex(int bytes)
    {
        static const char hex[] = "0123456789abcdef";
        std::uniform_int_distribution<int> d(0, 255);
        std::string out;
        for (int i = 0; i < bytes; ++i) {
            int b = d(m_rng);
            out.push_back(hex[b >> 4]);
            out.push_back(hex[b & 15]);
        }
        return out;
    }

    // the token a signed-in player's NAT connection presents ('auth' reply DBNAT)
    std::string nat_token(int user)
    {
        std::string tok = random_hex(12);
        m_natTokens[tok] = user;
        m_natTokenOrder.push_back(tok);
        while (m_natTokenOrder.size() > 4096) {
            m_natTokens.erase(m_natTokenOrder.front());
            m_natTokenOrder.erase(m_natTokenOrder.begin());
        }
        return tok;
    }

    std::string user_name(int user)
    {
        Session *u = user_session(user);
        return u ? u->name : "user " + std::to_string(user);
    }

    void on_nat_hello(Session &s, const aries::Packet &p, const char *rec)
    {
        auto it = m_natTokens.find(tagfield::get_string(rec, "TOKEN"));
        if (it == m_natTokens.end()) {
            logf(LOG_INFO, "#%d NAT channel refused: unknown token", s.id);
            fail(s, p, "auth");
            return;
        }
        s.kind = ConnKind::Signal;
        s.natUser = it->second;
        s.name = user_name(s.natUser);
        Record r;
        r.addr("ADDR", game_addr(s.natUser, s.peerAddr)).num("STUN", m_stunPort).num("TURN", 0);
#ifdef DEBURN_LOBBY_JUICE
        if (m_juice && m_cfg.turn) {
            std::string user = "u" + std::to_string(s.natUser) + "-" + random_hex(4), pass = random_hex(12);
            juice_server_credentials_t cred{};
            cred.username = user.c_str();
            cred.password = pass.c_str();
            cred.allocations_quota = std::max(1, m_cfg.turnQuota);
            if (juice_server_add_credentials(m_juice, &cred, 12ul * 3600 * 1000) == 0)
                r.num("TURN", 1).str("TURNUSER", user).str("TURNPASS", pass);
        }
#endif
        logf(LOG_INFO, "#%d NAT channel of %s (%s, real %s)", s.id, s.name.c_str(),
             tagfield::addr_text(game_addr(s.natUser, s.peerAddr)).c_str(), tagfield::addr_text(s.peerAddr).c_str());
        reply(s, p, r);
    }

    void on_nat_signal(Session &s, const aries::Packet &p, const char *rec)
    {
        if (s.kind != ConnKind::Signal || !s.natUser) { fail(s, p, "auth"); return; }
        uint32_t to = tagfield::get_address(rec, "TO", 0);
        Session *t = nullptr;
        for (auto &kv : m_sessions) {
            Session &o = *kv.second;
            if (o.kind == ConnKind::Signal && o.natUser && !m_dead.count(o.id) && !o.closing &&
                game_addr(o.natUser, o.peerAddr) == to)
                t = &o;   // the newest connection wins (map order = session id)
        }
        Record r;
        if (!t) {
            r.addr("TO", to).raw("SID", tagfield::get_string(rec, "SID"));
            send(s, p.kind, fourcc("nopr"), r);
            return;
        }
        r.addr("FROM", game_addr(s.natUser, s.peerAddr)).raw("T", tagfield::get_string(rec, "T"))
            .raw("SID", tagfield::get_string(rec, "SID")).raw("D", tagfield::get_string(rec, "D"));
        logf(LOG_DEBUG, "#%d NAT %s %s -> %s", s.id, tagfield::get_string(rec, "T").c_str(), s.name.c_str(),
             t->name.c_str());
        send(*t, p.kind, 0, r);
    }

    Config m_cfg;
    std::mt19937 m_rng;
    std::string m_tagName, m_tagValue;
    sock_t m_listen = kBadSock;
    int m_port = 0;
    uint32_t m_publicAddr = 0;
    std::map<int, std::unique_ptr<Session>> m_sessions;
    std::set<int> m_dead;
    std::map<int, int> m_users;         // user ident -> session id
    std::map<int, Room> m_rooms;
    std::map<int, Game> m_games;
    std::map<uint64_t, std::string> m_recentNames;   // on5: instance (address, race port) -> its last name
    int m_nextSession = 0, m_nextUser = 0, m_nextGame = 0;
    // on6: NAT traversal
    std::map<std::string, int> m_natTokens;            // 'auth' reply DBNAT -> user ident
    std::vector<std::string> m_natTokenOrder;          // oldest first (at most 4096 kept)
    int m_stunPort = 0;                                // the STUN / TURN UDP port (0 = none)
#ifdef DEBURN_LOBBY_JUICE
    juice_server_t *m_juice = nullptr;
#endif
};

static volatile std::sig_atomic_t g_stop = 0;
static void on_signal(int) { g_stop = 1; }

int main(int argc, char **argv)
{
    Config cfg;
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--help" || a == "-h") { usage(); return 0; }
        if (a == "--version") { std::printf("%s\n", kServerVersion); return 0; }
        if (a.compare(0, 2, "--") != 0) { std::fprintf(stderr, "unexpected argument %s (try --help)\n", a.c_str()); return 2; }
        std::string key = a.substr(2), value;
        size_t eq = key.find('=');
        if (eq != std::string::npos) { value = key.substr(eq + 1); key = key.substr(0, eq); }
        else if (i + 1 < argc) value = argv[++i];
        else { std::fprintf(stderr, "--%s needs a value\n", key.c_str()); return 2; }
        if (key == "config") { if (!load_config(cfg, value)) return 2; continue; }
        if (!set_option(cfg, key, value)) { std::fprintf(stderr, "unknown option --%s (try --help)\n", key.c_str()); return 2; }
    }
    static const char *levels[] = {"error", "warn", "info", "debug"};
    g_logLevel = -1;
    for (int i = 0; i < 4; ++i) if (cfg.logLevel == levels[i]) g_logLevel = i;
    if (g_logLevel < 0) { std::fprintf(stderr, "bad log level %s\n", cfg.logLevel.c_str()); return 2; }
    if (!cfg.tag.empty() && cfg.tag.find('=') == std::string::npos) {
        std::fprintf(stderr, "--tag must be NAME=VALUE (or \"\" for none)\n");
        return 2;
    }
#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) { std::fprintf(stderr, "WSAStartup failed\n"); return 1; }
#else
    std::signal(SIGPIPE, SIG_IGN);
#endif
    std::signal(SIGINT, on_signal);
    std::signal(SIGTERM, on_signal);
    Server server(cfg);
    if (!server.start()) return 1;
    server.run(&g_stop);
#ifdef _WIN32
    WSACleanup();
#endif
    return 0;
}
