// PC port: the Xbox's DirectSound device and sound buffers (port/include/dsound.h) on the port mixer
// (port/include/port/audio.h). RenderWare Audio's original source (src/renderware/audio) calls them; it computes
// distance, pan and Doppler itself, so nothing here has a position. What each call does was read in the game's DSOUND
// section (addresses at the functions); docs/research/pc-port.md "RenderWare Audio" has the summary.
//
// Not the console's: the resampling filter (linear here), and the effects (port/audio/gpfx.cpp). Not there at all,
// because the game never asks for it: buffers that DirectSound positions itself (DSBCAPS_CTRL3D), DSBCAPS_MIXIN
// submixes, and formats other than 8 or 16 bit PCM with one or two channels.
//
// $B3_AUDIO_VOICELOG=<file>: what every buffer was told, one line per buffer and RwaEndFrame in which that changed.
// $B3_AUDIO_FXIN=0: silences the buffers that play an effect's output (the player's engine).
#include <dsound.h>

#include <port/audio.h>
#include <port/window.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include <string>
#include <vector>

struct IDirectSoundBuffer {
    ULONG refs;
    DWORD flags;                      // DSBCAPS_*
    unsigned number;                  // in the order of creation, for the log
    paudio::Voice *voice;
    WAVEFORMATEX format;
    const BYTE *data;
    DWORD dataBytes;
    DWORD playStart, playLength;      // bytes in data
    DWORD loopStart, loopLength;      // bytes in the play region
    DWORD savedPosition;              // bytes in the play region: where Play begins
    LONG pitch;                       // 1/4096 octave above 48 kHz
    LONG volume, headroom;            // hundredths of a dB
    int numBins;
    BYTE bins[DSMIXBIN_ASSIGNMENT_MAX];
    LONG binVolumes[DSMIXBIN_COUNT];  // by the bin's number, not by the place in the list
    DWORD inputBin;                   // DSBCAPS_FXIN
    IDirectSoundBuffer *output;
    // what the program plays (PortAudioVoiceWave, PortAudioVoicePlace), and the log
    const void *wave;
    std::string name;
    std::string logged, events, place;
    uint32_t loggedEnds;
};

struct IDirectSound {
    ULONG refs;
    std::vector<BYTE> image;
    std::vector<DWORD> desc;          // a DSEFFECTIMAGEDESC
    struct EffectWrite { int effect, offset; std::vector<BYTE> data; };
    std::vector<EffectWrite> deferred;
};

namespace {

const HRESULT kBadRegion = (HRESULT)0x88780032;   // DSOUND's answer to a region outside the data (0x2F5D10, 0x2F4B58)

std::vector<IDirectSoundBuffer *> s_buffers;      // in the order of creation
unsigned s_created;
FILE *s_log;
unsigned s_works;

struct MixerGuard {
    MixerGuard() { paudio::MixerLock(); }
    ~MixerGuard() { paudio::MixerUnlock(); }
};

void Once(bool &told, const char *what)
{
    if (!told)
        fprintf(stderr, "deburn3: audio: DirectSound: %s is not supported\n", what);
    told = true;
}

bool Playing(const IDirectSoundBuffer *b) { return !b->inputBin && paudio::VoiceRegion(b->voice)->playing; }

void Event(IDirectSoundBuffer *b, const char *text)
{
    if (s_log)
        (b->events += ' ') += text;
}

// CDirectSoundBuffer's frequency (0x2F5A36, XAudioCalculatePitch 0x2F424C, RatioToPitch 0x2F9DE9): the hardware takes
// a pitch in 1/4096 octaves, rounded to the nearest; 0 Hz means the format's own rate.
LONG FrequencyToPitch(DWORD frequency)
{
    if (frequency == 48000 || !frequency)
        return 0;
    return lrint(4096.0 * log2((double)(frequency * 2.0833333e-05f)));
}

// 0x2FA9F9: the voice's pitch and that of the buffer it plays into, clamped to 16 bits' lower and 2 octaves' upper end
void ApplyPitch(IDirectSoundBuffer *b)
{
    LONG pitch = b->pitch + (b->output ? b->output->pitch : 0);
    pitch = pitch < DSBPITCH_MIN ? DSBPITCH_MIN : pitch > DSBPITCH_MAX ? DSBPITCH_MAX : pitch;
    paudio::VoiceSetPitch(b->voice, (float)exp2(pitch / 4096.0));
}

// 0x2FA7A5: a bin's attenuation in 1/64 dB, 12 bits. The sum is taken as an unsigned number: a positive total does not
// amplify, it is as silent as -64 dB.
DWORD Attenuation(const IDirectSoundBuffer *b, int bin)
{
    DWORD a = (DWORD)((b->headroom - b->volume - b->binVolumes[bin]) * 64 / 100);
    return a > 0xFFF ? 0xFFF : a;
}

void ApplyVolumes(IDirectSoundBuffer *b)
{
    static int fxin = -1;
    if (fxin < 0) {
        const char *e = getenv("B3_AUDIO_FXIN");
        fxin = !(e && *e == '0');
    }
    paudio::BinGain gains[DSMIXBIN_ASSIGNMENT_MAX];
    for (int i = 0; i < b->numBins; i++) {
        DWORD a = Attenuation(b, b->bins[i]);
        gains[i].bin = b->bins[i];
        gains[i].gain = a == 0xFFF || (b->inputBin && !fxin) ? 0.0f : (float)pow(10.0, a / -1280.0);
    }
    paudio::VoiceSetMixBins(b->voice, gains, b->numBins);
}

// IncludeSubMixBin 0x2F4734: a buffer with an output plays into that buffer's input bin, once per channel; the bin goes
// behind the others, or in the last places if there are eight.
void IncludeOutputBin(IDirectSoundBuffer *b)
{
    BYTE bin = (BYTE)b->output->inputBin;
    int have = 0, channels = b->format.nChannels;
    for (int i = 0; i < b->numBins; i++)
        have += b->bins[i] == bin;
    int missing = channels - have;
    if (missing <= 0)
        return;
    if (b->numBins + missing > DSMIXBIN_ASSIGNMENT_MAX)
        b->numBins = DSMIXBIN_ASSIGNMENT_MAX - missing;
    while (missing-- > 0)
        b->bins[b->numBins++] = bin;
}

void AssignBins(IDirectSoundBuffer *b, LPCDSMIXBINS bins)
{
    static const DSMIXBINVOLUMEPAIR kStereo[] = {{DSMIXBIN_FRONT_LEFT, 0}, {DSMIXBIN_FRONT_RIGHT, 0}};
    static const DSMIXBINS kDefault = {2, kStereo}, kNone = {0, NULL};
    if (!bins)   // the lists at 0x2FEF8C by channels, for one or two of them; none with an output (0x2FEF9C)
        bins = b->output ? &kNone : &kDefault;
    b->numBins = 0;
    for (DWORD i = 0; i < bins->dwMixBinCount && i < DSMIXBIN_ASSIGNMENT_MAX; i++) {
        DWORD bin = bins->lpMixBinVolumePairs[i].dwMixBin;
        if (bin >= paudio::BIN_COUNT)
            continue;
        b->bins[b->numBins++] = (BYTE)bin;
        b->binVolumes[bin] = bins->lpMixBinVolumePairs[i].lVolume;
    }
    if (b->output)
        IncludeOutputBin(b);
    ApplyVolumes(b);
}

DWORD BlockAlign(const IDirectSoundBuffer *b) { return b->format.nBlockAlign ? b->format.nBlockAlign : 2; }

DWORD Position(const IDirectSoundBuffer *b)
{
    if (!Playing(b))
        return b->savedPosition;
    return (DWORD)paudio::VoiceRegion(b->voice)->pos * BlockAlign(b);
}

// the regions as the mixer has them, in frames from the play region's start (0x2FBD5D)
void ApplyRegion(IDirectSoundBuffer *b)
{
    DWORD align = BlockAlign(b);
    paudio::Region *r = paudio::VoiceRegion(b->voice);
    r->data = b->data ? b->data + b->playStart : NULL;
    r->bits = b->format.wBitsPerSample;
    r->end = b->playLength / align;
    r->loopStart = b->loopStart / align;
    r->loopEnd = (b->loopStart + b->loopLength) / align;
}

// 0x2FC5F5: the position stays, and a later Play goes on from there
void Stop(IDirectSoundBuffer *b)
{
    if (!Playing(b))
        return;
    b->savedPosition = Position(b);
    paudio::Region *r = paudio::VoiceRegion(b->voice);
    r->playing = false;
    r->pos = 0;
    Event(b, "STOP");
}

// 0x2FC4DC
void Play(IDirectSoundBuffer *b, DWORD flags)
{
    paudio::Region *r = paudio::VoiceRegion(b->voice);
    bool looping = (flags & DSBPLAY_LOOPING) != 0;
    ApplyRegion(b);
    if (r->playing && !(flags & DSBPLAY_FROMSTART)) {
        r->looping = looping;
        return;
    }
    char text[64];
    r->pos = flags & DSBPLAY_FROMSTART ? 0 : b->savedPosition / BlockAlign(b);
    b->savedPosition = 0;
    r->looping = looping && r->loopEnd > r->loopStart;
    r->playing = r->data && r->end > 0;
    sprintf(text, "%s@%lu", looping ? "LOOP" : "PLAY", (unsigned long)r->pos);
    Event(b, text);
}

void SetRegions(IDirectSoundBuffer *b, DWORD playStart, DWORD playLength)
{
    bool playing = Playing(b), looping = playing && paudio::VoiceRegion(b->voice)->looping;
    b->playStart = playStart;
    b->playLength = playLength;
    b->loopStart = 0;
    b->loopLength = playLength;
    b->savedPosition = 0;
    ApplyRegion(b);
    if (playing)
        Play(b, DSBPLAY_FROMSTART | (looping ? DSBPLAY_LOOPING : 0));
}

void Log()
{
    unsigned long frame = PortFrameNumber();
    char line[1024];
    for (IDirectSoundBuffer *b : s_buffers) {
        int n = 0;
        DWORD align = BlockAlign(b);
        LONG pitch = b->pitch + (b->output ? b->output->pitch : 0);
        if (!b->inputBin) {
            uint32_t ends = paudio::VoiceRegion(b->voice)->ends;
            if (ends != b->loggedEnds)
                b->events.insert(0, " END");
            b->loggedEnds = ends;
        }
        n += sprintf(line + n, " rate %.1f pitch %ld vol %ld head %ld bins", 48000.0 * exp2(pitch / 4096.0), pitch, b->volume,
                     b->headroom);
        for (int i = 0; i < b->numBins; i++)
            n += sprintf(line + n, " %d:%ld(-%.2fdB)", b->bins[i], b->binVolumes[b->bins[i]],
                         Attenuation(b, b->bins[i]) / 64.0);
        if (!b->inputBin)
            n += sprintf(line + n, " play %lu+%lu loop %lu+%lu", b->playStart / align, b->playLength / align,
                         b->loopStart / align, b->loopLength / align);
        // silent and unchanged buffers are not worth a line
        if (b->events.empty() && (b->logged == line || !(Playing(b) || b->inputBin)))
            continue;
        b->logged = line;
        fprintf(s_log, "%lu/%u #%u %s%s%s%s%s\n", frame, s_works, b->number, b->inputBin ? "(effect)" : b->name.c_str(),
                b->events.c_str(), line, b->place.empty() ? "" : " | ", b->place.c_str());
        b->events.clear();
    }
}

void CloseLog()
{
    if (s_log)
        fclose(s_log);
    s_log = NULL;
}

} // namespace

extern "C" {

// ---- what the original does not tell DirectSound (port/src/renderware/audio/xbox/rwavoice.c)
void PortAudioVoiceWave(LPDIRECTSOUNDBUFFER b, const void *wave, const char *name, int stream)
{
    if (b->wave == wave && b->name == (name ? name : stream ? "(stream)" : "?"))
        return;
    b->wave = wave;
    b->name = name ? name : stream ? "(stream)" : "?";
    // The volume dials (pc-port.md "Separate volumes"). RenderWare's streams are the title and crash music; the Crash
    // FM station idents (sound\Ident0..9.awd, one wave each with the name "ident") belong to the announcer; everything
    // else is GAME AUDIO.
    int category = stream                              ? paudio::CAT_MUSIC
                   : !_stricmp(b->name.c_str(), "ident") ? paudio::CAT_SPEECH
                                                       : paudio::CAT_GAME;
    paudio::VoiceSetCategory(b->voice, category);
}

// position and velocity in the axes of the listener that hears it, x to the right as DirectSound has it
void PortAudioVoicePlace(LPDIRECTSOUNDBUFFER b, const float *p, const float *v, float minDistance, float maxDistance, float rolloff,
                         float volume, float frequency)
{
    if (!s_log)
        return;
    char text[320];
    snprintf(text, sizeof text, "pos %.4f %.4f %.4f vel %.4f %.4f %.4f min %g max %g rolloff %.6f level %.6f hz %.3f", p[0], p[1],
             p[2], v[0], v[1], v[2], minDistance, maxDistance, rolloff, volume, frequency);
    b->place = text;
}

// ---- the device
HRESULT WINAPI DirectSoundCreate(LPGUID, LPDIRECTSOUND *out, void *)
{
    paudio::Start();
    IDirectSound *ds = new IDirectSound();
    ds->refs = 1;
    *out = ds;
    if (!s_log) {
        if (const char *path = getenv("B3_AUDIO_VOICELOG")) {
            s_log = fopen(path, "w");
            atexit(CloseLog);
        }
    }
    return S_OK;
}

// Once per RwaEndFrame.
void WINAPI DirectSoundDoWork(void)
{
    s_works++;
    if (s_log)
        Log();
    paudio::SyncDoWork();
}

void WINAPI DirectSoundUseLightHRTF(void) {}

ULONG WINAPI IDirectSound_Release(LPDIRECTSOUND ds)
{
    if (--ds->refs)
        return ds->refs;
    delete ds;
    return 0;
}

HRESULT WINAPI IDirectSound_CreateSoundBuffer(LPDIRECTSOUND, LPCDSBUFFERDESC desc, LPDIRECTSOUNDBUFFER *out, void *)
{
    static bool told3D, toldMixin, toldBin;
    *out = NULL;
    if (desc->dwFlags & DSBCAPS_CTRL3D) {
        Once(told3D, "a buffer with a position");
        return E_NOTIMPL;
    }
    if (desc->dwFlags & DSBCAPS_MIXIN) {
        Once(toldMixin, "a submix buffer");
        return E_NOTIMPL;
    }
    bool fxin = (desc->dwFlags & DSBCAPS_FXIN) != 0;
    if (fxin && (!desc->dwInputMixBin || desc->dwInputMixBin >= paudio::BIN_COUNT)) {
        Once(toldBin, "an effect's output in this bin");
        return E_INVALIDARG;
    }
    IDirectSoundBuffer *b = new IDirectSoundBuffer();
    b->refs = 1;
    b->flags = desc->dwFlags;
    b->number = ++s_created;
    if (fxin) {
        // 0x2FEF78: always one channel of 16 bits at 48 kHz. It plays while a buffer that has it as its output does
        // (0x2FBAC1 starts it with the first, 0x2FB6B6 stops it after the last).
        b->format.wFormatTag = WAVE_FORMAT_PCM;
        b->format.nChannels = 1;
        b->format.nSamplesPerSec = 48000;
        b->format.nAvgBytesPerSec = 96000;
        b->format.nBlockAlign = 2;
        b->format.wBitsPerSample = 16;
        b->inputBin = desc->dwInputMixBin;
        b->voice = paudio::VoiceCreateFxIn((int)desc->dwInputMixBin);
        paudio::VoiceSetFollowsSources(b->voice, true);
        b->headroom = 0;                               // 0x2F68B9
    } else {
        b->format.nChannels = 1;
        b->format.nBlockAlign = 2;
        b->format.wBitsPerSample = 16;
        b->voice = paudio::VoiceCreateRegion(1, 48000);
        b->headroom = DSBHEADROOM_DEFAULT_2D;          // 0x2F68B9
        if (desc->lpwfxFormat) {
            HRESULT hr = IDirectSoundBuffer_SetFormat(b, desc->lpwfxFormat);
            if (FAILED(hr)) {
                paudio::VoiceDestroy(b->voice);
                delete b;
                return hr;
            }
        }
    }
    AssignBins(b, desc->lpMixBins);
    s_buffers.push_back(b);
    *out = b;
    return S_OK;
}

HRESULT WINAPI IDirectSound_GetSpeakerConfig(LPDIRECTSOUND, LPDWORD config)
{
    *config = XGetAudioFlags();   // 0x2F430F
    return S_OK;
}

// 0x2F812F. The effects are native code (port/audio/gpfx.cpp); an image it does not know leaves the sound without them.
HRESULT WINAPI IDirectSound_DownloadEffectsImage(LPDIRECTSOUND ds, LPCVOID image, DWORD size, LPCDSEFFECTIMAGELOC,
                                                 LPDSEFFECTIMAGEDESC *desc)
{
    if (!paudio::GpLoadImage(image, size))
        fprintf(stderr, "deburn3: audio: the DSP effects image was not recognised: no effects\n");
    ds->image.assign((const BYTE *)image, (const BYTE *)image + size);
    if (!desc)
        return S_OK;
    // 0x2F7EC2 returns the image's own table of effects with addresses in place of offsets. Nothing on the PC reads the
    // segments (the one reader is the console's voice chat), so there is only an empty one.
    ds->desc.assign(sizeof(DSEFFECTIMAGEDESC) / 4, 0);
    *desc = (LPDSEFFECTIMAGEDESC)ds->desc.data();
    return S_OK;
}

HRESULT WINAPI IDirectSound_GetEffectData(LPDIRECTSOUND, DWORD effect, DWORD offset, LPVOID data, DWORD size)
{
    return paudio::GpGetEffectData((int)effect, (int)offset, data, (int)size) ? S_OK : E_INVALIDARG;
}

HRESULT WINAPI IDirectSound_SetEffectData(LPDIRECTSOUND ds, DWORD effect, DWORD offset, LPCVOID data, DWORD size, DWORD apply)
{
    if (apply & DSFX_DEFERRED) {
        const BYTE *p = (const BYTE *)data;
        ds->deferred.push_back({(int)effect, (int)offset, std::vector<BYTE>(p, p + size)});
    } else {
        paudio::GpSetEffectData((int)effect, (int)offset, data, (int)size);
    }
    return S_OK;
}

HRESULT WINAPI IDirectSound_CommitEffectData(LPDIRECTSOUND ds)
{
    MixerGuard g;   // all of them between two blocks
    for (const IDirectSound::EffectWrite &w : ds->deferred)
        paudio::GpSetEffectData(w.effect, w.offset, w.data.data(), (int)w.data.size());
    ds->deferred.clear();
    return S_OK;
}

HRESULT WINAPI IDirectSound_SetI3DL2Listener(LPDIRECTSOUND, LPCDSI3DL2LISTENER l, DWORD)
{
    paudio::I3DL2Listener p;
    p.room = l->lRoom;
    p.roomHF = l->lRoomHF;
    p.roomRolloff = l->flRoomRolloffFactor;
    p.decayTime = l->flDecayTime;
    p.decayHFRatio = l->flDecayHFRatio;
    p.reflections = l->lReflections;
    p.reflectionsDelay = l->flReflectionsDelay;
    p.reverb = l->lReverb;
    p.reverbDelay = l->flReverbDelay;
    p.diffusion = l->flDiffusion;
    p.density = l->flDensity;
    p.hfReference = l->flHFReference;
    paudio::GpSetI3DL2Listener(p);
    return S_OK;
}

// The listener concerns only buffers with a position (DSBCAPS_CTRL3D), which are refused above.
HRESULT WINAPI IDirectSound_EnableHeadphones(LPDIRECTSOUND, BOOL) { return S_OK; }
HRESULT WINAPI IDirectSound_SetOrientation(LPDIRECTSOUND, FLOAT, FLOAT, FLOAT, FLOAT, FLOAT, FLOAT, DWORD) { return S_OK; }
HRESULT WINAPI IDirectSound_SetPosition(LPDIRECTSOUND, FLOAT, FLOAT, FLOAT, DWORD) { return S_OK; }
HRESULT WINAPI IDirectSound_SetVelocity(LPDIRECTSOUND, FLOAT, FLOAT, FLOAT, DWORD) { return S_OK; }
HRESULT WINAPI IDirectSound_SetDistanceFactor(LPDIRECTSOUND, FLOAT, DWORD) { return S_OK; }
HRESULT WINAPI IDirectSound_SetDopplerFactor(LPDIRECTSOUND, FLOAT, DWORD) { return S_OK; }
HRESULT WINAPI IDirectSound_SetRolloffFactor(LPDIRECTSOUND, FLOAT, DWORD) { return S_OK; }
HRESULT WINAPI IDirectSound_CommitDeferredSettings(LPDIRECTSOUND) { return S_OK; }

HRESULT WINAPI IDirectSound_GetOutputLevels(LPDIRECTSOUND, LPDSOUTPUTLEVELS levels, BOOL)
{
    memset(levels, 0, sizeof *levels);   // nothing in the game asks
    return S_OK;
}

// ---- the buffers
ULONG WINAPI IDirectSoundBuffer_Release(LPDIRECTSOUNDBUFFER b)
{
    if (--b->refs)
        return b->refs;
    IDirectSoundBuffer *output = b->output;
    for (IDirectSoundBuffer *o : s_buffers)
        if (o->output == b)
            o->output = NULL;
    s_buffers.erase(std::remove(s_buffers.begin(), s_buffers.end(), b), s_buffers.end());
    paudio::VoiceDestroy(b->voice);
    delete b;
    if (output)
        IDirectSoundBuffer_Release(output);
    return 0;
}

// 0x2F62B1, 0x2F622B, 0x2FC806: stops the buffer; the pitch and the mix bins are the format's again
HRESULT WINAPI IDirectSoundBuffer_SetFormat(LPDIRECTSOUNDBUFFER b, LPCWAVEFORMATEX format)
{
    static bool told;
    if (format->wFormatTag != WAVE_FORMAT_PCM || format->nChannels < 1 || format->nChannels > 2 ||
        (format->wBitsPerSample != 8 && format->wBitsPerSample != 16)) {
        Once(told, "a format other than PCM of 8 or 16 bits with one or two channels");
        return E_INVALIDARG;
    }
    paudio::VoiceSetFormat(b->voice, format->nChannels, 48000);
    {
        MixerGuard g;
        Stop(b);
        b->format = *format;
        b->format.nBlockAlign = (WORD)(format->nChannels * format->wBitsPerSample / 8);
        ApplyRegion(b);
    }
    b->pitch = FrequencyToPitch(format->nSamplesPerSec);
    ApplyPitch(b);
    AssignBins(b, NULL);
    return S_OK;
}

HRESULT WINAPI IDirectSoundBuffer_SetFrequency(LPDIRECTSOUNDBUFFER b, DWORD frequency)
{
    b->pitch = FrequencyToPitch(frequency ? frequency : b->format.nSamplesPerSec);
    ApplyPitch(b);
    return S_OK;
}

HRESULT WINAPI IDirectSoundBuffer_SetVolume(LPDIRECTSOUNDBUFFER b, LONG volume)   // 0x2F4808
{
    b->volume = volume;
    ApplyVolumes(b);
    return S_OK;
}

HRESULT WINAPI IDirectSoundBuffer_SetHeadroom(LPDIRECTSOUNDBUFFER b, DWORD headroom)   // 0x2F4824
{
    b->headroom = (LONG)headroom;
    ApplyVolumes(b);
    return S_OK;
}

// 0x2F5887: the output's input bin takes the place of all bins; each channel at 1 / channels
HRESULT WINAPI IDirectSoundBuffer_SetOutputBuffer(LPDIRECTSOUNDBUFFER b, LPDIRECTSOUNDBUFFER output)
{
    if (output)
        output->refs++;
    IDirectSoundBuffer *old = b->output;
    if (old) {
        BYTE bin = (BYTE)old->inputBin;
        b->numBins = (int)(std::remove(b->bins, b->bins + b->numBins, bin) - b->bins);
    }
    b->output = output;
    {
        MixerGuard g;
        paudio::VoiceRegion(b->voice)->output = output ? output->voice : NULL;
    }
    if (output) {
        b->numBins = 0;
        IncludeOutputBin(b);
        b->binVolumes[output->inputBin] = b->format.nChannels == 2 ? -602 : 0;
    }
    ApplyPitch(b);
    ApplyVolumes(b);
    if (old)
        IDirectSoundBuffer_Release(old);
    return S_OK;
}

HRESULT WINAPI IDirectSoundBuffer_SetMixBins(LPDIRECTSOUNDBUFFER b, LPCDSMIXBINS bins)   // 0x2F57BC
{
    AssignBins(b, bins);
    return S_OK;
}

HRESULT WINAPI IDirectSoundBuffer_SetMixBinVolumes(LPDIRECTSOUNDBUFFER b, LPCDSMIXBINS bins)   // 0x2F470F
{
    for (DWORD i = 0; i < bins->dwMixBinCount; i++)
        if (bins->lpMixBinVolumePairs[i].dwMixBin < DSMIXBIN_COUNT)
            b->binVolumes[bins->lpMixBinVolumePairs[i].dwMixBin] = bins->lpMixBinVolumePairs[i].lVolume;
    ApplyVolumes(b);
    return S_OK;
}

// for buffers with a position only
HRESULT WINAPI IDirectSoundBuffer_SetAllParameters(LPDIRECTSOUNDBUFFER, LPCDS3DBUFFER, DWORD) { return S_OK; }
HRESULT WINAPI IDirectSoundBuffer_SetRolloffCurve(LPDIRECTSOUNDBUFFER, const FLOAT *, DWORD, DWORD) { return S_OK; }
HRESULT WINAPI IDirectSoundBuffer_SetI3DL2Source(LPDIRECTSOUNDBUFFER, LPCDSI3DL2BUFFER, DWORD) { return S_OK; }

HRESULT WINAPI IDirectSoundBuffer_Play(LPDIRECTSOUNDBUFFER b, DWORD, DWORD, DWORD flags)
{
    if (b->inputBin)
        return S_OK;
    MixerGuard g;
    Play(b, flags);
    return S_OK;
}

// 0x2FC5F5. On the console the buffer reports "playing" until the hardware has let the voice go, and RenderWare waits for
// that in a loop (VoiceStop 0x20B590); here it has stopped when the call returns.
HRESULT WINAPI IDirectSoundBuffer_StopEx(LPDIRECTSOUNDBUFFER b, REFERENCE_TIME, DWORD)
{
    if (b->inputBin)
        return S_OK;
    MixerGuard g;
    Stop(b);
    return S_OK;
}

// 0x2F5D67, 0x2F5D10, 0x2FC58C: the loop region is the whole play region again, and a playing buffer starts anew
HRESULT WINAPI IDirectSoundBuffer_SetPlayRegion(LPDIRECTSOUNDBUFFER b, DWORD start, DWORD length)
{
    if (start > b->dataBytes || length > b->dataBytes - start)
        return kBadRegion;
    MixerGuard g;
    SetRegions(b, start, length ? length : b->dataBytes - start);
    return S_OK;
}

HRESULT WINAPI IDirectSoundBuffer_SetLoopRegion(LPDIRECTSOUNDBUFFER b, DWORD start, DWORD length)   // 0x2F4B58, 0x2FC5D7
{
    if (start > b->playLength || length > b->playLength - start)
        return kBadRegion;
    MixerGuard g;
    b->loopStart = start;
    b->loopLength = length ? length : b->playLength - start;
    ApplyRegion(b);
    return S_OK;
}

HRESULT WINAPI IDirectSoundBuffer_GetStatus(LPDIRECTSOUNDBUFFER b, LPDWORD status)   // 0x2FC090
{
    *status = 0;
    if (b->inputBin)
        return S_OK;
    MixerGuard g;
    const paudio::Region *r = paudio::VoiceRegion(b->voice);
    if (r->playing)
        *status = DSBSTATUS_PLAYING | (r->looping ? DSBSTATUS_LOOPING : 0);
    return S_OK;
}

// 0x2FC0D2: the write cursor is at least 32 samples ahead, and wraps
HRESULT WINAPI IDirectSoundBuffer_GetCurrentPosition(LPDIRECTSOUNDBUFFER b, LPDWORD play, LPDWORD write)
{
    MixerGuard g;
    DWORD position = Position(b);
    if (play)
        *play = position;
    if (write) {
        *write = position;
        if (Playing(b)) {
            const paudio::Region *r = paudio::VoiceRegion(b->voice);
            DWORD ahead = 32 * BlockAlign(b), end = r->looping ? b->loopStart + b->loopLength : b->playLength;
            *write = position + ahead < end ? position + ahead
                     : r->looping           ? b->loopStart + (position + ahead - end) % (b->loopLength ? b->loopLength : 1)
                                            : (position + ahead) % (b->dataBytes ? b->dataBytes : 1);
        }
    }
    return S_OK;
}

HRESULT WINAPI IDirectSoundBuffer_SetCurrentPosition(LPDIRECTSOUNDBUFFER b, DWORD play)   // 0x2FC685
{
    MixerGuard g;
    if (Playing(b))
        paudio::VoiceRegion(b->voice)->pos = play / BlockAlign(b);
    else
        b->savedPosition = play;
    return S_OK;
}

HRESULT WINAPI IDirectSoundBuffer_SetBufferData(LPDIRECTSOUNDBUFFER b, LPVOID data, DWORD size)   // 0x2F6381
{
    if (b->data == data && b->dataBytes == size)
        return S_OK;
    MixerGuard g;
    b->data = (const BYTE *)data;
    b->dataBytes = size;
    SetRegions(b, 0, size);
    return S_OK;
}

// ---- the decoder of RenderWare's WMA streams (src/renderware/audio/xbox/rwawmasource.c): no stream of this game is one,
// its WMA music goes through XWmaDecoderCreateMediaObject and WmaCreateInMemoryDecoderEx (port/audio/wma.cpp)
HRESULT WINAPI WmaCreateDecoderEx(LPCSTR, HANDLE, BOOL, DWORD, DWORD, DWORD, LPWAVEFORMATEX, XWmaFileMediaObject **out)
{
    static bool told;
    Once(told, "a RenderWare WMA stream");
    *out = NULL;
    return E_NOTIMPL;
}
ULONG WINAPI XWmaFileMediaObject_Release(XWmaFileMediaObject *p) { return p->Release(); }
HRESULT WINAPI XWmaFileMediaObject_GetStatus(XWmaFileMediaObject *p, LPDWORD status) { return p->GetStatus(status); }
HRESULT WINAPI XWmaFileMediaObject_Process(XWmaFileMediaObject *p, LPCXMEDIAPACKET in, LPCXMEDIAPACKET out) { return p->Process(in, out); }
HRESULT WINAPI XWmaFileMediaObject_Flush(XWmaFileMediaObject *p) { return p->Flush(); }
HRESULT WINAPI XWmaFileMediaObject_GetLength(XWmaFileMediaObject *p, LPDWORD length) { return p->GetLength(length); }
HRESULT WINAPI XWmaFileMediaObject_GetFileHeader(XWmaFileMediaObject *p, WMAXMOFileHeader *header) { return p->GetFileHeader(header); }
HRESULT WINAPI XWmaFileMediaObject_GetFileContentDescription(XWmaFileMediaObject *, WMAXMOFileContDesc *) { return E_NOTIMPL; }
HRESULT WINAPI XWmaFileMediaObject_SeekToTime(XWmaFileMediaObject *, DWORD, LPDWORD) { return E_NOTIMPL; }

}   // extern "C"
