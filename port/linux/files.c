/* The Linux build: Windows' file functions, and the handles of everything else (handles.h). */
#include "handles.h"

#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

static __thread DWORD t_error;
W void w32_SetLastError(DWORD e) { t_error = e; }
W DWORD w32_GetLastError(void) { return t_error; }
void b3_errno(void)
{
    switch (errno) {
    case 0: t_error = 0; break;
    case ENOENT: t_error = 2; break;            /* ERROR_FILE_NOT_FOUND */
    case ENOTDIR: t_error = 3; break;           /* ERROR_PATH_NOT_FOUND */
    case EMFILE: case ENFILE: t_error = 4; break;
    case EACCES: case EPERM: case EISDIR: case EROFS: t_error = 5; break;
    case EBADF: t_error = 6; break;
    case ENOMEM: t_error = 8; break;
    case EEXIST: t_error = 183; break;          /* ERROR_ALREADY_EXISTS */
    case ENOTEMPTY: t_error = 145; break;
    case ENOSPC: case EDQUOT: t_error = 112; break;
    case EIO: t_error = 30; break;
    default: t_error = 87; break;
    }
}

/* ---- names ---- */

/* `name` in the folder `dir` in any case of letters: written over `name` when there is one */
static int any_case(const char *dir, char *name)
{
    DIR *d = opendir(*dir ? dir : "/");
    if (!d)
        return 0;
    int found = 0;
    for (struct dirent *e; !found && (e = readdir(d));)
        if (!strcasecmp(e->d_name, name)) {
            memcpy(name, e->d_name, strlen(name));
            found = 1;
        }
    closedir(d);
    return found;
}

/* A file that is there under exactly this name is the usual case and costs one call. Else each part that isn't there is looked for in
 * another case of letters (a disc copied to a folder, saves brought from Windows); what has none stays as it is, to be created. */
const char *b3_path(const char *in, char *to, size_t size)
{
    if (!strcasecmp(in, "NUL"))
        return "/dev/null";
    size_t n = 0;
    for (; *in && n + 1 < size; in++) {
        char c = *in == '\\' ? '/' : *in;
        if (c == '/' && n && to[n - 1] == '/')
            continue;
        to[n++] = c;
    }
    to[n] = 0;
    if (!n || !access(to, F_OK))
        return to;
    for (char *part = to + (*to == '/'); *part;) {
        char *end = strchrnul(part, '/'), last = *end;
        *end = 0;
        if (access(to, F_OK)) {
            int ok;
            if (part == to) {
                ok = any_case(".", part);
            } else {
                part[-1] = 0;
                ok = any_case(to, part);
                part[-1] = '/';
            }
            if (!ok) {
                *end = last;
                break;
            }
        }
        *end = last;
        part = last ? end + 1 : end;
    }
    return to;
}

/* ---- handles ---- */
Handle *b3_handle(int kind)
{
    Handle *h = b3_low_alloc(sizeof *h);
    memset(h, 0, sizeof *h);
    h->magic = HANDLE_MAGIC;
    h->kind = kind;
    h->refs = 1;
    h->fd = -1;
    return h;
}
Handle *b3_get(void *p, int kind)
{
    uintptr_t a = (uintptr_t)p;
    Handle *h = p;
    if (a < HEAP_LO || a >= HEAP_HI || (a & 15) || h->magic != HANDLE_MAGIC || (kind && h->kind != kind)) {
        t_error = 6;                            /* ERROR_INVALID_HANDLE */
        return NULL;
    }
    return h;
}
void b3_drop(Handle *h)
{
    if (__atomic_sub_fetch(&h->refs, 1, __ATOMIC_ACQ_REL))
        return;
    if (h->fd >= 0)
        close(h->fd);
    b3_low_free(h->rows);
    h->magic = 0;
    b3_low_free(h);
}
W BOOL w32_CloseHandle(void *p)
{
    Handle *h = b3_get(p, 0);
    if (h)
        b3_drop(h);
    return h != NULL;
}

/* ---- files ---- */
#define INVALID ((void *)-1)
W void *w32_CreateFileA(const char *name, DWORD access_, DWORD share, void *sa, DWORD how, DWORD flags, void *like)
{
    (void)share; (void)sa; (void)flags; (void)like;
    char path[PATH_MAX];
    int write = (access_ & 0x40000000) || (access_ & 6), read = (access_ & 0x80000000) || (access_ & 1) || !write;
    int f = (write ? read ? O_RDWR : O_WRONLY : O_RDONLY) | O_CLOEXEC;
    b3_path(name, path, sizeof path);
    int there = !access(path, F_OK);
    if (how == 1) f |= O_CREAT | O_EXCL;        /* CREATE_NEW */
    else if (how == 2) f |= O_CREAT | O_TRUNC;  /* CREATE_ALWAYS */
    else if (how == 4) f |= O_CREAT;            /* OPEN_ALWAYS */
    else if (how == 5) f |= O_TRUNC;            /* TRUNCATE_EXISTING */
    int fd = open(path, f, 0666);
    struct stat s;
    if (fd >= 0 && !fstat(fd, &s) && S_ISDIR(s.st_mode)) {
        close(fd);
        fd = -1;
        errno = EACCES;
    }
    if (fd < 0) {
        b3_errno();
        if (how == 1 && there)
            t_error = 80;                       /* ERROR_FILE_EXISTS */
        return INVALID;
    }
    Handle *h = b3_handle(H_FILE);
    h->fd = fd;
    t_error = (how == 2 || how == 4) && there ? 183 : 0;
    return h;
}

/* a place in the file instead of the file's own position: the OVERLAPPED of Windows */
typedef struct {
    uint64_t status, done;
    uint32_t offset, offsetHigh;
    void *event;
} Overlapped;
static BOOL transfer(void *p, char *buf, DWORD n, DWORD *done, Overlapped *o, int write_)
{
    Handle *h = b3_get(p, H_FILE);
    if (done)
        *done = 0;
    if (!h)
        return 0;
    DWORD all = 0;
    off_t at = o ? (off_t)((uint64_t)o->offsetHigh << 32 | o->offset) : 0;
    while (all < n) {
        ssize_t r = write_ ? o ? pwrite(h->fd, buf + all, n - all, at + all) : write(h->fd, buf + all, n - all)
                           : o ? pread(h->fd, buf + all, n - all, at + all) : read(h->fd, buf + all, n - all);
        if (r < 0 && errno == EINTR)
            continue;
        if (r < 0) {
            b3_errno();
            return 0;
        }
        if (!r)
            break;
        all += (DWORD)r;
    }
    if (done)
        *done = all;
    if (o) {
        o->status = 0;
        o->done = all;
        if (o->event)
            w32_SetEvent(o->event);
        if (!write_ && n && !all) {
            t_error = 38;                       /* ERROR_HANDLE_EOF */
            return 0;
        }
    }
    return 1;
}
W BOOL w32_ReadFile(void *h, void *buf, DWORD n, DWORD *done, Overlapped *o) { return transfer(h, buf, n, done, o, 0); }
W BOOL w32_WriteFile(void *h, const void *buf, DWORD n, DWORD *done, Overlapped *o) { return transfer(h, (char *)buf, n, done, o, 1); }
W BOOL w32_GetOverlappedResult(void *h, Overlapped *o, DWORD *done, BOOL wait)
{
    (void)h; (void)wait;
    *done = (DWORD)o->done;
    return 1;
}
W BOOL w32_SetFilePointerEx(void *p, int64_t by, int64_t *now, DWORD from)
{
    Handle *h = b3_get(p, H_FILE);
    off_t r = h ? lseek(h->fd, by, from == 0 ? SEEK_SET : from == 1 ? SEEK_CUR : SEEK_END) : -1;
    if (r < 0) {
        t_error = h ? 131 : 6;                  /* ERROR_NEGATIVE_SEEK */
        return 0;
    }
    if (now)
        *now = r;
    return 1;
}
W DWORD w32_SetFilePointer(void *p, int32_t low, int32_t *high, DWORD from)
{
    int64_t by = high ? (int64_t)((uint64_t)(uint32_t)*high << 32 | (uint32_t)low) : low, now;
    if (!w32_SetFilePointerEx(p, by, &now, from))
        return 0xFFFFFFFF;
    if (high)
        *high = (int32_t)(now >> 32);
    t_error = 0;
    return (DWORD)now;
}
W BOOL w32_SetEndOfFile(void *p)
{
    Handle *h = b3_get(p, H_FILE);
    if (!h)
        return 0;
    if (ftruncate(h->fd, lseek(h->fd, 0, SEEK_CUR))) {
        b3_errno();
        return 0;
    }
    return 1;
}
W DWORD w32_GetFileSize(void *p, DWORD *high)
{
    Handle *h = b3_get(p, H_FILE);
    struct stat s;
    if (!h || fstat(h->fd, &s))
        return 0xFFFFFFFF;
    if (high)
        *high = (DWORD)((uint64_t)s.st_size >> 32);
    t_error = 0;
    return (DWORD)s.st_size;
}
W BOOL w32_DeleteFileA(const char *name)
{
    char path[PATH_MAX];
    if (!unlink(b3_path(name, path, sizeof path)))
        return 1;
    b3_errno();
    return 0;
}
W BOOL w32_MoveFileExA(const char *from, const char *to, DWORD flags)
{
    char a[PATH_MAX], b[PATH_MAX];
    b3_path(from, a, sizeof a);
    b3_path(to, b, sizeof b);
    if (!(flags & 1) && !access(b, F_OK)) {     /* MOVEFILE_REPLACE_EXISTING */
        t_error = 183;
        return 0;
    }
    if (!rename(a, b))
        return 1;
    b3_errno();
    return 0;
}
W BOOL w32_CreateDirectoryA(const char *name, void *sa)
{
    (void)sa;
    char path[PATH_MAX];
    if (!mkdir(b3_path(name, path, sizeof path), 0777))
        return 1;
    b3_errno();
    return 0;
}

/* ---- what a file is ---- */
#define EPOCH 116444736000000000ll             /* 1601 to 1970 in steps of 100 ns */
static int64_t stamp(struct timespec t) { return t.tv_sec * 10000000ll + t.tv_nsec / 100 + EPOCH; }
typedef struct __attribute__((packed)) {
    uint32_t attributes;
    int64_t created, read, written;
    uint32_t sizeHigh, size;
} Info;
static void info_of(const struct stat *s, Info *i)
{
    i->attributes = S_ISDIR(s->st_mode) ? 0x10 : 0x80 - ((s->st_mode & 0222) ? 0 : 0x7F);
    i->created = stamp(s->st_ctim);
    i->read = stamp(s->st_atim);
    i->written = stamp(s->st_mtim);
    i->sizeHigh = S_ISDIR(s->st_mode) ? 0 : (uint32_t)((uint64_t)s->st_size >> 32);
    i->size = S_ISDIR(s->st_mode) ? 0 : (uint32_t)s->st_size;
}
W BOOL w32_GetFileAttributesExA(const char *name, int level, Info *i)
{
    (void)level;
    char path[PATH_MAX];
    struct stat s;
    if (stat(b3_path(name, path, sizeof path), &s)) {
        b3_errno();
        return 0;
    }
    info_of(&s, i);
    return 1;
}
W DWORD w32_GetFileAttributesA(const char *name)
{
    Info i;
    return w32_GetFileAttributesExA(name, 0, &i) ? i.attributes : 0xFFFFFFFF;
}

/* ---- searches: the whole answer at once, sorted as Windows' file system has its names ---- */
typedef struct __attribute__((packed)) {
    Info i;
    uint32_t reserved[2];
    char name[260], shortName[14], end[2];
} Found;

static int fits(const char *p, const char *s)
{
    for (; *p; p++, s++) {
        if (*p == '*') {
            while (*p == '*')
                p++;
            if (!*p || (!strcmp(p, ".*") && !strchr(s, '.')))
                return 1;
            for (; *s; s++)
                if (fits(p, s))
                    return 1;
            return 0;
        }
        if (!*s || (*p != '?' && tolower((unsigned char)*p) != tolower((unsigned char)*s)))
            return 0;
    }
    return !*s;
}
static int by_name(const void *a, const void *b) { return strcasecmp(((const Found *)a)->name, ((const Found *)b)->name); }

W BOOL w32_FindNextFileA(void *p, Found *to)
{
    Handle *h = b3_get(p, H_FIND);
    if (!h)
        return 0;
    if (h->at >= h->count) {
        t_error = 18;                           /* ERROR_NO_MORE_FILES */
        return 0;
    }
    memcpy(to, (Found *)h->rows + h->at++, sizeof *to);
    return 1;
}
W void *w32_FindFirstFileA(const char *pattern, Found *to)
{
    char path[PATH_MAX];
    size_t n = strlen(pattern);
    while (n && pattern[n - 1] != '\\' && pattern[n - 1] != '/')
        n--;
    const char *what = pattern + n;
    char *in = strndup(pattern, n);
    b3_path(n ? in : ".", path, sizeof path);
    free(in);
    DIR *d = opendir(path);
    if (!d) {
        t_error = 3;
        return INVALID;
    }
    Found *rows = NULL;
    int count = 0, room = 0;
    for (struct dirent *e; (e = readdir(d));) {
        struct stat s;
        if (strlen(e->d_name) > 259 || !fits(what, e->d_name) || fstatat(dirfd(d), e->d_name, &s, 0))
            continue;
        if (count == room)
            rows = realloc(rows, (size_t)(room = room ? room * 2 : 16) * sizeof *rows);
        memset(&rows[count], 0, sizeof *rows);
        info_of(&s, &rows[count].i);
        strcpy(rows[count++].name, e->d_name);
    }
    closedir(d);
    if (!count) {
        t_error = 2;
        return INVALID;
    }
    qsort(rows, (size_t)count, sizeof *rows, by_name);
    Handle *h = b3_handle(H_FIND);
    h->rows = b3_low_alloc((size_t)count * sizeof *rows);
    memcpy(h->rows, rows, (size_t)count * sizeof *rows);
    free(rows);
    h->count = count;
    w32_FindNextFileA(h, to);
    return h;
}
W void *w32_FindFirstFileExA(const char *pattern, int level, Found *to, int op, void *filter, DWORD flags)
{
    (void)level; (void)op; (void)filter; (void)flags;
    return w32_FindFirstFileA(pattern, to);
}
W BOOL w32_FindClose(void *p) { return w32_CloseHandle(p); }

/* ---- time of day ---- */
typedef struct {
    uint16_t year, month, weekday, day, hour, minute, second, ms;
} SystemTime;
static void system_time(const struct tm *t, int ms, SystemTime *s)
{
    *s = (SystemTime){(uint16_t)(t->tm_year + 1900), (uint16_t)(t->tm_mon + 1), (uint16_t)t->tm_wday, (uint16_t)t->tm_mday,
                      (uint16_t)t->tm_hour, (uint16_t)t->tm_min, (uint16_t)t->tm_sec, (uint16_t)ms};
}
W void w32_GetSystemTime(SystemTime *s)
{
    struct timespec n;
    struct tm t;
    clock_gettime(CLOCK_REALTIME, &n);
    gmtime_r(&n.tv_sec, &t);
    system_time(&t, (int)(n.tv_nsec / 1000000), s);
}
W BOOL w32_FileTimeToSystemTime(const int64_t *f, SystemTime *s)
{
    int64_t v = *f - EPOCH, sec = v / 10000000, rest = v % 10000000;
    if (rest < 0) {
        rest += 10000000;
        sec--;
    }
    time_t at = sec;
    struct tm t;
    if (!gmtime_r(&at, &t))
        return 0;
    system_time(&t, (int)(rest / 10000), s);
    return 1;
}
W BOOL w32_SystemTimeToFileTime(const SystemTime *s, int64_t *f)
{
    struct tm t = {.tm_year = s->year - 1900, .tm_mon = s->month - 1, .tm_mday = s->day, .tm_hour = s->hour, .tm_min = s->minute, .tm_sec = s->second};
    *f = timegm(&t) * 10000000ll + s->ms * 10000ll + EPOCH;
    return 1;
}
W BOOL w32_FileTimeToLocalFileTime(const int64_t *f, int64_t *local)
{
    time_t now = time(NULL);                    /* as Windows: today's summer or winter time for every date */
    struct tm t;
    localtime_r(&now, &t);
    *local = *f + t.tm_gmtoff * 10000000ll;
    return 1;
}

/* ---- text: what isn't ASCII is UTF-8, in names of files and everywhere else ---- */
W int w32_MultiByteToWideChar(unsigned page, DWORD flags, const char *s, int n, WCH *to, int room)
{
    (void)page; (void)flags;
    const unsigned char *p = (const unsigned char *)s, *end = p + (n < 0 ? strlen(s) + 1 : (size_t)n);
    int k = 0;
    while (p < end) {
        uint32_t c = *p++;
        int more = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
        if (more && p + more <= end) {
            c &= 0x3Fu >> more;
            while (more--)
                c = c << 6 | (*p++ & 0x3F);
        }
        WCH out[2] = {(WCH)c, 0};
        int m = 1;
        if (c > 0xFFFF) {
            out[0] = (WCH)(0xD7C0 + (c >> 10));
            out[1] = (WCH)(0xDC00 | (c & 0x3FF));
            m = 2;
        }
        if (room) {
            if (k + m > room) {
                t_error = 122;                  /* ERROR_INSUFFICIENT_BUFFER */
                return 0;
            }
            memcpy(to + k, out, (size_t)m * 2);
        }
        k += m;
    }
    return k;
}
W int w32_WideCharToMultiByte(unsigned page, DWORD flags, const WCH *s, int n, char *to, int room, const char *def, BOOL *used)
{
    (void)page; (void)flags; (void)def;
    if (used)
        *used = 0;
    if (n < 0)
        for (n = 0; s[n++];)
            ;
    int k = 0;
    for (int i = 0; i < n; i++) {
        uint32_t c = s[i];
        if (c >= 0xD800 && c < 0xDC00 && i + 1 < n)
            c = ((c - 0xD7C0) << 10) + (s[++i] & 0x3FF);
        unsigned char out[4];
        int m = 1;
        if (c < 0x80) {
            out[0] = (unsigned char)c;
        } else {
            m = c < 0x800 ? 2 : c < 0x10000 ? 3 : 4;
            for (int j = m - 1; j; j--, c >>= 6)
                out[j] = (unsigned char)(0x80 | (c & 0x3F));
            out[0] = (unsigned char)((0xF00 >> m & 0xFF) | c);
        }
        if (room) {
            if (k + m > room) {
                t_error = 122;
                return 0;
            }
            memcpy(to + k, out, (size_t)m);
        }
        k += m;
    }
    return k;
}
