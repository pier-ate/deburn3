/* The Linux build: the log file and the crash report (on Windows: port/platform/crash.cpp and port/x64/port_host.cc). */
#include "w32.h"

#include <errno.h>
#include <execinfo.h>
#include <fcntl.h>
#include <limits.h>
#include <signal.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/ucontext.h>
#include <sys/uio.h>
#include <unistd.h>

#include <SDL3/SDL.h>

/* C++ functions of the port (elf.py NAMES) */
W const char *w32_PortDataFolder(void);
W const char *w32_PortGameFolder(void);
W void w32_PortExitRun(int code);

static char s_log[PATH_MAX];                /* the log file, "" when stderr is somebody else's */

W void w32_PortOpenLog(void)
{
    struct stat s;
    /* started from a desktop: nothing, or the session's journal; a terminal, a file and a pipe are somebody's who reads them */
    if (!fstat(2, &s) && (isatty(2) || S_ISREG(s.st_mode) || S_ISFIFO(s.st_mode)))
        return;
    char log[PATH_MAX], old[PATH_MAX], version[64] = "(own build)";
    const char *dir = w32_PortDataFolder();
    snprintf(log, sizeof log, "%s/deburn3.log", dir);
    snprintf(old, sizeof old, "%s/deburn3.previous.log", dir);
    rename(log, old);
    int fd = open(log, O_WRONLY | O_CREAT | O_TRUNC | O_APPEND, 0666);
    if (fd < 0)
        return;
    dup2(fd, 2);
    close(fd);
    setvbuf(stderr, NULL, _IONBF, 0);
    strcpy(s_log, log);
    snprintf(old, sizeof old, "%s/version.txt", w32_PortGameFolder());
    FILE *f = fopen(old, "r");
    if (f) {
        if (fscanf(f, "%63s", version) != 1)
            strcpy(version, "(unknown)");
        fclose(f);
    }
    fprintf(stderr, "deburn3: version %s, Linux, 64-bit\ndeburn3: game folder %s\ndeburn3: data folder %s\n", version, w32_PortGameFolder(), dir);
}

/* Starts the game again and ends this run: a child waits until this one is gone. */
W _Bool w32_PortRestartGame(void)
{
    int end[2];
    if (pipe(end))
        return 0;
    char **args = calloc((size_t)b3_argc + 1, sizeof *args);
    for (int i = 0, n = 0; i < b3_argc; i++) {
        if (!strcmp(b3_argv[i], "--renderer")) {
            i++;
            continue;
        }
        if (strncmp(b3_argv[i], "--renderer=", 11))
            args[n++] = b3_argv[i];
    }
    unsetenv("B3_GFX");
    unsetenv("B3_TESTSCRIPT");
    pid_t pid = fork();
    if (pid < 0)
        return 0;
    if (!pid) {
        char c;
        close(end[1]);
        while (read(end[0], &c, 1) < 0 && errno == EINTR)
            ;
        for (int fd = 3; fd < 1024; fd++)
            close(fd);
        execv("/proc/self/exe", args);
        _exit(127);
    }
    close(end[0]);                          /* the other end closes with this process */
    fprintf(stderr, "deburn3: restarting\n");
    w32_PortExitRun(0);
    return 1;
}

/* ---- crash report: only what may be called in a signal handler ---- */
static void say(const char *f, ...)
{
    char text[512];
    va_list ap;
    va_start(ap, f);
    int n = vsnprintf(text, sizeof text, f, ap);
    va_end(ap);
    if (n > 0 && write(2, text, n < (int)sizeof text ? (size_t)n : sizeof text - 1) < 0)
        return;
}

static int readable(const void *at, void *to, size_t n)
{
    struct iovec a = {to, n}, b = {(void *)at, n};
    return process_vm_readv(getpid(), &a, 1, &b, 1, 0) == (ssize_t)n;
}

/* Return addresses on the stack: values that point behind a call in the program's code (link.py keeps the map). The game's functions
 * have no frame pointers; old values show up too. */
extern char __executable_start[], etext[];
static void print_stack(uintptr_t pc, uintptr_t sp)
{
    say("deburn3:   at %#lx, return addresses on the stack (addr2line -fe deburn3, or the map):", (unsigned long)pc);
    int shown = 0;
    for (int i = 0; i < 8192 && shown < 40; i++) {
        uintptr_t v;
        unsigned char p[7];
        if (!readable((void *)(sp + 8 * (uintptr_t)i), &v, 8))
            break;
        if (v < (uintptr_t)__executable_start + 7 || v >= (uintptr_t)etext || !readable((void *)(v - 7), p, 7))
            continue;
        if (p[2] == 0xE8 || (p[5] == 0xFF && (p[6] & 0x38) == 0x10) || (p[4] == 0xFF && (p[5] & 0x38) == 0x10) ||
            (p[1] == 0xFF && (p[2] & 0x38) == 0x10) || (p[0] == 0xFF && (p[1] & 0x38) == 0x10)) {
            say(" %lx", (unsigned long)v);
            shown++;
        }
    }
    say("\n");
}

/* A message box for a player who sees no terminal: by this program in a new process (main() below), as this one is broken */
static void show(void)
{
    const char *no = getenv("B3_NOMESSAGEBOX"), *test = getenv("B3_TESTSCRIPT");
    if (!s_log[0] || (no && *no) || (test && *test))
        return;
    char *args[] = {"deburn3", "--crashed", s_log, NULL};
    execv("/proc/self/exe", args);
}
__attribute__((constructor)) static void crashed(int argc, char **argv)
{
    if (argc != 3 || strcmp(argv[1], "--crashed"))
        return;
    char text[PATH_MAX + 200];
    snprintf(text, sizeof text, "deburn3 has stopped because of an error.\n\nThe details are in\n%s\n\nYou can report it at "
             "https://github.com/pier-ate/deburn3/issues", argv[2]);
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "deburn3", text, NULL);
    _exit(3);
}

static void on_signal(int number, siginfo_t *i, void *context)
{
    static int s_once;
    if (__atomic_exchange_n(&s_once, 1, __ATOMIC_SEQ_CST))
        _exit(3);                           /* in the report itself */
    const greg_t *r = ((ucontext_t *)context)->uc_mcontext.gregs;
    const char *name = number == SIGSEGV ? "SIGSEGV" : number == SIGBUS ? "SIGBUS" : number == SIGFPE ? "SIGFPE" : number == SIGILL ? "SIGILL" : "SIGABRT";
    say("deburn3: CRASH: %s at %#llx, thread %d", name, r[REG_RIP], (int)gettid());
    if (number == SIGSEGV || number == SIGBUS)
        say(", %s %p", r[REG_ERR] & 2 ? "writing" : "reading", i->si_addr);
    say("\ndeburn3:   rax=%llX rbx=%llX rcx=%llX rdx=%llX rsi=%llX rdi=%llX r8=%llX r9=%llX rsp=%llX\n", r[REG_RAX], r[REG_RBX], r[REG_RCX],
        r[REG_RDX], r[REG_RSI], r[REG_RDI], r[REG_R8], r[REG_R9], r[REG_RSP]);
    print_stack((uintptr_t)r[REG_RIP], (uintptr_t)r[REG_RSP]);
    show();
    _exit(3);
}

void b3_crash_here(const char *what)
{
    say("deburn3: CRASH: %s\n", what);
    print_stack((uintptr_t)__builtin_return_address(0), (uintptr_t)__builtin_frame_address(0));
    show();
    _exit(3);
}

void b3_crash_thread(void)
{
    static __thread char *stack;
    enum { SIZE = 65536 };
    if (!stack)
        stack = mmap(NULL, SIZE, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    stack_t s = {.ss_sp = stack, .ss_size = SIZE};
    sigaltstack(&s, NULL);
}

void b3_crash_init(void)
{
    static const int all[] = {SIGSEGV, SIGBUS, SIGFPE, SIGILL, SIGABRT};
    struct sigaction a = {.sa_sigaction = on_signal, .sa_flags = SA_SIGINFO | SA_ONSTACK};
    b3_crash_thread();
    for (size_t i = 0; i < sizeof all / sizeof *all; i++)
        sigaction(all[i], &a, NULL);
    signal(SIGPIPE, SIG_IGN);
}
