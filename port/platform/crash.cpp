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
    fprintf(stderr, "b3port:   return addresses on the stack (exe+):");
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
    fprintf(stderr, "b3port:   call stack (EBP chain, exe+): %lX", c->Eip - base);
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
    ExitProcess(3);
    return EXCEPTION_EXECUTE_HANDLER;
}

static int InstallCrashFilter()
{
    SetUnhandledExceptionFilter(PortCrashFilter);
    return 0;
}
static int s_installed = InstallCrashFilter();
