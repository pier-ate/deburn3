/*
 * RenderWare Audio on the Xbox: the device, one object over DirectSound with the memory of all waves and the DSP's effects.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 */
#include <stdio.h>
#include "renderware/audio/rwavoice.h"
#include "renderware/audio/rwauuid.h"
#include "renderware/audio/rwaxboxwave.h"

/* what RwaPhysListener has behind its RwaObject; the device reads it through the object's data pointer */
typedef struct PhysListenerData {
    RwV3d    position;                  /* +0x00 */
    RwV3d    velocity;                  /* +0x0C */
    RwV3d    up;                        /* +0x18 */
    RwV3d    at;                        /* +0x24 */
    RwV3d    right;                     /* +0x30 */
    RwReal   rolloffFactor;             /* +0x3C */
    RwReal   dopplerFactor;             /* +0x40 */
    RwReal   distanceFactor;            /* +0x44 */
    RwUInt32 dirty;                     /* +0x48 */
} PhysListenerData;

#define physLISTENERDIRTYROLLOFF  0x10
#define physLISTENERDIRTYDOPPLER  0x20
#define physLISTENERDIRTYDISTANCE 0x40

const RwUUID rwaUUIDXboxDeviceClass = {0xAB00FC8E, 0x4570, 0x429A, {0xA5, 0x89, 0x28, 0x6D, 0xF1, 0x94, 0x55, 0x89}};

// GLOBAL: 0x003C34B8
static DSMIXBINVOLUMEPAIR stereoPairs[DSMIXBIN_ASSIGNMENT_MAX] = {
    {DSMIXBIN_FRONT_LEFT, 0}, {DSMIXBIN_FRONT_RIGHT, 0}, {DSMIXBIN_FXSEND_0, 0}, {DSMIXBIN_FXSEND_1, 0},
};
// GLOBAL: 0x003C34F8
static DSMIXBINVOLUMEPAIR pairs3D[DSMIXBIN_ASSIGNMENT_MAX] = {DSMIXBINVOLUMEPAIRS_REQUIRED_3D};
// GLOBAL: 0x003C3538
static DSMIXBINVOLUMEPAIR pairs3DReverb[DSMIXBIN_ASSIGNMENT_MAX] = {DSMIXBINVOLUMEPAIRS_DEFAULT_3D};
// GLOBAL: 0x003C3578
static DSMIXBINVOLUMEPAIR pairs3DSurround[DSMIXBIN_ASSIGNMENT_MAX] = {
    DSMIXBINVOLUMEPAIRS_REQUIRED_3D, {DSMIXBIN_FRONT_CENTER, -900}, {DSMIXBIN_I3DL2, 0}, {DSMIXBIN_LOW_FREQUENCY, -1200},
};
// GLOBAL: 0x003C35B8
static DSMIXBINVOLUMEPAIR quadPairs[DSMIXBIN_ASSIGNMENT_MAX] = {DSMIXBINVOLUMEPAIRS_DEFAULT_4CHANNEL};
// GLOBAL: 0x003C35F8
static DSMIXBINVOLUMEPAIR pairs51[DSMIXBIN_ASSIGNMENT_MAX] = {DSMIXBINVOLUMEPAIRS_DEFAULT_6CHANNEL};
// GLOBAL: 0x003C3638
static DSMIXBINVOLUMEPAIR pairs51Send[DSMIXBIN_ASSIGNMENT_MAX] = {DSMIXBINVOLUMEPAIRS_DEFAULT_6CHANNEL, {DSMIXBIN_FXSEND_0, 0}};

// GLOBAL: 0x003C3678
DSMIXBINS _rwaDefaultMixBins[rwaNUMMIXBINS] = {
    {4, stereoPairs}, {4, pairs3D}, {5, pairs3DReverb}, {7, pairs3DSurround}, {4, quadPairs}, {6, pairs51}, {7, pairs51Send},
};

static void *DeviceAttrSetEffectData(RwaObject *object, RwInt32 index, void *value);
static void *DeviceAttrSetVolume(RwaObject *object, RwInt32 index, void *value);
static void *DeviceAttrSetListener(RwaObject *object, RwInt32 index, void *value);
static void *DeviceAttrSetI3DL2(RwaObject *object, RwInt32 index, void *value);
static void *DeviceAttrSetVoices(RwaObject *object, RwInt32 index, void *value);
static void *DeviceAttrGetOutputLevels(RwaObject *object, RwInt32 index, void *value);
static void *DeviceAttrGetEffectData(RwaObject *object, RwInt32 index, void *value);
static void *DeviceAttrGetVolume(RwaObject *object, RwInt32 index, void *value);
static void *DeviceAttrGetListener(RwaObject *object, RwInt32 index, void *value);
static void *DeviceAttrGetI3DL2(RwaObject *object, RwInt32 index, void *value);
static void *DeviceAttrGetSpeakers(RwaObject *object, RwInt32 index, void *value);
static void *DeviceAttrGetFreeVoice(RwaObject *object, RwInt32 index, void *value);

// GLOBAL: 0x003C36B0
static RwaAttribute deviceSetTable[] = {
    RWAATTRIBUTEROW(rwaUUIDXboxDeviceSetEffectData, rwaUUIDTypePointer, DeviceAttrSetEffectData),
    RWAATTRIBUTEROW(rwaUUIDDeviceSetVolume, rwaUUIDTypeReal, DeviceAttrSetVolume),
    RWAATTRIBUTEROW(rwaUUIDDeviceSetListener, rwaUUIDTypePointer, DeviceAttrSetListener),
    RWAATTRIBUTEROW(rwaUUIDDeviceSetReverb, rwaUUIDTypePointer, DeviceAttrSetI3DL2),
    RWAATTRIBUTEROW(rwaUUIDDeviceSetSpeakers, rwaUUIDTypeInt32, RwaNop),
    RWAATTRIBUTEROW(rwaUUIDDeviceSet4, rwaUUIDTypePointer, RwaNop),
    RWAATTRIBUTEROW(rwaUUIDDeviceSetVoices, rwaUUIDTypePointer, DeviceAttrSetVoices),
};

// GLOBAL: 0x003C3758
static RwaAttribute deviceGetTable[] = {
    RWAATTRIBUTEROW(rwaUUIDXboxDeviceGetOutputLevels, rwaUUIDTypePointer, DeviceAttrGetOutputLevels),
    RWAATTRIBUTEROW(rwaUUIDXboxDeviceGetEffectData, rwaUUIDTypePointer, DeviceAttrGetEffectData),
    RWAATTRIBUTEROW(rwaUUIDDeviceGetVolume, rwaUUIDTypeReal, DeviceAttrGetVolume),
    RWAATTRIBUTEROW(rwaUUIDDeviceGetListener, rwaUUIDTypePointer, DeviceAttrGetListener),
    RWAATTRIBUTEROW(rwaUUIDDeviceGetReverb, rwaUUIDTypePointer, DeviceAttrGetI3DL2),
    RWAATTRIBUTEROW(rwaUUIDDeviceGetSpeakers, rwaUUIDTypeInt32, DeviceAttrGetSpeakers),
    RWAATTRIBUTEROW(rwaUUIDDeviceGetFreeVoice, rwaUUIDTypePointer, DeviceAttrGetFreeVoice),
};

// GLOBAL: 0x0041CA10
static RwaClass deviceClass = {0};
// GLOBAL: 0x0041CA6C
static RwLinkList devicePins = {0};
// GLOBAL: 0x0041CA74
static RwaAttributeSet deviceAttributes = {0};
// GLOBAL: 0x0041CA8C
static RwBool deviceClassOpen = FALSE;

// FUNCTION: 0x00209FF0
RwaObject *RwaDeviceCreate(RwaObject *parent, void *params, RwUInt32 flags, RwaObjectAllocFn alloc, void *data)
{
    return RwaObjectCreate(&deviceClass, parent, flags, params, alloc, data);
}

// FUNCTION: 0x0020A020
RwBool _rwaDeviceClassClose(void)
{
    if (deviceClassOpen) {
        if (!_rwaXboxDeviceInterfaceClose()) {
            return FALSE;
        }
        deviceClassOpen = FALSE;
    }
    return RwaClassDestroy(&deviceClass);
}

// FUNCTION: 0x0020A050
void _rwaMixBinLevelsToVolumes(const RwaMixBinLevels *levels, DSMIXBINVOLUMEPAIR *pairs)
{
    RwUInt32 i;

    for (i = 0; i < levels->count; i++) {
        pairs[i].dwMixBin = levels->bins[i].mixBin;
        pairs[i].lVolume = _rwaVolumeToMillibel(levels->bins[i].level);
    }
}

// FUNCTION: 0x0020A090
static RwBool DeviceCommitI3DL2(LPDIRECTSOUND directSound, const DSI3DL2LISTENER *listener, RwUInt32 flags)
{
    DSI3DL2LISTENER l;

    if (flags & rwaDEVICEFLAGREVERB) {
        l.lRoom = listener->lRoom;
        l.lRoomHF = listener->lRoomHF;
        l.flRoomRolloffFactor = listener->flRoomRolloffFactor;
        l.flDecayTime = listener->flDecayTime;
        l.flDecayHFRatio = listener->flDecayHFRatio;
        l.lReflections = listener->lReflections;
        l.flReflectionsDelay = listener->flReflectionsDelay;
        l.lReverb = listener->lReverb;
        l.flReverbDelay = listener->flReverbDelay;
        l.flDiffusion = listener->flDiffusion;
        l.flDensity = listener->flDensity;
        l.flHFReference = listener->flHFReference;
        if (FAILED(IDirectSound_SetI3DL2Listener(directSound, &l, DS3D_IMMEDIATE))) {
            return FALSE;
        }
    }
    return TRUE;
}

// FUNCTION: 0x0020A120
static void *DeviceDefaultParams(void *unused, void *params)
{
    RwaDeviceParams *p = (RwaDeviceParams *)params;
    DWORD            config = XGetAudioFlags();
    RwUInt32         speakers;

    p->maxVoices = 256;
    p->effectsFile = "d:\\data\\dsstdfx.bin";
    p->i3dl2Index = 3;
    p->crosstalkIndex = 4;
    p->memory = NULL;
    p->memorySize = 0x7FC000;
    p->reverb = TRUE;
    switch (DSSPEAKER_BASIC(config)) {
    case DSSPEAKER_MONO:
        speakers = rwaSPEAKERSMONO;
        break;
    case DSSPEAKER_SURROUND:
        speakers = rwaSPEAKERSSURROUND;
        if (config & DSSPEAKER_ENABLE_AC3) {
            speakers = rwaSPEAKERSDIGITAL;
        }
        break;
    default:
        speakers = rwaSPEAKERSSTEREO;
        break;
    }
    p->speakers = speakers;
    p->mixBins3DReverb = NULL;
    p->mixBins3DSurround = NULL;
    p->mixBinsStereo = NULL;
    p->mixBinsQuad = NULL;
    p->mixBins51 = NULL;
    p->headroom3D = 1.0f;
    p->headroom2D = 0.5f;
    return unused;
}

// FUNCTION: 0x0020A1B0
void RwaDeviceSetEffectData(RwaDevice *device, const RwaEffectData *data)
{
    if (SUCCEEDED(IDirectSound_SetEffectData(device->device.directSound, data->effect, data->offset, data->data, data->size,
                                             DSFX_DEFERRED))) {
        device->device.flags |= rwaDEVICEFLAGEFFECTDATA;
    }
}

// FUNCTION: 0x0020A1F0
void RwaDeviceSetListener(RwaDevice *device, RwaObject *listener)
{
    device->device.listener = listener;
}

// FUNCTION: 0x0020A200
void RwaDeviceSetI3DL2Listener(RwaDevice *device, const DSI3DL2LISTENER *listener)
{
    device->device.i3dl2 = *listener;
    device->device.flags |= rwaDEVICEFLAGI3DL2;
}

// FUNCTION: 0x0020A220
static void *DeviceAttrGetOutputLevels(RwaObject *object, RwInt32 index, void *value)
{
    IDirectSound_GetOutputLevels(((RwaDevice *)object)->device.directSound, (LPDSOUTPUTLEVELS)value, TRUE);
    return object;
}

// FUNCTION: 0x0020A240
static void *DeviceAttrSetEffectData(RwaObject *object, RwInt32 index, void *value)
{
    const RwaEffectData *data = (const RwaEffectData *)value;

    if (SUCCEEDED(IDirectSound_SetEffectData(((RwaDevice *)object)->device.directSound, data->effect, data->offset, data->data,
                                             data->size, DSFX_DEFERRED))) {
        ((RwaDevice *)object)->device.flags |= rwaDEVICEFLAGEFFECTDATA;
    }
    return object;
}

// FUNCTION: 0x0020A280
static void *DeviceAttrGetEffectData(RwaObject *object, RwInt32 index, void *value)
{
    const RwaEffectData *data = (const RwaEffectData *)value;

    IDirectSound_GetEffectData(((RwaDevice *)object)->device.directSound, data->effect, data->offset, data->data, data->size);
    return object;
}

// FUNCTION: 0x0020A2B0
static void *DeviceAttrSetVolume(RwaObject *object, RwInt32 index, void *value)
{
    ((RwaDevice *)object)->device.volume = *(const RwReal *)value;
    return object;
}

// FUNCTION: 0x0020A2C0
static void *DeviceAttrGetVolume(RwaObject *object, RwInt32 index, void *value)
{
    *(RwReal *)value = ((RwaDevice *)object)->device.volume;
    return object;
}

// FUNCTION: 0x0020A2D0
static void *DeviceAttrSetListener(RwaObject *object, RwInt32 index, void *value)
{
    ((RwaDevice *)object)->device.listener = (RwaObject *)value;
    return object;
}

// FUNCTION: 0x0020A2E0
static void *DeviceAttrGetListener(RwaObject *object, RwInt32 index, void *value)
{
    *(RwaObject **)value = ((RwaDevice *)object)->device.listener;
    return object;
}

// FUNCTION: 0x0020A2F0
static void *DeviceAttrSetI3DL2(RwaObject *object, RwInt32 index, void *value)
{
    ((RwaDevice *)object)->device.i3dl2 = *(const DSI3DL2LISTENER *)value;
    ((RwaDevice *)object)->device.flags |= rwaDEVICEFLAGI3DL2;
    return object;
}

// FUNCTION: 0x0020A310
static void *DeviceAttrGetI3DL2(RwaObject *object, RwInt32 index, void *value)
{
    *(DSI3DL2LISTENER *)value = ((RwaDevice *)object)->device.i3dl2;
    return object;
}

/* what DirectSound has now, which need not be what the device was created with (device->speakers) */
// FUNCTION: 0x0020A330
static void *DeviceAttrGetSpeakers(RwaObject *object, RwInt32 index, void *value)
{
    DWORD    config;
    RwUInt32 speakers;

    IDirectSound_GetSpeakerConfig(((RwaDevice *)object)->device.directSound, &config);
    switch (DSSPEAKER_BASIC(config)) {
    case DSSPEAKER_STEREO:
        speakers = rwaSPEAKERSSTEREO;
        break;
    case DSSPEAKER_MONO:
        speakers = rwaSPEAKERSMONO;
        break;
    case DSSPEAKER_SURROUND:
        speakers = (config & DSSPEAKER_ENABLE_AC3) ? rwaSPEAKERSDIGITAL : rwaSPEAKERSSURROUND;
        break;
    default:
        speakers = 0;
        break;
    }
    *(RwUInt32 *)value = speakers;
    return object;
}

// FUNCTION: 0x0020A3A0
static void *DeviceAttrSetVoices(RwaObject *object, RwInt32 index, void *value)
{
    _rwaDeviceSetVoices(object, 0, value);
    return object;
}

// FUNCTION: 0x0020A3C0
static void *DeviceAttrGetFreeVoice(RwaObject *object, RwInt32 index, void *value)
{
    void *voice;

    _rwaDeviceGetFreeVoice(object, 0, &voice);
    *(void **)value = voice;
    return object;
}

/* reads the DSP's program with the effects from a file and loads it; the two indices say which of its effects are the reverb and the crosstalk */
// FUNCTION: 0x0020A3F0
static RwBool DeviceLoadDSPImage(RwaDevice *device, const RwChar *fileName, DWORD i3dl2Index, DWORD crosstalkIndex)
{
    void            *file;
    void            *buffer;
    RwUInt32         size;
    RwUInt32         roundedSize;

    if (!fileName) {
        fileName = "d:\\data\\dsstdfx.bin";
    }
    file = RwOsGetFileInterface()->rwfopen(fileName, "rb");
    if (!file) {
        return FALSE;
    }
    if (RwOsGetFileInterface()->rwfseek(file, 0, SEEK_END)) {
        RwOsGetFileInterface()->rwfclose(file);
        return FALSE;
    }
    size = RwOsGetFileInterface()->rwftell(file);
    roundedSize = ((size + 2047) / 2048) * 2048;
    if (RwOsGetFileInterface()->rwfseek(file, 0, SEEK_SET)) {
        RwOsGetFileInterface()->rwfclose(file);
        return FALSE;
    }
    buffer = RwaMalloc(roundedSize, rwMEMHINTDUR_FUNCTION | rwaID_CORE);
    if (!buffer) {
        RwOsGetFileInterface()->rwfclose(file);
        return FALSE;
    }
    if (size != RwOsGetFileInterface()->rwfread(buffer, 1, roundedSize, file)) {
        RwaFree(buffer);
        RwOsGetFileInterface()->rwfclose(file);
        return FALSE;
    }
    RwOsGetFileInterface()->rwfclose(file);
    device->device.effectImageLoc.dwI3DL2ReverbIndex = i3dl2Index;
    device->device.effectImageLoc.dwCrosstalkIndex = crosstalkIndex;
    if (FAILED(IDirectSound_DownloadEffectsImage(device->device.directSound, buffer, size, &device->device.effectImageLoc,
                                                 &device->device.effectImageDesc))) {
        RwaFree(buffer);
        return FALSE;
    }
    RwaFree(buffer);
    return TRUE;
}

/* one coefficient of an effect; it takes effect with the next commit */
static __inline void DeviceSetCoefficient(RwaDeviceData *device, DWORD effect, DWORD offset, const void *data, DWORD size)
{
    if (SUCCEEDED(IDirectSound_SetEffectData(device->directSound, effect, offset, data, size, DSFX_DEFERRED))) {
        device->flags |= rwaDEVICEFLAGEFFECTDATA;
    }
}
#define DEVICESETCOEFFICIENT(rwaDevice, route, offset, value)                                                            \
    DeviceSetCoefficient(&(rwaDevice)->device, (route).effect, offset, &(value), sizeof(value));
/* the same one of all ten effects between the mix bins */
#define DEVICESETCOEFFICIENTS(device, params, offset, value)                                                             \
    DEVICESETCOEFFICIENT(device, (params)->negative[0], offset, value)                                                   \
    DEVICESETCOEFFICIENT(device, (params)->negative[1], offset, value)                                                   \
    DEVICESETCOEFFICIENT(device, (params)->negative[2], offset, value)                                                   \
    DEVICESETCOEFFICIENT(device, (params)->negative[3], offset, value)                                                   \
    DEVICESETCOEFFICIENT(device, (params)->negative[4], offset, value)                                                   \
    DEVICESETCOEFFICIENT(device, (params)->positive[0], offset, value)                                                   \
    DEVICESETCOEFFICIENT(device, (params)->positive[1], offset, value)                                                   \
    DEVICESETCOEFFICIENT(device, (params)->positive[2], offset, value)                                                   \
    DEVICESETCOEFFICIENT(device, (params)->positive[3], offset, value)                                                   \
    DEVICESETCOEFFICIENT(device, (params)->positive[4], offset, value)

/* places of an IIR filter's coefficients in the effect's state */
#define IIRB0 0x1C
#define IIRB1 0x20
#define IIRB2 0x24
#define IIRA1 0x28
#define IIRA2 0x2C

/* allocates the memory for the waves, opens DirectSound, loads the DSP's effects, takes the caller's mix bin lists, and sets the listener, the
   reverb and the effects that copy mix bins to their first values. Of the caller's own memory only the flag is kept, not the address. The
   speakers are noted for the voices; DirectSound is not told about them. */
// FUNCTION: 0x0020A540
static RwaObject *DeviceConstruct(RwaObject *object, RwaObject *parent, void *params, RwaObjectAllocFn alloc, void *data)
{
    RwaDevice             *device = (RwaDevice *)object;
    const RwaDeviceParams *p = (const RwaDeviceParams *)params;
    DSI3DL2LISTENER       listener;
    RwUInt32               coefficient;

    device->device.flags = 0;
    if (p->memory) {
        device->device.flags |= rwaDEVICEFLAGUSERMEMORY;
    } else {
        device->device.memory = RwaCalloc(p->memorySize, 1, rwMEMHINTDUR_EVENT | rwaID_DEVICE);
        if (!device->device.memory) {
            return NULL;
        }
    }
    device->device.listener = NULL;
    device->device.maxVoices = (RwUInt16)p->maxVoices;
    device->device.numVoices = 0;
    device->device.directSound = NULL;
    device->device.memorySize = p->memorySize;
    device->device.speakers = p->speakers;
    if (FAILED(DirectSoundCreate(NULL, &device->device.directSound, NULL))) {
        return NULL;
    }
    DirectSoundUseLightHRTF();
    if (!DeviceLoadDSPImage(device, p->effectsFile, p->i3dl2Index, p->crosstalkIndex)) {
        return NULL;
    }
    if (p->mixBins3DReverb) {
        _rwaMixBinLevelsToVolumes(p->mixBins3DReverb, pairs3DReverb);
    }
    if (p->mixBins3DSurround) {
        _rwaMixBinLevelsToVolumes(p->mixBins3DSurround, pairs3DSurround);
    }
    if (p->mixBinsStereo) {
        _rwaMixBinLevelsToVolumes(p->mixBinsStereo, stereoPairs);
    }
    if (p->mixBinsQuad) {
        _rwaMixBinLevelsToVolumes(p->mixBinsQuad, quadPairs);
    }
    if (p->mixBins51) {
        _rwaMixBinLevelsToVolumes(p->mixBins51, pairs51);
    }
    device->device.headroom3D = -_rwaVolumeToMillibel(p->headroom3D);
    device->device.headroom2D = -_rwaVolumeToMillibel(p->headroom2D);
    IDirectSound_SetDopplerFactor(device->device.directSound, 1.0f, DS3D_DEFERRED);
    IDirectSound_SetVelocity(device->device.directSound, 0.0f, 0.0f, 0.0f, DS3D_DEFERRED);
    IDirectSound_SetOrientation(device->device.directSound, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, DS3D_DEFERRED);
    device->device.volume = 1.0f;
    if (p->reverb) {
        device->device.flags |= rwaDEVICEFLAGREVERB;
    }
    if (device->device.flags & rwaDEVICEFLAGREVERB) {
        /* DirectSound's preset "generic", but with the room at -100 dB: no reverb is heard until the game sets one */
        listener.lRoom = -10000;
        listener.lRoomHF = -10000;
        listener.flRoomRolloffFactor = 0.0f;
        listener.flDecayTime = 1.49f;
        listener.flDecayHFRatio = 0.83f;
        listener.lReflections = -2602;
        listener.flReflectionsDelay = 0.007f;
        listener.lReverb = 200;
        listener.flReverbDelay = 0.011f;
        listener.flDiffusion = 100.0f;
        listener.flDensity = 100.0f;
        listener.flHFReference = 5000.0f;
        device->device.i3dl2 = listener;
        device->device.flags |= rwaDEVICEFLAGI3DL2;
    }
    device->device.encodedPan = p->encodedPan;
    device->device.negativeBins[0] = p->negative[0].mixBin;
    device->device.negativeBins[1] = p->negative[1].mixBin;
    device->device.negativeBins[2] = p->negative[2].mixBin;
    device->device.negativeBins[3] = p->negative[3].mixBin;
    device->device.negativeBins[4] = p->negative[4].mixBin;
    device->device.positiveBins[0] = p->positive[0].mixBin;
    device->device.positiveBins[1] = p->positive[1].mixBin;
    device->device.positiveBins[2] = p->positive[2].mixBin;
    device->device.positiveBins[3] = p->positive[3].mixBin;
    device->device.positiveBins[4] = p->positive[4].mixBin;
    device->device.lowFrequencyBin = p->lowFrequency.mixBin;

    /* b0 is -1 in the first five and +1 in the others, all else is 0: every effect copies its bin with that sign */
    coefficient = 0x800000;
    DEVICESETCOEFFICIENT(device, p->negative[0], IIRB0, coefficient)
    DEVICESETCOEFFICIENT(device, p->negative[1], IIRB0, coefficient)
    DEVICESETCOEFFICIENT(device, p->negative[2], IIRB0, coefficient)
    DEVICESETCOEFFICIENT(device, p->negative[3], IIRB0, coefficient)
    DEVICESETCOEFFICIENT(device, p->negative[4], IIRB0, coefficient)
    coefficient = 0x7FFFFF;
    DEVICESETCOEFFICIENT(device, p->positive[0], IIRB0, coefficient)
    DEVICESETCOEFFICIENT(device, p->positive[1], IIRB0, coefficient)
    DEVICESETCOEFFICIENT(device, p->positive[2], IIRB0, coefficient)
    DEVICESETCOEFFICIENT(device, p->positive[3], IIRB0, coefficient)
    DEVICESETCOEFFICIENT(device, p->positive[4], IIRB0, coefficient)
    coefficient = 0;
    DEVICESETCOEFFICIENTS(device, p, IIRB1, coefficient)
    DEVICESETCOEFFICIENTS(device, p, IIRB2, coefficient)
    DEVICESETCOEFFICIENTS(device, p, IIRA1, coefficient)
    DEVICESETCOEFFICIENTS(device, p, IIRA2, coefficient)
    IDirectSound_CommitDeferredSettings(device->device.directSound);
    return &device->object;
}

// FUNCTION: 0x0020AF20
static void DeviceDestruct(RwaObject *object, void *callBack, void *data)
{
    RwaDeviceData *device = RwaObjectGetData(object, RwaDeviceData);
    volatile struct {
        RwUInt32 a, b, c;
    } unused;                           /* set and never read; what it was is not known */

    /* only-matching form: without the volatile the store moves behind the three below */
    *(RwaObject *volatile *)&((RwaDevice *)object)->device.listener = NULL;
    unused.a = 0;
    unused.b = 0;
    unused.c = 0;
    _rwaXboxWaveClassRelease();
    IDirectSound_Release(device->directSound);
    if (!(device->flags & rwaDEVICEFLAGUSERMEMORY) && device->memory) {
        RwaFree(device->memory);
        device->memory = NULL;
        device->memorySize = 0;
    }
}

/* once a frame: first all voices, then what has changed of the listener, the reverb and the effects goes to DirectSound */
// FUNCTION: 0x0020AF70
static RwaObject *DeviceEndFrame(RwaObject *object)
{
    RwaDevice *device = (RwaDevice *)object;
    DWORD      config;

    _rwaObjectForAllEndFrame(object, TRUE);
    if (device->device.listener) {
        PhysListenerData *listener = RwaObjectGetData(device->device.listener, PhysListenerData);

        if (listener->dirty & physLISTENERDIRTYDOPPLER) {
            IDirectSound_SetDopplerFactor(device->device.directSound, listener->dopplerFactor, DS3D_IMMEDIATE);
            listener->dirty &= ~physLISTENERDIRTYDOPPLER;
        }
        if (listener->dirty & physLISTENERDIRTYDISTANCE) {
            IDirectSound_SetDistanceFactor(device->device.directSound, listener->distanceFactor, DS3D_IMMEDIATE);
            listener->dirty &= ~physLISTENERDIRTYDISTANCE;
        }
        if (listener->dirty & physLISTENERDIRTYROLLOFF) {
            IDirectSound_SetRolloffFactor(device->device.directSound, listener->rolloffFactor, DS3D_IMMEDIATE);
            listener->dirty &= ~physLISTENERDIRTYROLLOFF;
        }
        /* DirectSound's x axis points the other way */
        if (listener->dirty & (rwaLISTENERDIRTYAT | rwaLISTENERDIRTYUP)) {
            IDirectSound_SetOrientation(device->device.directSound, -listener->at.x, listener->at.y, listener->at.z, -listener->up.x,
                                        listener->up.y, listener->up.z, DS3D_IMMEDIATE);
            listener->dirty &= ~(rwaLISTENERDIRTYAT | rwaLISTENERDIRTYUP);
        }
        if (listener->dirty & rwaLISTENERDIRTYPOSITION) {
            IDirectSound_SetPosition(device->device.directSound, -listener->position.x, listener->position.y, listener->position.z,
                                     DS3D_IMMEDIATE);
            listener->dirty &= ~rwaLISTENERDIRTYPOSITION;
        }
        if (listener->dirty & rwaLISTENERDIRTYVELOCITY) {
            IDirectSound_SetVelocity(device->device.directSound, -listener->velocity.x, listener->velocity.y, listener->velocity.z,
                                     DS3D_IMMEDIATE);
            listener->dirty &= ~rwaLISTENERDIRTYVELOCITY;
        }
    }
    if (device->device.flags & rwaDEVICEFLAGI3DL2) {
        DeviceCommitI3DL2(device->device.directSound, &device->device.i3dl2, device->device.flags);
        device->device.flags &= ~rwaDEVICEFLAGI3DL2;
    }
    if (device->device.flags & rwaDEVICEFLAGEFFECTDATA) {
        device->device.flags &= ~rwaDEVICEFLAGEFFECTDATA;
        IDirectSound_CommitEffectData(device->device.directSound);
    }
    if (device->device.flags & rwaDEVICEFLAGSPEAKERS) {
        /* config is never used: the switch and its table show that the four cases assigned something */
        switch (device->device.speakers) {
        case rwaSPEAKERSSTEREO:
            config = DSSPEAKER_STEREO;
            break;
        case rwaSPEAKERSMONO:
            config = DSSPEAKER_MONO;
            break;
        case 3:                         /* headphones; no rwaSPEAKERS* has this number */
            IDirectSound_EnableHeadphones(device->device.directSound, TRUE);
            break;
        case rwaSPEAKERSSURROUND:
            config = DSSPEAKER_SURROUND;
            break;
        case rwaSPEAKERSDIGITAL:
            config = DSSPEAKER_SURROUND | DSSPEAKER_ENABLE_AC3;
            break;
        }
        device->device.flags &= ~rwaDEVICEFLAGSPEAKERS;
    }
    DirectSoundDoWork();
    return object;
}

// FUNCTION: 0x0020B0E0
static void DeviceClassSetUp(RwaClass *cls)
{
    RwaClassSetID(cls, &rwaUUIDXboxDeviceClass, NULL);
    cls->size = sizeof(RwaDevice) - sizeof(RwaObject);
    RwaClassSetAlignment(cls);
    cls->construct = DeviceConstruct;
    cls->destruct = DeviceDestruct;
    cls->endFrame = DeviceEndFrame;
    cls->defaultParams = DeviceDefaultParams;
    cls->paramsSize = sizeof(RwaDeviceParams);
}

// FUNCTION: 0x0020B320
RwaClass *_rwaDeviceClassRegister(void)
{
    RwaClass *cls;

    cls = RwaClassCreate(_rwaRootClass, 0, &deviceClass, NULL, NULL, rwMEMHINTDUR_EVENT | rwaID_DEVICE);
    if (!cls) {
        return NULL;
    }
    DeviceClassSetUp(cls);
    return cls;
}

// FUNCTION: 0x0020B350
RwaClass *_rwaDeviceClassOpen(void)
{
    RwaClass     *cls;
    RwaInterface *interfaceDef;

    cls = RwaClassCreate(_rwaRootClass, rwaCLASSFLAGHASATTRIBUTES | rwaCLASSFLAGHASPINS, &deviceClass, &deviceAttributes, &devicePins,
                         rwMEMHINTDUR_EVENT | rwaID_DEVICE);
    if (!cls) {
        return NULL;
    }
    DeviceClassSetUp(cls);
    if (!RwaClassSetAttributes(cls, deviceSetTable, 7, deviceGetTable, 7)) {
        RwaClassDestroy(cls);
        return NULL;
    }
    interfaceDef = _rwaXboxDeviceInterfaceOpen();
    if (!interfaceDef) {
        RwaClassDestroy(cls);
        return NULL;
    }
    RwaClassSetInterface(cls, interfaceDef);
    deviceClassOpen = TRUE;
    return cls;
}
