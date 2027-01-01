// PC port: a crash report for the port's own runs. On an unhandled exception it prints the exception, the
// faulting address and the code addresses found on the stack, as offsets from the executable's base (look them
// up in the link map: build/port/deburn3.map when linked with /MAP), then exits.
// Also the log file that stderr goes to when deburn3 is started by a double-click (PortOpenLog).
#include <port/gamefolder.h>

#include <windows.h>
#include <shellapi.h>
#include <objbase.h>

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>

#pragma comment(lib, "user32.lib")   // MessageBoxA
#pragma comment(lib, "shell32.lib")  // CommandLineToArgvW, ShellExecuteA
#pragma comment(lib, "ole32.lib")    // CoInitializeEx

static char s_log[1024];  // the log file, "" when stderr is somebody else's (a terminal's redirection, a test's file)
static char s_version[64] = "(own build)";  // version.txt in the game folder, which tools/portpackage.py writes

void PortOpenLog()
{
    HANDLE h = GetStdHandle(STD_ERROR_HANDLE);
    if (h && h != INVALID_HANDLE_VALUE && GetFileType(h) != FILE_TYPE_UNKNOWN)
        return;
    char log[sizeof s_log], old[sizeof s_log];
    const char *dir = PortDataFolder();
    snprintf(log, sizeof log, "%s\\deburn3.log", dir);
    snprintf(old, sizeof old, "%s\\deburn3.previous.log", dir);
    MoveFileExA(log, old, MOVEFILE_REPLACE_EXISTING);
    if (!freopen(log, "w", stderr))
        return;
    setvbuf(stderr, NULL, _IONBF, 0);   // complete also when the process ends without closing its files
    strcpy(s_log, log);
    snprintf(old, sizeof old, "%s\\version.txt", PortGameFolder());
    if (FILE *f = fopen(old, "r")) {
        fscanf(f, "%63s", s_version);
        fclose(f);
    }
    fprintf(stderr, "deburn3: version %s, %d-bit\n", s_version, (int)sizeof(void *) * 8);
    fprintf(stderr, "deburn3: game folder %s\ndeburn3: data folder %s\n", PortGameFolder(), dir);
}

// Starts the game again and ends this run (a changed renderer: port/frontend/pcsettings.cpp). The new one gets the same
// command line and environment but for a renderer given there, which would go before the setting, and a test script,
// which would start it again and again. Returns only when the start failed.
void PortExitRun(int code);   // port/xd3d/device.cpp
bool PortRestartGame()
{
    wchar_t exe[MAX_PATH];
    DWORD len = GetModuleFileNameW(NULL, exe, MAX_PATH);
    if (!len || len >= MAX_PATH)
        return false;
    std::wstring cmd = L"\"" + std::wstring(exe) + L"\"";
    int argc = 0;
    LPWSTR *argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    for (int i = 1; argv && i < argc; i++) {
        if (!wcscmp(argv[i], L"--renderer")) {
            i++;   // and its name
            continue;
        }
        if (wcsncmp(argv[i], L"--renderer=", 11))
            cmd += L" \"" + std::wstring(argv[i]) + L"\"";
    }
    LocalFree(argv);
    SetEnvironmentVariableW(L"B3_GFX", NULL);
    SetEnvironmentVariableW(L"B3_TESTSCRIPT", NULL);
    fprintf(stderr, "deburn3: restarting\n");
    fflush(stderr);
    STARTUPINFOW si = {sizeof si};
    PROCESS_INFORMATION pi = {};
    si.dwFlags = STARTF_USESTDHANDLES;   // none: the new run opens deburn3.log, which this one lets go of
    if (s_log[0]) {
        freopen("NUL", "w", stderr);
    } else {                             // somebody else's stderr: shared
        si.hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE);
        si.hStdError = GetStdHandle(STD_ERROR_HANDLE);
    }
    if (!CreateProcessW(exe, &cmd[0], NULL, NULL, !s_log[0], 0, NULL, NULL, &si, &pi)) {
        DWORD e = GetLastError();
        if (s_log[0] && freopen(s_log, "a", stderr))
            setvbuf(stderr, NULL, _IONBF, 0);
        fprintf(stderr, "deburn3: the restart failed (error %lu)\n", e);
        return false;
    }
    AllowSetForegroundWindow(pi.dwProcessId);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    PortExitRun(0);
    return true;
}

// ---- the crash as a GitHub issue: a page of the browser with the log filled in, which the player reads and sends, or not ----
// Issues are public: the user folder's path, network addresses and the lines about online play stay out. Static buffers: the heap may
// be what broke.
static const char ISSUE_URL[] = "https://github.com/pier-ate/deburn3/issues/new?title=";
// Who is not signed in goes through GitHub's login page, which gets this address encoded once more and forgets it when the result has
// more than some 8,000 characters (7,620 passed, 9,120 did not): the rooms and EncodedSize count those.
enum { LOG_PART = 16384, HEAD_ROOM = 2200, TAIL_ROOM = 4600 };
static char s_raw[LOG_PART + 1], s_clean[2 * LOG_PART], s_url[8192];
static size_t s_urlLen;

static size_t EncodedSize(char c)       // 1: as it is, 3: a space (+, then %2B), 5: %XX, then %25XX
{
    bool plain = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || (c && strchr("-_.~", c));
    return plain ? 1 : c == ' ' ? 3 : 5;
}

static void AddEncoded(const char *s, const char *end)
{
    for (; s < end && *s && s_urlLen + 4 < sizeof s_url; s++) {
        char c = (unsigned char)*s > 126 ? '?' : *s;
        s_urlLen += sprintf(s_url + s_urlLen, EncodedSize(c) == 5 ? "%%%02X" : "%c", c == ' ' ? '+' : (unsigned char)c);
    }
}
static void AddEncoded(const char *s) { AddEncoded(s, s + strlen(s)); }

// s_raw -> s_clean
static void CleanLog()
{
    const char *home = getenv("USERPROFILE");
    size_t homeLen = home ? strlen(home) : 0, n = 0;
    for (char *line = s_raw; *line;) {
        char *end = line + strcspn(line, "\r\n");
        char last = *end;
        *end = 0;
        if (*line && !strstr(line, "online") && !strstr(line, "lobby") && !strstr(line, "juice")) {
            for (const char *p = line; *p && n + 24 < sizeof s_clean;) {
                unsigned a, b, c, d;
                int used = 0;
                if (homeLen > 3 && !_strnicmp(p, home, homeLen)) {
                    n += sprintf(s_clean + n, "(user folder)");
                    p += homeLen;
                } else if (*p >= '0' && *p <= '9' && sscanf(p, "%3u.%3u.%3u.%3u%n", &a, &b, &c, &d, &used) == 4 && used) {
                    n += sprintf(s_clean + n, "(address)");
                    p += used;
                } else {
                    s_clean[n++] = *p == '`' ? '\'' : *p;
                    p++;
                }
            }
            s_clean[n++] = '\n';
        }
        line = last ? end + 1 : end;
    }
    s_clean[n] = 0;
}

static bool ReadLog(bool tail)
{
    HANDLE f = CreateFileA(s_log, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, 0, NULL);
    if (f == INVALID_HANDLE_VALUE)
        return false;
    DWORD size = GetFileSize(f, NULL), got = 0;
    bool cut = tail && size > LOG_PART;
    if (cut)
        SetFilePointer(f, (LONG)(size - LOG_PART), NULL, FILE_BEGIN);
    ReadFile(f, s_raw, LOG_PART, &got, NULL);
    CloseHandle(f);
    s_raw[got] = 0;
    if (cut) {          // from a whole line on: half a path would not be recognised
        char *p = strchr(s_raw, '\n');
        if (p)
            memmove(s_raw, p + 1, strlen(p + 1) + 1);
    } else if (!tail && size > LOG_PART) {
        char *p = strrchr(s_raw, '\n');
        if (p)
            *p = 0;
    }
    CleanLog();
    return true;
}

static void MakeIssue()
{
    s_urlLen = sprintf(s_url, "%s", ISSUE_URL);
    AddEncoded("Crash in deburn3 ");
    AddEncoded(s_version);
    s_urlLen += sprintf(s_url + s_urlLen, "&body=");
    AddEncoded("**What were you doing when it happened?**\n\n\n\n**Version:** ");
    AddEncoded(s_version);
    AddEncoded(sizeof(void *) == 8 ? " (64-bit)\n\n```\n" : " (32-bit)\n\n```\n");
    size_t room = 0, whole = 0;
    if (ReadLog(false)) {
        const char *p = s_clean, *end = s_clean;
        for (; *p && room < HEAD_ROOM; p++) {
            room += EncodedSize(*p);
            if (*p == '\n')
                end = p + 1;
        }
        for (const char *q = s_clean; *q; q++)
            whole += EncodedSize(*q);
        if (whole > HEAD_ROOM + TAIL_ROOM)
            AddEncoded(s_clean, end);
    }
    if (ReadLog(true)) {
        const char *p = s_clean + strlen(s_clean), *from = p;
        size_t most = whole > HEAD_ROOM + TAIL_ROOM ? TAIL_ROOM : HEAD_ROOM + TAIL_ROOM;
        for (room = 0; p > s_clean && room < most; p--) {
            room += EncodedSize(p[-1]);
            if (p == s_clean + 1 || p[-2] == '\n')
                from = p - 1;
        }
        if (whole > HEAD_ROOM + TAIL_ROOM)
            AddEncoded("...\n");
        AddEncoded(from);
    }
    AddEncoded("```\n");
}

static DWORD WINAPI CrashBox(void *)
{
    static char text[sizeof s_log + 512];
    snprintf(text, sizeof text, "deburn3 has stopped because of an error.\n\nThe details are in\n%s\n\n"
             "Do you want to report it on GitHub? Your browser opens a new issue with the details filled in. You can read and change it "
             "there; nothing is sent before you submit it. You need a GitHub account, and everybody can read the report.", s_log);
    if (MessageBoxA(NULL, text, "deburn3", MB_YESNO | MB_ICONERROR | MB_TOPMOST | MB_SETFOREGROUND) == IDYES) {
        MakeIssue();
        CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
        ShellExecuteA(NULL, "open", s_url, NULL, NULL, SW_SHOWNORMAL);
    }
    return 0;
}

// Tells a player why the window is gone. From a thread of its own: a message box runs its caller's message loop, and the
// game's windows must not get messages on a thread that has just crashed.
static void ShowCrash()
{
    const char *no = getenv("B3_NOMESSAGEBOX"), *test = getenv("B3_TESTSCRIPT");
    if (!s_log[0] || (no && *no) || (test && *test))
        return;
    if (HANDLE t = CreateThread(NULL, 0, CrashBox, NULL, 0, NULL))
        WaitForSingleObject(t, 10 * 60 * 1000);
}

static LONG WINAPI PortCrashFilter(EXCEPTION_POINTERS *ep)
{
    HMODULE exe = GetModuleHandleA(NULL);
    const IMAGE_NT_HEADERS *nt = (const IMAGE_NT_HEADERS *)((const char *)exe + ((const IMAGE_DOS_HEADER *)exe)->e_lfanew);
    DWORD base = (DWORD)(size_t)exe, top = base + nt->OptionalHeader.SizeOfImage;
    const CONTEXT *c = ep->ContextRecord;
    const EXCEPTION_RECORD *r = ep->ExceptionRecord;
    fprintf(stderr, "deburn3: CRASH: exception 0x%08lX at 0x%08lX (exe+0x%lX)", r->ExceptionCode, (DWORD)(size_t)r->ExceptionAddress,
            (DWORD)(size_t)r->ExceptionAddress - base);
    if (r->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && r->NumberParameters >= 2)
        fprintf(stderr, ", %s 0x%08lX", r->ExceptionInformation[0] ? "writing" : "reading",
                (DWORD)r->ExceptionInformation[1]);
    fprintf(stderr, "\nb3port:   eax=%08lX ebx=%08lX ecx=%08lX edx=%08lX esi=%08lX edi=%08lX ebp=%08lX esp=%08lX\n",
            c->Eax, c->Ebx, c->Ecx, c->Edx, c->Esi, c->Edi, c->Ebp, c->Esp);
    // Return addresses only: a value inside the port's .text whose preceding bytes are a call (E8 rel32, FF /2
    // with a register / memory operand). The exe's image also spans the .xbox data range, so a plain range test
    // lists data values.
    DWORD tlo = base, thi = top;
    const IMAGE_SECTION_HEADER *sec = IMAGE_FIRST_SECTION(nt);
    for (unsigned s = 0; s < nt->FileHeader.NumberOfSections; s++)
        if (!memcmp(sec[s].Name, ".text", 6)) {
            tlo = base + sec[s].VirtualAddress;
            thi = tlo + sec[s].Misc.VirtualSize;
        }
    fprintf(stderr, "deburn3:   return addresses on the stack (exe+):");
    const DWORD *sp = (const DWORD *)(size_t)c->Esp;
    int shown = 0;
    for (int i = 0; i < 4096 && shown < 32; i++) {
        MEMORY_BASIC_INFORMATION mbi;
        if (!VirtualQuery(sp + i, &mbi, sizeof(mbi)) || mbi.State != MEM_COMMIT)
            break;
        DWORD v = sp[i];
        if (v < tlo + 8 || v >= thi)
            continue;
        const unsigned char *p = (const unsigned char *)(size_t)v;
        bool call = p[-5] == 0xE8 || (p[-2] == 0xFF && (p[-1] & 0x38) == 0x10) ||
                    (p[-3] == 0xFF && (p[-2] & 0x38) == 0x10) || (p[-6] == 0xFF && (p[-5] & 0x38) == 0x10) ||
                    (p[-7] == 0xFF && (p[-6] & 0x38) == 0x10);
        if (call) {
            fprintf(stderr, " %lX", v - base);
            shown++;
        }
    }
    fprintf(stderr, "\n");
    // The frame-pointer chain (portbuild compiles with /Oy-): the real call stack, innermost first.
    fprintf(stderr, "deburn3:   call stack (EBP chain, exe+): %lX", c->Eip - base);
    const DWORD *fp = (const DWORD *)(size_t)c->Ebp;
    for (int i = 0; i < 48; i++) {
        MEMORY_BASIC_INFORMATION mbi;
        if (!fp || ((DWORD)(size_t)fp & 3) || !VirtualQuery(fp, &mbi, sizeof(mbi)) || mbi.State != MEM_COMMIT ||
            (DWORD)(size_t)fp < c->Esp)
            break;
        DWORD ret = fp[1];
        if (ret < tlo || ret >= thi)
            break;
        fprintf(stderr, " %lX", ret - base);
        const DWORD *next = (const DWORD *)(size_t)fp[0];
        if (next <= fp)
            break;
        fp = next;
    }
    fprintf(stderr, "\n");
    fflush(stderr);
    ShowCrash();
    ExitProcess(3);
    return EXCEPTION_EXECUTE_HANDLER;
}

// CRT failures end in __fastfail (exit code 0xC0000409) without reaching the exception filter: a pure virtual call,
// an invalid CRT parameter, abort() itself. Report them the same way, from a captured context.
static void ReportHere(const char *what)
{
    fprintf(stderr, "deburn3: CRASH: %s\n", what);
    CONTEXT c;
    RtlCaptureContext(&c);
    EXCEPTION_RECORD r = {};
    r.ExceptionCode = 0xC0000409;
    r.ExceptionAddress = (void *)(size_t)c.Eip;
    EXCEPTION_POINTERS ep = {&r, &c};
    PortCrashFilter(&ep);
}
static void __cdecl PortPurecall() { ReportHere("pure virtual function call (a vtable slot the port's class leaves abstract)"); }
static void __cdecl PortInvalidParameter(const wchar_t *, const wchar_t *, const wchar_t *, unsigned, uintptr_t)
{
    ReportHere("invalid parameter passed to a C runtime function");
}
static void __cdecl PortAbort(int) { ReportHere("abort()"); }

// A /GS stack-cookie failure: the function whose epilogue found its cookie overwritten (a local buffer overrun) is
// the one __security_check_cookie returns to; report it instead of the CRT's silent fast-fail. The Xbox build had
// no cookies, so the same overrun silently corrupted the caller's frame there. The CRT's __report_gsfailure cannot
// be replaced at link time (gs_report.obj comes in for other symbols), so start-up patches a jump into it.
#include <intrin.h>
extern "C" void __cdecl __report_gsfailure(void);
static void __cdecl PortGsFailure()
{
    HMODULE exe = GetModuleHandleA(NULL);
    fprintf(stderr, "deburn3: CRASH: /GS stack cookie overwritten (a local buffer overrun) in the function returning "
            "to exe+0x%lX\n", (DWORD)(size_t)_ReturnAddress() - (DWORD)(size_t)exe);
    ReportHere("stack cookie check");
    ExitProcess(4);
}
static void HookGsFailure()
{
    unsigned char *p = (unsigned char *)(void *)&__report_gsfailure;
    if (*p == 0xE9)   // an incremental-link thunk: follow it
        p += 5 + *(int *)(p + 1);
    DWORD old;
    if (!VirtualProtect(p, 5, PAGE_EXECUTE_READWRITE, &old))
        return;
    p[0] = 0xE9;
    *(int *)(p + 1) = (int)((unsigned char *)(void *)&PortGsFailure - (p + 5));
    VirtualProtect(p, 5, old, &old);
    FlushInstructionCache(GetCurrentProcess(), p, 5);
}

static int InstallCrashFilter()
{
    SetUnhandledExceptionFilter(PortCrashFilter);
    _set_purecall_handler(PortPurecall);
    _set_invalid_parameter_handler(PortInvalidParameter);
    signal(SIGABRT, PortAbort);
    _set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
    HookGsFailure();
    return 0;
}
static int s_installed = InstallCrashFilter();
