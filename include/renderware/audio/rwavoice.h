/*
 * RenderWare Audio on the Xbox: the voice and the device, the two classes over DirectSound.
 *
 * Written from the game's code; no source of this file is known. Every name in it is a guess after what the code does. A file that
 * includes this and calls DirectSound includes the XDK's own <xtl.h> and <dsound.h> before; here its interfaces are only named.
 */
#ifndef RENDERWARE_AUDIO_RWAVOICE_H
#define RENDERWARE_AUDIO_RWAVOICE_H

#include "renderware/audio/rwaobject.h"
#include "renderware/audio/rwamix.h"
#include "renderware/audio/rwawave.h"

struct IDirectSound;
struct IDirectSoundBuffer;

/* ---- the voice (xbox/rwavoice.c) ------------------------------------------------------------------------------------------------------ */

typedef struct RwaVoice {
    RwaObject                  object;          /* +0x000 */
    RwUInt32                   flags;           /* +0x028, W 20BD30 and the setters: dirty bits and states */
    RwV3d                      position;        /* +0x02C */
    RwV3d                      velocity;        /* +0x038 */
    RwV3d                      vector44;        /* +0x044, W 20C2F0: cone orientation or the up vector, not checked */
    RwReal                     frequency;       /* +0x050, pitch */
    RwReal                     volume;          /* +0x054 */
    RwReal                     pan;             /* +0x058 */
    RwReal                     real5C;          /* +0x05C, W 20CA50, 20D130 */
    RwUInt32                   i3dl2Buffer[12]; /* +0x060, DSI3DL2BUFFER; R W 20C5B0, 20C9B0, 20C9E0 */
    RwUInt32                   coneAngle90;     /* +0x090, W 20C470 */
    RwUInt32                   coneAngle94;     /* +0x094, W 20C4B0 */
    RwUInt32                   attribute98;     /* +0x098, W 20C4F0 */
    RwUInt32                   attribute9C;     /* +0x09C, W 20C530 */
    RwUInt32                   attributeA0;     /* +0x0A0, W 20C570 */
    RwaWave                   *wave;            /* +0x0A4 */
    RwUInt32                   playPosition;    /* +0x0A8 */
    RwUInt32                   padAC;           /* +0x0AC */
    RwUInt32                   padB0;           /* +0x0B0 */
    RwaMixLevels              *mixLevels;       /* +0x0B4 */
    void                      *padB8;           /* +0x0B8, W 20CA50 only */
    struct IDirectSoundBuffer *buffer;          /* +0x0BC */
    RwUInt32                   padC0;           /* +0x0C0, written once, never read */
    RwV3d                      vectorC4;        /* +0x0C4, W 20C670 */
    RwV3d                      vectorD0;        /* +0x0D0, W 20C6D0 */
    RwUInt32                   attributeDC;     /* +0x0DC, W 20C390 */
    RwUInt32                   attributeE0;     /* +0x0E0, W 20C3D0 */
    RwV3d                      vectorE4;        /* +0x0E4, W 20C330 */
    RwReal                     sendLevel;       /* +0x0F0, W 20C410 */
    RwReal                     minDistance;     /* +0x0F4, W 20C730 */
    RwReal                     maxDistance;     /* +0x0F8, W 20C770 */
    RwUInt32                   padFC[4];        /* +0x0FC */
    RwUInt32                   pad10C;          /* +0x10C */
    RwUInt32                   mixBins110[16];  /* +0x110, R 20CA50, 20D130 */
    RwUInt32                   numMixBins;      /* +0x150 */
    RwUInt32                   mixBins154[16];  /* +0x154, {bin, volume} pairs: DSMIXBINVOLUMEPAIR */
    /* description of the buffer to create, W 20CA50, R 20BEB0 */
    RwUInt32                   desc194[3];      /* +0x194 */
    RwUInt8                    desc1A0[4];      /* +0x1A0 */
    RwUInt32                   desc1A4[2];      /* +0x1A4 */
    RwUInt8                    desc1AC[4];      /* +0x1AC */
    RwUInt32                   desc1B0[3];      /* +0x1B0 */
} RwaVoice;                                     /* 0x1BC */

typedef struct RwaVoiceParams {
    RwUInt32 params00;                          /* +0x00, 7 by default */
    RwUInt32 params04[3];                       /* +0x04, 0 */
    RwReal   params10;                          /* +0x10, 1.0 */
} RwaVoiceParams;                               /* 0x14 */

/* ---- the device (xbox/rwadevice.c) ------------------------------------------------------------------------------------------------------ */

typedef struct RwaDeviceParams {
    RwUInt32      pad00;                        /* +0x00, 0x100 by default */
    const RwChar *effectsFile;                  /* +0x04, 0x36EA38 "d:\data\dsstdfx.bin" */
    RwInt32       i3dl2Index;                   /* +0x08, 3: effect numbers in that file (which is which: port/rw/audio) */
    RwInt32       crosstalkIndex;               /* +0x0C, 4 */
    RwUInt32      pad10;                        /* +0x10, 0 */
    RwUInt32      pad14;                        /* +0x14, 0x7FC000 */
    RwUInt32      speakers;                     /* +0x18, from XGetAudioFlags: 1 stereo, 2 mono, 4 surround, 5 surround with AC3 */
    RwBool        reverb;                       /* +0x1C, TRUE */
    RwInt32       pad20[5];                     /* +0x20, 0 */
    RwReal        headroom3D;                   /* +0x34, 1.0, linear; which of the two is 2D is the port's reading */
    RwReal        headroom2D;                   /* +0x38, 0.5 */
    /* only as far as DeviceDefaultParams (20A120) writes; the port has 11 pairs {effect, mix bin} from +0x40 on, so it is longer */
} RwaDeviceParams;                              /* at least 0x3C */

typedef struct RwaDevice {
    RwaObject            object;                /* +0x00 */
    RwUInt16             pad28;                 /* +0x28, W 20A540 the low half of params +0x00 (0x100) */
    RwUInt16             pad2A;                 /* +0x2A, W 20A540 0 */
    RwReal               volume;                /* +0x2C */
    void                *effects;               /* +0x30, the downloaded DSP image's description */
    RwUInt32             i3dl2Listener[12];     /* +0x34, DSI3DL2LISTENER */
    RwUInt32             speakers;              /* +0x64, W 20A540 params->speakers; given to 2F55AC (DSOUND) in a frame with dirty & 4 */
    RwUInt32             dirty;                 /* +0x68, 1 ?, 2 the I3DL2 listener, 4, 8 effect data to commit */
    struct IDirectSound *directSound;           /* +0x6C */
    RwUInt32             pad70[4];              /* +0x70, written once, never read */
    RwUInt32             pad80[2];              /* +0x80, W 20A3F0 */
    RwUInt32             pad88;                 /* +0x88 */
    RwUInt32             pad8C[12];             /* +0x8C, W 20A540 */
} RwaDevice;                                    /* 0xBC */

#endif /* RENDERWARE_AUDIO_RWAVOICE_H */
