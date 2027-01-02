/* The Linux build: the functions of Microsoft's C library that the game's objects call (w32.h). `long` has 4 bytes here, wchar_t 2, and a
 * `...` list is a row of 8-byte places. */
#include "w32.h"

#include <ctype.h>
#include <errno.h>
#include <immintrin.h>
#include <limits.h>
#include <math.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

/* ---- memory and strings: here in full, a call of Linux' own would save ten registers each time ---- */
W void *w32_memcpy(void *to, const void *from, size_t n)
{
    char *d = to;
    const char *s = from;
    if (n >= 16) {
        if (n >= 1024) {
            void *dd = d;
            __asm__ volatile("rep movsb" : "+D"(dd), "+S"(s), "+c"(n) : : "memory");
            return to;
        }
        __m128i last = _mm_loadu_si128((const __m128i *)(s + n - 16));
        char *end = d + n - 16;
        for (; d < end; d += 16, s += 16)
            _mm_storeu_si128((__m128i *)d, _mm_loadu_si128((const __m128i *)s));
        _mm_storeu_si128((__m128i *)end, last);
        return to;
    }
    if (n >= 8) {
        uint64_t a, b;
        __builtin_memcpy(&a, s, 8);
        __builtin_memcpy(&b, s + n - 8, 8);
        __builtin_memcpy(d, &a, 8);
        __builtin_memcpy(d + n - 8, &b, 8);
    } else if (n >= 4) {
        uint32_t a, b;
        __builtin_memcpy(&a, s, 4);
        __builtin_memcpy(&b, s + n - 4, 4);
        __builtin_memcpy(d, &a, 4);
        __builtin_memcpy(d + n - 4, &b, 4);
    } else if (n) {
        char a = s[0], b = s[n / 2], c = s[n - 1];
        d[0] = a;
        d[n / 2] = b;
        d[n - 1] = c;
    }
    return to;
}
W void *w32_memmove(void *to, const void *from, size_t n)
{
    char *d = to;
    const char *s = from;
    if ((size_t)(d - s) >= n)           /* in front of it, or apart (the loop above goes forward; its last 16 bytes are read first) */
        return (size_t)(s - d) >= 16 || n < 16 ? w32_memcpy(to, from, n) : memmove(to, from, n);
    while (n >= 16) {
        n -= 16;
        _mm_storeu_si128((__m128i *)(d + n), _mm_loadu_si128((const __m128i *)(s + n)));
    }
    while (n--) {
        d[n] = s[n];
        __asm__ volatile("" : : : "memory");
    }
    return to;
}
W void *w32_memset(void *to, int c, size_t n)
{
    char *d = to;
    if (n >= 16) {
        if (n >= 1024) {
            void *dd = d;
            __asm__ volatile("rep stosb" : "+D"(dd), "+c"(n) : "a"(c) : "memory");
            return to;
        }
        __m128i v = _mm_set1_epi8((char)c);
        char *end = d + n - 16;
        for (; d < end; d += 16)
            _mm_storeu_si128((__m128i *)d, v);
        _mm_storeu_si128((__m128i *)end, v);
        return to;
    }
    for (size_t i = 0; i < n; i++)
        ((volatile char *)d)[i] = (char)c;
    return to;
}
W int w32_memcmp(const void *a, const void *b, size_t n)
{
    const unsigned char *p = a, *q = b;
    for (; n >= 8; p += 8, q += 8, n -= 8) {
        uint64_t x, y;
        __builtin_memcpy(&x, p, 8);
        __builtin_memcpy(&y, q, 8);
        if (x != y) {
            int i = __builtin_ctzll(x ^ y) / 8;
            return p[i] < q[i] ? -1 : 1;
        }
    }
    for (; n; p++, q++, n--)
        if (*p != *q)
            return *p < *q ? -1 : 1;
    return 0;
}
W void *w32_memchr(const void *s, int c, size_t n) { return memchr(s, c, n); }
W size_t w32_strlen(const char *s)
{
    const char *p = s;
    while (*p) {
        p++;
        __asm__ volatile("" : : "r"(p));        /* or the compiler makes a call of strlen of it */
    }
    return (size_t)(p - s);
}
W int w32_strcmp(const char *a, const char *b)
{
    for (; *a && *a == *b; a++, b++)
        ;
    return *(const unsigned char *)a < *(const unsigned char *)b ? -1 : *(const unsigned char *)a > *(const unsigned char *)b;
}
W int w32_strncmp(const char *a, const char *b, size_t n)
{
    int r = strncmp(a, b, n);
    return r < 0 ? -1 : r > 0;
}
static int lower(int c) { return c >= 'A' && c <= 'Z' ? c + 32 : c; }
W int w32__strnicmp(const char *a, const char *b, size_t n)
{
    for (; n; a++, b++, n--) {
        int x = lower((unsigned char)*a), y = lower((unsigned char)*b);
        if (x != y || !x)
            return x - y;
    }
    return 0;
}
W int w32__stricmp(const char *a, const char *b) { return w32__strnicmp(a, b, (size_t)-1); }
W char *w32_strcpy(char *d, const char *s) { return strcpy(d, s); }
W char *w32_strncpy(char *d, const char *s, size_t n) { return strncpy(d, s, n); }
W char *w32_strcat(char *d, const char *s) { return strcat(d, s); }
W char *w32_strncat(char *d, const char *s, size_t n) { return strncat(d, s, n); }
W char *w32_strchr(const char *s, int c) { return strchr(s, c); }
W char *w32_strrchr(const char *s, int c) { return strrchr(s, c); }
W char *w32_strstr(const char *s, const char *t) { return strstr(s, t); }
W char *w32_strtok(char *s, const char *by)
{
    static __thread char *at;
    return strtok_r(s, by, &at);
}
static size_t wide_len(const WCH *s)
{
    size_t n = 0;
    while (s[n])
        n++;
    return n;
}
W size_t w32_wcslen(const WCH *s) { return wide_len(s); }
W int w32_lstrlenW(const WCH *s) { return s ? (int)wide_len(s) : 0; }
W int w32_isalpha(int c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }
W int w32_isspace(int c) { return c == ' ' || (c >= 9 && c <= 13); }
W int w32_tolower(int c) { return lower(c); }
W int w32_toupper(int c) { return c >= 'a' && c <= 'z' ? c - 32 : c; }

/* ---- numbers ---- */
W int32_t w32_strtol(const char *s, char **end, int base)
{
    long v = strtol(s, end, base);
    return v > INT32_MAX ? INT32_MAX : v < INT32_MIN ? INT32_MIN : (int32_t)v;
}
W uint32_t w32_strtoul(const char *s, char **end, int base)
{
    const char *p = s;
    while (w32_isspace(*p))
        p++;
    unsigned long v = strtoul(s, end, base);
    return *p == '-' ? (uint32_t)v : v > UINT32_MAX ? UINT32_MAX : (uint32_t)v;
}
W int w32_atoi(const char *s) { return w32_strtol(s, NULL, 10); }
W double w32_atof(const char *s) { return strtod(s, NULL); }
W int w32_rand(void)
{
    static __thread uint32_t seed = 1;
    seed = seed * 214013 + 2531011;
    return seed >> 16 & 0x7FFF;
}

/* The same steps as Microsoft's, as the order of equal elements shows in the game. */
typedef W int (*Compare)(void *ctx, const void *a, const void *b);
static void swap(char *a, char *b, size_t n)
{
    if (a != b)
        while (n--) {
            char t = *a;
            *a++ = *b;
            *b++ = t;
        }
}
W void w32_qsort_s(void *base, size_t count, size_t width, Compare cmp, void *ctx)
{
    char *lows[64], *highs[64];
    int depth = 0;
    if (count < 2)
        return;
    char *lo = base, *hi = lo + width * (count - 1);
    for (;;) {
        if ((size_t)(hi - lo) / width + 1 <= 8) {
            for (char *end = hi; end > lo; end -= width) {
                char *max = lo;
                for (char *p = lo + width; p <= end; p += width)
                    if (cmp(ctx, p, max) > 0)
                        max = p;
                swap(max, end, width);
            }
        } else {
            char *mid = lo + ((size_t)(hi - lo) / width + 1) / 2 * width;
            if (cmp(ctx, lo, mid) > 0)
                swap(lo, mid, width);
            if (cmp(ctx, lo, hi) > 0)
                swap(lo, hi, width);
            if (cmp(ctx, mid, hi) > 0)
                swap(mid, hi, width);
            char *l = lo, *h = hi;
            for (;;) {
                if (mid > l)
                    do
                        l += width;
                    while (l < mid && cmp(ctx, l, mid) <= 0);
                if (mid <= l)
                    do
                        l += width;
                    while (l <= hi && cmp(ctx, l, mid) <= 0);
                do
                    h -= width;
                while (h > mid && cmp(ctx, h, mid) > 0);
                if (h < l)
                    break;
                swap(l, h, width);
                if (mid == h)
                    mid = l;
            }
            h += width;
            if (mid < h)
                do
                    h -= width;
                while (h > mid && !cmp(ctx, h, mid));
            if (mid >= h)
                do
                    h -= width;
                while (h > lo && !cmp(ctx, h, mid));
            if (h - lo >= hi - l) {
                if (lo < h) {
                    lows[depth] = lo;
                    highs[depth++] = h;
                }
                if (l < hi) {
                    lo = l;
                    continue;
                }
            } else {
                if (l < hi) {
                    lows[depth] = l;
                    highs[depth++] = hi;
                }
                if (lo < h) {
                    hi = h;
                    continue;
                }
            }
        }
        if (!depth--)
            return;
        lo = lows[depth];
        hi = highs[depth];
    }
}

/* ---- mathematics (the float forms: port/x64/math64.cc) ---- */
#define MATH1(f) W double w32_##f(double x) { return f(x); }
#define MATH2(f) W double w32_##f(double x, double y) { return f(x, y); }
MATH1(sin) MATH1(cos) MATH1(tan) MATH1(asin) MATH1(acos) MATH1(atan) MATH1(exp) MATH1(exp2) MATH1(log) MATH1(log2) MATH1(log10)
MATH2(atan2) MATH2(pow) MATH2(fmod)
W double w32_sqrt(double x) { return _mm_cvtsd_f64(_mm_sqrt_sd(_mm_set_sd(x), _mm_set_sd(x))); }
W float w32_sqrtf(float x) { return _mm_cvtss_f32(_mm_sqrt_ss(_mm_set_ss(x))); }
W float w32_fmodf(float x, float y) { return fmodf(x, y); }
W float w32_tanhf(float x) { return tanhf(x); }
W int32_t w32_lrint(double x) { return _mm_cvtsd_si32(_mm_set_sd(x)); }
W int32_t w32_lrintf(float x) { return _mm_cvtss_si32(_mm_set_ss(x)); }

/* only "small numbers are 0" does something in a 64-bit program */
W unsigned w32__controlfp(unsigned value, unsigned mask)
{
    unsigned m = __builtin_ia32_stmxcsr();
    if (mask & 0x03000000)
        __builtin_ia32_ldmxcsr(m = (m & ~0x8040u) | ((value & 0x03000000) == 0x01000000 ? 0x8040u : 0));
    return 0x0008001F | ((m & 0x8040) ? 0x01000000 : 0);
}

/* ---- printf ---- */
typedef struct {
    char *c;            /* the text, or: */
    WCH *w;
    size_t room, n;     /* characters that fit; characters there would be */
} Out;
static void out(Out *o, unsigned c)
{
    if (o->n < o->room) {
        if (o->w)
            o->w[o->n] = (WCH)c;
        else
            o->c[o->n] = (char)c;
    }
    o->n++;
}
static void fill(Out *o, int c, int n)
{
    while (n-- > 0)
        out(o, (unsigned)c);
}

static void format(Out *o, const void *text, int wide, const uint64_t *ap)
{
#define CH(i) (wide ? (unsigned)((const WCH *)text)[i] : (unsigned)((const unsigned char *)text)[i])
    for (size_t i = 0; CH(i); i++) {
        if (CH(i) != '%') {
            out(o, CH(i));
            continue;
        }
        if (CH(++i) == '%') {
            out(o, '%');
            continue;
        }
        int left = 0, plus = 0, space = 0, alt = 0, zero = 0, width = 0, prec = -1, size = 4, longer = 0;
        for (;; i++) {
            unsigned c = CH(i);
            if (c == '-') left = 1;
            else if (c == '+') plus = 1;
            else if (c == ' ') space = 1;
            else if (c == '#') alt = 1;
            else if (c == '0') zero = 1;
            else break;
        }
        if (CH(i) == '*') {
            width = (int)*ap++;
            if (width < 0) {
                left = 1;
                width = -width;
            }
            i++;
        } else {
            for (; CH(i) >= '0' && CH(i) <= '9'; i++)
                width = width * 10 + (int)CH(i) - '0';
        }
        if (CH(i) == '.') {
            prec = 0;
            if (CH(++i) == '*') {
                prec = (int)*ap++;
                i++;
            } else {
                for (; CH(i) >= '0' && CH(i) <= '9'; i++)
                    prec = prec * 10 + (int)CH(i) - '0';
            }
        }
        for (;; i++) {
            unsigned c = CH(i);
            if (c == 'h') size = size == 2 ? 1 : 2, longer = -1;
            else if (c == 'l') size = longer == 1 ? 8 : 4, longer = 1;
            else if (c == 'w') longer = 1;
            else if (c == 'z' || c == 'j' || c == 't') size = 8;
            else if (c == 'L') ;
            else if (c == 'I' && CH(i + 1) == '6' && CH(i + 2) == '4') size = 8, i += 2;
            else if (c == 'I' && CH(i + 1) == '3' && CH(i + 2) == '2') size = 4, i += 2;
            else if (c == 'I') size = 8;
            else break;
        }
        unsigned c = CH(i);
        char num[512];
        const char *body = num, *sign = "";
        int len = 0;
        switch (c) {
        case 0:
            return;
        case 'd': case 'i': case 'u': case 'x': case 'X': case 'o': case 'p': {
            uint64_t v = *ap++;
            int base = c == 'o' ? 8 : c == 'x' || c == 'X' || c == 'p' ? 16 : 10;
            if (c == 'p') {
                size = 8;
                prec = 16;
            }
            if (c == 'd' || c == 'i') {
                int64_t s = size == 8 ? (int64_t)v : size == 4 ? (int32_t)v : size == 2 ? (int16_t)v : (int8_t)v;
                v = s < 0 ? 0 - (uint64_t)s : (uint64_t)s;
                sign = s < 0 ? "-" : plus ? "+" : space ? " " : "";
            } else {
                v = size == 8 ? v : size == 4 ? (uint32_t)v : size == 2 ? (uint16_t)v : (uint8_t)v;
                if (alt && v && base == 16)
                    sign = c == 'X' ? "0X" : "0x";
            }
            char *p = num + sizeof num;
            for (; v; v /= base)
                *--p = (c == 'x' ? "0123456789abcdef" : "0123456789ABCDEF")[v % base];
            len = (int)(num + sizeof num - p);
            if (alt && base == 8 && prec <= len)
                prec = len + 1;
            int digits = prec < 0 ? 1 : prec > 400 ? 400 : prec;
            if (prec < 0 && zero && !left && width - (int)strlen(sign) > digits)
                digits = width - (int)strlen(sign) > 400 ? 400 : width - (int)strlen(sign);
            while (len < digits) {
                *--p = '0';
                len++;
            }
            body = p;
            zero = 0;
            break;
        }
        case 'e': case 'E': case 'f': case 'F': case 'g': case 'G': case 'a': case 'A': {
            double v;
            memcpy(&v, ap++, 8);
            sign = signbit(v) ? "-" : plus ? "+" : space ? " " : "";
            char f[8] = {'%', 0};
            char *q = f + 1;
            if (alt)
                *q++ = '#';
            *q++ = '.';
            *q++ = '*';
            *q++ = (char)c;
            *q = 0;
            len = snprintf(num, sizeof num, f, prec < 0 ? (c == 'a' || c == 'A' ? 13 : 6) : prec > 100 ? 100 : prec, fabs(v));
            if (!isfinite(v)) {
                zero = 0;
                if (isnan(v)) {         /* as Microsoft's writes the one that 0 / 0 makes */
                    uint64_t bits;
                    memcpy(&bits, &v, 8);
                    len = snprintf(num, sizeof num, "%s", bits == 0xFFF8000000000000ull ? "nan(ind)" : bits >> 51 & 1 ? "nan" : "nan(snan)");
                }
            }
            break;
        }
        case 'c': case 'C': {
            unsigned v = (unsigned)*ap++;
            int w = longer > 0 || (longer == 0 && (c == 'C') != wide);
            if (!left)
                fill(o, zero ? '0' : ' ', width - 1);
            out(o, w ? (WCH)v : (unsigned char)v);
            if (left)
                fill(o, ' ', width - 1);
            continue;
        }
        case 's': case 'S': {
            const void *s = (const void *)(uintptr_t)*ap++;
            int w = longer > 0 || (longer == 0 && (c == 'S') != wide);
            if (!s) {
                s = "(null)";
                w = 0;
            }
            while ((prec < 0 || len < prec) && (w ? ((const WCH *)s)[len] : ((const unsigned char *)s)[len]))
                len++;
            if (!left)
                fill(o, zero ? '0' : ' ', width - len);
            for (int k = 0; k < len; k++)
                out(o, w ? ((const WCH *)s)[k] : ((const unsigned char *)s)[k]);
            if (left)
                fill(o, ' ', width - len);
            continue;
        }
        case 'n':
            *(int *)(uintptr_t)*ap++ = (int)o->n;
            continue;
        default:
            out(o, c);
            continue;
        }
        int pad = width - len - (int)strlen(sign);
        if (!left && !zero)
            fill(o, ' ', pad);
        for (; *sign; sign++)
            out(o, (unsigned char)*sign);
        if (!left && zero)
            fill(o, '0', pad);
        for (int k = 0; k < len; k++)
            out(o, (unsigned char)body[k]);
        if (left)
            fill(o, ' ', pad);
    }
#undef CH
}

/* options: 1 = _snprintf (no end mark when it does not fit, -1), 2 = snprintf (the whole length) */
static int finish(Out *o, uint64_t options, size_t count)
{
    size_t n = o->n, end;
    if (!o->c && !o->w)
        return (int)n;
    if (options & 1) {
        if (n < count)
            end = n;
        else
            return n == count ? (int)n : -1;
    } else if (!count) {
        return options & 2 ? (int)n : -1;
    } else {
        end = n < count ? n : count - 1;
    }
    if (o->w)
        o->w[end] = 0;
    else
        o->c[end] = 0;
    return n < count || (options & 3) ? (int)n : -2;
}
W int w32___stdio_common_vsprintf(uint64_t options, char *buf, size_t count, const char *f, void *locale, const uint64_t *ap)
{
    (void)locale;
    Out o = {buf, NULL, buf ? count : 0, 0};
    format(&o, f, 0, ap);
    return finish(&o, options, count);
}
W int w32___stdio_common_vswprintf(uint64_t options, WCH *buf, size_t count, const WCH *f, void *locale, const uint64_t *ap)
{
    (void)locale;
    Out o = {NULL, buf, buf ? count : 0, 0};
    format(&o, f, 1, ap);
    return finish(&o, options, count);
}

/* ---- scanf ---- */
W int w32___stdio_common_vsscanf(uint64_t options, const char *s, size_t count, const char *f, void *locale, const uint64_t *ap)
{
    (void)options; (void)count; (void)locale;
    const char *begin = s;
    int done = 0;
    for (; *f; f++) {
        if (w32_isspace((unsigned char)*f)) {
            while (w32_isspace((unsigned char)*s))
                s++;
            continue;
        }
        if (*f != '%' || f[1] == '%') {
            f += *f == '%';
            if (*s != *f)
                return *s || done ? done : -1;
            s++;
            continue;
        }
        f++;
        int skip = *f == '*', width = 0, size = 4;
        f += skip;
        for (; *f >= '0' && *f <= '9'; f++)
            width = width * 10 + *f - '0';
        int asked = 0;
        for (;; f++) {
            if (*f == 'h') size = size == 2 ? 1 : 2;
            else if (*f == 'l') size = asked++ ? 8 : 4;
            else if (*f == 'z' || *f == 'j' || *f == 't') size = 8;
            else if (*f == 'L') asked = 1;
            else if (*f == 'I' && f[1] == '6' && f[2] == '4') size = 8, f += 2;
            else break;
        }
        void *to = skip || *f == 0 ? NULL : (void *)(uintptr_t)*ap;
        if (*f == 'n') {
            if (!skip) {
                *(int *)to = (int)(s - begin);
                ap++;
            }
            continue;
        }
        if (*f != 'c' && *f != '[')
            while (w32_isspace((unsigned char)*s))
                s++;
        if (!*s)
            return done ? done : -1;
        char part[256], *end = part;
        size_t n = 0, most = width && width < 255 ? (size_t)width : 255;
        switch (*f) {
        case 'd': case 'i': case 'u': case 'x': case 'X': case 'o': case 'p': {
            while (n < most && s[n] && !w32_isspace((unsigned char)s[n]))
                n++;
            memcpy(part, s, n);
            part[n] = 0;
            uint64_t v = strtoull(part, &end, *f == 'i' ? 0 : *f == 'o' ? 8 : *f == 'd' || *f == 'u' ? 10 : 16);
            if (end == part)
                return done;
            if (to) {
                if (size == 8 || *f == 'p') *(uint64_t *)to = v;
                else if (size == 4) *(uint32_t *)to = (uint32_t)v;
                else if (size == 2) *(uint16_t *)to = (uint16_t)v;
                else *(uint8_t *)to = (uint8_t)v;
            }
            s += end - part;
            break;
        }
        case 'e': case 'E': case 'f': case 'g': case 'G': case 'a': {
            while (n < most && s[n] && !w32_isspace((unsigned char)s[n]))
                n++;
            memcpy(part, s, n);
            part[n] = 0;
            double v = strtod(part, &end);
            if (end == part)
                return done;
            if (to) {
                if (asked) *(double *)to = v;
                else *(float *)to = strtof(part, NULL);
            }
            s += end - part;
            break;
        }
        case 'c':
            for (most = width ? (size_t)width : 1; n < most && *s; n++, s++)
                if (to)
                    ((char *)to)[n] = *s;
            if (n < most)
                return done;
            break;
        case 's':
            for (most = width ? (size_t)width : SIZE_MAX; n < most && *s && !w32_isspace((unsigned char)*s); n++, s++)
                if (to)
                    ((char *)to)[n] = *s;
            if (to)
                ((char *)to)[n] = 0;
            break;
        case '[': {
            char set[256] = {0};
            f++;
            int not = *f == '^';
            f += not;
            for (int first = 1; *f && (*f != ']' || first); f++, first = 0) {
                if (f[1] == '-' && f[2] && f[2] != ']') {
                    for (int c = (unsigned char)*f; c <= (unsigned char)f[2]; c++)
                        set[c] = 1;
                    f += 2;
                } else {
                    set[(unsigned char)*f] = 1;
                }
            }
            for (most = width ? (size_t)width : SIZE_MAX; n < most && *s && set[(unsigned char)*s] != not; n++, s++)
                if (to)
                    ((char *)to)[n] = *s;
            if (!n)
                return done;
            if (to)
                ((char *)to)[n] = 0;
            break;
        }
        default:
            return done;
        }
        if (to) {
            done++;
            ap++;
        }
    }
    return done;
}

/* ---- files: a FILE of the game is a box in the low heap around one of Linux ---- */
typedef struct {
    FILE *f;
    int text;
} File;
W File *w32___acrt_iob_func(unsigned i)
{
    static File std[3];
    std[i].f = i == 0 ? stdin : i == 1 ? stdout : stderr;
    return &std[i];
}
W File *w32_fopen(const char *name, const char *mode)
{
    char path[PATH_MAX], m[8];
    int n = 0;
    for (const char *p = mode; *p && n < 6; p++)
        if (*p == 'r' || *p == 'w' || *p == 'a' || *p == '+' || *p == 'b')
            m[n++] = *p;
    m[n++] = 'e';           /* not handed on to other programs */
    m[n] = 0;
    FILE *f = fopen(b3_path(name, path, sizeof path), m);
    if (!f) {
        b3_errno();
        return NULL;
    }
    File *b = b3_low_alloc(sizeof *b);
    b->f = f;
    b->text = !strchr(mode, 'b');
    return b;
}
W int w32_fclose(File *b)
{
    int r = fclose(b->f);
    b3_low_free(b);
    return r;
}
W size_t w32_fread(void *buf, size_t size, size_t n, File *b) { return fread(buf, size, n, b->f); }
W size_t w32_fwrite(const void *buf, size_t size, size_t n, File *b) { return fwrite(buf, size, n, b->f); }
W int w32_fseek(File *b, int32_t off, int whence) { return fseek(b->f, off, whence); }
W int32_t w32_ftell(File *b) { return (int32_t)ftell(b->f); }
W int w32_feof(File *b) { return feof(b->f); }
W int w32_ferror(File *b) { return ferror(b->f); }
W int w32_fflush(File *b) { return fflush(b ? b->f : NULL); }
W int w32_fputc(int c, File *b) { return fputc(c, b->f); }
W int w32_fputs(const char *s, File *b) { return fputs(s, b->f) < 0 ? -1 : 0; }
W char *w32_fgets(char *buf, int n, File *b)
{
    char *r = fgets(buf, n, b->f);
    if (r && b->text) {             /* a file that Windows wrote */
        size_t len = strlen(buf);
        if (len > 1 && buf[len - 1] == '\n' && buf[len - 2] == '\r') {
            buf[len - 2] = '\n';
            buf[len - 1] = 0;
        }
    }
    return r;
}
W int w32___stdio_common_vfprintf(uint64_t options, File *b, const char *f, void *locale, const uint64_t *ap)
{
    (void)options; (void)locale;
    char small[1024], *text = small;
    Out o = {small, NULL, sizeof small, 0};
    format(&o, f, 0, ap);
    size_t n = o.n;
    if (n > sizeof small) {
        if (!(text = malloc(n)))
            return -1;
        o = (Out){text, NULL, n, 0};
        format(&o, f, 0, ap);
    }
    size_t w = fwrite(text, 1, n, b->f);
    if (text != small)
        free(text);
    return w == n ? (int)n : -1;
}
W int w32_remove(const char *name)
{
    char path[PATH_MAX];
    return unlink(b3_path(name, path, sizeof path));
}
W int w32_rename(const char *from, const char *to)
{
    char a[PATH_MAX], b[PATH_MAX];
    return rename(b3_path(from, a, sizeof a), b3_path(to, b, sizeof b));
}

/* ---- time ---- */
W int64_t w32__time64(int64_t *t)
{
    int64_t now = time(NULL);
    if (t)
        *t = now;
    return now;
}
W int32_t w32_clock(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    static int64_t start;
    int64_t ms = t.tv_sec * 1000ll + t.tv_nsec / 1000000;
    if (!start)
        start = ms;
    return (int32_t)(ms - start);
}
static int *tm_of(struct tm *t)     /* Microsoft's has the first nine members */
{
    static __thread int *low;
    if (!low)
        low = b3_low_alloc(9 * sizeof(int));
    int v[9] = {t->tm_sec, t->tm_min, t->tm_hour, t->tm_mday, t->tm_mon, t->tm_year, t->tm_wday, t->tm_yday, t->tm_isdst};
    return memcpy(low, v, sizeof v);
}
W int *w32__gmtime64(const int64_t *at)
{
    time_t t = *at;
    struct tm r;
    return gmtime_r(&t, &r) ? tm_of(&r) : NULL;
}
W int *w32__localtime64(const int64_t *at)
{
    time_t t = *at;
    struct tm r;
    return localtime_r(&t, &r) ? tm_of(&r) : NULL;
}

/* ---- the environment: copies in low memory, each kept as long as the variable has that value ---- */
W char *w32_getenv(const char *name)
{
    static int lock;
    static struct Var { struct Var *next; char *name, *value; } *vars;
    const char *v = getenv(name);
    if (!v)
        return NULL;
    b3_lock(&lock);
    struct Var *e = vars;
    while (e && strcmp(e->name, name))
        e = e->next;
    if (!e) {
        e = calloc(1, sizeof *e);
        e->name = strdup(name);
        e->next = vars;
        vars = e;
    }
    if (!e->value || strcmp(e->value, v))
        e->value = b3_low_text(v);
    b3_unlock(&lock);
    return e->value;
}

/* ---- function-local statics: Microsoft's scheme (`epoch` of a thread against a static's own) ---- */
__thread int w32__Init_thread_epoch = INT_MIN;
static int s_epoch = INT_MIN;
static pthread_mutex_t s_initLock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t s_initDone = PTHREAD_COND_INITIALIZER;
W void w32__Init_thread_header(int *state)
{
    pthread_mutex_lock(&s_initLock);
    while (*state == -1)
        pthread_cond_wait(&s_initDone, &s_initLock);
    if (*state == 0)
        *state = -1;
    else
        w32__Init_thread_epoch = s_epoch;
    pthread_mutex_unlock(&s_initLock);
}
W void w32__Init_thread_footer(int *state)
{
    pthread_mutex_lock(&s_initLock);
    *state = ++s_epoch;
    w32__Init_thread_epoch = s_epoch;
    pthread_mutex_unlock(&s_initLock);
    pthread_cond_broadcast(&s_initDone);
}

/* ---- what Microsoft's C++ library calls when something is wrong ---- */
W void w32__invoke_watson(const WCH *a, const WCH *b, const WCH *c, unsigned line, uintptr_t d)
{
    (void)a; (void)b; (void)c; (void)line; (void)d;
    b3_crash_here("invalid parameter passed to a C runtime function");
}
W void w32_std_error(int code)
{
    (void)code;
    b3_crash_here("a C++ library error");
}
W void w32_std_length(const char *what) { b3_crash_here(what); }
W void w32_abort(void) { b3_crash_here("abort()"); }
void *w32_std_raise_handler;
