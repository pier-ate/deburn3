// XMV movie playback: frame buffers, opening and the per-frame pump, config/tu_split.csv tu 557
// (0x1C9200-0x1C9480). See include/cg1/xmvmovie.h; Close is movie_006.cpp.
#include "core/consts/barrier.h"
#include "core/consts/mathconsts.h"
#include "core/consts/worldaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/fifty.h"
#include "core/consts/oldnames.h"
#include "cg1/xmvmovie.h"
#include <xgraphics.h>
#include "core/maths.h"

// FUNCTION: 0x001c92c0
// One step of opening `file`; true once the movie has shown its first frame (or failed).
bool CXmvMovie::Open(SMovieHeap *heap, DWORD flags, const char *file, float frameTime)
{
    switch (m_state) {
    case MOVIESTATE_OPENING:
    case MOVIESTATE_CLOSED: {
        m_44 = frameTime;
        m_flags = flags;
        DWORD decoderFlags = 0;
        if (flags & 2)
            decoderFlags = 1;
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
