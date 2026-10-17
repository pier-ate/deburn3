// Music stream (provisional; config/tu_split.csv tu 416, 0x155720-0x155FD0, .CRT$XCU segment 397;
// header blocks H1 H2).
#include "core/hconst/h1.h"
#include "core/hconst/h2.h"
#include <math.h>
#include "audio/musicstream.h"
#include "core/rdataconst.h"


// Linear gain to DirectSound millibels; silence below 1e-5.
static inline LONG GainToMillibels(float gain)
{
    if (gain > 1e-5) {
        float db = log10(gain) * g_k3A7950;     // decibels
        return (LONG)(db * g_k3A2928);
    }
    return DSBVOLUME_MIN;
}

// Link-only (RULES p572, esc227): the harness escapes both; in the final link Init 0x155720 popped EDI
// right after the rep stosd instead of with ESI before the g_musicRandom seed stores (game). /OPT:REF drops it.
__declspec(selectany) void *volatile g_linkEscapeMusic[] = { &g_musicRandom, &g_musicBufferClaimed };

// FUNCTION: 0x00155720
void CMusicStream::Init()
{
    DSSTREAMDESC desc = { 0 };
    WAVEFORMATEX format = { 0 };
    XSOUNDTRACK_DATA data = { 0 };
    format.wBitsPerSample = 16;
    desc.dwMaxAttachedPackets = MUSIC_PACKETS;
    desc.dwFlags = 0;
    format.wFormatTag = WAVE_FORMAT_PCM;
    format.nChannels = 2;
    format.nSamplesPerSec = 44100;
    format.nBlockAlign = 4;
    format.nAvgBytesPerSec = 44100 * 4;
    desc.lpwfxFormat = &format;
    desc.lpfnCallback = PacketDone;
    desc.lpvContext = this;
    DirectSoundCreateStream(&desc, &m_stream);

    m_mixPairs[0].dwMixBin = DSMIXBIN_FRONT_LEFT;
    m_mixPairs[1].dwMixBin = DSMIXBIN_FRONT_RIGHT;
    m_mixPairs[2].dwMixBin = DSMIXBIN_BACK_LEFT;
    m_mixPairs[3].dwMixBin = DSMIXBIN_BACK_RIGHT;
    m_mixPairs[4].dwMixBin = DSMIXBIN_FRONT_CENTER;
    m_mixPairs[5].dwMixBin = DSMIXBIN_LOW_FREQUENCY;
    m_mixBins.dwMixBinCount = 6;
    m_mixBins.lpMixBinVolumePairs = m_mixPairs;
    m_stream->SetMixBins(&m_mixBins);
    SetMixLevels(1.0f, 0.83f, 0.0f, 0.14f);
    m_stream->SetHeadroom(0);

    BYTE *buffer;
    if (g_musicBufferOwner >= 0 && g_musicBufferOwner != g_localOwnerId) {
        buffer = 0;
    } else if (g_musicBufferClaimed) {
        buffer = 0;
    } else {
        buffer = g_musicBuffer;
        g_musicBufferClaimed = -1;
    }
    m_buffer = buffer;
    m_bc = g_musicBufferSize;

    HANDLE find = XFindFirstSoundtrack(&data);
    if (find != INVALID_HANDLE_VALUE) {
        do
            m_numSoundtracks++;
        while (XFindNextSoundtrack(find, &data));
        XFindClose(find);
    }

    memset(m_packetStatus, 0, sizeof(m_packetStatus));
    m_decoder = 0;
    m_soundtrack = 0;
    m_song = 0;
    m_flags = 0;
    m_00 = 0;
    m_file = 0;
    m_fileHandle = INVALID_HANDLE_VALUE;
    m_state = MUSIC_IDLE;
    m_mode = 1;
    m_volume = 0.0f;
    g_musicRandom.b = 0x02B9D6F8;
    g_musicRandom.a = 0xFD462907;
}


// FUNCTION: 0x00155900  (NONMATCHING: the game keeps a zero in EBP across the switch and shapes the free-packet search differently; the state logic lines up)
// The stream's state machine, run every frame; ends by applying the volume. Recursive, so it
// keeps the declared thiscall convention.
void CMusicStream::Update()
{
    switch (m_state) {
    case MUSIC_OPENING: {
        int status = m_file->Poll();
        if (status == 2)
            break;
        if (m_flags & MUSICF_REOPEN) {
            if (status == 1)
                m_file->Close();
            m_flags &= ~(MUSICF_REOPEN | MUSICF_CLOSE);
            m_file = 0;
            m_fileHandle = INVALID_HANDLE_VALUE;
            m_state = MUSIC_IDLE;
            OpenSong(m_song);
            break;
        }
        if (m_flags & MUSICF_CLOSE) {
            if (status == 1)
                m_file->Close();
            m_file = 0;
            m_fileHandle = INVALID_HANDLE_VALUE;
            m_state = MUSIC_IDLE;
            m_flags &= ~MUSICF_CLOSE;
            break;
        }
        m_fileHandle = m_file->m_handle;
        m_state = MUSIC_IDLE;
        if (!(m_flags & MUSICF_DECODER))
            break;
        CreateDecoder();
    }
    // fall through
    case MUSIC_DECODER:
        if (!m_decoder)
            break;
        if (m_flags & MUSICF_STOPPED) {
            m_state = MUSIC_CLOSING;
            Update();
            break;
        }
        m_state = MUSIC_PLAYING;
        // fall through
    case MUSIC_PLAYING: {
        m_decoder->DoWork();
        DWORD status;
        m_decoder->GetStatus(&status);
        if (!(status & XMO_STATUSF_ACCEPT_OUTPUT_DATA))
            break;
        for (int submitted = 0;; submitted++) {
            int i = 0;
            while (m_packetStatus[i] == XMEDIAPACKET_STATUS_PENDING)
                if (++i >= MUSIC_PACKETS)
                    goto done;
            if (submitted >= 4)
                break;
            XMEDIAPACKET packet = { 0 };
            packet.pvBuffer = m_buffer + i * MUSIC_PACKET_SIZE;
            packet.dwMaxSize = MUSIC_PACKET_SIZE;
            packet.pdwCompletedSize = &m_decoded;
            if (FAILED(m_decoder->Process(0, &packet)))
                break;
            if (!m_decoded) {
                Stop();
                OpenSong(g_musicPlayer.NextSong());
                if (m_mode == 3 || (m_flags & MUSICF_LOOP))
                    Resume();
                break;
            }
            packet.pdwStatus = &m_packetStatus[i];
            packet.pdwCompletedSize = 0;
            packet.pContext = 0;
            if (m_stream->Process(&packet, 0) != 0)
                break;
        }
    done:
        break;
    }
    case MUSIC_CLOSING:
        m_decoder->Release();
        m_decoder = 0;
        m_file->Close();
        m_file = 0;
        m_00 = 0;
        m_fileHandle = INVALID_HANDLE_VALUE;
        m_state = MUSIC_IDLE;
        m_flags &= ~(MUSICF_STOPPED | 0x10);
        break;
    }
    SetVolume(m_volume * g_musicVolumeScale);
}

// FUNCTION: 0x00155bb0
void CMusicStream::Resume()
{
    if (!m_file)
        OpenSong(g_musicPlayer.NextSong());
    if (!m_decoder)
        CreateDecoder();
    m_flags &= ~(0x02 | 0x04 | 0x10);
    IDirectSoundStream_Pause(m_stream, DSSTREAMPAUSE_RESUME);
}

// FUNCTION: 0x00155c00
void CMusicStream::Stop()
{
    m_stream->Discontinuity();
    IDirectSoundStream_FlushEx(m_stream, 0, DSSTREAMFLUSHEX_ASYNC | DSSTREAMFLUSHEX_ENVELOPE);
    if (m_decoder) {
        m_state = MUSIC_CLOSING;
    } else if (m_state == MUSIC_DECODER) {
        m_flags |= MUSICF_STOPPED;
    } else if (m_state == MUSIC_OPENING) {
        m_flags |= MUSICF_CLOSE;
        m_file->Cancel();
    } else {
        if (m_file) {
            m_file->Close();
            m_file = 0;
            m_fileHandle = INVALID_HANDLE_VALUE;
        }
        m_state = MUSIC_IDLE;
    }
    m_flags &= ~(0x02 | 0x04 | 0x10 | 0x20);
    Update();
}

// FUNCTION: 0x00155ca0
// Packet completion callback of the stream: counts finished packets.
void __stdcall CMusicStream::PacketDone(LPVOID context, LPVOID packetContext, DWORD status)
{
    (*(int *)context)++;
}

// FUNCTION: 0x00155cb0
void CSoundtrackInfo::Load(int index)
{
    XSOUNDTRACK_DATA data;
    HANDLE find = XFindFirstSoundtrack(&data);
    for (; index; index--)
        XFindNextSoundtrack(find, &data);
    XFindClose(find);
    m_id = data.uSoundtrackId;
    m_songCount = data.uSongCount;
    m_length = data.uSoundtrackLength;
    m_4c = 0;
    m_54 = false;
    memcpy(m_name, data.szName, sizeof(m_name));
}

// FUNCTION: 0x00155d20
bool CMusicStream::Play(const CMusicSongId *id, int song, int mode)
{
    if (m_state != MUSIC_IDLE)
        return false;
    m_mode = mode;
    m_soundtrack = id->m_soundtrack;
    m_ac = id->m_b0;
    OpenSong(song);
    return true;
}

// FUNCTION: 0x00155d60
void CMusicStream::OpenSong(int song)
{
    m_song = song;
    if (m_state == MUSIC_OPENING) {
        m_flags = (m_flags & ~MUSICF_CLOSE) | MUSICF_REOPEN;
        return;
    }
    m_file = ((CDvdDevice *)g_fileDevice)->OpenSong(m_soundtrack, song);
    m_state = MUSIC_OPENING;
}

// FUNCTION: 0x00155db0
void CMusicStream::CreateDecoder()
{
    WMAXMODECODERPARAMETERS params = { 0 };
    if (m_state == MUSIC_OPENING) {
        m_flags |= MUSICF_DECODER;
        return;
    }
    params.hFile = m_fileHandle;
    params.dwLookaheadBufferSize = 0x10000;
    XWmaDecoderCreateMediaObject(&params, &m_decoder);
    m_state = MUSIC_DECODER;
}

// FUNCTION: 0x00155e10
void CMusicStream::SetMixLevels(float front, float rear, float centre, float sub)
{
    m_mixPairs[0].lVolume = GainToMillibels(front);
    m_mixPairs[1].lVolume = GainToMillibels(front);
    m_mixPairs[2].lVolume = GainToMillibels(rear);
    m_mixPairs[3].lVolume = GainToMillibels(rear);
    m_mixPairs[4].lVolume = GainToMillibels(centre);
    m_mixPairs[5].lVolume = GainToMillibels(sub);
    IDirectSoundStream_SetMixBinVolumes(m_stream, &m_mixBins);
}

// FUNCTION: 0x00155f70  (NONMATCHING: harness artifact only: build/map/functions.csv gives this function 0xFFE bytes, so the tail jump to the adjacent XDK stub counts as internal; the code is identical)
void CMusicStream::SetVolume(float gain)
{
    IDirectSoundStream_SetVolume(m_stream, GainToMillibels(gain));
}

// ==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
// Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
// address order; .bss in predicted name-hash order (docs/research/bss-order.md).
CRandom g_musicRandom;                                   // 0x0047a080
// ==== end datadefs ====
