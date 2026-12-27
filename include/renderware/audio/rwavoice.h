/*
 * RenderWare Audio on the Xbox: the voice and the device, the two classes over DirectSound.
 *
 * Written from the game's code; no source of this file is known. Every name in it is a guess after what the code does, except what
 * DirectSound's own header names (dsound.h of the XDK).
 */
#ifndef RENDERWARE_AUDIO_RWAVOICE_H
#define RENDERWARE_AUDIO_RWAVOICE_H

#include <xtl.h>
#include <dsound.h>

#include "renderware/audio/rwaobject.h"
#include "renderware/audio/rwamix.h"
#include "renderware/audio/rwawave.h"
#include "renderware/audio/rwalistener.h"

/* ---- mix bins ------------------------------------------------------------------------------------------------------------------------- */

/* a list of mix bins with linear volumes, as the application gives it; count of them follow */
typedef struct RwaMixBinLevel {
    RwUInt32 mixBin;                            /* +0x00, DSMIXBIN_* */
    RwReal   level;                             /* +0x04, linear */
} RwaMixBinLevel;                               /* 0x08 */

typedef struct RwaMixBinLevels {
    RwUInt32       count;                       /* +0x00 */
    RwaMixBinLevel bins[1];                     /* +0x04 */
} RwaMixBinLevels;

/* the same as DirectSound has it, with room for the most it takes */
typedef struct RwaMixBins {
    RwUInt32           count;                   /* +0x00 */
    DSMIXBINVOLUMEPAIR pairs[DSMIXBIN_ASSIGNMENT_MAX]; /* +0x04 */
} RwaMixBins;                                   /* 0x44 */

/* the lists a voice gets when it has none of its own */
typedef enum RwaDefaultMixBins {
    rwaMIXBINSSTEREO,                           /* front left, front right, sends 0 and 1 */
    rwaMIXBINS3D,                               /* the four 3D bins */
    rwaMIXBINS3DREVERB,                         /* with I3DL2 */
    rwaMIXBINS3DSURROUND,                       /* with the centre and the subwoofer, 9 and 12 dB lower */
    rwaMIXBINSQUAD,                             /* the four corners */
    rwaMIXBINS51,                               /* all six speakers */
    rwaMIXBINS51SEND,                           /* with send 0 */
    rwaNUMMIXBINS
} RwaDefaultMixBins;

// GLOBAL: 0x003C3678
extern DSMIXBINS _rwaDefaultMixBins[rwaNUMMIXBINS];

/* ---- the device (xbox/rwadevice.c) ------------------------------------------------------------------------------------------------------ */

/* a pair of an effect of the DSP's image and the mix bin that leads to it */
typedef struct RwaEffectRoute {
    RwUInt32 effect;                            /* +0x00 */
    RwUInt32 mixBin;                            /* +0x04 */
} RwaEffectRoute;                               /* 0x08 */

typedef struct RwaDeviceParams {
    RwUInt32      maxVoices;                    /* +0x00, 0x100 by default; nothing in the library checks it */
    const RwChar *effectsFile;                  /* +0x04, "d:\data\dsstdfx.bin" */
    DWORD         i3dl2Index;                   /* +0x08, 3: numbers of two effects in that file */
    DWORD         crosstalkIndex;               /* +0x0C, 4 */
    void         *memory;                       /* +0x10, for the waves; NULL = the device allocates it */
    RwUInt32      memorySize;                   /* +0x14, 0x7FC000 */
    RwUInt32      speakers;                     /* +0x18, rwaSPEAKERS* */
    RwBool        reverb;                       /* +0x1C, TRUE */
    RwaMixBinLevels *mixBins3DReverb;           /* +0x20, NULL: volumes for the default lists of the same name */
    RwaMixBinLevels *mixBins3DSurround;         /* +0x24 */
    RwaMixBinLevels *mixBinsStereo;             /* +0x28 */
    RwaMixBinLevels *mixBinsQuad;               /* +0x2C */
    RwaMixBinLevels *mixBins51;                 /* +0x30 */
    RwReal        headroom3D;                   /* +0x34, 1.0, linear */
    RwReal        headroom2D;                   /* +0x38, 0.5 */
    RwBool        encodedPan;                   /* +0x3C, the pan law with negative levels (rwavoice.c); not set by the defaults, nor what follows */
    RwaEffectRoute positive[5];                 /* +0x40, effects that copy a bin to a speaker: front left, front right, back left, back right,
                                                   centre; see RwaDeviceData.positiveBins */
    RwaEffectRoute negative[5];                 /* +0x68, the same with the other sign */
    RwaEffectRoute lowFrequency;                /* +0x90 */
} RwaDeviceParams;                              /* 0x98 */

#define rwaSPEAKERSSTEREO       1
#define rwaSPEAKERSMONO         2
#define rwaSPEAKERSSURROUND     4               /* Dolby Surround */
#define rwaSPEAKERSDIGITAL      5               /* Dolby Digital */

typedef struct RwaDeviceData {
    RwUInt16             maxVoices;             /* +0x00 (0x28) */
    RwUInt16             numVoices;             /* +0x02 */
    RwReal               volume;                /* +0x04 (0x2C) */
    RwaObject           *listener;              /* +0x08 (0x30), a RwaPhysListener */
    DSI3DL2LISTENER      i3dl2;                 /* +0x0C (0x34) */
    RwInt32              speakers;              /* +0x3C (0x64), rwaSPEAKERS* */
    volatile RwUInt32    flags;                 /* +0x40 (0x68), rwaDEVICEFLAG*; volatile: the code reads and writes it at every use */
    LPDIRECTSOUND        directSound;           /* +0x44 (0x6C) */
    void                *memory;                /* +0x48 (0x70), all waves live in it; every buffer has all of it as its data */
    RwUInt32             memorySize;            /* +0x4C (0x74) */
    RwInt32              headroom3D;            /* +0x50 (0x78), dB * 100 */
    RwInt32              headroom2D;            /* +0x54 (0x7C) */
    DSEFFECTIMAGELOC     effectImageLoc;        /* +0x58 (0x80) */
    LPDSEFFECTIMAGEDESC  effectImageDesc;       /* +0x60 (0x88) */
    RwBool               encodedPan;            /* +0x64 (0x8C) */
    RwUInt32             positiveBins[5];       /* +0x68 (0x90), front left, front right, back left, back right, centre */
    RwUInt32             negativeBins[5];       /* +0x7C (0xA4) */
    RwUInt32             lowFrequencyBin;       /* +0x90 (0xB8) */
} RwaDeviceData;                                /* 0x94 */

typedef struct RwaDevice {
    RwaObject     object;                       /* +0x00 */
    RwaDeviceData device;                       /* +0x28 */
} RwaDevice;                                    /* 0xBC */

#define rwaDEVICEFLAGREVERB         0x01
#define rwaDEVICEFLAGI3DL2          0x02        /* i3dl2 has changed */
#define rwaDEVICEFLAGSPEAKERS       0x04        /* never set here */
#define rwaDEVICEFLAGEFFECTDATA     0x08        /* effect data to commit */
#define rwaDEVICEFLAGUSERMEMORY     0x10

/* data of one effect of the DSP */
typedef struct RwaEffectData {
    DWORD effect;                               /* +0x00 */
    DWORD offset;                               /* +0x04 */
    void *data;                                 /* +0x08 */
    DWORD size;                                 /* +0x0C */
} RwaEffectData;                                /* 0x10 */

/* a device can keep sounds for short use: the attribute sets the list and gives the first sound that does not play (rwaeffectparam.c) */
typedef struct RwaSoundList {
    RwUInt32              count;                /* +0x00 */
    struct RwaObjectRef **sounds;               /* +0x04 */
} RwaSoundList;                                 /* 0x08 */

// EXTERN: 0x00209FF0
RwaObject *RwaDeviceCreate(RwaObject *parent, void *params, RwUInt32 flags, RwaObjectAllocFn alloc, void *data);
// EXTERN: 0x0020A020
RwBool     _rwaDeviceClassClose(void);
/* volumes of a list to dB * 100 */
// EXTERN: 0x0020A050
void       _rwaMixBinLevelsToVolumes(const RwaMixBinLevels *levels, DSMIXBINVOLUMEPAIR *pairs);
// EXTERN: 0x0020A1B0
void       RwaDeviceSetEffectData(RwaDevice *device, const RwaEffectData *data);
// EXTERN: 0x0020A1F0
void       RwaDeviceSetListener(RwaDevice *device, RwaObject *listener);
// EXTERN: 0x0020A200
void       RwaDeviceSetI3DL2Listener(RwaDevice *device, const DSI3DL2LISTENER *listener);
// EXTERN: 0x0020B320
RwaClass  *_rwaDeviceClassRegister(void);
// EXTERN: 0x0020B350
RwaClass  *_rwaDeviceClassOpen(void);

// EXTERN: 0x0024D5E0
void      *_rwaSoundListSet(RwaObject *object, RwInt32 index, void *value);
// EXTERN: 0x0024D650
void      *_rwaSoundListGet(RwaObject *object, RwInt32 index, void *value);

// EXTERN: 0x0020E450
RwaInterface *_rwaXboxDeviceInterfaceOpen(void);
// EXTERN: 0x0020E4A0
RwBool        _rwaXboxDeviceInterfaceClose(void);

/* ---- the voice (xbox/rwavoice.c) ------------------------------------------------------------------------------------------------------ */

typedef struct RwaVoice RwaVoice;

typedef struct RwaVoiceParams {
    RwUInt32               flags;               /* +0x00, 7 by default: rwaVOICEFLAG* */
    RwaVoice              *outputVoice;         /* +0x04, the submix the voice plays into */
    RwUInt32               inputMixBin;         /* +0x08, for a submix that takes a mix bin */
    const RwaMixBinLevels *mixBins;             /* +0x0C */
    RwReal                 headroom;            /* +0x10, 1.0, linear; only with rwaVOICEFLAGHEADROOM */
} RwaVoiceParams;                               /* 0x14 */

typedef struct RwaVoiceData {
    RwUInt32             flags;                 /* +0x000 (0x28), rwaVOICEFLAG* */
    RwV3d                position;              /* +0x004 (0x2C) */
    RwV3d                velocity;              /* +0x010 (0x38) */
    RwV3d                coneOrientation;       /* +0x01C (0x44) */
    RwReal               frequency;             /* +0x028 (0x50) */
    RwReal               volume;                /* +0x02C (0x54), linear, as the next one */
    RwReal               pan;                   /* +0x030 (0x58), -1 left .. 1 right */
    RwReal               distanceVolume;        /* +0x034 (0x5C) */
    DSI3DL2LISTENER      reverb;                /* +0x038 (0x60), used as the source's reverb: lRoom, lRoomHF, flRoomRolloffFactor */
    LONG                 direct;                /* +0x068 (0x90), these five go into DSI3DL2BUFFER */
    LONG                 obstructionHF;         /* +0x06C (0x94) */
    RwReal               obstructionLFRatio;    /* +0x070 (0x98) */
    LONG                 occlusionHF;           /* +0x074 (0x9C) */
    RwReal               occlusionLFRatio;      /* +0x078 (0xA0) */
    RwaWave             *wave;                  /* +0x07C (0xA4) */
    RwUInt32             playPosition;          /* +0x080 (0xA8), samples */
    DWORD                playCursor;            /* +0x084 (0xAC), bytes */
    DWORD                startCursor;           /* +0x088 (0xB0), bytes; where the next play begins */
    RwaMixLevels        *mixLevels;             /* +0x08C (0xB4) */
    RwaDeviceData       *device;                /* +0x090 (0xB8) */
    LPDIRECTSOUNDBUFFER  buffer;                /* +0x094 (0xBC) */
    DS3DBUFFER           ds3d;                  /* +0x098 (0xC0) */
    RwaMixBins           ownMixBins;            /* +0x0E4 (0x10C), from the parameters */
    RwaMixBins           mixBins;               /* +0x128 (0x150), of the buffer */
    RwaWaveFormat        format;                /* +0x16C (0x194), of the buffer */
    RwaVoice            *outputVoice;           /* +0x188 (0x1B0) */
    RwUInt32             inputMixBin;           /* +0x18C (0x1B4) */
    RwInt32              headroom;              /* +0x190 (0x1B8), dB * 100 */
} RwaVoiceData;                                 /* 0x194 */

struct RwaVoice {
    RwaObject    object;                        /* +0x000 */
    RwaVoiceData voice;                         /* +0x028 */
};                                              /* 0x1BC */

#define rwaVOICEFLAG3DMASK          0x00000007  /* positional; which bit is what is not known */
#define rwaVOICEFLAGHEADRELATIVE    0x00000008
#define rwaVOICEFLAG3DDIRTY         0x00000010  /* ds3d has changed */
#define rwaVOICEFLAG3D              0x00000020  /* is played as a positional voice */
#define rwaVOICEFLAGREVERBDIRTY     0x00000040
#define rwaVOICEFLAGFREQUENCYDIRTY  0x00000080
#define rwaVOICEFLAGVOLUMEDIRTY     0x00000100
#define rwaVOICEFLAGPANDIRTY        0x00000200
#define rwaVOICEFLAGPLAYDIRTY       0x00000400
#define rwaVOICEFLAGPLAYING         0x00000800
#define rwaVOICEFLAGPOSITIONDIRTY   0x00001000
#define rwaVOICEFLAGLOOPED          0x00002000
#define rwaVOICEFLAGWAVEDIRTY       0x00004000
#define rwaVOICEFLAGSUBMIX          0x00008000  /* DSBCAPS_MIXIN: other voices play into it */
#define rwaVOICEFLAGHASOUTPUT       0x00010000
#define rwaVOICEFLAGSUBMIXMASK      0x00068000  /* the kinds of voices without a wave; the two besides SUBMIX take a mix bin (DSBCAPS_FXIN) */
#define rwaVOICEFLAGMIXBINS2D       0x00080000  /* ownMixBins are for a voice without a position */
#define rwaVOICEFLAGMIXBINS3D       0x00100000
#define rwaVOICEFLAGHASI3DL2        0x00200000  /* mixBins has the reverb */
#define rwaVOICEFLAGHEADROOM        0x00400000
#define rwaVOICEFLAGMIXBINSDIRTY    0x00800000
#define rwaVOICEFLAGSOFTWARE3D      0x01000000  /* the library itself computes the levels of the speakers; the buffer has no DSBCAPS_CTRL3D */

// EXTERN: 0x0020B450
RwaObject *RwaVoiceCreate(RwaObject *parent, void *params, RwUInt32 flags, RwaObjectAllocFn alloc, void *data);
// EXTERN: 0x0020B480
RwBool     _rwaVoiceClassClose(void);
// EXTERN: 0x0020BC00
void       RwaVoiceSetPosition(RwaVoice *voice, const RwV3d *position);
// EXTERN: 0x0020BC20
void       RwaVoiceSetVelocity(RwaVoice *voice, const RwV3d *velocity);
// EXTERN: 0x0020BC40
void       RwaVoiceSetMinDistance(RwaVoice *voice, RwReal distance);
// EXTERN: 0x0020BC60
void       RwaVoiceSetMaxDistance(RwaVoice *voice, RwReal distance);
// EXTERN: 0x0020BC80
void       RwaVoiceSetFrequency(RwaVoice *voice, RwReal frequency);
// EXTERN: 0x0020BCA0
RwReal     RwaVoiceGetFrequency(const RwaVoice *voice);
// EXTERN: 0x0020BCB0
void       RwaVoiceSetVolume(RwaVoice *voice, RwReal volume);
// EXTERN: 0x0020BCD0
RwReal     RwaVoiceGetVolume(const RwaVoice *voice);
// EXTERN: 0x0020BCE0
void       RwaVoicePlay(RwaVoice *voice, RwBool play);
// EXTERN: 0x0020BD20
RwBool     RwaVoiceIsPlaying(const RwaVoice *voice);
// EXTERN: 0x0020BD30
void       RwaVoiceSetPlayPosition(RwaVoice *voice, RwUInt32 samples);
// EXTERN: 0x0020BDB0
RwUInt32   RwaVoiceGetPlayPosition(const RwaVoice *voice);
// EXTERN: 0x0020BDC0
void       RwaVoiceSetLooped(RwaVoice *voice, RwBool looped);
// EXTERN: 0x0020BEB0
void       RwaVoiceSetWave(RwaVoice *voice, RwaWave *wave);
// EXTERN: 0x0020C280
RwaWave   *RwaVoiceGetWave(const RwaVoice *voice);
// EXTERN: 0x0020C290
void       RwaVoiceSetPan(RwaVoice *voice, RwReal pan);
/* the level of the source's reverb, linear */
// EXTERN: 0x0020C2B0
void       RwaVoiceSetReverbLevel(RwaVoice *voice, RwReal level);
// EXTERN: 0x0020C2D0
void       RwaVoiceSetMixLevels(RwaVoice *voice, RwaMixLevels *mixLevels);
// EXTERN: 0x0020DEA0
RwaClass  *_rwaVoiceClassRegister(void);
// EXTERN: 0x0020DEE0
RwaClass  *_rwaVoiceClassOpen(void);

// EXTERN: 0x0020F950
RwaInterface *_rwaXboxVoiceInterfaceOpen(void);
// EXTERN: 0x0020F9A0
RwBool        _rwaXboxVoiceInterfaceClose(void);

/* ---- UUIDs ------------------------------------------------------------------------------------------------------------------------------- */

/* the device's class, also the family of the Xbox's other classes */
// GLOBAL: 0x0036EA28
extern const RwUUID rwaUUIDXboxDeviceClass;
// GLOBAL: 0x0036EA4C
extern const RwUUID rwaUUIDXboxVoiceClass;
/* PCM of the Xbox's ADPCM kind (core/rwawaveformat.c) */
// GLOBAL: 0x0036DC18
extern const RwUUID rwaUUIDCodecXboxADPCM;

/* the interface of the Xbox device (xbox/rwaifxboxdevice.c) */
// GLOBAL: 0x0036EC14
extern const RwUUID rwaUUIDXboxDeviceInterface;
// GLOBAL: 0x0036EC24
extern const RwUUID rwaUUIDXboxDeviceGetOutputLevels;
// GLOBAL: 0x0036EC34
extern const RwUUID rwaUUIDXboxDeviceSetEffectData;
// GLOBAL: 0x0036EC44
extern const RwUUID rwaUUIDXboxDeviceGetEffectData;

/* the interface of the Xbox voice (xbox/rwaifxboxvoice.c) */
// GLOBAL: 0x0036EC68
extern const RwUUID rwaUUIDXboxVoiceInterface;
// GLOBAL: 0x0036EC78
extern const RwUUID rwaUUIDXboxVoiceSetConeOrientation;
// GLOBAL: 0x0036EC88
extern const RwUUID rwaUUIDXboxVoiceGetConeOrientation;
// GLOBAL: 0x0036EC98
extern const RwUUID rwaUUIDXboxVoiceSetBufferConeOrientation;
// GLOBAL: 0x0036ECA8
extern const RwUUID rwaUUIDXboxVoiceGetBufferConeOrientation;
// GLOBAL: 0x0036ECB8
extern const RwUUID rwaUUIDXboxVoiceSetInsideConeAngle;
// GLOBAL: 0x0036ECC8
extern const RwUUID rwaUUIDXboxVoiceGetInsideConeAngle;
// GLOBAL: 0x0036ECD8
extern const RwUUID rwaUUIDXboxVoiceSetOutsideConeAngle;
// GLOBAL: 0x0036ECE8
extern const RwUUID rwaUUIDXboxVoiceGetOutsideConeAngle;
// GLOBAL: 0x0036ECF8
extern const RwUUID rwaUUIDXboxVoiceSetConeOutsideVolume;
// GLOBAL: 0x0036ED08
extern const RwUUID rwaUUIDXboxVoiceGetConeOutsideVolume;
// GLOBAL: 0x0036ED18
extern const RwUUID rwaUUIDXboxVoiceSetDirect;
// GLOBAL: 0x0036ED28
extern const RwUUID rwaUUIDXboxVoiceGetDirect;
// GLOBAL: 0x0036ED38
extern const RwUUID rwaUUIDXboxVoiceSetObstructionHF;
// GLOBAL: 0x0036ED48
extern const RwUUID rwaUUIDXboxVoiceGetObstructionHF;
// GLOBAL: 0x0036ED58
extern const RwUUID rwaUUIDXboxVoiceSetObstructionLFRatio;
// GLOBAL: 0x0036ED68
extern const RwUUID rwaUUIDXboxVoiceGetObstructionLFRatio;
// GLOBAL: 0x0036ED78
extern const RwUUID rwaUUIDXboxVoiceSetOcclusionHF;
// GLOBAL: 0x0036ED88
extern const RwUUID rwaUUIDXboxVoiceGetOcclusionHF;
// GLOBAL: 0x0036ED98
extern const RwUUID rwaUUIDXboxVoiceSetOcclusionLFRatio;
// GLOBAL: 0x0036EDA8
extern const RwUUID rwaUUIDXboxVoiceGetOcclusionLFRatio;
// GLOBAL: 0x0036EDB8
extern const RwUUID rwaUUIDXboxVoiceSetReverb;
// GLOBAL: 0x0036EDC8
extern const RwUUID rwaUUIDXboxVoiceGetReverb;

/* the 3D voice interface (core/rwaif3dvoice.c); the plain voice interface shares all from SetFrequency on */
// GLOBAL: 0x0036DCBC
extern const RwUUID rwaUUIDVoiceSetPosition;
// GLOBAL: 0x0036DCCC
extern const RwUUID rwaUUIDVoiceGetPosition;
// GLOBAL: 0x0036DCDC
extern const RwUUID rwaUUIDVoiceSetVelocity;
// GLOBAL: 0x0036DCEC
extern const RwUUID rwaUUIDVoiceGetVelocity;
// GLOBAL: 0x0036DCFC
extern const RwUUID rwaUUIDVoiceSetUp;
// GLOBAL: 0x0036DD0C
extern const RwUUID rwaUUIDVoiceGetUp;
// GLOBAL: 0x0036DD1C
extern const RwUUID rwaUUIDVoiceSetAt;
// GLOBAL: 0x0036DD2C
extern const RwUUID rwaUUIDVoiceGetAt;
// GLOBAL: 0x0036DD3C
extern const RwUUID rwaUUIDVoiceSetMinDistance;
// GLOBAL: 0x0036DD4C
extern const RwUUID rwaUUIDVoiceGetMinDistance;
// GLOBAL: 0x0036DD5C
extern const RwUUID rwaUUIDVoiceSetMaxDistance;
// GLOBAL: 0x0036DD6C
extern const RwUUID rwaUUIDVoiceGetMaxDistance;
// GLOBAL: 0x0036DD8C
extern const RwUUID rwaUUIDVoiceSetFrequency;
// GLOBAL: 0x0036DD9C
extern const RwUUID rwaUUIDVoiceGetFrequency;
// GLOBAL: 0x0036DDAC
extern const RwUUID rwaUUIDVoiceSetVolume;
// GLOBAL: 0x0036DDBC
extern const RwUUID rwaUUIDVoiceGetVolume;
// GLOBAL: 0x0036DDCC
extern const RwUUID rwaUUIDVoiceSetPlaying;
// GLOBAL: 0x0036DDDC
extern const RwUUID rwaUUIDVoiceGetPlaying;
// GLOBAL: 0x0036DDEC
extern const RwUUID rwaUUIDVoiceSetPlayPosition;
// GLOBAL: 0x0036DDFC
extern const RwUUID rwaUUIDVoiceGetPlayPosition;
// GLOBAL: 0x0036DE0C
extern const RwUUID rwaUUIDVoiceSetLooped;
// GLOBAL: 0x0036DE1C
extern const RwUUID rwaUUIDVoiceGetLooped;
// GLOBAL: 0x0036DE2C
extern const RwUUID rwaUUIDVoiceSetWave;
// GLOBAL: 0x0036DE3C
extern const RwUUID rwaUUIDVoiceGetWave;
// GLOBAL: 0x0036DE4C
extern const RwUUID rwaUUIDVoiceSetPan;
// GLOBAL: 0x0036DE5C
extern const RwUUID rwaUUIDVoiceGetPan;
// GLOBAL: 0x0036DE6C
extern const RwUUID rwaUUIDVoiceGetState;
// GLOBAL: 0x0036DE7C
extern const RwUUID rwaUUIDVoiceSetSendLevel;
// GLOBAL: 0x0036DE8C
extern const RwUUID rwaUUIDVoiceGetSendLevel;
// GLOBAL: 0x0036DE9C
extern const RwUUID rwaUUIDVoiceSetOutput;
// GLOBAL: 0x0036DEAC
extern const RwUUID rwaUUIDVoiceGetOutput;

/* the device interface (core/rwaifdevice.c) */
// GLOBAL: 0x0036DECC
extern const RwUUID rwaUUIDDeviceSetVolume;
// GLOBAL: 0x0036DEDC
extern const RwUUID rwaUUIDDeviceGetVolume;
// GLOBAL: 0x0036DEEC
extern const RwUUID rwaUUIDDeviceSetListener;
// GLOBAL: 0x0036DEFC
extern const RwUUID rwaUUIDDeviceGetListener;
// GLOBAL: 0x0036DF0C
extern const RwUUID rwaUUIDDeviceSetReverb;
// GLOBAL: 0x0036DF1C
extern const RwUUID rwaUUIDDeviceGetReverb;
// GLOBAL: 0x0036DF2C
extern const RwUUID rwaUUIDDeviceSetSpeakers;
// GLOBAL: 0x0036DF3C
extern const RwUUID rwaUUIDDeviceGetSpeakers;
// GLOBAL: 0x0036DF4C
extern const RwUUID rwaUUIDDeviceSet5;          /* the Xbox device does nothing for it */
// GLOBAL: 0x0036DF5C
extern const RwUUID rwaUUIDDeviceSetSoundList;
// GLOBAL: 0x0036DF6C
extern const RwUUID rwaUUIDDeviceGetSoundList;

#endif /* RENDERWARE_AUDIO_RWAVOICE_H */
