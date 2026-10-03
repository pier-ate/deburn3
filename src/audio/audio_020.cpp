// Music player (CMusicPlayer at 0x004115E8; provisional; config/tu_split.csv tu 415,
// 0x152E00-0x155720, .CRT$XCU segment 396; header blocks H1 H2 H3 H5 H4).
// Only the small methods are decompiled so far. The layout is include/audio/musicplayerdata.h.
#include "core/hconst/h1.h"
#include "core/hconst/h2.h"
#include <stdio.h>
#include "audio/musicplayerdata.h"
#include "camera/tracktables.h"

// TU-local copy of a pooled constant (initialised by 0x2BE780).
static float kSongSizeScale = 46.439910888671875f;

// FUNCTION: 0x001538d0
bool CMusicPlayerImpl::Func_1538D0()
{
    if (m_useStream)
        return m_streamState == 2 ? true : false;
    return true;
}

// FUNCTION: 0x00153580
int CMusicPlayerImpl::Func_153580()
{
    if (m_useStream) {
        if (m_streamObj)
            return m_streamObj->m_rate * m_streamObj->m_packetsDone;
        return 0;
    }
    return (int)((float)m_stream.m_00 * kSongSizeScale);
}

// FUNCTION: 0x00153890
bool CMusicPlayerImpl::Func_153890()
{
    if (m_useStream)
        return m_564_0;
    int state = m_stream.m_state;
    if (state == MUSIC_PLAYING || state == MUSIC_DECODER)
        return true;
    if (state == MUSIC_OPENING && (m_stream.m_flags & MUSICF_DECODER))
        return true;
    return false;
}

// FUNCTION: 0x001532d0
void CMusicPlayerImpl::Func_1532D0()
{
    if (m_554 != -1) {
        m_566 = true;
        m_564_0 = 1;
        if (m_useStream) {
            if (m_streamState == 6)
                ((CMusicPlayer *)this)->Func_153230();
        } else
            m_stream.Resume();
    }
}

// FUNCTION: 0x00154370
void CMusicPlayerImpl::ReleaseHandle()
{
    if (m_handle) {
        if (m_handle->IsActive())
            m_handle->Stop();
    }
    m_handle = 0;
    m_flags618 &= ~4u;
}

// FUNCTION: 0x001552e0
void CMusicPlayer::Func_1552E0()
{
    CMusicPlayerImpl *self = (CMusicPlayerImpl *)this;
    if (self->m_streamObj2) {
        self->m_streamObj2->Stop();
        self->m_streamObj2->Close();
        g_audioStreamPool.Free(self->m_streamObj2);
        self->m_streamObj2 = 0;
    }
    self->m_56c = false;
}

// FUNCTION: 0x001553d0 (NONMATCHING the RNG step: the game loads the high half (movsx [a+2]) before a and b using EAX/EDX only, ours loads b first and spends ESI on a; the rest matches; tried: CRandom::Int(), high half first, local v, assign through a, hi in a local, ShuffleBytes arg order)
void CMusicPlayer::Func_1553D0()
{
    CMusicPlayerImpl *self = (CMusicPlayerImpl *)this;
    self->m_615 = (unsigned char)(g_rand4A1BE0.Int() % sizeof(self->m_order));
    ShuffleBytes(sizeof(self->m_order), self->m_order);
}

// FUNCTION: 0x00155060
void __stdcall BuildTrackBankPath(CgsID track, char *path)
{
    sprintf(path, "%s%s%s%s", g_bankDir, g_bankLanguage[g_language],
            g_bankRegion[GetTrackRegion(FindTrackIndex(track))], g_bankExt);
}
