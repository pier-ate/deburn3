// Harness driver for src/cg1/movie/moviectl.cpp.
// The real XDK libraries instead of stand-ins (esc15): d3d8ltcg/xgraphicsltcg are CIL and join LTCG, so their
// custom conventions (0x34FA80 parent in EDI) come out as in the game; xmv.lib is plain code.
// HARNESS-LINK: d3d8ltcg.lib xgraphicsltcg.lib xmv.lib xboxkrnl.lib /FORCE:UNRESOLVED
#include "core/inobject.h"
#include <xtl.h>
#include <xmv.h>
#include "cg1/xmvmovie.h"
#include "core/maths.h"

#define g_frontEndMovie IN_OBJECT(g_game, 0x2d038, CXmvMovie *)  // 0x4D41D8
extern "C" char g_movieHeapStorage[sizeof(CFeStreamBuffer)];     // raw bytes: no start-up code for the constructor
char g_movieHeapStorage[sizeof(CFeStreamBuffer)];
#define g_movieHeap (*(CFeStreamBuffer *)g_movieHeapStorage)
static int (*volatile g_pick)();
int Min(int a, int b);

// 0x152BA: the app opens its movie (heap in EAX, movie in EDI, flags in ECX, time and file pushed).
extern "C" __declspec(dllexport) int HarnessOpen(CXmvMovie *movie, const char *file, DWORD flags)
{
    g_pick();
    if (movie->Open(&g_movieHeap, flags, file, 0.033f))
        return 1;
    return 0;
}

// 0x14CA9 / 0xD9FC7: pump (movie in ESI).
extern "C" __declspec(dllexport) void HarnessPump(float now)
{
    CXmvMovie *movie = &g_frontEndMovie;
    movie->m_time = now;
    g_pick();
    movie->Update();
}
