// deburn3 browser build: the game's files over HTTP (docs/research/pc-port-web.md "Browser shell",
// pc-port-web-assets.md). Inert under Node.js (b3_is_browser() is 0 there: NODERAWFS has the real files).
//
// - The disc: port/platform/disc.cpp reads one image file with positioned ReadFile calls. In the browser that file is
//   `game/deburn3-assets.xiso` (the page sets B3_ISO to it); win32.cpp's CreateFileA hands a "remote" handle for it and
//   its ReadFile lands in BrowserRemoteRead: synchronous HTTP range requests (sync XHR in the worker the game runs on,
//   port/web/shell/browserio.js) behind a block cache (256 KB blocks, LRU, sequential runs fetched as one request).
// - Saves and settings: the game writes `saves/..` and `deburn3.ini` through ordinary file calls into the in-memory file
//   system; serve.py keeps the real copies. At start-up every file serve.py lists under /saves/ is loaded into the file
//   system; when the game closes a file it wrote (CloseHandle, fclose, a rename onto it) the whole file is PUT back,
//   when it deletes one a DELETE is sent. Another static server (no endpoints) leaves the files in memory only (OPFS
//   persistence is open work).
#ifndef _GNU_SOURCE
#define _GNU_SOURCE   // fopencookie
#endif
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#include <algorithm>
#include <map>
#include <mutex>
#include <string>
#include <vector>

#include <port/disc.h>

extern "C" {
int b3_is_browser(void);
double b3_http_size(const char *url);
int b3_http_range(const char *url, double off, int n, void *dest);
int b3_http_get(const char *url, void *dest, int cap);
int b3_http_put(const char *url, const void *src, int n);
int b3_http_delete(const char *url);
}

namespace {

bool Browser()
{
    static int s = -1;
    if (s < 0)
        s = b3_is_browser();
    return s != 0;
}

constexpr uint64_t kBlock = 256 * 1024;
constexpr int kMaxBlocks = 48;            // 12 MB
constexpr int kRun = 4;                   // blocks fetched at once after a sequential miss
constexpr uint32_t kDirect = 256 * 1024;  // reads this big or bigger skip the cache

struct Remote {
    std::string url;
    uint64_t size = 0;
};
struct Block {
    std::vector<uint8_t> data;
    uint64_t stamp = 0;
};

// used from constructor(101) (xbedata.cpp reads default.xbe from the image) before this file's dynamic initialisers
// run: function-local statics
std::mutex g_mx;
std::vector<Remote> &RemotesObj()
{
    static std::vector<Remote> s;
    return s;
}
std::map<std::pair<int, uint64_t>, Block> &CacheObj()
{
    static std::map<std::pair<int, uint64_t>, Block> s;
    return s;
}
#define g_remotes RemotesObj()
#define g_cache CacheObj()

// (wb8) per-thread disc-read time for $B3_WEB_PROF (b3_prof_disc): the whole BrowserRemoteRead call (lock wait included)
// and the synchronous XHRs inside it
thread_local double t_readMs, t_xhrMs;
thread_local unsigned t_xhrN;
double NowMs()
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000.0 + ts.tv_nsec / 1e6;
}
uint64_t g_stamp, g_requests, g_bytes, g_hits, g_lastBlock = ~0ull;
int g_lastId = -1;
bool g_log;

void Stats(const char *why)
{
    if (g_log)
        fprintf(stderr, "deburn3: http %s: %llu requests, %.1f MB fetched, %llu cache hits\n", why,
                (unsigned long long)g_requests, g_bytes / 1048576.0, (unsigned long long)g_hits);
}

// n bytes at `off` of the remote, straight into dest; returns bytes (short at the end of the file), -1 on failure
long Fetch(int id, uint64_t off, uint64_t n, void *dest)
{
    const Remote &r = g_remotes[id];
    if (off >= r.size)
        return 0;
    if (off + n > r.size)
        n = r.size - off;
    uint8_t *d = (uint8_t *)dest;
    uint64_t done = 0;
    while (done < n) {
        int c = (int)(n - done > (8u << 20) ? (8u << 20) : n - done);
        double t0 = NowMs();
        int got = b3_http_range(r.url.c_str(), (double)(off + done), c, d + done);
        t_xhrMs += NowMs() - t0;
        t_xhrN++;
        if (got <= 0) {
            fprintf(stderr, "deburn3: http: range %llu+%d of %s failed\n", (unsigned long long)(off + done), c,
                    r.url.c_str());
            return -1;
        }
        g_requests++;
        g_bytes += got;
        done += got;
    }
    if (g_log && (g_requests & 63) == 0)
        Stats("progress");
    return (long)done;
}

// ---- save paths ----
std::string Norm(const char *p)
{
    std::string s(p ? p : "");
    for (char &c : s)
        if (c == '\\')
            c = '/';
    while (s.compare(0, 2, "./") == 0)
        s.erase(0, 2);
    return s;
}

bool IsSavePath(const std::string &s)
{
    return s == "deburn3.ini" || (s.compare(0, 6, "saves/") == 0 && s.find("..") == std::string::npos);
}

void MkdirP(const std::string &file)
{
    for (size_t i = 1; i < file.size(); i++)
        if (file[i] == '/')
            mkdir(file.substr(0, i).c_str(), 0777);
}

std::map<FILE *, std::string> &OpenObj()   // FILE * opened for writing under a save path
{
    static std::map<FILE *, std::string> s;
    return s;
}
#define g_open OpenObj()
std::mutex g_openMx;

__attribute__((constructor(102))) void BrowserFsInit()
{
    if (!Browser())
        return;
    g_log = getenv("B3_HTTPLOG") != nullptr;
    int cap = 1 << 20;
    std::vector<char> list(cap);
    int n = b3_http_get("saves/", list.data(), cap - 1);
    if (n <= 0) {
        fprintf(stderr, "deburn3: saves: no server endpoint (saves stay in memory for this session)\n");
        return;
    }
    list[n] = 0;
    int loaded = 0;
    for (const char *p = list.data(); (p = strstr(p, "\"path\": \"")) != nullptr;) {
        p += 9;
        const char *e = strchr(p, '"');
        if (!e)
            break;
        std::string path(p, e - p);
        p = e;
        if (!IsSavePath(path))
            continue;
        std::vector<char> buf(8 << 20);
        int got = b3_http_get(path.c_str(), buf.data(), (int)buf.size());
        if (got < 0)
            continue;
        MkdirP(path);
        int fd = open(path.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0666);
        if (fd < 0)
            continue;
        if (got)
            (void)!write(fd, buf.data(), got);
        close(fd);
        loaded++;
    }
    fprintf(stderr, "deburn3: saves: %d file(s) loaded from the server\n", loaded);
}

} // namespace

// ---- called from win32.cpp ----
bool BrowserIsRemotePath(const char *path)
{
    if (!Browser())
        return false;
    std::string s = Norm(path);
    return s.compare(0, 5, "game/") == 0;
}

bool BrowserRemoteOpen(const char *path, int *id, unsigned long long *size)
{
    std::string s = Norm(path);
    std::lock_guard<std::mutex> l(g_mx);
    for (size_t i = 0; i < g_remotes.size(); i++)
        if (g_remotes[i].url == s) {
            *id = (int)i;
            *size = g_remotes[i].size;
            return true;
        }
    double sz = b3_http_size(s.c_str());
    if (sz < 0)
        return false;
    g_log = g_log || getenv("B3_HTTPLOG") != nullptr;
    Remote r;
    r.url = s;
    r.size = (uint64_t)sz;
    g_remotes.push_back(r);
    *id = (int)g_remotes.size() - 1;
    *size = r.size;
    fprintf(stderr, "deburn3: http: %s is %.1f MB\n", s.c_str(), sz / 1048576.0);
    return true;
}

long BrowserRemoteReadLocked(int id, unsigned long long off, void *buf, size_t n);

extern "C" void b3_prof_disc(double *readMs, double *xhrMs, unsigned *xhrN)
{
    *readMs = t_readMs;
    *xhrMs = t_xhrMs;
    *xhrN = t_xhrN;
}

long BrowserRemoteRead(int id, unsigned long long off, void *buf, size_t n)
{
    double t0 = NowMs();
    long r;
    {
        std::lock_guard<std::mutex> l(g_mx);
        r = BrowserRemoteReadLocked(id, off, buf, n);
    }
    t_readMs += NowMs() - t0;
    return r;
}

long BrowserRemoteReadLocked(int id, unsigned long long off, void *buf, size_t n)
{
    if (id < 0 || id >= (int)g_remotes.size())
        return -1;
    const uint64_t size = g_remotes[id].size;
    if (off >= size)
        return 0;
    if (off + n > size)
        n = size - off;
    if (n >= kDirect) {
        g_lastId = -1;
        return Fetch(id, off, n, buf);
    }
    uint8_t *out = (uint8_t *)buf;
    size_t done = 0;
    while (done < n) {
        uint64_t pos = off + done, bi = pos / kBlock;
        auto key = std::make_pair(id, bi);
        auto it = g_cache.find(key);
        if (it == g_cache.end()) {
            // a miss: one block, or kRun blocks when the previous access was the block before this one
            int run = (g_lastId == id && g_lastBlock + 1 == bi) ? kRun : 1;
            uint64_t last = (size - 1) / kBlock;
            if (bi + run - 1 > last)
                run = (int)(last - bi + 1);
            std::vector<uint8_t> tmp;
            tmp.resize((size_t)run * kBlock);
            long got = Fetch(id, bi * kBlock, (uint64_t)run * kBlock, tmp.data());
            if (got <= 0)
                return done ? (long)done : -1;
            while ((int)g_cache.size() + run > kMaxBlocks && !g_cache.empty()) {
                auto victim = g_cache.begin();
                for (auto j = g_cache.begin(); j != g_cache.end(); ++j)
                    if (j->second.stamp < victim->second.stamp)
                        victim = j;
                g_cache.erase(victim);
            }
            for (int k = 0; k < run; k++) {
                uint64_t from = (uint64_t)k * kBlock;
                if (from >= (uint64_t)got)
                    break;
                size_t len = (size_t)std::min<uint64_t>(kBlock, got - from);
                Block &b = g_cache[std::make_pair(id, bi + k)];
                b.data.assign(tmp.begin() + from, tmp.begin() + from + len);
                b.stamp = ++g_stamp;
            }
            it = g_cache.find(key);
            if (it == g_cache.end())
                return done ? (long)done : -1;
        } else {
            g_hits++;
        }
        it->second.stamp = ++g_stamp;
        g_lastId = id;
        g_lastBlock = bi;
        uint64_t inBlock = pos - bi * kBlock;
        if (inBlock >= it->second.data.size())
            break;
        size_t c = (size_t)std::min<uint64_t>(it->second.data.size() - inBlock, n - done);
        memcpy(out + done, it->second.data.data() + inBlock, c);
        done += c;
    }
    return (long)done;
}

void BrowserSaveChanged(const char *path)
{
    if (!Browser())
        return;
    std::string s = Norm(path);
    if (!IsSavePath(s))
        return;
    FILE *f = nullptr;
    int fd = open(s.c_str(), O_RDONLY);
    if (fd < 0)
        return;
    struct stat st;
    std::vector<uint8_t> buf;
    if (fstat(fd, &st) == 0) {
        buf.resize((size_t)st.st_size);
        size_t got = 0;
        while (got < buf.size()) {
            ssize_t r = read(fd, buf.data() + got, buf.size() - got);
            if (r <= 0)
                break;
            got += (size_t)r;
        }
        buf.resize(got);
    }
    close(fd);
    (void)f;
    int rc = b3_http_put(s.c_str(), buf.data(), (int)buf.size());
    fprintf(stderr, "deburn3: saves: %s (%u bytes) %s\n", s.c_str(), (unsigned)buf.size(),
            rc == 200 ? "stored on the server"
                      : rc == 204 ? "stored in the browser (OPFS)" : "NOT stored (no server endpoint, no OPFS)");
}

void BrowserSaveDeleted(const char *path)
{
    if (!Browser())
        return;
    std::string s = Norm(path);
    if (IsSavePath(s))
        b3_http_delete(s.c_str());
}

// ---- stdio: the game's fopen / fclose of save files (linked with -Wl,--wrap=fopen,--wrap=fclose) ----
extern "C" {
FILE *__real_fopen(const char *path, const char *mode);
int __real_fclose(FILE *f);

// A disc file for a reader that wants a FILE* (the XMV decoder, port/platform/xmv.cpp): the path "\x01" "b3disc:<xbox
// path>" opens a stream whose reads and seeks are the disc reader's (port/platform/disc.cpp PortVf*, over the block
// cache), instead of the copy under cache/disc the native build makes.
static ssize_t DiscRead(void *c, char *buf, size_t n) { return (ssize_t)PortVfread(buf, 1, n, c); }
static int DiscSeek(void *c, off64_t *off, int whence)
{
    if (PortVfseek(c, (long)*off, whence))
        return -1;
    *off = PortVftell(c);
    return 0;
}
static int DiscClose(void *c) { return PortVfclose(c); }

FILE *__wrap_fopen(const char *path, const char *mode)
{
    if (path && path[0] == '\x01' && !strncmp(path + 1, "b3disc:", 7)) {
        void *v = PortVfopen(path + 8, "rb");
        if (!v)
            return NULL;
        cookie_io_functions_t io = {DiscRead, NULL, DiscSeek, DiscClose};
        FILE *f = fopencookie(v, "rb", io);
        if (!f)
            PortVfclose(v);
        return f;
    }
    FILE *f = __real_fopen(path, mode);
    if (f && mode && strpbrk(mode, "wa+") && Browser() && IsSavePath(Norm(path))) {
        std::lock_guard<std::mutex> l(g_openMx);
        g_open[f] = path;
    }
    return f;
}

int __wrap_fclose(FILE *f)
{
    std::string path;
    if (Browser()) {
        std::lock_guard<std::mutex> l(g_openMx);
        auto it = g_open.find(f);
        if (it != g_open.end()) {
            path = it->second;
            g_open.erase(it);
        }
    }
    int r = __real_fclose(f);
    if (!path.empty())
        BrowserSaveChanged(path.c_str());
    return r;
}
}
