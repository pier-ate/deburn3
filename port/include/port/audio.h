// PC port: the audio mixer and output (port/audio/mixer.cpp). No Xbox types: the Xbox DirectSound streams
// (port/audio/dsstream.cpp) and RenderWare Audio (port/rw/audio/) sit on top of it.
//
// A voice plays a queue of 16-bit PCM buffers (1 or 2 channels, any rate) at a volume, a left / right gain and a
// pitch ratio. Buffers are copied when queued; each one is reported done (played or flushed) to the owner, which
// polls for it on its own thread (the mixer never calls back into game code). The mix is 48 kHz stereo float:
//   $B3_AUDIO=sdl (default): an SDL3 audio device stream; falls back to null when no device opens.
//   $B3_AUDIO=null: no device; a thread consumes the voices at the real-time rate, so streams keep their pace.
//   $B3_AUDIO_WAV=<path>: also records the mix (16-bit stereo 48 kHz WAV; the header is kept valid while it grows).
//   $B3_AUDIO_VOLUME=<0..>: master gain (default 1).
#pragma once

#include <stdint.h>

namespace paudio {

enum { OUT_RATE = 48000 };

struct Voice;

struct Done {
    uint32_t token;
    bool flushed;
};

Voice *VoiceCreate(int channels, int rate);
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
void VoiceSetGains(Voice *v, float left, float right);
void VoiceSetPitch(Voice *v, float ratio);   // playback rate multiplier (1 = the voice's rate)
int VoiceQueued(Voice *v);              // buffers not yet done
uint64_t VoicePlayedFrames(Voice *v);   // source frames played since creation / the last flush
bool VoiceActive(Voice *v);             // has queued data and is not paused

// Starts the output on first use (also done by VoiceCreate). Returns the output kind ("sdl" / "null").
const char *Start();
// Millibels (DirectSound) to a linear gain; <= -10000 is silence.
float MillibelsToGain(long mb);

// Decodes Xbox IMA ADPCM (WAVE_FORMAT_XBOX_ADPCM, 0x69): blocks of 36 bytes per channel (a 4-byte header with the
// first sample and step index, then 32 bytes of nibbles in 4-byte groups per channel), 64 samples per channel per
// block. Returns the frames written to `out` (interleaved); a trailing partial block is ignored.
uint32_t XboxAdpcmDecode(const uint8_t *src, uint32_t bytes, int channels, int16_t *out);
inline uint32_t XboxAdpcmFrames(uint32_t bytes, int channels) { return bytes / (36u * channels) * 64u; }

} // namespace paudio
