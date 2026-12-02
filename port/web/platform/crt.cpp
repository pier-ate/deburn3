// deburn3 web build: the MSVC C runtime functions the game and the port use that the Emscripten libc lacks or spells
// with other semantics (port/web/include/msvccrt.h). Wide strings are 16-bit (wchar_t = unsigned short).
#include <msvccrt.h>

#include <emscripten.h>
#include <ctype.h>
#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <string>
#include <vector>

extern "C" {

// ---- narrow: MSVC _snprintf / _vsnprintf (no terminator when the text fills the buffer exactly, -1 if it does not
// fit) ----
int _vsnprintf(char *buf, unsigned int count, const char *fmt, va_list ap)
{
    va_list aq;
    va_copy(aq, ap);
    int need = vsnprintf(NULL, 0, fmt, aq);
    va_end(aq);
    if (need < 0)
        return -1;
    if ((unsigned)need < count)
        return vsnprintf(buf, count, fmt, ap);
    std::string tmp((size_t)need + 1, '\0');
    vsnprintf(&tmp[0], tmp.size(), fmt, ap);
    memcpy(buf, tmp.data(), count);
    return (unsigned)need == count ? need : -1;
}

int _snprintf(char *buf, unsigned int count, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    int n = _vsnprintf(buf, count, fmt, ap);
    va_end(ap);
    return n;
}

char *PortStrLwr(char *s)
{
    for (char *p = s; *p; p++)
        *p = (char)tolower((unsigned char)*p);
    return s;
}
char *PortStrUpr(char *s)
{
    for (char *p = s; *p; p++)
        *p = (char)toupper((unsigned char)*p);
    return s;
}

char *PortUltoa(unsigned long v, char *buf, int radix)
{
    char tmp[40];
    int n = 0;
    do {
        int d = (int)(v % (unsigned)radix);
        tmp[n++] = (char)(d < 10 ? '0' + d : 'a' + d - 10);
        v /= (unsigned)radix;
    } while (v);
    for (int i = 0; i < n; i++)
        buf[i] = tmp[n - 1 - i];
    buf[n] = 0;
    return buf;
}

char *PortItoa(int v, char *buf, int radix)
{
    if (radix == 10 && v < 0) {
        buf[0] = '-';
        PortUltoa((unsigned long)(-(long long)v), buf + 1, 10);
        return buf;
    }
    return PortUltoa((unsigned long)(unsigned)v, buf, radix);
}

void *PortAlignedMalloc(size_t n, size_t a)
{
    void *p = NULL;
    if (a < sizeof(void *))
        a = sizeof(void *);
    return posix_memalign(&p, a, n ? n : 1) == 0 ? p : NULL;
}

// ---- wide (16-bit) ----
size_t PortWcslen16(const wchar_t *s)
{
    size_t n = 0;
    while (s[n])
        n++;
    return n;
}

static unsigned short Up16(unsigned short c) { return c < 128 ? (unsigned short)toupper(c) : c; }

int _wcsicmp(const wchar_t *a, const wchar_t *b)
{
    for (;; a++, b++) {
        int d = (int)Up16(*a) - (int)Up16(*b);
        if (d || !*a)
            return d;
    }
}

int _wcsnicmp(const wchar_t *a, const wchar_t *b, size_t n)
{
    for (; n; n--, a++, b++) {
        int d = (int)Up16(*a) - (int)Up16(*b);
        if (d || !*a)
            return d;
    }
    return 0;
}

// MSVC's wide printf: %s / %ls / %ws a wide string, %S / %hs a narrow one, %c a wide character, %C / %hc a narrow
// one; numbers as in the narrow printf. Returns the length, or -1 when it did not fit in n (MSVC: no terminator then).
int _vsnwprintf(wchar_t *out, size_t n, const wchar_t *fmt, va_list ap)
{
    std::vector<unsigned short> o;   // (libc++ has no char_traits<unsigned short>)
    auto putn = [&](const char *s, size_t len) {
        for (size_t i = 0; i < len; i++)
            o.push_back((unsigned char)s[i]);
    };
    for (const wchar_t *p = fmt; *p; p++) {
        if (*p != '%') {
            o.push_back(*p);
            continue;
        }
        p++;
        if (*p == '%') {
            o.push_back('%');
            continue;
        }
        std::string spec = "%";
        while (*p && strchr("-+ #0", (char)*p))
            spec += (char)*p++;
        int width = -1, prec = -1;
        if (*p == '*') {
            width = va_arg(ap, int);
            spec += std::to_string(width);
            p++;
        } else {
            while (*p >= '0' && *p <= '9')
                spec += (char)*p++;
        }
        if (*p == '.') {
            spec += *p++;
            if (*p == '*') {
                prec = va_arg(ap, int);
                spec += std::to_string(prec);
                p++;
            } else {
                std::string d;
                while (*p >= '0' && *p <= '9')
                    d += (char)*p++;
                spec += d;
                prec = d.empty() ? 0 : atoi(d.c_str());
            }
        }
        int sz = 0;   // 'h' 1, 'l' 2, 'L'/'ll'/'I64' 3, 'w' 2
        if (*p == 'h') { sz = 1; p++; }
        else if (*p == 'l') { sz = 2; p++; if (*p == 'l') { sz = 3; p++; } }
        else if (*p == 'w') { sz = 2; p++; }
        else if (*p == 'L') { sz = 3; p++; }
        else if (p[0] == 'I' && p[1] == '6' && p[2] == '4') { sz = 3; p += 3; }
        else if (*p == 'I') { p++; }
        wchar_t c = *p;
        if (!c)
            break;
        char tmp[512];
        if (c == 's' || c == 'S') {
            bool wide = c == 's' ? sz != 1 : sz == 2;
            std::vector<unsigned short> s;
            if (wide) {
                const unsigned short *w = (const unsigned short *)va_arg(ap, const wchar_t *);
                if (!w) w = (const unsigned short *)u"(null)";
                for (; *w && (prec < 0 || (int)s.size() < prec); w++)
                    s.push_back(*w);
            } else {
                const char *a = va_arg(ap, const char *);
                if (!a) a = "(null)";
                for (; *a && (prec < 0 || (int)s.size() < prec); a++)
                    s.push_back((unsigned char)*a);
            }
            int w = 0;
            const char *q = spec.c_str() + 1;
            bool left = false;
            while (*q && strchr("-+ #0", *q))
                left |= *q++ == '-';
            if (width < 0)
                w = atoi(q);
            else {
                w = width < 0 ? -width : width;
                left |= width < 0;
            }
            if (!left)
                for (int i = (int)s.size(); i < w; i++) o.push_back(' ');
            o.insert(o.end(), s.begin(), s.end());
            if (left)
                for (int i = (int)s.size(); i < w; i++) o.push_back(' ');
            continue;
        }
        if (c == 'c' || c == 'C') {
            int v = va_arg(ap, int);
            o.push_back((unsigned short)((c == 'c' ? sz != 1 : sz == 2) ? v : (unsigned char)v));
            continue;
        }
        if (c == 'n') {
            *va_arg(ap, int *) = (int)o.size();
            continue;
        }
        if (strchr("diouxX", (char)c)) {
            if (sz == 3) {
                spec += "ll";
                spec += (char)c;
                snprintf(tmp, sizeof tmp, spec.c_str(), va_arg(ap, long long));
            } else {
                if (sz == 1) spec += "h";
                spec += (char)c;
                snprintf(tmp, sizeof tmp, spec.c_str(), va_arg(ap, int));
            }
        } else if (strchr("eEfgGaA", (char)c)) {
            spec += (char)c;
            snprintf(tmp, sizeof tmp, spec.c_str(), va_arg(ap, double));
        } else if (c == 'p') {
            snprintf(tmp, sizeof tmp, "%08X", (unsigned)(size_t)va_arg(ap, void *));
        } else {
            tmp[0] = 0;
        }
        putn(tmp, strlen(tmp));
    }
    size_t len = o.size();
    if (len < n) {
        memcpy(out, o.data(), len * 2);
        out[len] = 0;
        return (int)len;
    }
    if (n)
        memcpy(out, o.data(), n * 2);
    return len == n ? (int)len : -1;
}

int _snwprintf(wchar_t *b, size_t n, const wchar_t *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    int r = _vsnwprintf(b, n, fmt, ap);
    va_end(ap);
    return r;
}

// ---- floating-point control: recorded only (WebAssembly has round-to-nearest, denormals, no traps) ----
static unsigned s_controlfp = 0x0009001F;   // _CW_DEFAULT-like: all exceptions masked, 53-bit precision
static unsigned s_csr = 0x1F80;

unsigned int _controlfp(unsigned int v, unsigned int mask)
{
    s_controlfp = (s_controlfp & ~mask) | (v & mask);
    return s_controlfp;
}
unsigned int _control87(unsigned int v, unsigned int mask) { return _controlfp(v, mask); }
unsigned int _clearfp(void) { return 0; }
unsigned int _statusfp(void) { return 0; }
void _mm_setcsr(unsigned int csr) { s_csr = csr; }

void PortWebExit(int status)
{
    fflush(stdout);
    fflush(stderr);
    emscripten_force_exit(status);
    for (;;) {
    }
}

// ---- the time-stamp counter (RenderWare's timer hooks): nanoseconds ----
unsigned long long __rdtsc(void)
{
    timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (unsigned long long)ts.tv_sec * 1000000000ull + (unsigned long long)ts.tv_nsec;
}

}  // extern "C"
