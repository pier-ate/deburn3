// Harness driver for src/cg1/movie/moviectl.cpp.
#include "cg1/xmvmovie.h"
#include "core/maths.h"

CXmvMovie g_frontEndMovie;              // 0x4D41D8
SMovieHeap g_movieHeap;
static int (*volatile g_pick)();
int Min(int a, int b);

// 0x152BA: the app opens its movie (heap in EAX, movie in EDI, flags in ECX, time and file pushed).
extern "C" __declspec(dllexport) int HarnessOpen(CXmvMovie *movie, const char *file, DWORD flags)
{
    g_pick();
    if (movie->Open(&g_movieHeap, flags, 0.033f, file))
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
