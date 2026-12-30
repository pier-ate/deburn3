// Harness driver for src/cg1/movie/xmvmovie.cpp.
#include "core/inobject.h"
#include <xtl.h>
#include <xmv.h>
#include "cg1/xmvmovie.h"
#include "cg1/movie/d3drelease.h"
#include "common/pin.h"

// XMV is a plain (non-LTCG) library: standard __stdcall, clobbers the scratch registers.
static void (*volatile g_xmvHook)(XMVDecoder *);
void __stdcall XMVDecoder_CloseDecoder(XMVDecoder *dec) { g_xmvHook(dec); }
PIN_FUNC(XMVDecoder_CloseDecoder);

#define g_frontEndMovie IN_OBJECT(g_game, 0x2d038, CXmvMovie *)  // 0x4D41D8
struct CAppMovieHost { char m_pad[0x1D0]; CXmvMovie m_movie; char m_pad2[0x6C - 0x64]; int m_state; };
static void (*volatile g_pump)(CXmvMovie *);
int g_sink;

// 0x154A0: app shutdown of its movie (`push esi; call` with esi = &host->m_movie).
extern "C" __declspec(dllexport) void HarnessEntry(CAppMovieHost *host)
{
    if (host->m_state == MOVIESTATE_CLOSED)
        return;
    CXmvMovie *movie = &host->m_movie;
    g_pump(movie);
    movie->Close();
    host->m_state = MOVIESTATE_CLOSED;
}

// 0xD9FD9: the front-end movie (`push 0x4D41D8; call`).
extern "C" __declspec(dllexport) void HarnessFrontEnd()
{
    g_frontEndMovie.Close();
    g_sink++;
}
