// PC port: RenderWare src/plcore/rwstring.c -- the engine's string function table (C runtime plus a few of
// RenderWare's own: case-insensitive compare, upper / lower case, strchr / strrchr).
#include "../rwport.h"

#include <stdarg.h>
#include <stdio.h>

extern RwInt32 stringModuleInstances;   // RW 0x0041AD24 (the module keeps no globals offset)

// RW 0x001E3980 / 0x001E3990: the string module's engine plugin open / close (no globals of its own)
void *_rwStringModuleOpen(void *instance, RwInt32, RwInt32)
{
    stringModuleInstances++;
    return instance;
}
void *_rwStringModuleClose(void *instance, RwInt32, RwInt32)
{
    stringModuleInstances--;
    return instance;
}

// RW 0x001E39A0: ASCII-only case-insensitive compare (0 when either string is NULL)
static int RwStricmp(const char *a, const char *b)
{
    if (!a || !b)
        return 0;
    char ca, cb;
    do {
        ca = *a++;
        cb = *b++;
        if (ca >= 'A' && ca <= 'Z')
            ca += 'a' - 'A';
        if (cb >= 'A' && cb <= 'Z')
            cb += 'a' - 'A';
        if (ca != cb)
            return (int)ca - (int)cb;
    } while (ca && cb);
    return 0;
}

// RW 0x001E39F0
static char *RwStrUpr(char *s)
{
    if (s)
        for (char *p = s; *p; p++)
            if (*p >= 'a' && *p <= 'z')
                *p -= 'a' - 'A';
    return s;
}

// RW 0x001E3A20
static char *RwStrLwr(char *s)
{
    if (s)
        for (char *p = s; *p; p++)
            if (*p >= 'A' && *p <= 'Z')
                *p += 'a' - 'A';
    return s;
}

// RW 0x001E3A50
static char *RwStrchr(const char *s, int c)
{
    char ch;
    do {
        ch = *s;
        if (ch == (char)c)
            return (char *)s;
        s++;
    } while (ch);
    return 0;
}

// RW 0x001E3A70
static char *RwStrrchr(const char *s, int c)
{
    const char *last = 0;
    char ch;
    do {
        ch = *s;
        if (ch == (char)c)
            last = s;
        s++;
    } while (ch);
    return (char *)last;
}

static int RwVsprintf(char *buf, const char *fmt, char *args) { return vsprintf(buf, fmt, (va_list)args); }
static char *RwStrcpy(char *d, const char *s) { return strcpy(d, s); }
static char *RwStrncpy(char *d, const char *s, size_t n) { return strncpy(d, s, n); }
static char *RwStrcat(char *d, const char *s) { return strcat(d, s); }
static char *RwStrncat(char *d, const char *s, size_t n) { return strncat(d, s, n); }
static char *RwStrstr(const char *s, const char *f) { return (char *)strstr(s, f); }
static int RwStrcmp(const char *a, const char *b) { return strcmp(a, b); }
static int RwStrncmp(const char *a, const char *b, size_t n) { return strncmp(a, b, n); }
static size_t RwStrlen(const char *s) { return strlen(s); }
static char *RwStrtok(char *s, const char *d) { return strtok(s, d); }

// RW 0x001E3A90 _rwStringOpen
RwBool _rwStringOpen()
{
    RwStringFunctions &f = RWSRCGLOBAL(stringFuncs);
    f.vecSprintf = sprintf;
    f.vecVsprintf = RwVsprintf;
    f.vecStrcpy = RwStrcpy;
    f.vecStrncpy = RwStrncpy;
    f.vecStrcat = RwStrcat;
    f.vecStrncat = RwStrncat;
    f.vecStrrchr = RwStrrchr;
    f.vecStrchr = RwStrchr;
    f.vecStrstr = RwStrstr;
    f.vecStrcmp = RwStrcmp;
    f.vecStrncmp = RwStrncmp;
    f.vecStricmp = RwStricmp;
    f.vecStrlen = RwStrlen;
    f.vecStrUpr = RwStrUpr;
    f.vecStrLwr = RwStrLwr;
    f.vecStrtok = RwStrtok;
    f.vecSscanf = sscanf;
    return 1;
}
