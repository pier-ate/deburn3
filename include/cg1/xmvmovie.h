// An XMV movie being decoded into a pair of D3D surfaces (double-buffered). Opened by 0x1C92C0,
// pumped by 0x1C93D0 (this=ESI), closed by 0x1C9480. Instances: the front-end/attract movie global
// 0x4D41D8 and the app's movie at app+0x1D0 (0x154A0).
// Shared header for movie_006 (Close) and moviectl.cpp (tu 557, 0x1C9200-0x1C9480: frame set-up,
// open, pump), which should include it when decompiled.
#ifndef CG1_XMVMOVIE_H
#define CG1_XMVMOVIE_H

#include <xtl.h>
#include <xmv.h>

enum EMovieState
{
    MOVIESTATE_OPENING = 1,
    MOVIESTATE_PLAYING = 2,
    MOVIESTATE_ENDED   = 3,
    MOVIESTATE_DONE    = 0x17,
    MOVIESTATE_CLOSED  = 0x18,
};

// One decode buffer: a texture header set up in place by 0x1C9200 over contiguous memory, its
// level-0 surface (the GetNextFrame target) and two words stored with it.
struct CMovieFrame
{
    D3DTexture  m_texture;              // +0x00
    D3DSurface *m_surface;              // +0x14
    DWORD       m_18;                   // +0x18
    DWORD       m_1C;                   // +0x1C
};

struct CXmvMovie
{
    void Close();                       // 0x1C9480 (this on the stack, ret 4)

    CMovieFrame  m_frames[2];           // +0x00
    int          m_current;             // +0x40 frame being shown
    int          m_44;                  // +0x44
    DWORD        m_flags;               // +0x48 (1: loop, 2: fixed frame rate)
    int          m_state;               // +0x4C EMovieState
    XMVDecoder  *m_decoder;             // +0x50
    float        m_startTime;           // +0x54
    float        m_frameTime;           // +0x58
    DWORD        m_frameClock;          // +0x5C
    bool         m_paused;              // +0x60
    bool         m_finished;            // +0x61
    bool         m_62;                  // +0x62
    bool         m_newFrame;            // +0x63
};

#endif
