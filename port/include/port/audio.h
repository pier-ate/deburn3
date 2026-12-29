// PC port: the audio mixer and output (port/audio/mixer.cpp, port/audio/gpfx.cpp). No Xbox types: the Xbox
// DirectSound streams (port/audio/dsstream.cpp) and sound buffers (port/audio/dsbuffer.cpp, under the original
// RenderWare Audio source) sit on top of it.
//
// The mixer follows the Xbox audio hardware's (MCPX) structure, docs/research/pc-port.md "Audio: the Xbox mix":
//   VP (voice processor): every voice plays a queue of 16-bit PCM buffers (1 or 2 channels, any rate) at a volume
//     and a pitch ratio into up to 8 of the 31 DirectSound mix bins (front L/R, centre, LFE, rear L/R, the four 3D
//     bins, the I3DL2 reverb send and 20 effect sends), each at its own gain; a bin's headroom (1 bit = -6 dB by
//     default, IDirectSound::SetMixBinHeadroom) attenuates everything mixed into it. A stereo voice puts its left
//     channel into its even bin slots and its right channel into its odd slots; a mono voice into all of them.
//   GP (global processor): the DSP effects image the game downloads (port/audio/gpfx.cpp) reads VP bins and writes
//     the six speaker bins and its own output bins; an "FX in" voice (VoiceCreateFxIn) plays a GP output bin back
//     into the VP, one block later (the hardware's 32-sample latency, here one mixer block).
//   Output: the six speakers downmixed to stereo (L = FL + 0.707 FC + 0.707 BL, likewise R; the LFE is dropped as
//     the Xbox's own stereo downmix does, unless $B3_AUDIO_LFE=<gain>), the master gain, then a soft limiter above
//     -1 dBFS as a last safety net (the Xbox clips instead; the limiter only touches what would have clipped).
// Outputs:
//   $B3_AUDIO=sdl (default): an SDL3 audio device stream; falls back to null when no device opens.
//   $B3_AUDIO=null: no device; a thread consumes the voices at the real-time rate, so streams keep their pace.
//   $B3_AUDIO_WAV=<path>: also records the mix (16-bit stereo 48 kHz WAV; the header is kept valid while it grows).
//   $B3_AUDIO_VOLUME=<0..>: master gain (default 1). $B3_AUDIO_LIMIT=0: no limiter (measurements).
//   $B3_AUDIO_STATS=1: once a second, the RMS / peak of every active bin and of the output (stderr), and of each
//     volume category's share of the speakers (game / music / speech, after the dials, before the master gain).
// Buffers are copied when queued; each one is reported done (played or flushed) to the owner, which polls for it on
// its own thread (the mixer never calls back into game code).
#pragma once

#include <stddef.h>
#include <stdint.h>

namespace paudio {

enum { OUT_RATE = 48000 };

// DirectSound mix bins (DSMIXBIN_*, the XDK's numbering).
enum Bin {
    BIN_FL = 0, BIN_FR, BIN_FC, BIN_LFE, BIN_BL, BIN_BR,
    BIN_XTLK_FL, BIN_XTLK_FR, BIN_XTLK_BL, BIN_XTLK_BR,
    BIN_I3DL2 = 10,
    BIN_FXSEND0 = 11,   // .. BIN_FXSEND0 + 19 = 30
    BIN_COUNT = 31,
    BIN_MAX_PER_VOICE = 8,
};

struct BinGain {
    int bin;
    float gain;   // linear
};

struct Voice;

// The PC volume dials' categories (pc-port.md "Separate volumes"): each voice is in one, and the mix scales it by
// that category's gain (on top of the game's own levels, under the master gain). New voices are CAT_GAME.
enum Category {
    CAT_GAME = 0,   // engines, crashes, tyres, effects, ambience, the menus' cues (RW voices and pool sounds)
    CAT_MUSIC,      // EA Trax, the title / crash .rws music, movie soundtracks (DirectSound and RW streams)
    CAT_SPEECH,     // the Crash FM DJ (CAudioStream group 14) and the station idents (sound\IdentN.awd)
    CAT_COUNT
};
void VoiceSetCategory(Voice *v, int category);
// A category's gain (linear, 0..1), live.
void SetCategoryGain(int category, float gain);

struct Done {
    uint32_t token;
    bool flushed;
};

Voice *VoiceCreate(int channels, int rate);
// A voice whose source is GP output bin `gpBin` (DirectSound's DSBCAPS_FXIN buffers: an effect's output played back
// as a voice, e.g. positioned in 3D). It is always playing; volume and bins as any voice.
Voice *VoiceCreateFxIn(int gpBin);

// A voice that plays live memory, as the Xbox's sound buffers do (port/audio/dsbuffer.cpp): the mixer reads the samples
// where they are, so a stream can write behind the play position. All positions in frames, relative to `data`.
// Change the fields only between MixerLock and MixerUnlock.
struct Region {
    const uint8_t *data = nullptr;
    int bits = 16;                          // 8 (unsigned) or 16, 1 or 2 channels (VoiceSetFormat)
    uint32_t end = 0;                       // the play region's length; without looping the voice stops there
    uint32_t loopStart = 0, loopEnd = 0;    // looping: from loopEnd back to loopStart
    bool playing = false, looping = false;
    double pos = 0;                         // 0 again after a natural end
    uint32_t ends = 0;                      // natural ends so far
    Voice *output = nullptr;                // the FX-in voice that carries this one's effect, or null
};
Voice *VoiceCreateRegion(int channels, int rate);
Region *VoiceRegion(Voice *v);
// An FX-in voice made with this on is heard only while a playing region voice has it as its output.
void VoiceSetFollowsSources(Voice *v, bool on);

void VoiceDestroy(Voice *v);
void VoiceSetFormat(Voice *v, int channels, int rate);
// Queues `frames` interleaved frames (copied). A looped buffer plays [0, frames) once, then [loopStart, loopEnd)
// until VoiceStopLoop / flush (loopEnd 0 = the end).
void VoiceQueue(Voice *v, const int16_t *pcm, uint32_t frames, uint32_t token, bool loop = false,
                uint32_t loopStart = 0, uint32_t loopEnd = 0);
void VoiceStopLoop(Voice *v);           // the looping buffer plays on to its end, then completes
int VoicePollDone(Voice *v, Done *out, int max);
void VoiceFlush(Voice *v);              // every queued buffer is reported done with flushed = true
void VoiceSetPaused(Voice *v, bool paused);
void VoiceSetVolume(Voice *v, float linear);
// Front left / right bins only, at these gains (the default: both at 1).
void VoiceSetGains(Voice *v, float left, float right);
// The voice's bins (at most BIN_MAX_PER_VOICE; replaces the previous set).
void VoiceSetMixBins(Voice *v, const BinGain *bins, int count);
void VoiceSetPitch(Voice *v, float ratio);   // playback rate multiplier (1 = the voice's rate)
int VoiceQueued(Voice *v);              // buffers not yet done
uint64_t VoicePlayedFrames(Voice *v);   // source frames played since creation / the last flush
bool VoiceActive(Voice *v);             // has queued data and is not paused

// The mixer's lock (for the GP's parameter changes that reallocate).
void MixerLock();
void MixerUnlock();

// Mix bin headroom in bits (IDirectSound::SetMixBinHeadroom; 0..7, default 1 = -6 dB on every bin).
void SetBinHeadroom(int bin, int bits);

// $B3_AUDIO_NULLSYNC's clock, once per DirectSoundDoWork (once per RwaEndFrame): while the frame counter stands still
// (a loading loop that services the sound) every call after the fourth moves the sound on by 256 frames.
void SyncDoWork();

// Starts the output on first use (also done by VoiceCreate). Returns the output kind ("sdl" / "null").
const char *Start();
// Millibels (DirectSound) to a linear gain; <= -10000 is silence.
float MillibelsToGain(long mb);
// Linear to millibels as DirectSound callers compute it (2000 log10, clamped to -10000..0).
long GainToMillibels(float linear);

// ---- GP: the DSP effects image (port/audio/gpfx.cpp). The mixer calls GpProcess under its lock.
// Loads an effects image (dsstdfx.bin layout); false if it is not one. Effects whose code the port knows (by
// code size and layout) run natively; others are skipped.
bool GpLoadImage(const void *image, size_t size);
bool GpLoaded();
// IDirectSound::SetEffectData: `bytes` of effect `index`'s state at byte `offset` (24-bit values in dwords).
void GpSetEffectData(int index, int offset, const void *data, int bytes);
// IDirectSound::GetEffectData; false if the range is not in the effect's state.
bool GpGetEffectData(int index, int offset, void *data, int bytes);
// IDirectSound::SetI3DL2Listener (DSI3DL2LISTENER: 12 dwords).
struct I3DL2Listener {
    int32_t room, roomHF;
    float roomRolloff, decayTime, decayHFRatio;
    int32_t reflections;
    float reflectionsDelay;
    int32_t reverb;
    float reverbDelay, diffusion, density, hfReference;
};
void GpSetI3DL2Listener(const I3DL2Listener &l);
// One block: `vp` the VP bins (BIN_COUNT x frames, after the bin headroom), `speakers` the six speaker bins to add
// to, `gpOut` the GP output bins (BIN_COUNT x frames, cleared by the caller) FX-in voices read next block.
void GpProcess(float *const *vp, float *const *speakers, float *const *gpOut, int frames);

// Decodes Xbox IMA ADPCM (WAVE_FORMAT_XBOX_ADPCM, 0x69): blocks of 36 bytes per channel (a 4-byte header with the
// first sample and step index, then 32 bytes of nibbles in 4-byte groups per channel), 64 samples per channel per
// block. Returns the frames written to `out` (interleaved); a trailing partial block is ignored.
uint32_t XboxAdpcmDecode(const uint8_t *src, uint32_t bytes, int channels, int16_t *out);
inline uint32_t XboxAdpcmFrames(uint32_t bytes, int channels) { return bytes / (36u * channels) * 64u; }

} // namespace paudio
