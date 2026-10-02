// XMV movie playback: frame buffers, opening and the per-frame pump, config/tu_split.csv tu 557
// (0x1C9200-0x1C9480). See include/cg1/xmvmovie.h; Close is movie_006.cpp.
#include "cg1/xmvmovie.h"
#include <xgraphics.h>
#include "core/maths.h"

// FUNCTION: 0x001c9200  (NONMATCHING: this in ESI instead of EDI: the d3d8ltcg surface helper 0x34FA80 takes its parent in EDI (and reads EBX), which the stand-in doesn't reproduce)
// Sets up a linear texture header in place over the next 128-byte aligned block of the heap and
// takes its level-0 surface.
bool CMovieFrame::Create(SMovieHeap *heap, UINT width, UINT height)
{
    DWORD size = XGSetTextureHeader(width, height, 1, 0, (D3DFORMAT)0x12, 0, &m_texture, 0, 0);
    DWORD offset = (heap->m_used + 0x7f) & ~0x7f;
    heap->m_align = 0x80;
    heap->m_used = size + offset;
    if (heap->m_used > heap->m_size) {
        heap->m_last = 0;
        offset = 0;
    } else {
        heap->m_last = offset;
    }
    DWORD data = m_texture.Data + offset;
    if ((m_texture.Common & D3DCOMMON_TYPE_MASK) != D3DCOMMON_TYPE_PUSHBUFFER)
        data &= 0x0FFFFFFF;
    m_texture.Data = data;
    m_texture.GetSurfaceLevel(0, &m_surface);
    m_width = width;
    m_height = height;
    return true;
}

// FUNCTION: 0x001c92c0  (NONMATCHING: register allocation (the game takes this in EDI directly and keeps 2 in EBX for the flag test and the frame loop))
// One step of opening `file`; true once the movie has shown its first frame (or failed).
bool CXmvMovie::Open(SMovieHeap *heap, DWORD flags, float frameTime, const char *file)
{
    switch (m_state) {
    case MOVIESTATE_OPENING:
    case MOVIESTATE_CLOSED: {
        m_44 = frameTime;
        m_flags = flags;
        DWORD decoderFlags = (flags & 2) ? 1 : 0;
        if (flags & 1)
            decoderFlags |= 2;
        XMVDecoder_CreateDecoderForFile(decoderFlags, file, &m_decoder);
        XMVVIDEO_DESC desc;
        XMVDecoder_GetVideoDescriptor(m_decoder, &desc);
        if (m_flags & 2)
            m_frameTime = frameTime;
        else
            m_frameTime = desc.FramesPerSecond * (1.0f / 60.0f);
        for (int i = 0; i < 2; i++)
            m_frames[i].Create(heap, desc.Width, desc.Height);
        m_time = -1.0f;
        m_frameClock = 0;
        m_paused = false;
        m_finished = false;
        m_62 = false;
        m_newFrame = false;
        m_current = 0;
        m_state = MOVIESTATE_PLAYING;
    }
    case MOVIESTATE_PLAYING:
        if (!m_newFrame) {
            Update();
            return false;
        }
        m_state = MOVIESTATE_ENDED;
    }
    m_state = MOVIESTATE_DONE;
    return true;
}

// FUNCTION: 0x001c93d0
// Decodes as many frames as the clock is ahead of the movie (at most five).
void CXmvMovie::Update()
{
    int frames = 0;
    if (!m_paused && m_time >= 0.0f) {
        frames = (int)((m_time - m_frameClock * 0.001f) / m_frameTime);
        if (frames < 0)
            return;
        frames = Min(frames, 4);
    }
    do {
        XMVRESULT result;
        XMVDecoder_GetNextFrame(m_decoder, m_frames[m_current].m_surface, &result, &m_frameClock);
        switch (result) {
        case XMV_NEWFRAME:
            m_current = (m_current + 1) % 2;
            m_newFrame = true;
            break;
        case 2:
        case 3:
            m_finished = true;
            break;
        }
    } while (--frames >= 0);
}
