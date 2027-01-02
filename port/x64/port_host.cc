// The 64-bit build's own parts of the port that talk to the system: ordinary 64-bit code (port/x64/build.py).
#include <windows.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>

// A function of the game that nothing provides (port/x64/link64.py generates the callers).
extern "C" void Port64Missing(const char *name)
{
    fprintf(stderr, "deburn3: TRAP: %s is not in the 64-bit build\n", name);
    fflush(stderr);
    abort();
}

// The EA library's critical section (28 bytes) holds the address of one of Windows. what: 0 initialise, 1 enter, 2 leave.
extern "C" void Port64Section(void *cs, int what)
{
    volatile LONG *slot = (volatile LONG *)cs;
    if (!what)
        *slot = 0;
    if (!*slot) {
        CRITICAL_SECTION *c = (CRITICAL_SECTION *)calloc(1, sizeof *c);
        InitializeCriticalSection(c);
        if (InterlockedCompareExchange(slot, (LONG)(size_t)c, 0)) {
            DeleteCriticalSection(c);
            free(c);
        }
    }
    CRITICAL_SECTION *c = (CRITICAL_SECTION *)(size_t)(unsigned)*slot;
    if (what == 1)
        EnterCriticalSection(c);
    else if (what == 2)
        LeaveCriticalSection(c);
}

// The save device's file calls: `ov` is a 32-bit OVERLAPPED. what: 0 read, 1 write, 2 / 3 GetOverlappedResult without / with waiting. The
// port opens every file for ordinary calls (port/platform/xapi.cpp drops FILE_FLAG_OVERLAPPED), so a call is complete when it returns.
extern "C" BOOL WINAPI PortReadFile(HANDLE h, LPVOID buf, DWORD n, LPDWORD read, LPOVERLAPPED ov);     // port/platform/disc.cpp
struct Overlapped32 {
    DWORD error, done, offset, offsetHigh, event;
};
extern "C" int Port64FileIo(int what, void *h, void *buf, unsigned long n, unsigned long *done, void *ov)
{
    Overlapped32 *o = (Overlapped32 *)ov;
    if (what >= 2) {
        *done = o->done;
        SetLastError(o->error);
        return o->error == ERROR_SUCCESS;
    }
    OVERLAPPED w = {};
    w.Offset = o->offset;
    w.OffsetHigh = o->offsetHigh;
    BOOL ok = what ? WriteFile(h, buf, n, done, &w) : PortReadFile(h, buf, n, done, &w);
    o->error = ok ? ERROR_SUCCESS : GetLastError();
    o->done = *done;
    return ok;
}

#ifndef PORT_LINUX          // (Linux: port/linux/start.c and crash.c)
// ---- crash report: the call stack by the exe's unwind tables, as addresses to look up in its map ----
static void PrintStack(CONTEXT c)
{
    fprintf(stderr, "deburn3:   call stack:");
    for (int i = 0; i < 40 && (c.Rip || !i); i++) {       // (a call of a null pointer: the caller is on the stack)
        fprintf(stderr, " %llX", c.Rip);
        DWORD64 base = 0, frame = 0;
        void *data = 0;
        RUNTIME_FUNCTION *f = RtlLookupFunctionEntry(c.Rip, &base, 0);
        MEMORY_BASIC_INFORMATION mbi;
        if (!VirtualQuery((void *)c.Rsp, &mbi, sizeof mbi) || mbi.State != MEM_COMMIT)
            break;
        if (f) {
            RtlVirtualUnwind(0, base, c.Rip, f, &c, &data, &frame, 0);
        } else {                                // a leaf function, or a jump to nowhere
            c.Rip = *(DWORD64 *)c.Rsp;
            c.Rsp += 8;
        }
    }
    fprintf(stderr, "\n");
}

void Port64ShowCrash();     // port/platform/crash.cpp's ShowCrash (fixes.py): tells a player where the log is

static LONG WINAPI Filter64(EXCEPTION_POINTERS *ep)
{
    const EXCEPTION_RECORD *r = ep->ExceptionRecord;
    const CONTEXT *c = ep->ContextRecord;
    fprintf(stderr, "deburn3: CRASH: exception 0x%08lX at %p", r->ExceptionCode, r->ExceptionAddress);
    if (r->ExceptionCode == EXCEPTION_ACCESS_VIOLATION)
        fprintf(stderr, ", %s %p", r->ExceptionInformation[0] ? "writing" : "reading", (void *)r->ExceptionInformation[1]);
    fprintf(stderr, "\ndeburn3:   rax=%llX rbx=%llX rcx=%llX rdx=%llX rsi=%llX rdi=%llX r8=%llX r9=%llX rsp=%llX\n", c->Rax, c->Rbx, c->Rcx,
            c->Rdx, c->Rsi, c->Rdi, c->R8, c->R9, c->Rsp);
    PrintStack(*c);
    fflush(stderr);
    Port64ShowCrash();
    ExitProcess(3);
}

static void Here(const char *what)
{
    fprintf(stderr, "deburn3: CRASH: %s\n", what);
    CONTEXT c;
    RtlCaptureContext(&c);
    PrintStack(c);
    fflush(stderr);
    Port64ShowCrash();
    ExitProcess(3);
}
static void OnAbort(int) { Here("abort()"); }
static void OnParameter(const wchar_t *, const wchar_t *, const wchar_t *, unsigned, uintptr_t) { Here("invalid parameter passed to a C runtime function"); }

// The game keeps addresses in 4 bytes: everything the C library hands out has to lie in the low 4 GB (the exe is not randomised, and
// Windows then fills the address space from the bottom).
static void CheckLow()
{
    void *small = malloc(64), *large = malloc(8 << 20), *pages = VirtualAlloc(0, 1 << 20, MEM_RESERVE, PAGE_READWRITE);
    int local;
    if (((size_t)small | (size_t)large | (size_t)pages | (size_t)&local) >> 32) {
        fprintf(stderr, "deburn3: memory above 4 GB: heap %p %p, pages %p, stack %p\n", small, large, pages, (void *)&local);
        const char *no = getenv("B3_NOMESSAGEBOX");
        if (!no || !*no)
            MessageBoxA(NULL, "deburn3 cannot start: Windows gave it memory above 4 GB.\n\nIf \"Force randomization for images (Mandatory ASLR)\" "
                        "is on in Windows Security > App & browser control > Exploit protection, turn it off for deburn3.exe.", "deburn3",
                        MB_OK | MB_ICONERROR);
        exit(1);
    }
    free(small);
    free(large);
    VirtualFree(pages, 0, MEM_RELEASE);
}

static int Install()
{
    SetUnhandledExceptionFilter(Filter64);
    _set_invalid_parameter_handler(OnParameter);
    signal(SIGABRT, OnAbort);
    _set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
    CheckLow();
    return 0;
}
#pragma section(".CRT$XCAB", read)
__declspec(allocate(".CRT$XCAB")) static void (*s_install)() = [] { Install(); };
#pragma comment(linker, "/include:g_port64Install")
extern "C" void (**g_port64Install)() = &s_install;
#endif
