// PC port: a crash report for the port's own runs. On an unhandled exception it prints the exception, the
// faulting address and the code addresses found on the stack, as offsets from the executable's base (look them
// up in the link map: build/port/b3port.map when linked with /MAP), then exits.
#include <windows.h>

#include <stdio.h>

static LONG WINAPI PortCrashFilter(EXCEPTION_POINTERS *ep)
{
    HMODULE exe = GetModuleHandleA(NULL);
    const IMAGE_NT_HEADERS *nt = (const IMAGE_NT_HEADERS *)((const char *)exe + ((const IMAGE_DOS_HEADER *)exe)->e_lfanew);
    DWORD base = (DWORD)(size_t)exe, top = base + nt->OptionalHeader.SizeOfImage;
    const CONTEXT *c = ep->ContextRecord;
    const EXCEPTION_RECORD *r = ep->ExceptionRecord;
    fprintf(stderr, "b3port: CRASH: exception 0x%08lX at 0x%08lX (exe+0x%lX)", r->ExceptionCode, (DWORD)(size_t)r->ExceptionAddress,
            (DWORD)(size_t)r->ExceptionAddress - base);
    if (r->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && r->NumberParameters >= 2)
        fprintf(stderr, ", %s 0x%08lX", r->ExceptionInformation[0] ? "writing" : "reading",
                (DWORD)r->ExceptionInformation[1]);
    fprintf(stderr, "\nb3port:   eax=%08lX ebx=%08lX ecx=%08lX edx=%08lX esi=%08lX edi=%08lX ebp=%08lX esp=%08lX\n",
            c->Eax, c->Ebx, c->Ecx, c->Edx, c->Esi, c->Edi, c->Ebp, c->Esp);
    fprintf(stderr, "b3port:   stack code addresses (exe+):");
    const DWORD *sp = (const DWORD *)(size_t)c->Esp;
    int shown = 0;
    for (int i = 0; i < 2048 && shown < 24; i++) {
        MEMORY_BASIC_INFORMATION mbi;
        if (!VirtualQuery(sp + i, &mbi, sizeof(mbi)) || mbi.State != MEM_COMMIT)
            break;
        DWORD v = sp[i];
        if (v > base + 0x1000 && v < top) {
            fprintf(stderr, " %lX", v - base);
            shown++;
        }
    }
    fprintf(stderr, "\n");
    fflush(stderr);
    ExitProcess(3);
    return EXCEPTION_EXECUTE_HANDLER;
}

static int InstallCrashFilter()
{
    SetUnhandledExceptionFilter(PortCrashFilter);
    return 0;
}
static int s_installed = InstallCrashFilter();
