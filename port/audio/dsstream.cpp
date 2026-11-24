// PC port: Xbox DirectSound streams (the EA Trax music, movie soundtracks, user soundtracks) on the port mixer
// (port/include/port/audio.h). Each submitted XMEDIAPACKET is decoded (PCM 8/16-bit, or Xbox ADPCM 0x69) and queued
// on a mixer voice; when the mixer has played it, the packet completes: *pdwCompletedSize, *pdwStatus = 0
// (XMEDIAPACKET_STATUS_SUCCESS), then the stream callback or the completion event, as on the Xbox. Completions are
// delivered on the game's thread, from every call into the stream API (the game polls GetStatus each frame); on the
// Xbox they come from a DPC. Flushed packets complete with XMEDIAPACKET_STATUS_FLUSHED (E_ABORT).
//
// Volume (millibels), headroom (millibels of attenuation, 0..10000) and the mix bins: the front left / right bin
// volumes become the voice's left / right gains; the centre bin is folded into both at -3 dB; rear and LFE bins
// are dropped (stereo output). Frequency: SetFrequency changes the playback rate.
#include <xtl.h>

#include <port/audio.h>

#include <stdio.h>
#include <stdlib.h>

#include <deque>
#include <vector>

namespace {

bool Trace()
{
    static int on = -1;
    if (on < 0)
        on = getenv("B3_AUDIOLOG") != NULL;
    return on != 0;
}

struct Stream : IDirectSoundStream {
    DSSTREAMDESC desc;
    WAVEFORMATEX fmt;
    paudio::Voice *voice;
    std::deque<XMEDIAPACKET> pending;   // submitted, not completed, in order
    uint32_t nextToken, firstToken;     // token of pending.front() = firstToken
    bool paused;
    LONG volume, headroom;
    float mixLeft, mixRight;
    std::vector<int16_t> scratch;
};

void Complete(Stream *s, const XMEDIAPACKET &p, DWORD status)
{
    if (p.pdwCompletedSize)
        *p.pdwCompletedSize = status == 0 ? p.dwMaxSize : 0;
    if (p.pdwStatus)
        *p.pdwStatus = status;
    if (s->desc.lpfnCallback)
        s->desc.lpfnCallback(s->desc.lpvContext, p.pContext, status);
    else if (p.hCompletionEvent)
        SetEvent(p.hCompletionEvent);
}

void Service(Stream *s)
{
    paudio::Done done[64];
    int n;
    while ((n = paudio::VoicePollDone(s->voice, done, 64)) > 0) {
        for (int i = 0; i < n && !s->pending.empty(); i++) {
            XMEDIAPACKET p = s->pending.front();
            s->pending.pop_front();
            s->firstToken++;
            Complete(s, p, done[i].flushed ? (DWORD)E_ABORT : 0);
        }
    }
}

void ApplyGain(Stream *s)
{
    float g = paudio::MillibelsToGain(s->volume) * paudio::MillibelsToGain(-s->headroom);
    paudio::VoiceSetVolume(s->voice, g);
    paudio::VoiceSetGains(s->voice, s->mixLeft, s->mixRight);
}

void ApplyFormat(Stream *s)
{
    paudio::VoiceSetFormat(s->voice, s->fmt.nChannels ? s->fmt.nChannels : 2,
                           s->fmt.nSamplesPerSec ? s->fmt.nSamplesPerSec : 44100);
}

// Decodes a packet's bytes in the stream's format to PCM16 frames in s->scratch; returns the frame count.
uint32_t Decode(Stream *s, const void *data, DWORD bytes)
{
    int ch = s->fmt.nChannels > 1 ? 2 : 1;
    if (s->fmt.wFormatTag == 0x69) {   // WAVE_FORMAT_XBOX_ADPCM
        uint32_t frames = paudio::XboxAdpcmFrames(bytes, ch);
        s->scratch.resize((size_t)frames * ch);
        return paudio::XboxAdpcmDecode((const uint8_t *)data, bytes, ch, s->scratch.data());
    }
    if (s->fmt.wBitsPerSample == 8) {
        uint32_t frames = bytes / ch;
        s->scratch.resize((size_t)frames * ch);
        for (uint32_t i = 0; i < frames * ch; i++)
            s->scratch[i] = (int16_t)((((const uint8_t *)data)[i] - 128) << 8);
        return frames;
    }
    uint32_t frames = bytes / (2 * ch);
    s->scratch.assign((const int16_t *)data, (const int16_t *)data + (size_t)frames * ch);
    return frames;
}

} // namespace

extern "C" {
HRESULT WINAPI DirectSoundCreateStream(LPCDSSTREAMDESC d, LPDIRECTSOUNDSTREAM *out)
{
    Stream *s = new Stream();
    s->desc = *d;
    if (d->lpwfxFormat)
        s->fmt = *d->lpwfxFormat;
    s->voice = paudio::VoiceCreate(s->fmt.nChannels ? s->fmt.nChannels : 2,
                                   s->fmt.nSamplesPerSec ? s->fmt.nSamplesPerSec : 44100);
    s->paused = false;
    s->volume = 0;
    s->headroom = 0;
    s->mixLeft = s->mixRight = 1.0f;
    s->nextToken = s->firstToken = 0;
    ApplyGain(s);
    if (Trace())
        fprintf(stderr, "audio: DirectSoundCreateStream %p: tag 0x%x %d ch %lu Hz, %lu packets\n", (void *)s,
                s->fmt.wFormatTag, s->fmt.nChannels, (unsigned long)s->fmt.nSamplesPerSec,
                (unsigned long)d->dwMaxAttachedPackets);
    *out = s;
    return S_OK;
}

ULONG WINAPI IDirectSoundStream_Release(LPDIRECTSOUNDSTREAM ps)
{
    Stream *s = (Stream *)ps;
    paudio::VoiceFlush(s->voice);
    Service(s);
    paudio::VoiceDestroy(s->voice);
    delete s;
    return 0;
}

HRESULT WINAPI IDirectSoundStream_GetStatus(LPDIRECTSOUNDSTREAM ps, LPDWORD status)
{
    Stream *s = (Stream *)ps;
    Service(s);
    DWORD max = s->desc.dwMaxAttachedPackets ? s->desc.dwMaxAttachedPackets : 1;
    DWORD st = s->pending.size() < max ? XMO_STATUSF_ACCEPT_INPUT_DATA : 0;
    if (!s->pending.empty())
        st |= s->paused ? 0x00020000 : 0x00010000;   // DSSTREAMSTATUS_PAUSED / DSSTREAMSTATUS_PLAYING
    *status = st;
    return S_OK;
}

HRESULT WINAPI IDirectSoundStream_Process(LPDIRECTSOUNDSTREAM ps, LPCXMEDIAPACKET in, LPCXMEDIAPACKET)
{
    Stream *s = (Stream *)ps;
    Service(s);
    if (in->pdwStatus)
        *in->pdwStatus = XMEDIAPACKET_STATUS_PENDING;
    uint32_t frames = Decode(s, in->pvBuffer, in->dwMaxSize);
    if (Trace() && (s->nextToken < 4 || s->nextToken % 256 == 0)) {
        int peak = 0;
        for (size_t i = 0; i < s->scratch.size(); i++)
            peak = abs(s->scratch[i]) > peak ? abs(s->scratch[i]) : peak;
        fprintf(stderr, "audio: stream %p packet %u: %lu bytes, %u frames, peak %d, volume %ld mB, paused %d\n",
                (void *)s, s->nextToken, (unsigned long)in->dwMaxSize, frames, peak, s->volume, s->paused);
    }
    s->pending.push_back(*in);
    paudio::VoiceQueue(s->voice, s->scratch.data(), frames, s->nextToken++);
    return S_OK;
}

HRESULT WINAPI IDirectSoundStream_Discontinuity(LPDIRECTSOUNDSTREAM ps) { Service((Stream *)ps); return S_OK; }

HRESULT WINAPI IDirectSoundStream_SetFormat(LPDIRECTSOUNDSTREAM ps, LPCWAVEFORMATEX f)
{
    Stream *s = (Stream *)ps;
    if (f) {
        s->fmt = *f;
        ApplyFormat(s);
    }
    return S_OK;
}

HRESULT WINAPI IDirectSoundStream_SetFrequency(LPDIRECTSOUNDSTREAM ps, DWORD hz)
{
    Stream *s = (Stream *)ps;
    if (hz && s->fmt.nSamplesPerSec)
        paudio::VoiceSetPitch(s->voice, (float)hz / s->fmt.nSamplesPerSec);
    return S_OK;
}

HRESULT WINAPI IDirectSoundStream_SetVolume(LPDIRECTSOUNDSTREAM ps, LONG v)
{
    Stream *s = (Stream *)ps;
    Service(s);
    s->volume = v;
    ApplyGain(s);
    return S_OK;
}

HRESULT WINAPI IDirectSoundStream_SetHeadroom(LPDIRECTSOUNDSTREAM ps, DWORD h)
{
    Stream *s = (Stream *)ps;
    s->headroom = (LONG)h;
    ApplyGain(s);
    return S_OK;
}

HRESULT WINAPI IDirectSoundStream_SetMixBins(LPDIRECTSOUNDSTREAM, LPCDSMIXBINS) { return S_OK; }

HRESULT WINAPI IDirectSoundStream_SetMixBinVolumes(LPDIRECTSOUNDSTREAM ps, LPCDSMIXBINS bins)
{
    Stream *s = (Stream *)ps;
    Service(s);
    if (!bins || !bins->lpMixBinVolumePairs)
        return S_OK;
    float left = 0, right = 0, centre = 0;
    for (DWORD i = 0; i < bins->dwMixBinCount; i++) {
        const DSMIXBINVOLUMEPAIR &p = bins->lpMixBinVolumePairs[i];
        float g = paudio::MillibelsToGain(p.lVolume);
        if (p.dwMixBin == DSMIXBIN_FRONT_LEFT)
            left = g;
        else if (p.dwMixBin == DSMIXBIN_FRONT_RIGHT)
            right = g;
        else if (p.dwMixBin == DSMIXBIN_FRONT_CENTER)
            centre = g;
    }
    s->mixLeft = left + centre * 0.7071f;
    s->mixRight = right + centre * 0.7071f;
    ApplyGain(s);
    return S_OK;
}

HRESULT WINAPI IDirectSoundStream_Pause(LPDIRECTSOUNDSTREAM ps, DWORD pause)
{
    Stream *s = (Stream *)ps;
    Service(s);
    s->paused = pause == DSSTREAMPAUSE_PAUSE;
    paudio::VoiceSetPaused(s->voice, s->paused);
    return S_OK;
}

HRESULT WINAPI IDirectSoundStream_PauseEx(LPDIRECTSOUNDSTREAM ps, REFERENCE_TIME, DWORD pause)
{
    return IDirectSoundStream_Pause(ps, pause);
}

HRESULT WINAPI IDirectSoundStream_FlushEx(LPDIRECTSOUNDSTREAM ps, REFERENCE_TIME, DWORD)
{
    Stream *s = (Stream *)ps;
    paudio::VoiceFlush(s->voice);
    Service(s);
    return S_OK;
}

HRESULT WINAPI IDirectSoundStream_Flush(LPDIRECTSOUNDSTREAM ps) { return IDirectSoundStream_FlushEx(ps, 0, 0); }
}
