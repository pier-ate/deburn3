// Harness driver for src/assets/assets_004.cpp: the only caller is 0x1162D1
// (mov eax,[edi+4]; mov dl,[ebp+4]; push edx; call, esi = skeleton).
#include "assets/skeldebug.h"
#include "common/conv.h"
#include "common/pin.h"

static void (*volatile g_fp)();
static volatile int g_s;
CFont *volatile g_fontp;
static int g_count;
CCameraHolder *g_cameraHolder;
// esc329: re-escaped g_cameraHolder (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_camEsc[] = { &g_cameraHolder };   // the game sets the current view elsewhere
struct CFont { int x; };
CFont g_debugFont;

// TransformPointsSSE (0x38C00): the real one, linked from assets_004.render008.cpp (esc264, ddc).

// esc675: the real bodies now (assets_004.line3d.cpp)

extern "C" int __cdecl sprintf(char *buf, const char *fmt, ...) { g_fp(); *buf = *fmt; return 0; }
PIN_FUNC(sprintf);

struct COwner { char pad[4]; CMatrix *model; };
extern "C" __declspec(dllexport) void HarnessEntry(CSkeleton *skel, COwner *o, char *flags)
{
    skel->DrawDebug(o->model, flags[4] != 0);
}
