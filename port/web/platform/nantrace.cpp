// deburn3 web build (wb4): a NaN / value-change tracer for an instrumented debug build.
//
// Build: B3_WEB_OUT=build/web_dbg B3_WEB_SRC_CFLAGS="-finstrument-functions-after-inlining"
//        python tools/webbuild.py --jobs 14 --link
// clang then calls __cyg_profile_func_enter / _exit at every src/ function's entry and exit (after inlining). With
// $B3_NANTRACE=<va>:<len>[:<from-step>] these hooks scan that memory range (floats) at every call; the first entry / exit
// at which a NaN appears in it (or, with B3_NANTRACE_MODE=change, at which any dword of the range changes) prints the
// JS call stack (function names from --profiling-funcs) with the previous hook event: the writer is the function that
// ran between the two events. Without $B3_NANTRACE the hooks return at once; in the normal build nothing calls them.
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <emscripten.h>

namespace {
unsigned s_va, s_len, s_fromStep;
int s_state = -1;           // -1 not parsed, 0 off, 1 watching, 2 reported
bool s_change;
unsigned s_shadow[256], s_old[256];
int s_reports, s_maxReports = 1;
void *s_prevFn;
int s_prevKind;

__attribute__((no_instrument_function)) bool Armed()
{
    if (s_state < 0) {
        s_state = 0;
        if (const char *e = getenv("B3_NANTRACE")) {
            const char *m = getenv("B3_NANTRACE_MODE");
            s_change = m && !strcmp(m, "change");
            if (sscanf(e, "%x:%x:%u", &s_va, &s_len, &s_fromStep) >= 2 && (!s_change || s_len <= sizeof s_shadow)) {
                s_state = 1;
                if (const char *r = getenv("B3_NANTRACE_MAX"))
                    s_maxReports = atoi(r);
                fprintf(stderr, "deburn3: nantrace %s 0x%X+0x%X from g_frameCount %u\n",
                        s_change ? "change" : "nan", s_va, s_len, s_fromStep);
            }
        }
    }
    if (s_state != 1)
        return false;
    unsigned step;
    memcpy(&step, (const void *)(size_t)0x4A1EB4, 4);   // g_frameCount (testscript's kFrameCount)
    return step >= s_fromStep;
}

__attribute__((no_instrument_function)) bool Hit()
{
    const unsigned *p = (const unsigned *)(size_t)s_va;
    if (s_change) {
        static bool s_init;
        bool hit = s_init && memcmp(s_shadow, p, s_len) != 0;
        if (hit)
            memcpy(s_old, s_shadow, s_len);
        memcpy(s_shadow, p, s_len);
        s_init = true;
        return hit;
    }
    // (the canonical quiet NaN arithmetic makes, either sign; -1 and other integers with NaN bits are not floats)
    for (unsigned i = 0; i < s_len / 4; i++)
        if ((p[i] & 0x7FFFFFFFu) == 0x7FC00000u)
            return true;
    return false;
}

__attribute__((no_instrument_function)) void Check(void *fn, int kind)
{
    if (!Armed())
        return;
    if (Hit()) {
        unsigned step;
        memcpy(&step, (const void *)(size_t)0x4A1EB4, 4);
        fprintf(stderr, "deburn3: nantrace hit at g_frameCount %u, %s of fn %p (previous event: %s of fn %p); dwords:",
                step, kind ? "exit" : "entry", fn, s_prevKind ? "exit" : "entry", s_prevFn);
        const unsigned *p = (const unsigned *)(size_t)s_va;
        for (unsigned i = 0, n = 0; i < s_len / 4 && n < 24; i++)
            if (s_change ? true : ((p[i] & 0x7FFFFFFFu) == 0x7FC00000u)) {
                if (s_change && p[i] == s_old[i])
                    continue;
                if (s_change)
                    fprintf(stderr, " +0x%X=%08X(was %08X)", i * 4, p[i], s_old[i]);
                else
                    fprintf(stderr, " +0x%X=%08X", i * 4, p[i]);
                n++;
            }
        fprintf(stderr, "\n");
        char buf[8192];
        emscripten_get_callstack(EM_LOG_C_STACK | EM_LOG_NO_PATHS, buf, sizeof buf);
        fprintf(stderr, "%s\n", buf);
        EM_ASM({ try { var f = wasmTable.get($0); var g = wasmTable.get($1);
                       err("nantrace fn " + (f && f.name) + " prev " + (g && g.name)); } catch (e) {} },
               (int)(size_t)fn, (int)(size_t)s_prevFn);
        if (++s_reports >= s_maxReports)
            s_state = 2;
    }
    s_prevFn = fn;
    s_prevKind = kind;
}
}  // namespace

extern "C" {
__attribute__((no_instrument_function)) void __cyg_profile_func_enter(void *fn, void *)
{
    Check(fn, 0);
}
__attribute__((no_instrument_function)) void __cyg_profile_func_exit(void *fn, void *)
{
    Check(fn, 1);
}
}
