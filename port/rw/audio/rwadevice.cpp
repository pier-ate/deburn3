// PC port: RenderWare Audio's Xbox device (RW 0x209FF0..0x20B3D0: the DirectSound object, the DSP effects image and
// the device-wide levels) on the port mixer's GP (port/audio/gpfx.cpp). Plain C++ for the port build only.
//
// The original device (0x20A540, through AudioLoadDspImage 0x209FF0 -> 0x1F6050) creates DirectSound, uses the light
// HRTF, downloads the effects image named in the descriptor (0x20A3F0; the game's CSoundMgr::LoadEffects 0x14A4E0
// passes "Sound/DSP/B3XboxFx.bin" with the I3DL2 reverb at effect 0x10 and the crosstalk canceller at 0x11), keeps
// the two voice headrooms (-mB of the descriptor's +0x34 for 3D voices, +0x38 for 2D: 1.0 and 0.5 = 0 and 602 mB),
// sets the default I3DL2 listener (room -10000: the reverb off) when +0x1C is set, then writes the IIR2 send
// effects' coefficients: the descriptor's +0x40.. pairs are {effect, mix bin}; effects of the pairs at +0x68..+0x88
// get B0 = -1.0, those at +0x40..+0x60 B0 = +1.0, every other coefficient 0 (so y = -2x / +2x: each routes an
// effect-send bin to a speaker at +6 dB, undoing the bin's 6 dB headroom). In B3XboxFx.bin: effects 4..8 read
// sends 0x19, 0xD, 0xE, 0xF, 0x10 and effects 9..13 sends 0x13..0x17, into FL, FR, BL, BR, FC; effect 14 (send
// 0x18 -> LFE) keeps its image default, which is exactly unity.
// SetEffectData (RwDspPushParam 0x20A1B0, the engine filters' parameters) and SetI3DL2Listener
// (AudioSetI3DL2Listener 0x20A200, the game's reverb room level) go to the GP.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rwaudio.h"

extern "C" const char *PortMapPath(const char *in, char *out);   // port/platform/xapi.cpp
#include <port/disc.h>

namespace {

// CDspImageDesc (include/audio/dspimage.h), as 0x20A540 reads it
struct DeviceDesc {
    int f00;
    const char *path;          // +0x04
    int i3dl2Index;            // +0x08
    int xtalkIndex;            // +0x0C
    int f10, f14;
    int speakers;              // +0x18 1 stereo, 2 mono, 4 surround (the game's XGetAudioFlags mapping)
    int reverbOn;              // +0x1C: start with the default (silent) I3DL2 listener
    int mixLists[5];           // +0x20..+0x30
    float headroom3D;          // +0x34 (linear; headroom = -mB)
    float headroom2D;          // +0x38
    int f3c;
    int route[22];             // +0x40: {effect, mix bin} x 11
};

struct RwaDevice {
    unsigned char bytes[0x400];   // the game reads nothing from it; it passes it back as the effects handle
};

RwaDevice s_device;
float s_gain2D = 0.5f, s_gain3D = 1.0f;   // the voice headrooms as linear gains (602 / 0 mB)
int s_speakers = 1;

bool Trace()
{
    static int on = -1;
    if (on < 0)
        on = getenv("B3_AUDIOLOG") != NULL;
    return on != 0;
}

void SetData(int effect, int offset, uint32_t value)
{
    paudio::GpSetEffectData(effect, offset, &value, 4);
}

} // namespace

float RwaHeadroomGain2D() { return s_gain2D; }
float RwaHeadroomGain3D() { return s_gain3D; }
int RwaSpeakerConfig() { return s_speakers; }

extern "C" {

// RW 0x00209FF0 AudioLoadDspImage
void *AudioLoadDspImage(int, const void *descp, int, int, int)
{
    const DeviceDesc *d = (const DeviceDesc *)descp;
    if (!d)
        return &s_device;
    s_speakers = d->speakers;
    s_gain3D = d->headroom3D > 0 ? paudio::MillibelsToGain(paudio::GainToMillibels(d->headroom3D)) : 1.0f;
    s_gain2D = d->headroom2D > 0 ? paudio::MillibelsToGain(paudio::GainToMillibels(d->headroom2D)) : 1.0f;
    const char *path = d->path ? d->path : "d:\\data\\dsstdfx.bin";
    char mapped[260];
    snprintf(mapped, sizeof mapped, "%s", path);
    void *f = PortVfopen(path, "rb");
    bool ok = false;
    if (f) {
        PortVfseek(f, 0, SEEK_END);
        long n = PortVftell(f);
        PortVfseek(f, 0, SEEK_SET);
        if (n > 0) {
            unsigned char *buf = (unsigned char *)malloc(n);
            if (PortVfread(buf, 1, n, f) == (size_t)n)
                ok = paudio::GpLoadImage(buf, (size_t)n);
            free(buf);
        }
        PortVfclose(f);
    }
    if (!ok) {
        fprintf(stderr, "deburn3: audio: cannot load the DSP effects image %s (%s): no effects\n", path, mapped);
        return &s_device;
    }
    if (d->reverbOn) {   // 0x20A540's default listener: the reverb silent until the game sets one
        paudio::I3DL2Listener l = {-10000, -10000, 0.0f, 1.49f, 0.83f, -2602, 0.007f, 200, 0.011f, 100, 100, 5000};
        paudio::GpSetI3DL2Listener(l);
    }
    // the send effects: pairs 5..9 (+0x68..) B0 = -1.0, pairs 0..4 (+0x40..) B0 = +1.0; B1, B2, A1, A2 = 0
    for (int k = 0; k < 5; k++) {
        SetData(d->route[10 + 2 * k], 0x1C, 0x800000);
        SetData(d->route[2 * k], 0x1C, 0x7FFFFF);
    }
    for (int off = 0x20; off <= 0x2C; off += 4)
        for (int k = 0; k < 10; k++)
            SetData(d->route[k < 5 ? 10 + 2 * k : 2 * (k - 5)], off, 0);
    if (Trace())
        fprintf(stderr, "audio: DSP image %s loaded: speakers %d, voice headroom 2D %.3f 3D %.3f\n", path,
                s_speakers, s_gain2D, s_gain3D);
    return &s_device;
}

// RW 0x0020A200 AudioSetI3DL2Listener
// The listener's reverb parameters (DSI3DL2LISTENER, 12 dwords; applied at the device's next commit).
void AudioSetI3DL2Listener(void *, const void *params)
{
    if (!params)
        return;
    paudio::I3DL2Listener l;
    memcpy(&l, params, sizeof l);
    if (Trace())
        fprintf(stderr, "audio: I3DL2 listener: room %d roomHF %d decay %.2f s HF ratio %.2f reflections %d "
                "(%.3f s) reverb %d (%.3f s)\n", l.room, l.roomHF, l.decayTime, l.decayHFRatio, l.reflections,
                l.reflectionsDelay, l.reverb, l.reverbDelay);
    paudio::GpSetI3DL2Listener(l);
}

} // extern "C"

// RW 0x0020A1B0 RwDspPushParam
// One SetEffectData record {effect index, byte offset, data, size} (deferred until the device commits; the port
// applies it at once). The game's header declares it with C++ linkage (include/audio/dspfilter.h).
struct SDspParam;
void RwDspPushParam(int, SDspParam *p)
{
    const int *r = (const int *)p;
    if (r && r[2])
        paudio::GpSetEffectData(r[0], r[1], (const void *)(size_t)r[2], r[3]);
}
