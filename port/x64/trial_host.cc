// The system's side of the 64-bit trial: an ordinary program of the CPU's width, not converted. B3_BASE is where the 4 GB begin that
// hold all that the game points to (port/x64/ir32.py); the game runs on a stack inside them.
#include <windows.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "trial_host.h"

static FILE *s_log;
static char *s_arena;
static int s_argc;
static char **s_argv;

static char *Reserve(unsigned address, unsigned size)
{
    char *want = (char *)((ULONG_PTR)B3_BASE + address);
    char *p = (char *)VirtualAlloc(want, size, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    if (p != want) {
        printf("no memory at %p\n", want);
        exit(2);
    }
    return p;
}

// The game's data at its own addresses behind B3_BASE, as port/platform/xbedata.cpp places it. Pointers to code in it are not redirected.
#if !B3_BASE
#pragma bss_seg(".xbox")
static char s_xbox[0x780000];
#pragma bss_seg()
#endif
static void LoadImage()
{
    const unsigned lo = 0x2CC000, hi = 0x76C000;
#if B3_BASE
    Reserve(lo & ~0xFFFFu, hi - (lo & ~0xFFFFu));
#else
    // Windows puts things of its own there: the exe is based at 0x10000 and this section, its first large one, keeps the range free
    if ((ULONG_PTR)s_xbox > lo || (ULONG_PTR)s_xbox + sizeof s_xbox < hi) {
        printf("the .xbox section at %p does not cover the data range\n", s_xbox);
        exit(2);
    }
#endif
    FILE *f = fopen(getenv("B3_XBE"), "rb");
    if (!f) {
        printf("no default.xbe\n");
        exit(2);
    }
    fseek(f, 0, SEEK_END);
    unsigned n = ftell(f);
    unsigned char *d = (unsigned char *)malloc(n);
    fseek(f, 0, SEEK_SET);
    if (fread(d, 1, n, f) != n || memcmp(d, "XBEH", 4)) {
        printf("default.xbe is not an XBE\n");
        exit(2);
    }
    fclose(f);
    const unsigned *head = (const unsigned *)(d + 0x100);
    const unsigned *section = (const unsigned *)(d + (head[0x20 / 4] - head[1]));
    for (unsigned i = 0; i < head[0x1C / 4]; i++, section += 14) {
        unsigned va = section[1], raw = section[3], size = section[4];
        unsigned a = va > lo ? va : lo, b = va + size < hi ? va + size : hi;
        if (a < b && raw + size <= n)
            memcpy((char *)((ULONG_PTR)B3_BASE + a), d + raw + (a - va), b - a);
    }
    free(d);
}

extern "C" {
char *HostArena() { return s_arena; }
int HostNumArgs() { return s_argc; }
const char *HostArg(int i) { return s_argv[i]; }
void HostText(const char *text) { fputs(text, s_log); }

void HostLog(const char *format, ...)
{
    va_list a;
    va_start(a, format);
    vfprintf(s_log, format, a);
    va_end(a);
}

int HostLoad(const char *path, char *to)
{
    FILE *f = fopen(path, "rb");
    if (!f) {
        printf("no file %s\n", path);
        exit(2);
    }
    int size = (int)fread(to, 1, 0x400000, f);
    fclose(f);
    return size;
}
}

#ifdef _M_X64
// Calls f with the stack [bottom, top); the thread's own limits in the TEB follow, for the stack probes of large frames.
extern "C" __attribute__((naked)) void OnStack(void (*f)(), char *top, char *bottom)
{
    __asm__("pushq %rbx\n"
            "pushq %gs:8\n"
            "pushq %gs:16\n"
            "movq %rsp, %rbx\n"
            "movq %rdx, %gs:8\n"
            "movq %r8, %gs:16\n"
            "movq %rdx, %rsp\n"
            "subq $32, %rsp\n"
            "callq *%rcx\n"
            "movq %rbx, %rsp\n"
            "popq %gs:16\n"
            "popq %gs:8\n"
            "popq %rbx\n"
            "retq\n");
}
#endif

int main(int argc, char **argv)
{
    if (argc < 4)
        return 2;
    LoadImage();
    s_arena = Reserve(0x30000000, 0x4000000);
    s_log = fopen(argv[1], "w");
    // the arguments are strings the game's side reads: they have to lie in its 4 GB
    char *text = Reserve(0x2F000000, 0x10000);
    s_argc = argc;
    s_argv = (char **)malloc(sizeof(char *) * argc);
    for (int i = 0; i < argc; i++) {
        s_argv[i] = text;
        text += sprintf(text, "%s", argv[i]) + 1;
    }
#ifdef _M_X64
    char *stack = Reserve(0x38000000, 0x200000);
    OnStack(Trial, stack + 0x200000, stack);
#else
    Trial();
#endif
    fclose(s_log);
    int local;
    printf("pointers of %d bytes, code at %p, game memory at %p, main's stack at %p", (int)sizeof(void *), (void *)Trial, s_arena, &local);
    return 0;
}
