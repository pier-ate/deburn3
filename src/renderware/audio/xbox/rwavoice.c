/*
 * RenderWare Audio on the Xbox: the voice, one DirectSound buffer that plays a wave, or a submix other voices play into.
 *
 * Every buffer has the whole wave memory of the device as its data; a wave is a play region in it. Setting something only marks it
 * (rwaVOICEFLAG*DIRTY); VoiceEndFrame gives what has changed to DirectSound.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 */
#include <math.h>
#include <stdio.h>
#include "renderware/audio/rwavoice.h"
#include "renderware/audio/rwauuid.h"
#include "renderware/audio/rwaxboxwave.h"

#define voiceHEARALL (rwaHEARROLLOFF | rwaHEARDOPPLER | rwaHEARDIRECTION)

typedef struct SubmixSearch {
    RwUInt32  mixBin;                   /* +0x00 */
    RwaVoice *voice;                    /* +0x04 */
} SubmixSearch;

const RwUUID rwaUUIDXboxVoiceClass = {0x61DC3746, 0x5C48, 0x4D00, {0xBB, 0xF8, 0xE3, 0x96, 0x7F, 0x22, 0xAF, 0xF5}};

#define voicePI          3.14159265358979323846
#define voiceDEGREES(d)  ((RwReal)((d) * voicePI / 180.0))

static const RwReal minFrequency = (RwReal)DSBFREQUENCY_MIN;
static const RwReal maxFrequency = (RwReal)DSBFREQUENCY_MAX;
/* where the speakers stand. Single constants, not arrays: the code reads them from here, elements of a const array become literals. */
static const RwReal angleFrontLeft = voiceDEGREES(30.0);
static const RwReal angleFrontRight = voiceDEGREES(330.0);
static const RwReal angleCentre = voiceDEGREES(0.0);
static const RwReal angleBackLeft = voiceDEGREES(110.0);
static const RwReal angleBackRight = voiceDEGREES(250.0);
static const RwReal angleFull = voiceDEGREES(360.0);
/* the encoded pan law: level = sin(angle + offset) * scale + bias */
static const RwReal offsetFrontLeft = voiceDEGREES(65.0);
static const RwReal offsetFrontRight = voiceDEGREES(-245.0);
static const RwReal offsetCentre = voiceDEGREES(-90.0);
static const RwReal offsetBackLeft = voiceDEGREES(-55.0);
static const RwReal offsetBackRight = voiceDEGREES(-125.0);
static const RwReal scaleFrontLeft = 0.75f;
static const RwReal biasFrontLeft = 0.0f;
static const RwReal scaleFrontRight = 0.75f;
static const RwReal biasFrontRight = 0.0f;
static const RwReal scaleCentre = 0.475f;
static const RwReal biasCentre = 0.325f;
static const RwReal scaleBackLeft = 0.575f;
static const RwReal biasBackLeft = 0.325f;
static const RwReal scaleBackRight = 0.575f;
static const RwReal biasBackRight = 0.325f;
/* one point: no rolloff by DirectSound, the listener has computed it */
static const RwReal rolloffCurve = 1.0f;
/* a constant of this file too (0x36EABC): as a number it would be the one that RenderWare Graphics' balight.c has at 0x36D6B8 */
static const RwReal angleQuarter = voiceDEGREES(90.0);
/* likewise (0x36EAC0): the game code's own pi / 4 is another object (0x3B1818) */
static const RwReal angleEighth = voiceDEGREES(45.0);

/* where the angle stands between two speakers, 0 .. pi / 2: sine and cosine of it are the levels of the two */
static __inline RwReal PanAngle(RwReal angle, RwReal from, RwReal to)
{
    return (RwReal)((angle - from) / (to - from)) * angleQuarter;
}

static void *VoiceAttrSetConeOrientation(RwaObject *object, RwInt32 index, void *value);
static void *VoiceAttrGetConeOrientation(RwaObject *object, RwInt32 index, void *value);
static void *VoiceAttrSetBufferConeOrientation(RwaObject *object, RwInt32 index, void *value);
static void *VoiceAttrGetBufferConeOrientation(RwaObject *object, RwInt32 index, void *value);
static void *VoiceAttrSetInsideConeAngle(RwaObject *object, RwInt32 index, void *value);
static void *VoiceAttrGetInsideConeAngle(RwaObject *object, RwInt32 index, void *value);
static void *VoiceAttrSetOutsideConeAngle(RwaObject *object, RwInt32 index, void *value);
static void *VoiceAttrGetOutsideConeAngle(RwaObject *object, RwInt32 index, void *value);
static void *VoiceAttrSetConeOutsideVolume(RwaObject *object, RwInt32 index, void *value);
static void *VoiceAttrGetConeOutsideVolume(RwaObject *object, RwInt32 index, void *value);
static void *VoiceAttrSetDirect(RwaObject *object, RwInt32 index, void *value);
static void *VoiceAttrGetDirect(RwaObject *object, RwInt32 index, void *value);
static void *VoiceAttrSetObstructionHF(RwaObject *object, RwInt32 index, void *value);
static void *VoiceAttrGetObstructionHF(RwaObject *object, RwInt32 index, void *value);
static void *VoiceAttrSetObstructionLFRatio(RwaObject *object, RwInt32 index, void *value);
static void *VoiceAttrGetObstructionLFRatio(RwaObject *object, RwInt32 index, void *value);
static void *VoiceAttrSetOcclusionHF(RwaObject *object, RwInt32 index, void *value);
static void *VoiceAttrGetOcclusionHF(RwaObject *object, RwInt32 index, void *value);
static void *VoiceAttrSetOcclusionLFRatio(RwaObject *object, RwInt32 index, void *value);
static void *VoiceAttrGetOcclusionLFRatio(RwaObject *object, RwInt32 index, void *value);
static void *VoiceAttrSetReverb(RwaObject *object, RwInt32 index, void *value);
static void *VoiceAttrGetReverb(RwaObject *object, RwInt32 index, void *value);
static void *VoiceAttrSetPosition(RwaObject *object, RwInt32 index, void *value);
static void *VoiceAttrGetPosition(RwaObject *object, RwInt32 index, void *value);
static void *VoiceAttrSetVelocity(RwaObject *object, RwInt32 index, void *value);
static void *VoiceAttrGetVelocity(RwaObject *object, RwInt32 index, void *value);
static void *VoiceAttrSetBufferPosition(RwaObject *object, RwInt32 index, void *value);
static void *VoiceAttrGetBufferPosition(RwaObject *object, RwInt32 index, void *value);
static void *VoiceAttrSetBufferVelocity(RwaObject *object, RwInt32 index, void *value);
static void *VoiceAttrGetBufferVelocity(RwaObject *object, RwInt32 index, void *value);
static void *VoiceAttrSetMinDistance(RwaObject *object, RwInt32 index, void *value);
static void *VoiceAttrGetMinDistance(RwaObject *object, RwInt32 index, void *value);
static void *VoiceAttrSetMaxDistance(RwaObject *object, RwInt32 index, void *value);
static void *VoiceAttrGetMaxDistance(RwaObject *object, RwInt32 index, void *value);
static void *VoiceAttrSetFrequency(RwaObject *object, RwInt32 index, void *value);
static void *VoiceAttrGetFrequency(RwaObject *object, RwInt32 index, void *value);
static void *VoiceAttrSetVolume(RwaObject *object, RwInt32 index, void *value);
static void *VoiceAttrGetVolume(RwaObject *object, RwInt32 index, void *value);
static void *VoiceAttrSetPlaying(RwaObject *object, RwInt32 index, void *value);
static void *VoiceAttrGetPlaying(RwaObject *object, RwInt32 index, void *value);
static void *VoiceAttrSetPlayPosition(RwaObject *object, RwInt32 index, void *value);
static void *VoiceAttrGetPlayPosition(RwaObject *object, RwInt32 index, void *value);
static void *VoiceAttrSetLooped(RwaObject *object, RwInt32 index, void *value);
static void *VoiceAttrGetLooped(RwaObject *object, RwInt32 index, void *value);
static void *VoiceAttrSetWave(RwaObject *object, RwInt32 index, void *value);
static void *VoiceAttrGetWave(RwaObject *object, RwInt32 index, void *value);
static void *VoiceAttrSetPan(RwaObject *object, RwInt32 index, void *value);
static void *VoiceAttrGetPan(RwaObject *object, RwInt32 index, void *value);
static void *VoiceAttrGet2D(RwaObject *object, RwInt32 index, void *value);
static void *VoiceAttrSetReverbLevel(RwaObject *object, RwInt32 index, void *value);
static void *VoiceAttrGetReverbLevel(RwaObject *object, RwInt32 index, void *value);
static void *VoiceAttrSetMixLevels(RwaObject *object, RwInt32 index, void *value);
static void *VoiceAttrGetMixLevels(RwaObject *object, RwInt32 index, void *value);

/* a buffer needs a format at its birth; the wave's own comes with RwaVoiceSetWave */
// GLOBAL: 0x003C3878
static WAVEFORMATEX defaultFormat = {WAVE_FORMAT_PCM, 1, 48000, 96000, 2, 16, sizeof(WAVEFORMATEX)};

/* What the 3D voice's interface calls the position and velocity relative to the listener are the buffer's own position and velocity here. */
// GLOBAL: 0x003C3890
static RwaAttribute voiceSetTable[] = {
    RWAATTRIBUTEROW(rwaUUIDXboxVoiceSetConeOrientation, rwaUUIDTypeV3d, VoiceAttrSetConeOrientation),
    RWAATTRIBUTEROW(rwaUUIDXboxVoiceSetBufferConeOrientation, rwaUUIDTypeV3d, VoiceAttrSetBufferConeOrientation),
    RWAATTRIBUTEROW(rwaUUIDXboxVoiceSetInsideConeAngle, rwaUUIDTypeUInt32, VoiceAttrSetInsideConeAngle),
    RWAATTRIBUTEROW(rwaUUIDXboxVoiceSetOutsideConeAngle, rwaUUIDTypeUInt32, VoiceAttrSetOutsideConeAngle),
    RWAATTRIBUTEROW(rwaUUIDXboxVoiceSetConeOutsideVolume, rwaUUIDTypeReal, VoiceAttrSetConeOutsideVolume),
    RWAATTRIBUTEROW(rwaUUIDXboxVoiceSetDirect, rwaUUIDTypeInt32, VoiceAttrSetDirect),
    RWAATTRIBUTEROW(rwaUUIDXboxVoiceSetObstructionHF, rwaUUIDTypeInt32, VoiceAttrSetObstructionHF),
    RWAATTRIBUTEROW(rwaUUIDXboxVoiceSetObstructionLFRatio, rwaUUIDTypeReal, VoiceAttrSetObstructionLFRatio),
    RWAATTRIBUTEROW(rwaUUIDXboxVoiceSetOcclusionHF, rwaUUIDTypeInt32, VoiceAttrSetOcclusionHF),
    RWAATTRIBUTEROW(rwaUUIDXboxVoiceSetOcclusionLFRatio, rwaUUIDTypeReal, VoiceAttrSetOcclusionLFRatio),
    RWAATTRIBUTEROW(rwaUUIDXboxVoiceSetReverb, rwaUUIDTypePointer, VoiceAttrSetReverb),
    RWAATTRIBUTEROW(rwaUUIDVoiceSetPosition, rwaUUIDTypeV3d, VoiceAttrSetPosition),
    RWAATTRIBUTEROW(rwaUUIDVoiceSetVelocity, rwaUUIDTypeV3d, VoiceAttrSetVelocity),
    RWAATTRIBUTEROW(rwaUUIDVoiceSetListenerRelativePos, rwaUUIDTypeV3d, VoiceAttrSetBufferPosition),
    RWAATTRIBUTEROW(rwaUUIDVoiceSetListenerRelativeVel, rwaUUIDTypeV3d, VoiceAttrSetBufferVelocity),
    RWAATTRIBUTEROW(rwaUUIDVoiceSetMinDistance, rwaUUIDTypeReal, VoiceAttrSetMinDistance),
    RWAATTRIBUTEROW(rwaUUIDVoiceSetMaxDistance, rwaUUIDTypeReal, VoiceAttrSetMaxDistance),
    RWAATTRIBUTEROW(rwaUUIDVoiceSetFrequency, rwaUUIDTypeReal, VoiceAttrSetFrequency),
    RWAATTRIBUTEROW(rwaUUIDVoiceSetVolume, rwaUUIDTypeReal, VoiceAttrSetVolume),
    RWAATTRIBUTEROW(rwaUUIDVoiceSetPlaying, rwaUUIDTypeBool, VoiceAttrSetPlaying),
    RWAATTRIBUTEROW(rwaUUIDVoiceSetPlayPosition, rwaUUIDTypeUInt32, VoiceAttrSetPlayPosition),
    RWAATTRIBUTEROW(rwaUUIDVoiceSetLooped, rwaUUIDTypeBool, VoiceAttrSetLooped),
    RWAATTRIBUTEROW(rwaUUIDVoiceSetWave, rwaUUIDTypePointer, VoiceAttrSetWave),
    RWAATTRIBUTEROW(rwaUUIDVoiceSetPan, rwaUUIDTypeReal, VoiceAttrSetPan),
    RWAATTRIBUTEROW(rwaUUIDVoiceSetSendLevel, rwaUUIDTypeReal, VoiceAttrSetReverbLevel),
    RWAATTRIBUTEROW(rwaUUIDVoiceSetMixLevels, rwaUUIDTypePointer, VoiceAttrSetMixLevels),
};

// GLOBAL: 0x003C3B00
static RwaAttribute voiceGetTable[] = {
    RWAATTRIBUTEROW(rwaUUIDXboxVoiceGetConeOrientation, rwaUUIDTypeV3d, VoiceAttrGetConeOrientation),
    RWAATTRIBUTEROW(rwaUUIDXboxVoiceGetBufferConeOrientation, rwaUUIDTypeV3d, VoiceAttrGetBufferConeOrientation),
    RWAATTRIBUTEROW(rwaUUIDXboxVoiceGetInsideConeAngle, rwaUUIDTypeUInt32, VoiceAttrGetInsideConeAngle),
    RWAATTRIBUTEROW(rwaUUIDXboxVoiceGetOutsideConeAngle, rwaUUIDTypeUInt32, VoiceAttrGetOutsideConeAngle),
    RWAATTRIBUTEROW(rwaUUIDXboxVoiceGetConeOutsideVolume, rwaUUIDTypeReal, VoiceAttrGetConeOutsideVolume),
    RWAATTRIBUTEROW(rwaUUIDXboxVoiceGetDirect, rwaUUIDTypeInt32, VoiceAttrGetDirect),
    RWAATTRIBUTEROW(rwaUUIDXboxVoiceGetObstructionHF, rwaUUIDTypeInt32, VoiceAttrGetObstructionHF),
    RWAATTRIBUTEROW(rwaUUIDXboxVoiceGetObstructionLFRatio, rwaUUIDTypeReal, VoiceAttrGetObstructionLFRatio),
    RWAATTRIBUTEROW(rwaUUIDXboxVoiceGetOcclusionHF, rwaUUIDTypeInt32, VoiceAttrGetOcclusionHF),
    RWAATTRIBUTEROW(rwaUUIDXboxVoiceGetOcclusionLFRatio, rwaUUIDTypeReal, VoiceAttrGetOcclusionLFRatio),
    RWAATTRIBUTEROW(rwaUUIDXboxVoiceGetReverb, rwaUUIDTypePointer, VoiceAttrGetReverb),
    RWAATTRIBUTEROW(rwaUUIDVoiceGetPosition, rwaUUIDTypeV3d, VoiceAttrGetPosition),
    RWAATTRIBUTEROW(rwaUUIDVoiceGetVelocity, rwaUUIDTypeV3d, VoiceAttrGetVelocity),
    RWAATTRIBUTEROW(rwaUUIDVoiceGetListenerRelativePos, rwaUUIDTypeV3d, VoiceAttrGetBufferPosition),
    RWAATTRIBUTEROW(rwaUUIDVoiceGetListenerRelativeVel, rwaUUIDTypeV3d, VoiceAttrGetBufferVelocity),
    RWAATTRIBUTEROW(rwaUUIDVoiceGetMinDistance, rwaUUIDTypeReal, VoiceAttrGetMinDistance),
    RWAATTRIBUTEROW(rwaUUIDVoiceGetMaxDistance, rwaUUIDTypeReal, VoiceAttrGetMaxDistance),
    RWAATTRIBUTEROW(rwaUUIDVoiceGetFrequency, rwaUUIDTypeReal, VoiceAttrGetFrequency),
    RWAATTRIBUTEROW(rwaUUIDVoiceGetVolume, rwaUUIDTypeReal, VoiceAttrGetVolume),
    RWAATTRIBUTEROW(rwaUUIDVoiceGetPlaying, rwaUUIDTypeBool, VoiceAttrGetPlaying),
    RWAATTRIBUTEROW(rwaUUIDVoiceGetPlayPosition, rwaUUIDTypeUInt32, VoiceAttrGetPlayPosition),
    RWAATTRIBUTEROW(rwaUUIDVoiceGetLooped, rwaUUIDTypeBool, VoiceAttrGetLooped),
    RWAATTRIBUTEROW(rwaUUIDVoiceGetWave, rwaUUIDTypePointer, VoiceAttrGetWave),
    RWAATTRIBUTEROW(rwaUUIDVoiceGetPan, rwaUUIDTypeReal, VoiceAttrGetPan),
    RWAATTRIBUTEROW(rwaUUIDVoiceGet2D, rwaUUIDTypeBool, VoiceAttrGet2D),
    RWAATTRIBUTEROW(rwaUUIDVoiceGetSendLevel, rwaUUIDTypeReal, VoiceAttrGetReverbLevel),
    RWAATTRIBUTEROW(rwaUUIDVoiceGetMixLevels, rwaUUIDTypePointer, VoiceAttrGetMixLevels),
};

/* the outputs of a mix description (RwaMixEntry.output) as DirectSound's mix bins; 0 is no output, and the last, 30, is DSMIXBIN_FXSEND_19 */
// GLOBAL: 0x003C3D88
static RwUInt8 outputMixBins[28] = {
    DSMIXBIN_FRONT_LEFT, DSMIXBIN_FRONT_LEFT, DSMIXBIN_FRONT_RIGHT, DSMIXBIN_BACK_LEFT, DSMIXBIN_BACK_RIGHT, DSMIXBIN_FRONT_CENTER,
    DSMIXBIN_LOW_FREQUENCY, DSMIXBIN_I3DL2, DSMIXBIN_FXSEND_0, DSMIXBIN_FXSEND_1, DSMIXBIN_FXSEND_2, DSMIXBIN_FXSEND_3,
    DSMIXBIN_FXSEND_4, DSMIXBIN_FXSEND_5, DSMIXBIN_FXSEND_6, DSMIXBIN_FXSEND_7, DSMIXBIN_FXSEND_8, DSMIXBIN_FXSEND_9,
    DSMIXBIN_FXSEND_10, DSMIXBIN_FXSEND_11, DSMIXBIN_FXSEND_12, DSMIXBIN_FXSEND_13, DSMIXBIN_FXSEND_14, DSMIXBIN_FXSEND_15,
    DSMIXBIN_FXSEND_16, DSMIXBIN_FXSEND_17, DSMIXBIN_FXSEND_18, 30,
};

// GLOBAL: 0x0041CA90
static RwaAttributeSet voiceAttributes = {0};
// GLOBAL: 0x0041CAA8
static RwaClass voiceClass = {0};
// GLOBAL: 0x0041CB04
static RwLinkList voicePins = {0};
/* buffers created by RwaVoiceSetWave, for the message */
// GLOBAL: 0x0041CB0C
static RwUInt32 numBuffers = 0;
// GLOBAL: 0x0041CB10
static RwBool voiceClassOpen = FALSE;

/* the setters as macros: the constructor and the frame function have them in line */
#define voiceSETPOSITION(v, p)        ((v)->voice.position = *(p))
#define voiceSETVELOCITY(v, p)        ((v)->voice.velocity = *(p))
#define voiceSETCONEORIENTATION(v, p) ((v)->voice.coneOrientation = *(p))
#define voiceDATA(object) (&((RwaVoice *)(object))->voice)
#define voiceFROMDATA(data) ((RwaVoice *)((RwUInt8 *)(data) - offsetof(RwaVoice, voice)))
/* v: RwaVoice *, data: its RwaVoiceData *. Every setter goes from the object to the data and back: this is the only form found that gives
   the stores of the constructor and of the frame function, which load and store the flags once for every setter. */
#define voiceSET(v, data, member, value, flag)                                                                           \
    {                                                                                                                    \
        RwaVoiceData *_data = &(v)->voice;                                                                               \
        RwaVoice     *_v = voiceFROMDATA(_data);                                                                         \
        _v->voice.member = (value);                                                                                      \
        _v->voice.flags |= (flag);                                                                                       \
    }
#define voiceSETMINDISTANCE(v, data, d)   voiceSET(v, data, ds3d.flMinDistance, d, rwaVOICEFLAG3DDIRTY)
#define voiceSETMAXDISTANCE(v, data, d)   voiceSET(v, data, ds3d.flMaxDistance, d, rwaVOICEFLAG3DDIRTY)
#define voiceSETFREQUENCY(v, data, f)     voiceSET(v, data, frequency, f, rwaVOICEFLAGFREQUENCYDIRTY)
#define voiceSETVOLUME(v, data, f)        voiceSET(v, data, volume, f, rwaVOICEFLAGVOLUMEDIRTY)
#define voiceSETPAN(v, data, f)           voiceSET(v, data, pan, f, rwaVOICEFLAGPANDIRTY)
#define voiceSETDIRECT(v, data, l)        voiceSET(v, data, direct, l, rwaVOICEFLAGREVERBDIRTY)
#define voiceSETOBSTRUCTIONHF(v, data, l) voiceSET(v, data, obstructionHF, l, rwaVOICEFLAGREVERBDIRTY)
#define voiceSETOBSTRUCTIONLF(v, data, f) voiceSET(v, data, obstructionLFRatio, f, rwaVOICEFLAGREVERBDIRTY)
#define voiceSETOCCLUSIONHF(v, data, l)   voiceSET(v, data, occlusionHF, l, rwaVOICEFLAGREVERBDIRTY)
#define voiceSETOCCLUSIONLF(v, data, f)   voiceSET(v, data, occlusionLFRatio, f, rwaVOICEFLAGREVERBDIRTY)
#define voiceSETREVERB(v, data, r)        voiceSET(v, data, reverb, *(r), rwaVOICEFLAGREVERBDIRTY)
/* DirectSound's x axis points the other way */
#define voiceSETBUFFERVECTOR(v, data, member, p)                                                                         \
    {                                                                                                                    \
        RwaVoiceData *_data = &(v)->voice;                                                                               \
        RwaVoice     *_v = voiceFROMDATA(_data);                                                                         \
        _v->voice.ds3d.member.x = -(p)->x;                                                                               \
        _v->voice.ds3d.member.y = (p)->y;                                                                                \
        _v->voice.ds3d.member.z = (p)->z;                                                                                \
        _v->voice.flags |= rwaVOICEFLAG3DDIRTY;                                                                          \
    }
#define voiceGETBUFFERVECTOR(v, member, p)                                                                               \
    ((p)->x = -(v)->voice.ds3d.member.x, (p)->y = (v)->voice.ds3d.member.y, (p)->z = (v)->voice.ds3d.member.z)
#define voiceSETPLAYING(data, playing)                                                                                   \
    {                                                                                                                    \
        if (playing) {                                                                                                   \
            (data)->flags |= rwaVOICEFLAGPLAYING;                                                                        \
        } else {                                                                                                         \
            (data)->flags &= ~rwaVOICEFLAGPLAYING;                                                                       \
        }                                                                                                                \
        (data)->flags |= rwaVOICEFLAGPLAYDIRTY;                                                                          \
    }
#define voiceSETLOOPED(data, looped)                                                                                     \
    {                                                                                                                    \
        if (looped) {                                                                                                    \
            (data)->flags |= rwaVOICEFLAGLOOPED;                                                                         \
        } else {                                                                                                         \
            (data)->flags &= ~rwaVOICEFLAGLOOPED;                                                                        \
        }                                                                                                                \
    }

/* data: RwaVoiceData * */
#define voiceDROPWAVE(data)                                                                                              \
    if ((data)->wave) {                                                                                                  \
        (data)->wave = NULL;                                                                                             \
        (data)->flags &= ~rwaVOICEFLAGWAVEDIRTY;                                                                         \
    }
#define voiceRELEASEBUFFER(data)                                                                                         \
    {                                                                                                                    \
        IDirectSoundBuffer_Release((data)->buffer);                                                                      \
        (data)->buffer = NULL;                                                                                           \
    }

// FUNCTION: 0x0020B450
RwaObject *RwaVoiceCreate(RwaObject *parent, void *params, RwUInt32 flags, RwaObjectAllocFn alloc, void *data)
{
    return RwaObjectCreate(&voiceClass, parent, flags, params, alloc, data);
}

// FUNCTION: 0x0020B480
RwBool _rwaVoiceClassClose(void)
{
    if (voiceClassOpen) {
        if (!_rwaXboxVoiceInterfaceClose()) {
            return FALSE;
        }
        voiceClassOpen = FALSE;
    }
    return RwaClassDestroy(&voiceClass);
}

static __inline RwBool VoiceHasMixBin(const RwaVoiceData *voice, RwUInt32 mixBin)
{
    RwUInt32 i;

    for (i = 0; i < voice->mixBins.count; i++) {
        if (voice->mixBins.pairs[i].dwMixBin == mixBin) {
            return TRUE;
        }
    }
    return FALSE;
}

/* Makes the buffer ready for a new wave: positional or not, whether its mix bins have the reverb, and everything at the beginning. The mix bins
   are those the voice has had so far: with its first wave, and for a submix, it has none yet, so rwaVOICEFLAGHASI3DL2 goes. */
// FUNCTION: 0x0020B4B0
static RwBool VoiceResetBuffer(RwaVoiceData *voice, RwBool positional)
{

    if (positional) {
        voice->flags |= rwaVOICEFLAG3D;
        if (!(voice->flags & rwaVOICEFLAGSOFTWARE3D)) {
            if (FAILED(IDirectSoundBuffer_SetRolloffCurve(voice->buffer, &rolloffCurve, 1, DS3D_DEFERRED))) {
                return FALSE;
            }
        }
    } else {
        voice->flags &= ~rwaVOICEFLAG3D;
    }
    if (VoiceHasMixBin(voice, DSMIXBIN_I3DL2)) {
        voice->flags |= rwaVOICEFLAGHASI3DL2;
    } else {
        voice->flags &= ~rwaVOICEFLAGHASI3DL2;
    }
    voice->playPosition = 0;
    voice->playCursor = 0;
    voice->startCursor = 0;
    voice->distanceVolume = 1.0f;
    return TRUE;
}

/* For RwaObjectForAll: the submix that takes a mix bin. FALSE for any other object, and RwaObjectForAll stops at the first FALSE: a mistake,
   for the search begins with the object made last and ends there, unless that is the submix. */
// FUNCTION: 0x0020B550
static RwBool VoiceFindSubmix(RwaObject *object, void *data)
{
    SubmixSearch *search = (SubmixSearch *)data;

    if (!RwaUUIDCompare(&rwaUUIDXboxVoiceClass, object->cls->id.uuid) &&
        ((RwaVoice *)object)->voice.inputMixBin == search->mixBin) {
        search->voice = (RwaVoice *)object;
        return TRUE;
    }
    return FALSE;
}

static __inline RwBool BufferIsPlaying(LPDIRECTSOUNDBUFFER buffer)
{
    if (buffer) {
        DWORD status = 0;

        if (SUCCEEDED(IDirectSoundBuffer_GetStatus(buffer, &status))) {
            return status & DSBSTATUS_PLAYING;
        }
    }
    return FALSE;
}

/* stops the buffer and waits for it, maxTries times at most (-1 = as long as it takes); FALSE = it still plays */
// FUNCTION: 0x0020B590
static RwBool VoiceStop(RwaVoiceData *voice, RwUInt32 maxTries)
{
    LPDIRECTSOUNDBUFFER buffer = voice->buffer;
    RwBool              result = TRUE;

    if (BufferIsPlaying(buffer)) {
        RwUInt32 tries = 0;

        result = FALSE;
        IDirectSoundBuffer_StopEx(buffer, 0, 0);
        do {
            DWORD status;

            if (maxTries < (RwUInt32)-1) {
                tries++;
            }
            Sleep(0);
            IDirectSoundBuffer_GetStatus(buffer, &status);
            if (!(status & DSBSTATUS_PLAYING)) {
                result = TRUE;
                break;
            }
        } while (tries <= maxTries);
    }
    return result;
}

/*
 * The levels of the six speakers for a device with the encoded pan law: the mix description's levels go in, and a negative level turns
 * into a positive one in the mix bin whose effect changes the sign (RwaDeviceData.negativeBins). The first six levels must be those of front
 * left, front right, centre, subwoofer, back left and back right, whatever the description says: its outputs are not looked at here. With the
 * wave's rwaWAVEFLAG80 they replace the levels that VoicePan found, else they scale them.
 */
#define voiceSETMIXBIN(pair, bin)                                                                                        \
    if ((pair)->dwMixBin != (bin)) {                                                                                     \
        (pair)->dwMixBin = (bin);                                                                                        \
        changed = TRUE;                                                                                                  \
    }
#define voiceENCODELEVEL(level, i, positive, negative)                                                                   \
    {                                                                                                                    \
        DSMIXBINVOLUMEPAIR *pair = &voice->mixBins.pairs[i];                                                             \
                                                                                                                         \
        if (*(level) < 0.0f) {                                                                                           \
            voiceSETMIXBIN(pair, negative)                                                                               \
            *(level) = (RwReal)fabs(*(level));                                                                           \
        } else {                                                                                                         \
            voiceSETMIXBIN(pair, positive)                                                                               \
        }                                                                                                                \
    }

/* `pair` in front of the test, not in its arms: that gives frontLeft its register (EBX) */
// FUNCTION: 0x0020B610
static void VoiceEncodeLevels(RwaVoiceData *voice, RwReal *frontLeft, RwReal *frontRight, RwReal *centre, RwReal *lowFrequency,
                              RwReal *backLeft, RwReal *backRight)
{
    RwaDeviceData *device = voice->device;
    RwBool         changed = FALSE;

    if (voice->mixLevels && voice->wave) {
        if (RwaWaveGetFlag80(voice->wave) == TRUE) {
            *frontLeft = voice->mixLevels->levels[0];
            *frontRight = voice->mixLevels->levels[1];
            *centre = voice->mixLevels->levels[2];
            *lowFrequency = voice->mixLevels->levels[3];
            *backLeft = voice->mixLevels->levels[4];
            *backRight = voice->mixLevels->levels[5];
        } else {
            *frontLeft *= voice->mixLevels->levels[0];
            *frontRight *= voice->mixLevels->levels[1];
            *centre *= voice->mixLevels->levels[2];
            *lowFrequency *= voice->mixLevels->levels[3];
            *backLeft *= voice->mixLevels->levels[4];
            *backRight *= voice->mixLevels->levels[5];
        }
    }
    voiceENCODELEVEL(frontLeft, 0, device->positiveBins[0], device->negativeBins[0])
    voiceENCODELEVEL(frontRight, 1, device->positiveBins[1], device->negativeBins[1])
    voiceENCODELEVEL(centre, 2, device->positiveBins[4], device->negativeBins[4])
    voiceSETMIXBIN(&voice->mixBins.pairs[3], device->lowFrequencyBin)
    voiceENCODELEVEL(backLeft, 4, device->positiveBins[2], device->negativeBins[2])
    voiceENCODELEVEL(backRight, 5, device->positiveBins[3], device->negativeBins[3])
    if (changed) {
        DSMIXBINS mixBins;

        mixBins.lpMixBinVolumePairs = voice->mixBins.pairs;
        mixBins.dwMixBinCount = voice->mixBins.count;
        if (FAILED(IDirectSoundBuffer_SetMixBins(voice->buffer, &mixBins))) {
            voiceRELEASEBUFFER(voice)
        }
    }
}

/* the levels of the speakers for a sound from an angle: with constant power between the two next to it, or encoded for a surround decoder */
// FUNCTION: 0x0020B8F0
static void VoicePan(RwReal angle, RwReal *frontLeft, RwReal *frontRight, RwReal *centre, RwReal *lowFrequency, RwReal *backLeft,
                     RwReal *backRight, RwaVoiceData *voice)
{
    RwaDeviceData *device = voice->device;
    RwReal         a, level;

    switch (device->speakers) {
    case rwaSPEAKERSSURROUND:
    case rwaSPEAKERSDIGITAL:
        if (device->encodedPan) {
            *centre = (RwReal)sin(angle + offsetCentre) * scaleCentre + biasCentre;
            *frontLeft = (RwReal)sin(angle + offsetFrontLeft) * scaleFrontLeft + biasFrontLeft;
            *frontRight = (RwReal)sin(angle + offsetFrontRight) * scaleFrontRight + biasFrontRight;
            *backLeft = (RwReal)sin(angle + offsetBackLeft) * scaleBackLeft + biasBackLeft;
            *backRight = (RwReal)sin(angle + offsetBackRight) * scaleBackRight + biasBackRight;
        } else if (angle >= angleFrontRight) {
            a = PanAngle(angle, angleFrontRight, angleFull);
            *centre = (RwReal)sin(a);
            *frontRight = (RwReal)cos(a);
            *frontLeft = 0.0f;
            *backRight = 0.0f;
            *backLeft = 0.0f;
        } else if (angleFrontLeft > angle && angle >= angleCentre) {
            a = PanAngle(angle, angleCentre, angleFrontLeft);
            *frontLeft = (RwReal)sin(a);
            *centre = (RwReal)cos(a);
            *backRight = 0.0f;
            *frontRight = 0.0f;
            *backLeft = 0.0f;
        } else if (angleBackLeft > angle && angle >= angleFrontLeft) {
            a = PanAngle(angle, angleFrontLeft, angleBackLeft);
            *backLeft = (RwReal)sin(a);
            *frontLeft = (RwReal)cos(a);
            *backRight = 0.0f;
            *frontRight = 0.0f;
            *centre = 0.0f;
        } else if (angleBackRight > angle && angle >= angleBackLeft) {
            a = PanAngle(angle, angleBackLeft, angleBackRight);
            *backRight = (RwReal)sin(a);
            *backLeft = (RwReal)cos(a);
            *frontLeft = 0.0f;
            *frontRight = 0.0f;
            *centre = 0.0f;
        } else if (angleFrontRight > angle && angle >= angleBackRight) {
            a = PanAngle(angle, angleBackRight, angleFrontRight);
            *frontRight = (RwReal)sin(a);
            *backRight = (RwReal)cos(a);
            *frontLeft = 0.0f;
            *backLeft = 0.0f;
            *centre = 0.0f;
        }
        if (voice->mixLevels) {
            *lowFrequency = 1.0f;
        } else {
            *lowFrequency = 0.0f;
        }
        return;
    default:
        a = angle * 0.5f;
        level = (RwReal)sin(angleEighth + a);
        *frontLeft = level >= 0.0f ? level : -level;
        level = (RwReal)sin(a - angleEighth);
        *frontRight = level >= 0.0f ? level : -level;
        /* the same four lines in both cases, not behind the switch: the compiler merges them, but the number of uses decides the
           registers of the parameters */
        *centre = 0.0f;
        *lowFrequency = 0.0f;
        *backLeft = 0.0f;
        *backRight = 0.0f;
        break;
    case rwaSPEAKERSMONO:
        *frontLeft = 1.0f;
        *frontRight = 1.0f;
        *centre = 0.0f;
        *lowFrequency = 0.0f;
        *backLeft = 0.0f;
        *backRight = 0.0f;
        break;
    }
}

// FUNCTION: 0x0020BBD0
static void *VoiceDefaultParams(void *unused, void *params)
{
    RwaVoiceParams *p = (RwaVoiceParams *)params;

    p->flags = rwaVOICEFLAG3DMASK;
    p->inputMixBin = 0;
    p->mixBins = NULL;
    p->outputVoice = NULL;
    p->headroom = 1.0f;
    return unused;
}

// FUNCTION: 0x0020BC00
void RwaVoiceSetPosition(RwaVoice *voice, const RwV3d *position)
{
    voiceSETPOSITION(voice, position);
}

// FUNCTION: 0x0020BC20
void RwaVoiceSetVelocity(RwaVoice *voice, const RwV3d *velocity)
{
    voiceSETVELOCITY(voice, velocity);
}

// FUNCTION: 0x0020BC40
void RwaVoiceSetMinDistance(RwaVoice *voice, RwReal distance)
{
    voiceSETMINDISTANCE(voice, &voice->voice, distance);
}

// FUNCTION: 0x0020BC60
void RwaVoiceSetMaxDistance(RwaVoice *voice, RwReal distance)
{
    voiceSETMAXDISTANCE(voice, &voice->voice, distance);
}

// FUNCTION: 0x0020BC80
void RwaVoiceSetFrequency(RwaVoice *voice, RwReal frequency)
{
    voiceSETFREQUENCY(voice, &voice->voice, frequency);
}

// FUNCTION: 0x0020BCA0
RwReal RwaVoiceGetFrequency(const RwaVoice *voice)
{
    return voice->voice.frequency;
}

// FUNCTION: 0x0020BCB0
void RwaVoiceSetVolume(RwaVoice *voice, RwReal volume)
{
    voiceSETVOLUME(voice, &voice->voice, volume);
}

// FUNCTION: 0x0020BCD0
RwReal RwaVoiceGetVolume(const RwaVoice *voice)
{
    return voice->voice.volume;
}

// FUNCTION: 0x0020BCE0
void RwaVoicePlay(RwaVoice *voice, RwBool play)
{
    voiceSETPLAYING(&voice->voice, play)
}

// FUNCTION: 0x0020BD20
RwBool RwaVoiceIsPlaying(const RwaVoice *voice)
{
    return (voice->voice.flags & rwaVOICEFLAGPLAYING) != 0;
}

/* only for a voice that has a wave; ADPCM begins at the block that has the sample */
// FUNCTION: 0x0020BD30
void RwaVoiceSetPlayPosition(RwaVoice *voice, RwUInt32 samples)
{
    RwUInt32 cursor;

    /* the Xbox's ADPCM has 64 samples in a block of 36 bytes a channel */
    if (!RwaUUIDCompare(voice->voice.wave->format.codec, &rwaUUIDCodecXboxADPCM)) {
        cursor = samples / 64 * voice->voice.wave->format.numChannels * 36;
    } else {
        cursor = (voice->voice.wave->targetFormat.bitDepth >> 3) * voice->voice.wave->targetFormat.numChannels * samples;
    }
    voice->voice.playCursor = cursor;
    voice->voice.startCursor = cursor;
    voice->voice.playPosition = samples;
    voice->voice.flags |= rwaVOICEFLAGPOSITIONDIRTY;
}

// FUNCTION: 0x0020BDB0
RwUInt32 RwaVoiceGetPlayPosition(const RwaVoice *voice)
{
    return voice->voice.playPosition;
}

// FUNCTION: 0x0020BDC0
void RwaVoiceSetLooped(RwaVoice *voice, RwBool looped)
{
    voiceSETLOOPED(&voice->voice, looped)
}

/* the mix bins of a voice that has none of its own; hardware3D: DirectSound pans, not VoicePan */
// FUNCTION: 0x0020BDF0
static __inline void VoiceGetDefaultMixBins(DSMIXBINS *mixBins, RwUInt32 speakers, RwBool positional, RwUInt32 numChannels, RwBool hardware3D,
                                            RwBool reverb)
{
    if (positional) {
        if (hardware3D) {
            if (speakers == rwaSPEAKERSDIGITAL) {
                *mixBins = _rwaDefaultMixBins[rwaMIXBINS3DSURROUND];
            } else {
                *mixBins = _rwaDefaultMixBins[rwaMIXBINS3DREVERB];
            }
        } else if (reverb) {
            *mixBins = _rwaDefaultMixBins[rwaMIXBINS51SEND];
        } else {
            *mixBins = _rwaDefaultMixBins[rwaMIXBINS51];
        }
    } else if (speakers == rwaSPEAKERSSURROUND) {
        *mixBins = _rwaDefaultMixBins[rwaMIXBINS51];
    } else {
        switch (numChannels) {
        case 1:
        case 2:
            *mixBins = _rwaDefaultMixBins[rwaMIXBINSSTEREO];
            break;
        case 4:
            *mixBins = _rwaDefaultMixBins[rwaMIXBINSQUAD];
            break;
        case 6:
            *mixBins = _rwaDefaultMixBins[rwaMIXBINS51];
            break;
        }
    }
}

/* Drops the old wave and takes a new one; NULL only stops the voice. The buffer is made with the first wave, and again when a positional wave
   follows one that is not, or the other way round. If DirectSound refuses anything, the voice is left without buffer and wave. */
// FUNCTION: 0x0020BEB0
void RwaVoiceSetWave(RwaVoice *rwaVoice, RwaWave *wave)
{
    RwaVoiceData  *voice = &rwaVoice->voice;
    RwaWaveFormat *format;
    RwBool         positional;
    RwBool         created;
    HRESULT        result;
    DWORD          start;
    /* all of them out here: the function has a stack slot of its own for each */
    DSBUFFERDESC        desc;
    DSMIXBINS           mixBins;
    char                message[128];
    WAVEFORMATEX        pcm;
    XBOXADPCMWAVEFORMAT adpcm;

    voiceDROPWAVE(voice)
    if (wave) {
        created = FALSE;
        format = &wave->targetFormat;
        positional = (wave->flags & rwaWAVEFLAGPOSITIONAL) != 0;
        if (voice->buffer && positional != (RwBool)((voice->flags & rwaVOICEFLAG3D) != 0)) {
            VoiceStop(voice, (RwUInt32)-1);
            voiceRELEASEBUFFER(voice)
        }
        if (!voice->buffer) {
            VoiceGetDefaultMixBins(&mixBins, voice->device->speakers, positional, 1, !(voice->flags & rwaVOICEFLAGSOFTWARE3D),
                                   voice->device->flags & rwaDEVICEFLAGREVERB);
            desc.dwBufferBytes = 0;
            if (voice->flags & rwaVOICEFLAGSOFTWARE3D) {
                desc.dwFlags = 0;
            } else {
                desc.dwFlags = positional ? DSBCAPS_CTRL3D | DSBCAPS_MUTE3DATMAXDISTANCE : 0;
            }
            desc.dwInputMixBin = 0;
            desc.dwSize = sizeof(desc);
            desc.lpMixBins = &mixBins;
            desc.lpwfxFormat = &defaultFormat;
            result = IDirectSound_CreateSoundBuffer(voice->device->directSound, &desc, &voice->buffer, NULL);
            if (FAILED(result)) {
                /* the messages go nowhere in this build */
                sprintf(message, "buffer create fail state = 0x%lx buffer count = %d error = %d\n", voice, numBuffers, result);
                sprintf(message, "bufferDesc = 0x%lx\n", &desc);
                return;
            }
            numBuffers++;
            if (SUCCEEDED(IDirectSoundBuffer_SetBufferData(voice->buffer, voice->device->memory, voice->device->memorySize))) {
                created = TRUE;
            } else {
                voiceRELEASEBUFFER(voice)
                return;
            }
        }
        /* the buffer needs the wave's format */
        if (format->numChannels != voice->format.numChannels || format->codec != voice->format.codec ||
            format->bitDepth != voice->format.bitDepth || created) {
            if (!created) {
                VoiceStop(voice, (RwUInt32)-1);
            }
            if (!RwaUUIDCompare(format->codec, &rwaUUIDCodecXboxADPCM)) {
                adpcm.wfx.wFormatTag = WAVE_FORMAT_XBOX_ADPCM;
                adpcm.wfx.nChannels = format->numChannels;
                adpcm.wfx.nSamplesPerSec = format->sampleRate;
                adpcm.wfx.wBitsPerSample = 4;
                adpcm.wfx.cbSize = sizeof(adpcm) - sizeof(adpcm.wfx);
                adpcm.wfx.nBlockAlign = (WORD)(format->numChannels * 36);
                adpcm.wfx.nAvgBytesPerSec = adpcm.wfx.nBlockAlign * adpcm.wfx.nSamplesPerSec / 64;
                adpcm.wSamplesPerBlock = 64;
                if (FAILED(IDirectSoundBuffer_SetFormat(voice->buffer, (LPCWAVEFORMATEX)&adpcm))) {
                    voiceRELEASEBUFFER(voice)
                    return;
                }
            } else {
                memset(&pcm, 0, sizeof(pcm));
                pcm.wFormatTag = WAVE_FORMAT_PCM;
                pcm.nChannels = format->numChannels;
                pcm.nSamplesPerSec = format->sampleRate;
                pcm.wBitsPerSample = format->bitDepth;
                pcm.nBlockAlign = (WORD)(pcm.nChannels * (pcm.wBitsPerSample >> 3));
                pcm.nAvgBytesPerSec = pcm.nBlockAlign * pcm.nSamplesPerSec;
                if (FAILED(IDirectSoundBuffer_SetFormat(voice->buffer, &pcm))) {
                    voiceRELEASEBUFFER(voice)
                    return;
                }
            }
            if (voice->flags & rwaVOICEFLAGHASOUTPUT) {
                if (FAILED(IDirectSoundBuffer_SetOutputBuffer(voice->buffer, voice->outputVoice->voice.buffer))) {
                    voiceRELEASEBUFFER(voice)
                    return;
                }
            } else {
                voice->flags |= rwaVOICEFLAGMIXBINSDIRTY;
            }
            {
                /* a size with a name of its own is loaded in front of the address */
                RwUInt32 size = sizeof(RwaWaveFormat);

                memcpy(&voice->format, format, size);
            }
        }
        voice->flags |= rwaVOICEFLAGMIXBINSDIRTY;
        /* the wave is a region of the device's memory */
        start = (RwUInt8 *)_rwaXboxWaveGetAddress(wave->data) - (RwUInt8 *)voice->device->memory;
        if (FAILED(IDirectSoundBuffer_SetPlayRegion(voice->buffer, start, format->dataSize)) ||
            FAILED(IDirectSoundBuffer_SetLoopRegion(voice->buffer, 0, format->dataSize)) ||
            FAILED(IDirectSoundBuffer_SetCurrentPosition(voice->buffer, 0)) ||
            FAILED(IDirectSoundBuffer_SetHeadroom(voice->buffer, voice->flags & rwaVOICEFLAGHEADROOM ? voice->headroom
                                                                 : positional                       ? voice->device->headroom3D
                                                                                                    : voice->device->headroom2D)) ||
            !VoiceResetBuffer(voice, positional)) {
            voiceRELEASEBUFFER(voice)
            return;
        }
        voice->flags |= rwaVOICEFLAGWAVEDIRTY;
        voice->wave = wave;
    } else {
        VoiceStop(voice, (RwUInt32)-1);
    }
}

// FUNCTION: 0x0020C280
RwaWave *RwaVoiceGetWave(const RwaVoice *voice)
{
    return voice->voice.wave;
}

// FUNCTION: 0x0020C290
void RwaVoiceSetPan(RwaVoice *voice, RwReal pan)
{
    voiceSETPAN(voice, &voice->voice, pan);
}

// FUNCTION: 0x0020C2B0
void RwaVoiceSetReverbLevel(RwaVoice *voice, RwReal level)
{
    voice->voice.reverb.lRoom = _rwaVolumeToMillibel(level);
    voice->voice.flags |= rwaVOICEFLAGREVERBDIRTY;
}

// FUNCTION: 0x0020C2D0
void RwaVoiceSetMixLevels(RwaVoice *voice, RwaMixLevels *mixLevels)
{
    voice->voice.mixLevels = mixLevels;
    voice->voice.flags |= rwaVOICEFLAGMIXBINSDIRTY;
}

// FUNCTION: 0x0020C2F0
static void *VoiceAttrSetConeOrientation(RwaObject *object, RwInt32 index, void *value)
{
    voiceSETCONEORIENTATION((RwaVoice *)object, (const RwV3d *)value);
    return object;
}

// FUNCTION: 0x0020C310
static void *VoiceAttrGetConeOrientation(RwaObject *object, RwInt32 index, void *value)
{
    *(RwV3d *)value = ((RwaVoice *)object)->voice.coneOrientation;
    return object;
}

// FUNCTION: 0x0020C330
static void *VoiceAttrSetBufferConeOrientation(RwaObject *object, RwInt32 index, void *value)
{
    voiceSETBUFFERVECTOR((RwaVoice *)object, voiceDATA(object), vConeOrientation, (const RwV3d *)value);
    return object;
}

// FUNCTION: 0x0020C360
static void *VoiceAttrGetBufferConeOrientation(RwaObject *object, RwInt32 index, void *value)
{
    voiceGETBUFFERVECTOR((RwaVoice *)object, vConeOrientation, (RwV3d *)value);
    return object;
}

// FUNCTION: 0x0020C390
static void *VoiceAttrSetInsideConeAngle(RwaObject *object, RwInt32 index, void *value)
{
    ((RwaVoice *)object)->voice.ds3d.dwInsideConeAngle = *(const RwUInt32 *)value;
    ((RwaVoice *)object)->voice.flags |= rwaVOICEFLAG3DDIRTY;
    return object;
}

// FUNCTION: 0x0020C3B0
static void *VoiceAttrGetInsideConeAngle(RwaObject *object, RwInt32 index, void *value)
{
    *(RwUInt32 *)value = ((RwaVoice *)object)->voice.ds3d.dwInsideConeAngle;
    return object;
}

// FUNCTION: 0x0020C3D0
static void *VoiceAttrSetOutsideConeAngle(RwaObject *object, RwInt32 index, void *value)
{
    ((RwaVoice *)object)->voice.ds3d.dwOutsideConeAngle = *(const RwUInt32 *)value;
    ((RwaVoice *)object)->voice.flags |= rwaVOICEFLAG3DDIRTY;
    return object;
}

// FUNCTION: 0x0020C3F0
static void *VoiceAttrGetOutsideConeAngle(RwaObject *object, RwInt32 index, void *value)
{
    *(RwUInt32 *)value = ((RwaVoice *)object)->voice.ds3d.dwOutsideConeAngle;
    return object;
}

// FUNCTION: 0x0020C410
static void *VoiceAttrSetConeOutsideVolume(RwaObject *object, RwInt32 index, void *value)
{
    RwReal volume = *(const RwReal *)value;

    ((RwaVoice *)object)->voice.ds3d.lConeOutsideVolume = _rwaVolumeToMillibel(volume);
    ((RwaVoice *)object)->voice.flags |= rwaVOICEFLAG3DDIRTY;
    return object;
}

/* a linear volume of dB * 100 */
#define voiceMILLIBELTOVOLUME(l) ((RwReal)pow(10.0, (l) * 0.0005f))

// FUNCTION: 0x0020C440
static void *VoiceAttrGetConeOutsideVolume(RwaObject *object, RwInt32 index, void *value)
{
    *(RwReal *)value = voiceMILLIBELTOVOLUME(((RwaVoice *)object)->voice.ds3d.lConeOutsideVolume);
    return object;
}

// FUNCTION: 0x0020C470
static void *VoiceAttrSetDirect(RwaObject *object, RwInt32 index, void *value)
{
    voiceSETDIRECT((RwaVoice *)object, voiceDATA(object), *(const RwInt32 *)value);
    return object;
}

// FUNCTION: 0x0020C490
static void *VoiceAttrGetDirect(RwaObject *object, RwInt32 index, void *value)
{
    *(RwInt32 *)value = ((RwaVoice *)object)->voice.direct;
    return object;
}

// FUNCTION: 0x0020C4B0
static void *VoiceAttrSetObstructionHF(RwaObject *object, RwInt32 index, void *value)
{
    voiceSETOBSTRUCTIONHF((RwaVoice *)object, voiceDATA(object), *(const RwInt32 *)value);
    return object;
}

// FUNCTION: 0x0020C4D0
static void *VoiceAttrGetObstructionHF(RwaObject *object, RwInt32 index, void *value)
{
    *(RwInt32 *)value = ((RwaVoice *)object)->voice.obstructionHF;
    return object;
}

// FUNCTION: 0x0020C4F0
static void *VoiceAttrSetObstructionLFRatio(RwaObject *object, RwInt32 index, void *value)
{
    voiceSETOBSTRUCTIONLF((RwaVoice *)object, voiceDATA(object), *(const RwReal *)value);
    return object;
}

// FUNCTION: 0x0020C510
static void *VoiceAttrGetObstructionLFRatio(RwaObject *object, RwInt32 index, void *value)
{
    *(RwReal *)value = ((RwaVoice *)object)->voice.obstructionLFRatio;
    return object;
}

// FUNCTION: 0x0020C530
static void *VoiceAttrSetOcclusionHF(RwaObject *object, RwInt32 index, void *value)
{
    voiceSETOCCLUSIONHF((RwaVoice *)object, voiceDATA(object), *(const RwInt32 *)value);
    return object;
}

// FUNCTION: 0x0020C550
static void *VoiceAttrGetOcclusionHF(RwaObject *object, RwInt32 index, void *value)
{
    *(RwInt32 *)value = ((RwaVoice *)object)->voice.occlusionHF;
    return object;
}

// FUNCTION: 0x0020C570
static void *VoiceAttrSetOcclusionLFRatio(RwaObject *object, RwInt32 index, void *value)
{
    voiceSETOCCLUSIONLF((RwaVoice *)object, voiceDATA(object), *(const RwReal *)value);
    return object;
}

// FUNCTION: 0x0020C590
static void *VoiceAttrGetOcclusionLFRatio(RwaObject *object, RwInt32 index, void *value)
{
    *(RwReal *)value = ((RwaVoice *)object)->voice.occlusionLFRatio;
    return object;
}

// FUNCTION: 0x0020C5B0
static void *VoiceAttrSetReverb(RwaObject *object, RwInt32 index, void *value)
{
    voiceSETREVERB((RwaVoice *)object, voiceDATA(object), (const DSI3DL2LISTENER *)value);
    return object;
}

// FUNCTION: 0x0020C5D0
static void *VoiceAttrGetReverb(RwaObject *object, RwInt32 index, void *value)
{
    *(DSI3DL2LISTENER *)value = ((RwaVoice *)object)->voice.reverb;
    return object;
}

// FUNCTION: 0x0020C5F0
static void *VoiceAttrSetPosition(RwaObject *object, RwInt32 index, void *value)
{
    voiceSETPOSITION((RwaVoice *)object, (const RwV3d *)value);
    return object;
}

// FUNCTION: 0x0020C610
static void *VoiceAttrGetPosition(RwaObject *object, RwInt32 index, void *value)
{
    *(RwV3d *)value = ((RwaVoice *)object)->voice.position;
    return object;
}

// FUNCTION: 0x0020C630
static void *VoiceAttrSetVelocity(RwaObject *object, RwInt32 index, void *value)
{
    voiceSETVELOCITY((RwaVoice *)object, (const RwV3d *)value);
    return object;
}

// FUNCTION: 0x0020C650
static void *VoiceAttrGetVelocity(RwaObject *object, RwInt32 index, void *value)
{
    *(RwV3d *)value = ((RwaVoice *)object)->voice.velocity;
    return object;
}

// FUNCTION: 0x0020C670
static void *VoiceAttrSetBufferPosition(RwaObject *object, RwInt32 index, void *value)
{
    voiceSETBUFFERVECTOR((RwaVoice *)object, voiceDATA(object), vPosition, (const RwV3d *)value);
    return object;
}

// FUNCTION: 0x0020C6A0
static void *VoiceAttrGetBufferPosition(RwaObject *object, RwInt32 index, void *value)
{
    voiceGETBUFFERVECTOR((RwaVoice *)object, vPosition, (RwV3d *)value);
    return object;
}

// FUNCTION: 0x0020C6D0
static void *VoiceAttrSetBufferVelocity(RwaObject *object, RwInt32 index, void *value)
{
    voiceSETBUFFERVECTOR((RwaVoice *)object, voiceDATA(object), vVelocity, (const RwV3d *)value);
    return object;
}

// FUNCTION: 0x0020C700
static void *VoiceAttrGetBufferVelocity(RwaObject *object, RwInt32 index, void *value)
{
    voiceGETBUFFERVECTOR((RwaVoice *)object, vVelocity, (RwV3d *)value);
    return object;
}

// FUNCTION: 0x0020C730
static void *VoiceAttrSetMinDistance(RwaObject *object, RwInt32 index, void *value)
{
    voiceSETMINDISTANCE((RwaVoice *)object, voiceDATA(object), *(const RwReal *)value);
    return object;
}

// FUNCTION: 0x0020C750
static void *VoiceAttrGetMinDistance(RwaObject *object, RwInt32 index, void *value)
{
    *(RwReal *)value = ((RwaVoice *)object)->voice.ds3d.flMinDistance;
    return object;
}

// FUNCTION: 0x0020C770
static void *VoiceAttrSetMaxDistance(RwaObject *object, RwInt32 index, void *value)
{
    voiceSETMAXDISTANCE((RwaVoice *)object, voiceDATA(object), *(const RwReal *)value);
    return object;
}

// FUNCTION: 0x0020C790
static void *VoiceAttrGetMaxDistance(RwaObject *object, RwInt32 index, void *value)
{
    *(RwReal *)value = ((RwaVoice *)object)->voice.ds3d.flMaxDistance;
    return object;
}

// FUNCTION: 0x0020C7B0
static void *VoiceAttrSetFrequency(RwaObject *object, RwInt32 index, void *value)
{
    voiceSETFREQUENCY((RwaVoice *)object, voiceDATA(object), *(const RwReal *)value);
    return object;
}

// FUNCTION: 0x0020C7D0
static void *VoiceAttrGetFrequency(RwaObject *object, RwInt32 index, void *value)
{
    *(RwReal *)value = ((RwaVoice *)object)->voice.frequency;
    return object;
}

// FUNCTION: 0x0020C7E0
static void *VoiceAttrSetVolume(RwaObject *object, RwInt32 index, void *value)
{
    voiceSETVOLUME((RwaVoice *)object, voiceDATA(object), *(const RwReal *)value);
    return object;
}

// FUNCTION: 0x0020C800
static void *VoiceAttrGetVolume(RwaObject *object, RwInt32 index, void *value)
{
    *(RwReal *)value = ((RwaVoice *)object)->voice.volume;
    return object;
}

// FUNCTION: 0x0020C810
static void *VoiceAttrSetPlaying(RwaObject *object, RwInt32 index, void *value)
{
    voiceSETPLAYING(voiceDATA(object), *(const RwBool *)value)
    return object;
}

// FUNCTION: 0x0020C850
static void *VoiceAttrGetPlaying(RwaObject *object, RwInt32 index, void *value)
{
    *(RwBool *)value = (((RwaVoice *)object)->voice.flags & rwaVOICEFLAGPLAYING) != 0;
    return object;
}

// FUNCTION: 0x0020C870
static void *VoiceAttrSetPlayPosition(RwaObject *object, RwInt32 index, void *value)
{
    RwaVoiceSetPlayPosition((RwaVoice *)object, *(const RwUInt32 *)value);
    return object;
}

// FUNCTION: 0x0020C890
static void *VoiceAttrGetPlayPosition(RwaObject *object, RwInt32 index, void *value)
{
    *(RwUInt32 *)value = ((RwaVoice *)object)->voice.playPosition;
    return object;
}

// FUNCTION: 0x0020C8B0
static void *VoiceAttrSetLooped(RwaObject *object, RwInt32 index, void *value)
{
    voiceSETLOOPED(voiceDATA(object), *(const RwBool *)value)
    return object;
}

// FUNCTION: 0x0020C8E0
static void *VoiceAttrGetLooped(RwaObject *object, RwInt32 index, void *value)
{
    *(RwBool *)value = (((RwaVoice *)object)->voice.flags & rwaVOICEFLAGLOOPED) == rwaVOICEFLAGLOOPED;
    return object;
}

// FUNCTION: 0x0020C900
static void *VoiceAttrSetWave(RwaObject *object, RwInt32 index, void *value)
{
    RwaVoiceSetWave((RwaVoice *)object, (RwaWave *)value);
    return object;
}

// FUNCTION: 0x0020C920
static void *VoiceAttrGetWave(RwaObject *object, RwInt32 index, void *value)
{
    *(RwaWave **)value = ((RwaVoice *)object)->voice.wave;
    return object;
}

// FUNCTION: 0x0020C940
static void *VoiceAttrSetPan(RwaObject *object, RwInt32 index, void *value)
{
    voiceSETPAN((RwaVoice *)object, voiceDATA(object), *(const RwReal *)value);
    return object;
}

// FUNCTION: 0x0020C960
static void *VoiceAttrGetPan(RwaObject *object, RwInt32 index, void *value)
{
    *(RwReal *)value = ((RwaVoice *)object)->voice.pan;
    return object;
}

/* does the voice play without a position? */
// FUNCTION: 0x0020C970
static void *VoiceAttrGet2D(RwaObject *object, RwInt32 index, void *value)
{
    RwaVoice *voice = (RwaVoice *)object;
    RwBool    state = FALSE;

    if (voice->voice.wave) {
        state = (voice->voice.wave->flags & rwaWAVEFLAGPOSITIONAL) == 0;
    } else if (voice->voice.flags & rwaVOICEFLAGSUBMIX) {
        state = (voice->voice.flags & rwaVOICEFLAG3DMASK) == 0;
    }
    *(RwBool *)value = state;
    return object;
}

// FUNCTION: 0x0020C9B0
static void *VoiceAttrSetReverbLevel(RwaObject *object, RwInt32 index, void *value)
{
    RwReal level = *(const RwReal *)value;

    ((RwaVoice *)object)->voice.reverb.lRoom = _rwaVolumeToMillibel(level);
    ((RwaVoice *)object)->voice.flags |= rwaVOICEFLAGREVERBDIRTY;
    return object;
}

// FUNCTION: 0x0020C9E0
static void *VoiceAttrGetReverbLevel(RwaObject *object, RwInt32 index, void *value)
{
    *(RwReal *)value = voiceMILLIBELTOVOLUME(((RwaVoice *)object)->voice.reverb.lRoom);
    return object;
}

// FUNCTION: 0x0020CA10
static void *VoiceAttrSetMixLevels(RwaObject *object, RwInt32 index, void *value)
{
    ((RwaVoice *)object)->voice.mixLevels = (RwaMixLevels *)value;
    ((RwaVoice *)object)->voice.flags |= rwaVOICEFLAGMIXBINSDIRTY;
    return object;
}

// FUNCTION: 0x0020CA30
static void *VoiceAttrGetMixLevels(RwaObject *object, RwInt32 index, void *value)
{
    *(RwaMixLevels **)value = ((RwaVoice *)object)->voice.mixLevels;
    return object;
}

/* takes the parameters, sets everything to its default, and makes the buffer of a submix; that of a voice with a wave comes with the wave */
// FUNCTION: 0x0020CA50
static RwaObject *VoiceConstruct(RwaObject *object, RwaObject *parent, void *params, RwaObjectAllocFn alloc, void *data)
{
    RwaVoice             *rwaVoice = (RwaVoice *)object;
    RwaVoiceData         *voice = &rwaVoice->voice;
    const RwaVoiceParams *p = (const RwaVoiceParams *)params;

    voice->flags = p->flags;
    voice->outputVoice = p->outputVoice;
    voice->inputMixBin = p->inputMixBin;
    voice->flags |= p->flags & rwaVOICEFLAGHEADROOM;
    voice->headroom = -_rwaVolumeToMillibel(p->headroom);
    voice->buffer = NULL;
    memset(&voice->mixBins, 0, sizeof(voice->mixBins));
    memset(&voice->ownMixBins, 0, sizeof(voice->ownMixBins));
    if (p->mixBins) {
        RwUInt32 found = 0;
        RwUInt32 i, k;

        /* A list with the four 3D bins is for a positional voice, one with none of them for the other kind, and one with only some of them is
           ignored. With rwaVOICEFLAGSOFTWARE3D every list is for a positional voice. */
        for (i = 0; i < _rwaDefaultMixBins[rwaMIXBINS3D].dwMixBinCount; i++) {
            for (k = 0; k < p->mixBins->count; k++) {
                if (_rwaDefaultMixBins[rwaMIXBINS3D].lpMixBinVolumePairs[i].dwMixBin == p->mixBins->bins[k].mixBin) {
                    found++;
                    break;
                }
            }
            if (found == _rwaDefaultMixBins[rwaMIXBINS3D].dwMixBinCount) {
                break;
            }
        }
        if (found == _rwaDefaultMixBins[rwaMIXBINS3D].dwMixBinCount) {
            voice->flags |= rwaVOICEFLAGMIXBINS3D;
            voice->ownMixBins.count = p->mixBins->count;
            _rwaMixBinLevelsToVolumes(p->mixBins, voice->ownMixBins.pairs);
        } else if (voice->flags & rwaVOICEFLAGSOFTWARE3D) {
            voice->flags |= rwaVOICEFLAGMIXBINS3D;
            voice->ownMixBins.count = p->mixBins->count;
            _rwaMixBinLevelsToVolumes(p->mixBins, voice->ownMixBins.pairs);
        } else if (found <= 0) {
            voice->flags |= rwaVOICEFLAGMIXBINS2D;
            voice->ownMixBins.count = p->mixBins->count;
            _rwaMixBinLevelsToVolumes(p->mixBins, voice->ownMixBins.pairs);
        }
        /* no submix given: the one that takes one of the list's bins */
        if (!voice->outputVoice) {
            SubmixSearch search = {0, NULL};

            for (i = 0; i < voice->ownMixBins.count; i++) {
                search.mixBin = voice->ownMixBins.pairs[i].dwMixBin;
                RwaObjectForAll(VoiceFindSubmix, &search);
                if (search.voice) {
                    voice->outputVoice = search.voice;
                    break;
                }
            }
        }
    }
    voice->flags |= voice->outputVoice ? rwaVOICEFLAGHASOUTPUT : 0;
    voice->device = RwaObjectGetData(parent, RwaDeviceData);
    {
        RwV3d zero = {0.0f, 0.0f, 0.0f};
        RwV3d ahead = {0.0f, 0.0f, 1.0f};

        voice->ds3d.dwMode = (voice->flags & rwaVOICEFLAGHEADRELATIVE) != 0;
        voice->ds3d.dwSize = sizeof(voice->ds3d);
        voice->ds3d.vPosition.x = 0.0f;
        voice->ds3d.vPosition.y = 0.0f;
        voice->ds3d.vPosition.z = 0.0f;
        voice->ds3d.vVelocity.x = 0.0f;
        voice->ds3d.vVelocity.y = 0.0f;
        voice->ds3d.vVelocity.z = 0.0f;
        voice->ds3d.vConeOrientation.x = 0.0f;
        voice->ds3d.vConeOrientation.y = 0.0f;
        voice->ds3d.vConeOrientation.z = 1.0f;
        voice->ds3d.dwInsideConeAngle = DS3D_DEFAULTCONEANGLE;
        voice->ds3d.dwOutsideConeAngle = DS3D_DEFAULTCONEANGLE;
        voice->ds3d.lConeOutsideVolume = 0;
        voice->ds3d.flDistanceFactor = 1.0f;
        voice->ds3d.flRolloffFactor = 1.0f;
        voice->ds3d.flDopplerFactor = 1.0f;
        voice->distanceVolume = 1.0f;
        voice->frequency = 48000.0f;
        voice->pan = 0.0f;
        voice->playPosition = 0;
        voice->playCursor = 0;
        voice->startCursor = 0;
        voice->wave = NULL;
        voice->mixLevels = NULL;
        if (!(voice->flags & rwaVOICEFLAGSUBMIXMASK)) {
            /* RwaVoiceSetWave(NULL), RwaVoicePlay(FALSE), RwaVoiceSetLooped(FALSE) in line */
            {
                RwaVoiceData *_data = &rwaVoice->voice;

                voiceDROPWAVE(_data)
                VoiceStop(_data, (RwUInt32)-1);
            }
            {
                RwaVoiceData *_data = &rwaVoice->voice;

                voiceSETPLAYING(_data, FALSE)
            }
            {
                RwaVoiceData *_data = &rwaVoice->voice;

                voiceSETLOOPED(_data, FALSE)
            }
        }
        voiceSETVOLUME(rwaVoice, voice, 1.0f);
        voiceSETPOSITION(rwaVoice, &zero);
        voiceSETVELOCITY(rwaVoice, &zero);
        voiceSETCONEORIENTATION(rwaVoice, &ahead);
        voiceSETMINDISTANCE(rwaVoice, voice, 1.0f);
        voiceSETMAXDISTANCE(rwaVoice, voice, 10000.0f);
    }
    RwaWaveFormatInitialize(&voice->format);
    if (voice->device->flags & rwaDEVICEFLAGREVERB) {
        DSI3DL2LISTENER reverb;

        reverb.lRoom = 0;
        reverb.lRoomHF = 0;
        reverb.flRoomRolloffFactor = 10.0f;
        reverb.flDecayTime = 1.49f;
        reverb.flDecayHFRatio = 0.83f;
        reverb.lReflections = -2602;
        reverb.flReflectionsDelay = 0.007f;
        reverb.lReverb = 200;
        reverb.flReverbDelay = 0.011f;
        reverb.flDiffusion = 100.0f;
        reverb.flDensity = 100.0f;
        reverb.flHFReference = 5000.0f;
        voiceSETREVERB(rwaVoice, voice, &reverb);
        voice->flags |= rwaVOICEFLAGHASI3DL2;
        voiceSETDIRECT(rwaVoice, voice, 0);
        voiceSETOBSTRUCTIONHF(rwaVoice, voice, 0);
        voiceSETOBSTRUCTIONLF(rwaVoice, voice, 0.25f);
        voiceSETOCCLUSIONHF(rwaVoice, voice, 0);
        voiceSETOCCLUSIONLF(rwaVoice, voice, 0.25f);
    }
    if (voice->flags & rwaVOICEFLAGSUBMIXMASK) {
        DSBUFFERDESC desc;
        DSMIXBINS    mixBins;

        voice->flags |= voice->flags & rwaVOICEFLAG3DMASK ? rwaVOICEFLAG3D : 0;
        VoiceGetDefaultMixBins(&mixBins, voice->device->speakers, (voice->flags & rwaVOICEFLAG3D) != 0, 2,
                               !(voice->flags & rwaVOICEFLAGSOFTWARE3D), voice->device->flags & rwaDEVICEFLAGREVERB);
        if (voice->flags & rwaVOICEFLAG3D) {
            if (voice->flags & rwaVOICEFLAGMIXBINS3D) {
                mixBins.dwMixBinCount = voice->ownMixBins.count;
                mixBins.lpMixBinVolumePairs = voice->ownMixBins.pairs;
            }
        } else if (voice->flags & rwaVOICEFLAGMIXBINS2D) {
            mixBins.dwMixBinCount = voice->ownMixBins.count;
            mixBins.lpMixBinVolumePairs = voice->ownMixBins.pairs;
        }
        desc.dwBufferBytes = 0;
        desc.dwFlags = voice->flags & rwaVOICEFLAGSUBMIX ? DSBCAPS_MIXIN : DSBCAPS_FXIN;
        if (!(voice->flags & rwaVOICEFLAGSOFTWARE3D)) {
            desc.dwFlags |= voice->flags & rwaVOICEFLAG3DMASK ? DSBCAPS_CTRL3D : 0;
        }
        desc.dwInputMixBin = voice->inputMixBin;
        desc.dwSize = sizeof(desc);
        desc.lpMixBins = &mixBins;
        desc.lpwfxFormat = NULL;
        if (FAILED(IDirectSound_CreateSoundBuffer(voice->device->directSound, &desc, &voice->buffer, NULL))) {
            return NULL;
        }
        VoiceResetBuffer(voice, (voice->flags & rwaVOICEFLAG3D) != 0);
        voice->mixBins.count = mixBins.dwMixBinCount;
        memcpy(voice->mixBins.pairs, mixBins.lpMixBinVolumePairs, mixBins.dwMixBinCount * sizeof(DSMIXBINVOLUMEPAIR));
        if (voice->flags & rwaVOICEFLAGHEADROOM) {
            IDirectSoundBuffer_SetHeadroom(voice->buffer, voice->headroom);
        }
    }
    voice->device->numVoices++;
    return object;
}

/* for RwaObjectForAll: stops a playing voice whose output is about to go */
// FUNCTION: 0x0020D050
static RwBool VoiceStopIfOutput(RwaObject *object, void *data)
{
    if (!RwaUUIDCompare(object->cls->id.uuid, &rwaUUIDXboxVoiceClass) && ((RwaVoice *)object)->voice.outputVoice == (RwaVoice *)data &&
        (((RwaVoice *)object)->voice.flags & rwaVOICEFLAGPLAYING)) {
        RwaVoiceData *voice = &((RwaVoice *)object)->voice;

        voiceDROPWAVE(voice)
        VoiceStop(voice, (RwUInt32)-1);
    }
    return TRUE;
}

// FUNCTION: 0x0020D0B0
static void VoiceDestruct(RwaObject *object, void *callBack, void *data)
{
    RwaVoiceData *voice = &((RwaVoice *)object)->voice;

    if (voice->flags & rwaVOICEFLAGSUBMIXMASK) {
        RwaObjectForAll(VoiceStopIfOutput, object);
    }
    voiceDROPWAVE(voice)
    VoiceStop(voice, (RwUInt32)-1);
    voice->mixLevels = NULL;
    if (voice->buffer) {
        voiceRELEASEBUFFER(voice)
    }
    voice->device->numVoices--;
}

/* the volumes of voice->mixBins to the buffer; the message goes nowhere in this build */
#define voiceUPDATEVOLUMES(voice, volumes, message, text)                                                                \
    {                                                                                                                    \
        volumes.dwMixBinCount = (voice)->mixBins.count;                                                                  \
        volumes.lpMixBinVolumePairs = (voice)->mixBins.pairs;                                                            \
        if (FAILED(IDirectSoundBuffer_SetMixBinVolumes((voice)->buffer, &volumes))) {                                    \
            sprintf(message, text, (voice));                                                                             \
        }                                                                                                                \
    }

/* -64 dB: a buffer's volume is never set lower */
#define voiceMINVOLUME 0.00063095734f

/* by value: a struct assignment in place gives another order of the loads in VoiceEndFrame */
static __inline RwV3d PhysListenerGetPosition(const RwaPhysListener *listener)
{
    return listener->position;
}

static __inline RwV3d PhysListenerGetVelocity(const RwaPhysListener *listener)
{
    return listener->velocity;
}

static __inline RwBool VoiceBufferIsPlaying(const RwaVoiceData *voice)
{
    DWORD status = 0;

    if (voice->buffer && SUCCEEDED(IDirectSoundBuffer_GetStatus(voice->buffer, &status))) {
        return status & DSBSTATUS_PLAYING;
    }
    return FALSE;
}

static __inline RwBool VoiceFindMixBin(const RwaVoiceData *voice, RwUInt32 mixBin, RwUInt32 count, RwUInt32 *index)
{
    RwUInt32 k;

    for (k = 0; k < count; k++) {
        if (mixBin == voice->mixBins.pairs[k].dwMixBin) {
            *index = k;
            return TRUE;
        }
    }
    return FALSE;
}

/* Once a frame: works out what the listener hears of the voice, gives DirectSound everything that has changed, and asks it how far the
   buffer has played. Not everything is as sparing as the flags suggest: the volume of a positional voice and the levels of a mix description
   are sent every frame, and so is the pan of a voice without a position once its reverb has been set: only for rwaVOICEFLAGSOFTWARE3D and a
   device with a reverb does somebody take its rwaVOICEFLAGREVERBDIRTY away. */
// FUNCTION: 0x0020D130
static RwaObject *VoiceEndFrame(RwaObject *object)
{
    RwaVoice     *rwaVoice = (RwaVoice *)object;
    RwaVoiceData *voice = &rwaVoice->voice;
    RwReal        frequencyScale = 1.0f;

    /* the mix bins: the voice's own list or the default one, and what the mix description needs */
    if ((voice->flags & rwaVOICEFLAGMIXBINSDIRTY) && voice->wave) {
        DSMIXBINS mixBins;
        RwBool    positional = (voice->wave->flags & rwaWAVEFLAGPOSITIONAL) != 0;

        VoiceGetDefaultMixBins(&mixBins, voice->device->speakers, positional, voice->wave->targetFormat.numChannels,
                               !(voice->flags & rwaVOICEFLAGSOFTWARE3D), voice->device->flags & rwaDEVICEFLAGREVERB);
        if (voice->ownMixBins.count) {
            if (positional) {
                if (voice->flags & rwaVOICEFLAGMIXBINS3D) {
                    mixBins.dwMixBinCount = voice->ownMixBins.count;
                    mixBins.lpMixBinVolumePairs = voice->ownMixBins.pairs;
                }
            } else {
                if (voice->flags & rwaVOICEFLAGMIXBINS2D) {
                    mixBins.dwMixBinCount = voice->ownMixBins.count;
                    mixBins.lpMixBinVolumePairs = voice->ownMixBins.pairs;
                }
            }
        }
        memcpy(voice->mixBins.pairs, mixBins.lpMixBinVolumePairs, mixBins.dwMixBinCount * sizeof(DSMIXBINVOLUMEPAIR));
        voice->mixBins.count = mixBins.dwMixBinCount;
        if (voice->wave) {
            if (voice->mixLevels) {
                const RwaMixDesc *desc = voice->mixLevels->desc;
                RwaMixEntry      *entries = desc->entries;
                RwUInt32          i, k, channel, count, mixBin;

                if (positional) {
                    /* the bins the description needs behind those the voice has */
                    for (i = 0; i < desc->numEntries; i++) {
                        count = voice->mixBins.count;
                        mixBin = outputMixBins[entries[i].output];
                        if (voice->device->speakers == rwaSPEAKERSMONO || voice->device->speakers == rwaSPEAKERSSTEREO) {
                            if (voice->flags & rwaVOICEFLAGSOFTWARE3D) {
                                if (mixBin == DSMIXBIN_FRONT_LEFT) {
                                    mixBin = DSMIXBIN_FRONT_LEFT;
                                } else if (mixBin == DSMIXBIN_FRONT_RIGHT) {
                                    mixBin = DSMIXBIN_FRONT_RIGHT;
                                } else if (mixBin == DSMIXBIN_BACK_LEFT) {
                                    mixBin = DSMIXBIN_FRONT_LEFT;
                                } else if (mixBin == DSMIXBIN_BACK_RIGHT) {
                                    mixBin = DSMIXBIN_FRONT_RIGHT;
                                }
                            } else {
                                /* without effect: outputMixBins has none of these bins */
                                if (mixBin == DSMIXBIN_XTLK_FRONT_LEFT) {
                                    mixBin = DSMIXBIN_FRONT_LEFT;
                                } else if (mixBin == DSMIXBIN_XTLK_FRONT_RIGHT) {
                                    mixBin = DSMIXBIN_FRONT_RIGHT;
                                } else if (mixBin == DSMIXBIN_XTLK_BACK_LEFT) {
                                    mixBin = DSMIXBIN_XTLK_FRONT_LEFT;
                                } else if (mixBin == DSMIXBIN_XTLK_BACK_RIGHT) {
                                    mixBin = DSMIXBIN_XTLK_FRONT_RIGHT;
                                }
                            }
                        }
                        if (VoiceFindMixBin(voice, mixBin, count, &k)) {
                            entries[i].mixBinIndex = k;
                        } else {
                            voice->mixBins.pairs[count].dwMixBin = mixBin;
                            entries[i].mixBinIndex = count;
                            voice->mixBins.count++;
                            mixBins.lpMixBinVolumePairs = voice->mixBins.pairs;
                            mixBins.dwMixBinCount = voice->mixBins.count;
                        }
                    }
                } else {
                    /* DirectSound gives the bins of a list to the channels in turn */
                    for (channel = 0; channel < (RwUInt32)desc->numChannels; channel++) {
                        k = channel;
                        for (i = 0; i < desc->numEntries; i++) {
                            if (channel == (RwUInt32)entries[i].channel) {
                                voice->mixBins.pairs[k].dwMixBin = outputMixBins[entries[i].output];
                                entries[i].mixBinIndex = k;
                                k += desc->numChannels;
                            }
                        }
                    }
                    voice->mixBins.count = desc->numEntries;
                    mixBins.lpMixBinVolumePairs = voice->mixBins.pairs;
                    mixBins.dwMixBinCount = voice->mixBins.count;
                }
            }
            if (FAILED(IDirectSoundBuffer_SetMixBins(voice->buffer, &mixBins))) {
                voiceRELEASEBUFFER(voice)
                return object;
            }
            voice->flags &= ~rwaVOICEFLAGMIXBINSDIRTY;
        }
    }
    /* the place, as the listener hears it: panned here (rwaVOICEFLAGSOFTWARE3D) or by DirectSound */
    if (voice->device->listener && (voice->flags & rwaVOICEFLAG3D) && (voice->wave || (voice->flags & rwaVOICEFLAGSUBMIXMASK))) {
        RwaSoundPlace source;
        RwaSoundHeard result;

        source.maxDistance = rwaVoice->voice.ds3d.flMaxDistance;
        source.minDistance = rwaVoice->voice.ds3d.flMinDistance;
        source.position = rwaVoice->voice.position;
        source.velocity = rwaVoice->voice.velocity;
        source.at = rwaVoice->voice.coneOrientation;
        if (voice->flags & rwaVOICEFLAGHEADRELATIVE) {
            RwV3d            velocity, position; /* in this order: it is in their stack slots */
            RwaPhysListener *listener;

            voiceSETBUFFERVECTOR(rwaVoice, voice, vPosition, &source.position);
            voiceSETBUFFERVECTOR(rwaVoice, voice, vVelocity, &source.velocity);
            voiceSETBUFFERVECTOR(rwaVoice, voice, vConeOrientation, &source.at);
            listener = (RwaPhysListener *)voice->device->listener;
            position = PhysListenerGetPosition(listener);
            velocity = PhysListenerGetVelocity(listener);
            RwV3dAddMacro(&source.position, &source.position, &position);
            RwV3dAddMacro(&source.velocity, &source.velocity, &velocity);
            _rwaPhysListenerHear((RwaPhysListener *)voice->device->listener, &source, &result, voice->device->speakers, voiceHEARALL);
        } else {
            _rwaListenerFindNearest((RwaPhysListener *)voice->device->listener, object, &source, &result, voice->device->speakers,
                                    voiceHEARALL);
            voiceSETBUFFERVECTOR(rwaVoice, voice, vPosition, &source.position);
            voiceSETBUFFERVECTOR(rwaVoice, voice, vVelocity, &source.velocity);
            voiceSETBUFFERVECTOR(rwaVoice, voice, vConeOrientation, &source.at);
        }
        voice->distanceVolume = result.rolloff;
        voice->flags |= rwaVOICEFLAGVOLUMEDIRTY;
        if (voice->flags & rwaVOICEFLAG3DDIRTY) {
            if (voice->flags & rwaVOICEFLAGSOFTWARE3D) {
                RwReal    frontLeft, frontRight, centre, lowFrequency, backLeft, backRight;
                DSMIXBINS volumes; /* beside the levels, not inside the macro: that keeps it out of their stack slots */
                char      message[128];

                VoicePan(result.angle, &frontLeft, &frontRight, &centre, &lowFrequency, &backLeft, &backRight, voice);
                if (voice->device->speakers == rwaSPEAKERSSURROUND && voice->device->encodedPan == TRUE) {
                    VoiceEncodeLevels(voice, &frontLeft, &frontRight, &centre, &lowFrequency, &backLeft, &backRight);
                }
                voice->mixBins.pairs[0].lVolume = _rwaVolumeToMillibel(frontLeft);
                voice->mixBins.pairs[1].lVolume = _rwaVolumeToMillibel(frontRight);
                voice->mixBins.pairs[2].lVolume = _rwaVolumeToMillibel(centre);
                voice->mixBins.pairs[3].lVolume = _rwaVolumeToMillibel(lowFrequency);
                voice->mixBins.pairs[4].lVolume = _rwaVolumeToMillibel(backLeft);
                voice->mixBins.pairs[5].lVolume = _rwaVolumeToMillibel(backRight);
                voiceUPDATEVOLUMES(voice, volumes, message, "SetMixBinVolumes failed in update pos state = 0x%lx\n")
                if (voice->wave) {
                    frequencyScale = result.doppler;
                    voice->flags |= rwaVOICEFLAGFREQUENCYDIRTY;
                }
            } else {
                IDirectSoundBuffer_SetAllParameters(voice->buffer, &voice->ds3d, DS3D_IMMEDIATE);
            }
            voice->flags &= ~rwaVOICEFLAG3DDIRTY;
        }
    }
    /* a new wave plays at its own rate unless somebody has set another */
    if (voice->flags & rwaVOICEFLAGWAVEDIRTY) {
        if (!(voice->flags & rwaVOICEFLAGFREQUENCYDIRTY)) {
            voiceSETFREQUENCY(rwaVoice, voice, (RwReal)voice->wave->targetFormat.sampleRate);
        }
        voice->flags &= ~rwaVOICEFLAGWAVEDIRTY;
    }
    if (voice->wave && (voice->flags & rwaVOICEFLAGFREQUENCYDIRTY)) {
        RwReal frequency = voice->frequency * frequencyScale;

        if (frequency < minFrequency) {
            frequency = minFrequency;
        } else if (frequency > maxFrequency) {
            frequency = maxFrequency;
        }
        IDirectSoundBuffer_SetFrequency(voice->buffer, (DWORD)frequency);
        voice->flags &= ~rwaVOICEFLAGFREQUENCYDIRTY;
    }
    if ((voice->flags & rwaVOICEFLAGVOLUMEDIRTY) && (voice->wave || (voice->flags & rwaVOICEFLAGSUBMIXMASK))) {
        IDirectSoundBuffer_SetVolume(voice->buffer,
                                     _rwaVolumeToMillibel(voice->device->volume * voice->distanceVolume * voice->volume *
                                                          (1.0f - voiceMINVOLUME) + voiceMINVOLUME));
        voice->flags &= ~rwaVOICEFLAGVOLUMEDIRTY;
    }
    /* a voice panned here has its reverb in the seventh bin (rwaMIXBINS51SEND) */
    if ((voice->flags & rwaVOICEFLAGREVERBDIRTY) && (voice->device->flags & rwaDEVICEFLAGREVERB) &&
        (voice->flags & rwaVOICEFLAGSOFTWARE3D) && voice->wave) {
        DSMIXBINS volumes;
        char      message[128];

        voice->mixBins.pairs[6].lVolume = voice->reverb.lRoom;
        voiceUPDATEVOLUMES(voice, volumes, message, "SetMixBinVolumes failed in reverb state = 0x%lx\n")
        voice->flags &= ~rwaVOICEFLAGREVERBDIRTY;
    }
    /* the pan of a voice without a position */
    if (((voice->flags & rwaVOICEFLAGPANDIRTY) || (voice->flags & rwaVOICEFLAGREVERBDIRTY)) && voice->wave &&
        !(voice->flags & rwaVOICEFLAG3D)) {
        RwReal    left, right;
        DSMIXBINS volumes;
        char      message[128];

        if (voice->pan > 0.0f) {
            right = 1.0f;
        } else {
            right = voice->pan + 1.0f;
        }
        if (voice->pan < 0.0f) {
            left = 1.0f;
        } else {
            left = 1.0f - voice->pan;
        }
        voice->mixBins.pairs[0].lVolume = _rwaVolumeToMillibel(left);
        voice->mixBins.pairs[1].lVolume = _rwaVolumeToMillibel(right);
        voiceUPDATEVOLUMES(voice, volumes, message, "SetMixBinVolumes failed in pan state = 0x%lx\n")
        voice->flags &= ~rwaVOICEFLAGPANDIRTY;
    }
    /* the application's mix levels, every frame */
    if (voice->mixLevels && voice->wave) {
        RwaMixLevels     *mixLevels = voice->mixLevels;
        const RwaMixDesc *desc = mixLevels->desc;
        RwUInt32          numEntries = desc->numEntries;
        RwUInt32          i;
        DSMIXBINS         volumes;
        char              message[128];

        for (i = 0; i < numEntries; i++) {
            RwaMixEntry *entry = &desc->entries[i];

            /* The six speakers of a voice the library pans belong to VoicePan. But if it plays into a submix, these levels replace the panned
               ones: so for the voices of CPlayerChannel (cg1/audioengine.h). */
            if ((voice->flags & rwaVOICEFLAGSOFTWARE3D) && !voice->outputVoice &&
                (entry->mixBinIndex == 0 || entry->mixBinIndex == 1 || entry->mixBinIndex == 2 || entry->mixBinIndex == 3 || entry->mixBinIndex == 4 ||
                 entry->mixBinIndex == 5)) {
                continue;
            }
            voice->mixBins.pairs[entry->mixBinIndex].lVolume = _rwaVolumeToMillibel(mixLevels->levels[i]);
        }
        voiceUPDATEVOLUMES(voice, volumes, message, "SetMixBinVolumes failed. state = 0x%lx\n")
    }
    /* play or stop; the play position in samples */
    if (voice->wave) {
        if (voice->flags & rwaVOICEFLAGPLAYDIRTY) {
            if (voice->flags & rwaVOICEFLAGPLAYING) {
                IDirectSoundBuffer_SetCurrentPosition(voice->buffer, voice->startCursor);
                if (SUCCEEDED(IDirectSoundBuffer_Play(voice->buffer, 0, 0, voice->flags & rwaVOICEFLAGLOOPED ? DSBPLAY_LOOPING : 0))) {
                    voice->playCursor = voice->startCursor;
                    voice->startCursor = 0;
                }
            } else {
                IDirectSoundBuffer_StopEx(voice->buffer, 0, 0);
                voice->playCursor = 0;
            }
            voice->flags &= ~(rwaVOICEFLAGPLAYDIRTY | rwaVOICEFLAGPLAYING);
        }
        voice->playPosition = !RwaUUIDCompare(voice->wave->format.codec, &rwaUUIDCodecXboxADPCM)
                                  ? voice->playCursor / voice->wave->format.numChannels * 64 / 36
                                  : voice->playCursor * 8 / (voice->wave->format.numChannels * voice->wave->format.bitDepth);
    } else {
        voice->playPosition = 0;
    }
    /* where the buffer is, and whether it still plays */
    if (!(voice->flags & rwaVOICEFLAGSUBMIXMASK)) {
        if (VoiceBufferIsPlaying(voice)) {
            IDirectSoundBuffer_GetCurrentPosition(voice->buffer, &voice->playCursor, NULL);
            if (!(voice->flags & rwaVOICEFLAGPLAYDIRTY)) {
                voice->flags |= rwaVOICEFLAGPLAYING;
            }
        } else {
            voice->playCursor = voice->startCursor;
            if (!(voice->flags & rwaVOICEFLAGPLAYDIRTY)) {
                voice->flags &= ~rwaVOICEFLAGPLAYING;
            }
        }
    }
    voice->flags &= ~rwaVOICEFLAGPOSITIONDIRTY;
    /* the reverb of a positional voice that DirectSound pans */
    if ((voice->flags & rwaVOICEFLAGREVERBDIRTY) && (voice->flags & rwaVOICEFLAG3D) &&
        (voice->wave || (voice->flags & rwaVOICEFLAGSUBMIXMASK))) {
        if ((voice->device->flags & rwaDEVICEFLAGREVERB) && (voice->flags & rwaVOICEFLAGHASI3DL2)) {
            DSI3DL2BUFFER source;

            source.flRoomRolloffFactor = voice->reverb.flRoomRolloffFactor;
            source.lDirect = voice->direct;
            source.lDirectHF = 0;
            source.lRoom = voice->reverb.lRoom;
            source.lRoomHF = voice->reverb.lRoomHF;
            source.Obstruction.flLFRatio = voice->obstructionLFRatio;
            source.Obstruction.lHFLevel = voice->obstructionHF;
            source.Occlusion.flLFRatio = voice->occlusionLFRatio;
            source.Occlusion.lHFLevel = voice->occlusionHF;
            IDirectSoundBuffer_SetI3DL2Source(voice->buffer, &source, DS3D_IMMEDIATE);
        }
        voice->flags &= ~rwaVOICEFLAGREVERBDIRTY;
    }
    return object;
}

// FUNCTION: 0x0020DC60
static void VoiceClassSetUp(RwaClass *cls)
{
    RwaClassSetID(cls, &rwaUUIDXboxVoiceClass, NULL);
    cls->size = sizeof(RwaVoice) - sizeof(RwaObject);
    RwaClassSetAlignment(cls);
    cls->construct = VoiceConstruct;
    cls->destruct = VoiceDestruct;
    cls->endFrame = VoiceEndFrame;
    cls->defaultParams = VoiceDefaultParams;
    cls->paramsSize = sizeof(RwaVoiceParams);
}

// FUNCTION: 0x0020DEA0
RwaClass *_rwaVoiceClassRegister(void)
{
    RwaClass *cls;

    cls = RwaClassCreate(RwaClassFindByUUID(NULL, &rwaUUIDXboxDeviceClass, NULL), 0, &voiceClass, NULL, NULL,
                         rwMEMHINTDUR_EVENT | rwaID_VOICE);
    if (!cls) {
        return NULL;
    }
    VoiceClassSetUp(cls);
    return cls;
}

// FUNCTION: 0x0020DEE0
RwaClass *_rwaVoiceClassOpen(void)
{
    RwaClass     *cls;
    RwaInterface *interfaceDef;

    cls = RwaClassCreate(RwaClassFindByUUID(NULL, &rwaUUIDXboxDeviceClass, NULL), rwaCLASSFLAGHASATTRIBUTES | rwaCLASSFLAGHASPINS,
                         &voiceClass, &voiceAttributes, &voicePins, rwMEMHINTDUR_EVENT | rwaID_VOICE);
    if (!cls) {
        return NULL;
    }
    VoiceClassSetUp(cls);
    if (!RwaClassSetAttributes(cls, voiceSetTable, 26, voiceGetTable, 27)) {
        RwaClassDestroy(cls);
        return NULL;
    }
    interfaceDef = _rwaXboxVoiceInterfaceOpen();
    if (!interfaceDef) {
        RwaClassDestroy(cls);
        return NULL;
    }
    RwaClassSetInterface(cls, interfaceDef);
    voiceClassOpen = TRUE;
    return cls;
}
