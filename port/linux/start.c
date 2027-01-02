/* The Linux build: the start and the end of the program, and the libraries that the game's objects call. */
#include "w32.h"

#include <fcntl.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <SDL3/SDL.h>

#include "b3wma.h"
#include "b3xmv.h"

int b3_argc;
char **b3_argv;
static char **s_lowArgs;

/* ---- the end ---- */
typedef W void (*AtExit)(void);
static AtExit *s_atExit;
static int s_numAtExit, s_atExitLock;
W int w32_atexit(AtExit f)
{
    b3_lock(&s_atExitLock);
    if (!(s_numAtExit & 63))
        s_atExit = realloc(s_atExit, (size_t)(s_numAtExit + 64) * sizeof *s_atExit);
    s_atExit[s_numAtExit++] = f;
    b3_unlock(&s_atExitLock);
    return 0;
}
W void w32_exit(int code)
{
    while (s_numAtExit)
        s_atExit[--s_numAtExit]();
    fflush(NULL);
    _exit(code);            /* not exit(): the game's threads still run */
}
W void w32__exit(int code) { _exit(code); }
W void w32_ExitProcess(unsigned code)
{
    fflush(NULL);
    _exit((int)code);
}

/* ---- the start ---- */
W int *w32___p___argc(void) { return &b3_argc; }
W char ***w32___p___argv(void) { return &s_lowArgs; }

typedef W void (*Constructor)(void);
extern Constructor __start_game_ctors[], __stop_game_ctors[];
W void w32_PortDataInitNow(void);           /* port/platform/xbedata.cpp: fills the Xbox' data range from default.xbe */
W int w32_main(int argc, char **argv);      /* src/assets/main.cpp */

W void *w32_calloc(size_t n, size_t size);
W void *w32_realloc(void *p, size_t n);
static void *low_calloc(size_t n, size_t size) { return w32_calloc(n, size); }
static void *low_realloc(void *p, size_t n) { return w32_realloc(p, n ? n : 1); }

static void run(void *unused)
{
    (void)unused;
    b3_default_float_mode();
    w32_PortDataInitNow();
    for (Constructor *c = __start_game_ctors; c < __stop_game_ctors; c++)
        if (*c)
            (*c)();
    w32_exit(w32_main(b3_argc, s_lowArgs));
}

int main(int argc, char **argv)
{
    for (int fd = 0; fd < 3; fd++)          /* started without them: the next file opened would become stderr */
        if (fcntl(fd, F_GETFD) < 0)
            open("/dev/null", O_RDWR);
    b3_memory_init();
    b3_crash_init();
    SDL_SetMemoryFunctions(b3_low_alloc, low_calloc, low_realloc, b3_low_free);
    b3_argc = argc;
    b3_argv = argv;
    s_lowArgs = b3_low_alloc(((size_t)argc + 1) * sizeof *s_lowArgs);
    for (int i = 0; i < argc; i++)
        s_lowArgs[i] = b3_low_text(argv[i]);
    s_lowArgs[argc] = NULL;
    size_t size;
    char *stack = b3_low_stack(&size);
    b3_call_on(stack + size, run, NULL);
    return 0;
}

/* ---- libraries. Those of the port are linked in or found beside the program; a Windows DLL by another name there is none. ---- */
W void *w32_LoadLibraryA(const char *name) { return !strcmp(name, "juice.dll") ? (void *)1 : NULL; }
W int w32_FreeLibrary(void *m) { return (void)m, 1; }
W void *w32_GetProcAddress(void *m, const char *name) { return (void)m, (void)name, NULL; }
W void *w32_GetModuleHandleA(const char *name) { return name ? NULL : (void *)0x800000; }       /* (link.py: the program's address) */
W int w32___HrLoadAllImportsForDll(const char *name) { return (void)name, 0; }

/* SDL asks for sound on a thread of its own, whose stack is anywhere; the mixer keeps addresses of local variables in 4 bytes. One stack is
 * enough, as SDL holds the stream's lock meanwhile. (The game has one stream: port/audio/mixer.cpp.) */
typedef struct {
    void (*f)(void *user, SDL_AudioStream *s, int more, int all);
    void *user;
    SDL_AudioStream *s;
    int more, all;
} Ask;
static char *s_soundStack;
static Ask s_sound;
static void ask(void *p)
{
    const Ask *a = p;
    a->f(a->user, a->s, a->more, a->all);
}
static void on_sound(void *user, SDL_AudioStream *s, int more, int all)
{
    static __thread int ready;
    if (!ready) {
        ready = 1;
        b3_default_float_mode();
        b3_crash_thread();
    }
    (void)user;
    s_sound.s = s;
    s_sound.more = more;
    s_sound.all = all;
    b3_call_on(s_soundStack, ask, &s_sound);
}
SDL_AudioStream *b3_SDL_OpenAudioDeviceStream(SDL_AudioDeviceID id, const SDL_AudioSpec *spec, SDL_AudioStreamCallback f, void *user)
{
    size_t size;
    if (!s_soundStack)
        s_soundStack = (char *)b3_low_stack(&size) + size;
    s_sound.f = f;
    s_sound.user = user;
    return SDL_OpenAudioDeviceStream(id, spec, on_sound, user);
}

/* The decoders hand out objects and samples of Linux' heap; the callers keep 4-byte addresses. */
typedef struct {
    B3Wma *d;
    short *pcm;
    int room, channels;
} Wma;
W Wma *w32_b3wma_open(int channels, int rate, int bytes, int align, const unsigned char *extra, int size)
{
    B3Wma *d = b3wma_open(channels, rate, bytes, align, extra, size);
    if (!d)
        return NULL;
    Wma *w = b3_low_alloc(sizeof *w);
    *w = (Wma){d, NULL, 0, channels};
    return w;
}
W int w32_b3wma_decode(Wma *w, const unsigned char *data, int size, uint32_t *pcm)
{
    const short *p = NULL;
    int n = b3wma_decode(w->d, data, size, &p);
    if (n > 0) {
        int bytes = n * w->channels * 2;
        if (bytes > w->room) {
            b3_low_free(w->pcm);
            w->pcm = b3_low_alloc((size_t)(w->room = bytes * 2));
        }
        memcpy(w->pcm, p, (size_t)bytes);
        *pcm = (uint32_t)(uintptr_t)w->pcm;
    }
    return n;
}
W void w32_b3wma_close(Wma *w)
{
    if (!w)
        return;
    b3wma_close(w->d);
    b3_low_free(w->pcm);
    b3_low_free(w);
}
W const char *w32_b3wma_version(void)
{
    static char text[80];
    snprintf(text, sizeof text, "%s", b3wma_version());
    return text;
}

W B3Xmv **w32_b3xmv_open(const char *path)
{
    char p[PATH_MAX];
    B3Xmv *x = b3xmv_open(b3_path(path, p, sizeof p));
    if (!x)
        return NULL;
    B3Xmv **b = b3_low_alloc(sizeof *b);
    *b = x;
    return b;
}
W void w32_b3xmv_info(B3Xmv **b, B3XmvInfo *info) { b3xmv_info(*b, info); }
W int w32_b3xmv_decode(B3Xmv **b, unsigned char *bgra, int pitch, unsigned *ms) { return b3xmv_decode(*b, bgra, pitch, ms); }
W void w32_b3xmv_rewind(B3Xmv **b) { b3xmv_rewind(*b); }
W void w32_b3xmv_close(B3Xmv **b)
{
    if (!b)
        return;
    b3xmv_close(*b);
    b3_low_free(b);
}
W const char *w32_b3xmv_version(void)
{
    static char text[80];
    snprintf(text, sizeof text, "%s", b3xmv_version());
    return text;
}
