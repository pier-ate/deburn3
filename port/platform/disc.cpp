// PC port: the game disc read straight from an Xbox disc image (port/include/port/disc.h).
//
// XDVDFS (tools/xdvdfs.py shows the same format in Python): the game partition starts at 0x18300000 in a Redump image
// and at 0 in a trimmed "XISO"; it is recognised by "MICROSOFT*XBOX*MEDIA" at sector 32 of the partition (a few other
// known partition offsets are tried too). Sector 32 holds the volume descriptor: root directory sector (+0x14) and size
// (+0x18). A directory is a binary tree of entries (left u16, right u16 [dword offsets], sector u32, size u32, attr u8,
// name length u8, name), 0xFFFF marks padding. The whole tree is read once into a hash map (lower-case path -> sector,
// size); a read is then one positioned ReadFile of the shared handle (opened FILE_FLAG_OVERLAPPED so that offsets are
// per call and threads do not share a file pointer).
//
// Win32 handles for the game's file code: a virtual file is a real kernel event handle (a unique, closable identity)
// plus a table row {offset in the image, size, position}; PortReadFile / PortSetFilePointer / PortGetFileSize /
// PortCloseHandle look the handle up and pass every other handle through to Windows.
#include <port/disc.h>
#include <port/gamefolder.h>
#include <port/region.h>

#include <windows.h>

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <unordered_map>
#include <vector>

extern "C" const char *PortMapPath(const char *in, char *out);   // port/platform/xapi.cpp

namespace {

struct Node {
    uint32_t sector, size;
};

struct Image {
    bool tried = false, ok = false;
    HANDLE h = INVALID_HANDLE_VALUE;
    uint64_t base = 0;
    std::unordered_map<std::string, Node> files;
};
// first used while default.xbe is loaded, before the C++ dynamic initialisers run (xbedata.cpp): function-local statics
Image &ImgObj()
{
    static Image s_img;
    return s_img;
}
#define g_img ImgObj()

// ---- positioned reads of the image ----
bool ImgRead(uint64_t off, void *buf, uint32_t n)
{
    static thread_local HANDLE ev;
    if (!ev)
        ev = CreateEventW(NULL, TRUE, FALSE, NULL);
    unsigned char *p = (unsigned char *)buf;
    while (n) {
        uint32_t chunk = n > (1u << 24) ? (1u << 24) : n;
        OVERLAPPED ov = {};
        ov.hEvent = ev;
        ov.Offset = (DWORD)off;
        ov.OffsetHigh = (DWORD)(off >> 32);
        ResetEvent(ev);
        DWORD got = 0;
        if (!::ReadFile(g_img.h, p, chunk, &got, &ov)) {
            if (GetLastError() != ERROR_IO_PENDING || !GetOverlappedResult(g_img.h, &ov, &got, TRUE))
                return false;
        }
        if (!got)
            return false;
        p += got;
        off += got;
        n -= got;
    }
    return true;
}

uint32_t U32(const unsigned char *p) { uint32_t v; memcpy(&v, p, 4); return v; }
uint32_t U16(const unsigned char *p) { return p[0] | p[1] << 8; }

std::string Lower(std::string s)
{
    for (char &c : s)
        c = (char)tolower((unsigned char)c);
    return s;
}

void Walk(uint32_t sector, uint32_t size, const std::string &dir, int depth)
{
    if (!size || depth > 32)
        return;
    std::vector<unsigned char> d(size);
    if (!ImgRead(g_img.base + (uint64_t)sector * 2048, d.data(), size))
        return;
    std::vector<uint32_t> stack(1, 0);
    std::vector<bool> seen(size / 4 + 1, false);
    while (!stack.empty()) {
        uint32_t o = stack.back();
        stack.pop_back();
        if (o * 4 + 14 > size || seen[o])
            continue;
        seen[o] = true;
        const unsigned char *e = &d[o * 4];
        uint32_t l = U16(e), r = U16(e + 2), s = U32(e + 4), sz = U32(e + 8), attr = e[12], nl = e[13];
        if (l == 0xFFFF || o * 4 + 14 + nl > size)
            continue;
        std::string name = Lower(std::string((const char *)e + 14, nl));
        std::string path = dir.empty() ? name : dir + "/" + name;
        if (attr & 0x10)
            Walk(s, sz, path, depth + 1);
        else
            g_img.files[path] = Node{s, sz};
        if (l)
            stack.push_back(l);
        if (r)
            stack.push_back(r);
    }
}

bool OpenImage()
{
    if (g_img.tried)
        return g_img.ok;
    g_img.tried = true;
    const char *path;
    const char *err;
    if (PortDiscSource(&path, &err) != PORT_DISC_IMAGE)
        return false;
    g_img.h = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING,
                          FILE_FLAG_OVERLAPPED | FILE_FLAG_RANDOM_ACCESS, NULL);
    if (g_img.h == INVALID_HANDLE_VALUE) {
        fprintf(stderr, "deburn3: disc: cannot open the image %s (error %lu)\n", path, GetLastError());
        return false;
    }
    static const uint64_t kBases[] = {0x18300000ull, 0, 0xFD90000ull, 0x2080000ull};
    bool found = false;
    for (uint64_t b : kBases) {
        char sig[20];
        if (ImgRead(b + 32 * 2048ull, sig, 20) && memcmp(sig, "MICROSOFT*XBOX*MEDIA", 20) == 0) {
            g_img.base = b;
            found = true;
            break;
        }
    }
    if (!found) {
        fprintf(stderr, "deburn3: disc: %s is not an Xbox disc image (no MICROSOFT*XBOX*MEDIA at sector 32)\n", path);
        return false;
    }
    unsigned char hdr[0x20];
    if (!ImgRead(g_img.base + 32 * 2048ull, hdr, sizeof hdr))
        return false;
    Walk(U32(hdr + 0x14), U32(hdr + 0x18), "", 0);
    g_img.ok = !g_img.files.empty();
    fprintf(stderr, "deburn3: disc: image %s, partition at 0x%llX, %u files\n", path, (unsigned long long)g_img.base,
            (unsigned)g_img.files.size());
    return g_img.ok;
}

// an Xbox path -> key of g_img.files; false if it is not a disc path (another drive)
bool Key(const char *in, std::string &out)
{
    if (!in)
        return false;
    if (in[0] && in[1] == ':') {
        if (tolower((unsigned char)in[0]) != 'd')
            return false;
        in += 2;
    }
    out.clear();
    for (; *in; in++) {
        char c = *in == '\\' ? '/' : (char)tolower((unsigned char)*in);
        if (c == '/' && (out.empty() || out.back() == '/'))
            continue;
        out += c;
    }
    while (!out.empty() && out.back() == '/')
        out.pop_back();
    return true;
}

const Node *Find(const char *xboxPath)
{
    std::string k;
    if (!OpenImage() || !Key(xboxPath, k))
        return NULL;
    auto it = g_img.files.find(k);
    return it == g_img.files.end() ? NULL : &it->second;
}

// ---- Win32 virtual handles ----
struct VH {
    uint64_t off;
    uint32_t size, pos;
};
SRWLOCK g_lock = SRWLOCK_INIT;
std::unordered_map<HANDLE, VH> &VhObj()
{
    static std::unordered_map<HANDLE, VH> s_vh;
    return s_vh;
}
#define g_vh VhObj()

bool Lookup(HANDLE h, VH *out)
{
    AcquireSRWLockShared(&g_lock);
    auto it = g_vh.find(h);
    bool ok = it != g_vh.end();
    if (ok)
        *out = it->second;
    ReleaseSRWLockShared(&g_lock);
    return ok;
}

void SetPos(HANDLE h, uint32_t pos)
{
    AcquireSRWLockExclusive(&g_lock);
    auto it = g_vh.find(h);
    if (it != g_vh.end())
        it->second.pos = pos;
    ReleaseSRWLockExclusive(&g_lock);
}

// ---- stdio-like ----
struct Vf {
    FILE *fp;
    uint64_t off;
    uint32_t size, pos;
    bool eof;
};

} // namespace

extern "C" {

int PortDiscIsImage(void)
{
    return OpenImage() ? 1 : 0;
}

long long PortDiscFileSize(const char *xboxPath)
{
    const Node *n = Find(xboxPath);
    return n ? (long long)n->size : -1;
}

void *PortDiscReadAll(const char *xboxPath, size_t *size)
{
    const Node *n = Find(xboxPath);
    if (!n)
        return NULL;
    void *b = malloc(n->size ? n->size : 1);
    if (!b || !ImgRead(g_img.base + (uint64_t)n->sector * 2048, b, n->size)) {
        free(b);
        return NULL;
    }
    *size = n->size;
    return b;
}

const char *PortDiscExtract(const char *xboxPath)
{
    const Node *n = Find(xboxPath);
    if (!n)
        return NULL;
    static std::unordered_map<std::string, std::string> s_done;
    std::string k;
    Key(xboxPath, k);
    auto it = s_done.find(k);
    if (it != s_done.end())
        return it->second.c_str();
    std::string dir = std::string(PortCacheDir()) + "\\disc";
    CreateDirectoryA(PortCacheDir(), NULL);
    CreateDirectoryA(dir.c_str(), NULL);
    std::string flat = k;
    for (char &c : flat)
        if (c == '/')
            c = '_';
    std::string out = dir + "\\" + flat;
    WIN32_FILE_ATTRIBUTE_DATA a;
    if (!(GetFileAttributesExA(out.c_str(), GetFileExInfoStandard, &a) && !a.nFileSizeHigh && a.nFileSizeLow == n->size)) {
        std::string tmp = out + "." + std::to_string(GetCurrentProcessId()) + ".tmp";
        FILE *f = fopen(tmp.c_str(), "wb");
        if (!f)
            return NULL;
        std::vector<unsigned char> buf(1 << 20);
        bool ok = true;
        for (uint32_t done = 0; done < n->size && ok;) {
            uint32_t c = n->size - done > buf.size() ? (uint32_t)buf.size() : n->size - done;
            ok = ImgRead(g_img.base + (uint64_t)n->sector * 2048 + done, buf.data(), c) && fwrite(buf.data(), 1, c, f) == c;
            done += c;
        }
        fclose(f);
        if (!ok || !MoveFileExA(tmp.c_str(), out.c_str(), MOVEFILE_REPLACE_EXISTING)) {
            DeleteFileA(tmp.c_str());
            return NULL;
        }
        fprintf(stderr, "deburn3: disc: extracted %s (%u bytes) to %s\n", k.c_str(), n->size, out.c_str());
    }
    return (s_done[k] = out).c_str();
}

// ---- stdio-like ----
void *PortVfopen(const char *xboxPath, const char *mode)
{
    bool read = mode && mode[0] == 'r' && !strchr(mode, '+');
    std::string k;
    if (read && PortDiscIsImage() && Key(xboxPath, k)) {
        const Node *n = Find(xboxPath);
        if (!n)
            return NULL;
        Vf *v = new Vf();
        v->off = g_img.base + (uint64_t)n->sector * 2048;
        v->size = n->size;
        return v;
    }
    char mapped[MAX_PATH];
    FILE *fp = fopen(PortMapPath(xboxPath, mapped), mode);
    if (!fp)
        return NULL;
    Vf *v = new Vf();
    v->fp = fp;
    return v;
}

size_t PortVfread(void *buf, size_t size, size_t n, void *f)
{
    Vf *v = (Vf *)f;
    if (v->fp)
        return fread(buf, size, n, v->fp);
    if (!size || !n)
        return 0;
    uint64_t want = (uint64_t)size * n, left = v->size > v->pos ? v->size - v->pos : 0;
    if (want > left) {
        want = left;
        v->eof = true;
    }
    want -= want % size;
    if (want && !ImgRead(v->off + v->pos, buf, (uint32_t)want))
        return 0;
    v->pos += (uint32_t)want;
    return (size_t)(want / size);
}

int PortVfseek(void *f, long off, int whence)
{
    Vf *v = (Vf *)f;
    if (v->fp)
        return fseek(v->fp, off, whence);
    long long p = whence == SEEK_SET ? off : whence == SEEK_CUR ? (long long)v->pos + off : (long long)v->size + off;
    if (p < 0)
        return -1;
    v->pos = p > v->size ? v->size : (uint32_t)p;   // reads past the end read nothing
    v->eof = false;
    return 0;
}

long PortVftell(void *f)
{
    Vf *v = (Vf *)f;
    return v->fp ? ftell(v->fp) : (long)v->pos;
}

int PortVfclose(void *f)
{
    Vf *v = (Vf *)f;
    int r = v->fp ? fclose(v->fp) : 0;
    delete v;
    return r;
}

char *PortVfgets(char *buf, int n, void *f)
{
    Vf *v = (Vf *)f;
    if (v->fp)
        return fgets(buf, n, v->fp);
    int i = 0;
    while (i < n - 1 && v->pos < v->size) {
        char c;
        if (!ImgRead(v->off + v->pos, &c, 1))
            break;
        v->pos++;
        buf[i++] = c;
        if (c == '\n')
            break;
    }
    if (v->pos >= v->size)
        v->eof = true;
    buf[i] = 0;
    return i ? buf : NULL;
}

int PortVfeof(void *f)
{
    Vf *v = (Vf *)f;
    return v->fp ? feof(v->fp) : v->eof;
}

size_t PortVfwrite(const void *buf, size_t size, size_t n, void *f)
{
    Vf *v = (Vf *)f;
    return v->fp ? fwrite(buf, size, n, v->fp) : 0;
}

int PortVfputs(const char *s, void *f)
{
    Vf *v = (Vf *)f;
    return v->fp ? fputs(s, v->fp) : -1;
}

int PortVfflush(void *f)
{
    Vf *v = (Vf *)f;
    return v->fp ? fflush(v->fp) : 0;
}

// ---- Win32 virtual handles (declared in port/include/xbox/xkernel.h) ----

// Called by PortCreateFileA for a disc path when the disc is an image; INVALID_HANDLE_VALUE with the last error set if
// the file is not there. *handled = 0 when the path is not a disc path or the disc is not an image.
HANDLE PortDiscCreateHandle(const char *xboxPath, int *handled)
{
    *handled = 0;
    if (!PortDiscIsImage())
        return INVALID_HANDLE_VALUE;
    std::string k;
    if (!Key(xboxPath, k))
        return INVALID_HANDLE_VALUE;
    *handled = 1;
    const Node *n = Find(xboxPath);
    if (!n) {
        SetLastError(ERROR_FILE_NOT_FOUND);
        return INVALID_HANDLE_VALUE;
    }
    HANDLE h = CreateEventW(NULL, TRUE, TRUE, NULL);   // signalled, as a file handle with no I/O pending is
    AcquireSRWLockExclusive(&g_lock);
    g_vh[h] = VH{g_img.base + (uint64_t)n->sector * 2048, n->size, 0};
    ReleaseSRWLockExclusive(&g_lock);
    return h;
}

BOOL WINAPI PortReadFile(HANDLE h, LPVOID buf, DWORD n, LPDWORD read, LPOVERLAPPED ov)
{
    VH v;
    if (!Lookup(h, &v)) {
        BOOL ok = ::ReadFile(h, buf, n, read, ov);
        if (ok && read && !ov)
            PortRegionFixRead(buf, *read);
        return ok;
    }
    uint64_t pos = ov ? ((uint64_t)ov->OffsetHigh << 32 | ov->Offset) : v.pos;
    uint64_t left = v.size > pos ? v.size - pos : 0;
    DWORD c = n > left ? (DWORD)left : n;
    if (c && !ImgRead(v.off + pos, buf, c)) {
        SetLastError(ERROR_READ_FAULT);
        return FALSE;
    }
    if (pos == 0)
        PortRegionFixRead(buf, c);
    if (!ov)
        SetPos(h, (uint32_t)pos + c);
    else {
        ov->Internal = 0;
        ov->InternalHigh = c;
        if (ov->hEvent)
            SetEvent(ov->hEvent);
    }
    if (read)
        *read = c;
    return TRUE;
}

DWORD WINAPI PortSetFilePointer(HANDLE h, LONG lo, PLONG hi, DWORD method)
{
    VH v;
    if (!Lookup(h, &v))
        return ::SetFilePointer(h, lo, hi, method);
    long long d = hi ? ((long long)*hi << 32 | (DWORD)lo) : (long long)lo;
    long long p = method == FILE_BEGIN ? d : method == FILE_CURRENT ? (long long)v.pos + d : (long long)v.size + d;
    if (p < 0) {
        SetLastError(ERROR_NEGATIVE_SEEK);
        return INVALID_SET_FILE_POINTER;
    }
    SetPos(h, (uint32_t)(p > 0xFFFFFFFFll ? 0xFFFFFFFFll : p));
    if (hi)
        *hi = (LONG)(p >> 32);
    SetLastError(NO_ERROR);
    return (DWORD)p;
}

BOOL WINAPI PortSetFilePointerEx(HANDLE h, LARGE_INTEGER dist, PLARGE_INTEGER newPos, DWORD method)
{
    VH v;
    if (!Lookup(h, &v))
        return ::SetFilePointerEx(h, dist, newPos, method);
    long long p = method == FILE_BEGIN ? dist.QuadPart
                  : method == FILE_CURRENT ? (long long)v.pos + dist.QuadPart : (long long)v.size + dist.QuadPart;
    if (p < 0) {
        SetLastError(ERROR_NEGATIVE_SEEK);
        return FALSE;
    }
    SetPos(h, (uint32_t)(p > 0xFFFFFFFFll ? 0xFFFFFFFFll : p));
    if (newPos)
        newPos->QuadPart = p;
    return TRUE;
}

DWORD WINAPI PortGetFileSize(HANDLE h, LPDWORD hi)
{
    VH v;
    if (!Lookup(h, &v))
        return ::GetFileSize(h, hi);
    if (hi)
        *hi = 0;
    return v.size;
}

BOOL WINAPI PortCloseHandle(HANDLE h)
{
    AcquireSRWLockExclusive(&g_lock);
    g_vh.erase(h);
    ReleaseSRWLockExclusive(&g_lock);
    return ::CloseHandle(h);
}

} // extern "C"
