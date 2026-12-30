// An XMV movie being decoded into a pair of D3D surfaces (double-buffered). Opened by 0x1C92C0, pumped by 0x1C93D0 (this=ESI),
// closed by 0x1C9480. The game has one: CB3FrontEnd::m_movie (0x004D41D8).
// This header does without <xtl.h> and <xmv.h>, because app/feloader.h, which most files read, has a movie as a member. The
// files that decode or draw one include them.
#ifndef CG1_XMVMOVIE_H
#define CG1_XMVMOVIE_H

#include "cg1/streambuffer.h"

struct D3DTexture;
struct D3DSurface;
struct XMVDecoder;

// The steps of opening a movie. Whether an open one still runs is in m_finished.
enum EMovieState
{
    MOVIESTATE_OPENING       = 1,       // not open yet, like MOVIESTATE_CLOSED
    MOVIESTATE_FIRST_PICTURE = 2,       // the file is open, the first picture is being decoded
    MOVIESTATE_OPENED        = 3,       // it is there (never seen: MOVIESTATE_DONE follows at once)
    MOVIESTATE_DONE          = 0x17,    // opened: the movie can be drawn
    MOVIESTATE_CLOSED        = 0x18
};

// One decode buffer: a texture header set up in place by 0x1C9200 over contiguous memory, its level-0 surface (the
// GetNextFrame target) and its size in pixels.
struct CMovieFrame
{
    unsigned long m_texture[5];         // +0x00 a D3DTexture
    D3DSurface *m_surface;              // +0x14
    int         m_width;                // +0x18
    int         m_height;               // +0x1C

    D3DTexture *Texture() { return (D3DTexture *)m_texture; }
    // 0x1C9200 (this=EAX, heap=ESI, height=EBX; ret 4)
    bool Create(CFeStreamBuffer *heap, unsigned width, unsigned height);
};

// The two pictures take turns: the one shown is always the older, and the next one is decoded over it.
// The memory of both is taken from the heap in Open; Close does not give it back.
struct CXmvMovie
{
    // 0x1C92C0 (this=EDI, heap=EAX, flags=ECX; ret 8)
    bool Open(CFeStreamBuffer *heap, unsigned long flags, const char *file, float frameTime);
    void Update();                      // 0x1C93D0 (this=ESI)
    void Close();                       // 0x1C9480 (this on the stack, ret 4)

    // The picture to draw, or 0 when the movie has ended.
    const CMovieFrame *Picture() const { return m_finished ? 0 : &m_frames[m_current]; }

    CMovieFrame  m_frames[2];           // +0x00
    int          m_current;             // +0x40 frame being shown, which the next picture is decoded into
    float        m_wantedFrameTime;     // +0x44 the frame time asked for
    unsigned long m_flags;              // +0x48 (1: loop, 2: pictures at m_wantedFrameTime instead of the film's own; no movie has 2)
    int          m_state;               // +0x4C EMovieState
    XMVDecoder  *m_decoder;             // +0x50
    float        m_time;                // +0x54 a clock for Update to catch up with, in seconds; always -1 = none: the decoder keeps the time
    float        m_frameTime;           // +0x58 seconds per picture; without flag 2 the file's rate / 60 (1/2 for 30 a second)
    unsigned long m_frameClock;         // +0x5C time of the picture in milliseconds
    bool         m_paused;              // +0x60
    bool         m_finished;            // +0x61
    bool         m_worldMapMoving;      // +0x62 set by the world map while its pictures move; no reader known
    bool         m_newFrame;            // +0x63
};

#endif
