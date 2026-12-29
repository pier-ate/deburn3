/*
 * RenderWare Audio, core: the class of sounds.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 *
 * A sound keeps all its attributes itself and passes them on to its voice when it has one.
 */
#include <string.h>
#include "renderware/audio/rwasound.h"
#include "renderware/audio/rwauuid.h"

static void *SoundAttrSetPriority(RwaObject *object, RwInt32 index, void *value);
static void *SoundAttrGetPriority(RwaObject *object, RwInt32 index, void *value);
static void *SoundAttrSetPriorityWeight(RwaObject *object, RwInt32 index, void *value);
static void *SoundAttrGetPriorityWeight(RwaObject *object, RwInt32 index, void *value);
static void *SoundAttrSetPosition(RwaObject *object, RwInt32 index, void *value);
static void *SoundAttrSetVelocity(RwaObject *object, RwInt32 index, void *value);
static void *SoundAttrSetListenerRelativePos(RwaObject *object, RwInt32 index, void *value);
static void *SoundAttrSetListenerRelativeVel(RwaObject *object, RwInt32 index, void *value);
static void *SoundAttrSetMinDistance(RwaObject *object, RwInt32 index, void *value);
static void *SoundAttrGetMinDistance(RwaObject *object, RwInt32 index, void *value);
static void *SoundAttrSetMaxDistance(RwaObject *object, RwInt32 index, void *value);
static void *SoundAttrGetMaxDistance(RwaObject *object, RwInt32 index, void *value);
static void *SoundAttrSetFrequency(RwaObject *object, RwInt32 index, void *value);
static void *SoundAttrGetFrequency(RwaObject *object, RwInt32 index, void *value);
static void *SoundAttrSetVolume(RwaObject *object, RwInt32 index, void *value);
static void *SoundAttrGetVolume(RwaObject *object, RwInt32 index, void *value);
static void *SoundAttrPlay(RwaObject *object, RwInt32 index, void *value);
static void *SoundAttrGetPlaying(RwaObject *object, RwInt32 index, void *value);
static void *SoundAttrSetPlayPosition(RwaObject *object, RwInt32 index, void *value);
static void *SoundAttrGetPlayPosition(RwaObject *object, RwInt32 index, void *value);
static void *SoundAttrSetLooped(RwaObject *object, RwInt32 index, void *value);
static void *SoundAttrGetLooped(RwaObject *object, RwInt32 index, void *value);
static void *SoundAttrSetWave(RwaObject *object, RwInt32 index, void *value);
static void *SoundAttrSetPan(RwaObject *object, RwInt32 index, void *value);
static void *SoundAttrGetPan(RwaObject *object, RwInt32 index, void *value);
static void *SoundAttrGet2D(RwaObject *object, RwInt32 index, void *value);
static void *SoundAttrSetSendLevel(RwaObject *object, RwInt32 index, void *value);
static void *SoundAttrGetSendLevel(RwaObject *object, RwInt32 index, void *value);
static void *SoundAttrSetMixLevels(RwaObject *object, RwInt32 index, void *value);

const RwUUID rwaUUIDSoundClass = {0x7F2A948F, 0xCABF, 0x4D7D, {0x85, 0x5C, 0xF1, 0xE4, 0xA1, 0x76, 0x9B, 0xA4}};

// GLOBAL: 0x003C15B8
static RwaAttribute soundSetTable[] = {
    RWAATTRIBUTEROW(rwaUUIDSoundSetPriority, rwaUUIDTypeReal, SoundAttrSetPriority),
    RWAATTRIBUTEROW(rwaUUIDSoundSetPriorityWeight, rwaUUIDTypeReal, SoundAttrSetPriorityWeight),
    RWAATTRIBUTEROW(rwaUUIDVoiceSetPosition, rwaUUIDTypeV3d, SoundAttrSetPosition),
    RWAATTRIBUTEROW(rwaUUIDVoiceSetVelocity, rwaUUIDTypeV3d, SoundAttrSetVelocity),
    RWAATTRIBUTEROW(rwaUUIDVoiceSetListenerRelativePos, rwaUUIDTypeV3d, SoundAttrSetListenerRelativePos),
    RWAATTRIBUTEROW(rwaUUIDVoiceSetListenerRelativeVel, rwaUUIDTypeV3d, SoundAttrSetListenerRelativeVel),
    RWAATTRIBUTEROW(rwaUUIDVoiceSetMinDistance, rwaUUIDTypeReal, SoundAttrSetMinDistance),
    RWAATTRIBUTEROW(rwaUUIDVoiceSetMaxDistance, rwaUUIDTypeReal, SoundAttrSetMaxDistance),
    RWAATTRIBUTEROW(rwaUUIDVoiceSetFrequency, rwaUUIDTypeReal, SoundAttrSetFrequency),
    RWAATTRIBUTEROW(rwaUUIDVoiceSetVolume, rwaUUIDTypeReal, SoundAttrSetVolume),
    RWAATTRIBUTEROW(rwaUUIDVoiceSetPlaying, rwaUUIDTypeBool, SoundAttrPlay),
    RWAATTRIBUTEROW(rwaUUIDVoiceSetPlayPosition, rwaUUIDTypeUInt32, SoundAttrSetPlayPosition),
    RWAATTRIBUTEROW(rwaUUIDVoiceSetLooped, rwaUUIDTypeBool, SoundAttrSetLooped),
    RWAATTRIBUTEROW(rwaUUIDVoiceSetWave, rwaUUIDTypePointer, SoundAttrSetWave),
    RWAATTRIBUTEROW(rwaUUIDVoiceSetPan, rwaUUIDTypeReal, SoundAttrSetPan),
    RWAATTRIBUTEROW(rwaUUIDVoiceSetSendLevel, rwaUUIDTypeReal, SoundAttrSetSendLevel),
    RWAATTRIBUTEROW(rwaUUIDVoiceSetMixLevels, rwaUUIDTypePointer, SoundAttrSetMixLevels),
};

/* Four rows have functions of the listeners: they return the member at the same offset (0x3C, 0x48, 0x64, 0x68), and the linker kept only one
   of functions with equal code */
// GLOBAL: 0x003C1750
static RwaAttribute soundGetTable[] = {
    RWAATTRIBUTEROW(rwaUUIDSoundGetPriority, rwaUUIDTypeReal, SoundAttrGetPriority),
    RWAATTRIBUTEROW(rwaUUIDSoundGetPriorityWeight, rwaUUIDTypeReal, SoundAttrGetPriorityWeight),
    RWAATTRIBUTEROW(rwaUUIDVoiceGetPosition, rwaUUIDTypeV3d, _rwaSoundGetPosition),
    RWAATTRIBUTEROW(rwaUUIDVoiceGetVelocity, rwaUUIDTypeV3d, _rwaListenerGetVelocity),
    RWAATTRIBUTEROW(rwaUUIDVoiceGetListenerRelativePos, rwaUUIDTypeV3d, _rwaListenerGetUp),
    RWAATTRIBUTEROW(rwaUUIDVoiceGetListenerRelativeVel, rwaUUIDTypeV3d, _rwaSoundGetListenerRelativeVel),
    RWAATTRIBUTEROW(rwaUUIDVoiceGetMinDistance, rwaUUIDTypeReal, SoundAttrGetMinDistance),
    RWAATTRIBUTEROW(rwaUUIDVoiceGetMaxDistance, rwaUUIDTypeReal, SoundAttrGetMaxDistance),
    RWAATTRIBUTEROW(rwaUUIDVoiceGetFrequency, rwaUUIDTypeReal, SoundAttrGetFrequency),
    RWAATTRIBUTEROW(rwaUUIDVoiceGetVolume, rwaUUIDTypeReal, SoundAttrGetVolume),
    RWAATTRIBUTEROW(rwaUUIDVoiceGetPlaying, rwaUUIDTypeBool, SoundAttrGetPlaying),
    RWAATTRIBUTEROW(rwaUUIDVoiceGetPlayPosition, rwaUUIDTypeUInt32, SoundAttrGetPlayPosition),
    RWAATTRIBUTEROW(rwaUUIDVoiceGetLooped, rwaUUIDTypeBool, SoundAttrGetLooped),
    RWAATTRIBUTEROW(rwaUUIDVoiceGetWave, rwaUUIDTypePointer, _rwaPhysListenerGetRolloffFactor),
    RWAATTRIBUTEROW(rwaUUIDVoiceGetPan, rwaUUIDTypeReal, SoundAttrGetPan),
    RWAATTRIBUTEROW(rwaUUIDVoiceGet2D, rwaUUIDTypeBool, SoundAttrGet2D),
    RWAATTRIBUTEROW(rwaUUIDVoiceGetSendLevel, rwaUUIDTypeReal, SoundAttrGetSendLevel),
    RWAATTRIBUTEROW(rwaUUIDVoiceGetMixLevels, rwaUUIDTypePointer, _rwaPhysListenerGetDopplerFactor),
};

// GLOBAL: 0x0041B7A0
static RwaAttributeSet soundAttributes = {0};
// GLOBAL: 0x0041B7B8
static RwaClass soundClass = {0};
// GLOBAL: 0x0041B814
static RwLinkList soundPins = {0};
// GLOBAL: 0x0041B81C
static RwBool soundClassOpen = 0;

// FUNCTION: 0x001FAFA0
RwaSound *RwaSoundCreate(RwaObject *parent, RwaSoundParams *params, RwUInt32 flags, RwaObjectAllocFn alloc, void *data)
{
    return (RwaSound *)RwaObjectCreate(&soundClass, parent, flags, params, alloc, data);
}

// FUNCTION: 0x001FAFD0
RwBool _rwaSoundClassClose(void)
{
    if (soundClassOpen) {
        if (!_rwaSoundInterfaceClose()) {
            return FALSE;
        }
        soundClassOpen = FALSE;
    }
    return RwaClassDestroy(&soundClass);
}

// FUNCTION: 0x001FB000
static RwaObject *SoundConstruct(RwaObject *object, RwaObject *parent, void *params, RwaObjectAllocFn alloc, void *data)
{
    RwaSoundSource *source = &((RwaSound *)object)->source;

    memset(source, 0, sizeof(RwaSoundSource));
    rwLLLinkInitialize(&source->link);
    _rwaSoundManagerAdd((RwaSound *)object);
    source->flags = (RwUInt8)(((const RwaSoundParams *)params)->flags & rwaSOUNDFLAGPARAMS);
    source->frequency = 22050.0f;
    source->volume = 0xFF;
    source->pan = 0;
    source->time = 0;
    source->playPosition = 0;
    source->startPosition = 0;
    source->priority = 0x7F;
    source->priorityWeight = 0x7F;
    source->audibility = 0x7F;
    source->voice = NULL;
    source->minDistance = 1.0f;
    source->maxDistance = 10000.0f;
    return object;
}

// FUNCTION: 0x001FB070
static void SoundDestruct(RwaObject *object, void *callBack, void *data)
{
    RwaSound *sound = (RwaSound *)object;

    _rwaSoundManagerRequest(&sound->source, rwaSOUNDREQUESTSTOP);
    if (rwLLLinkAttached(&sound->source.link)) {
        rwLinkListRemoveLLLink(&sound->source.link);
    }
}

/* ends the sound when its voice has stopped, else asks for its new audibility */
// FUNCTION: 0x001FB0A0
static RwaObject *SoundBeginFrame(RwaObject *object)
{
    RwaSoundSource *source = &((RwaSound *)object)->source;

    if (source->flags & rwaSOUNDFLAGPLAYING) {
        RwaSoundRequest request = rwaSOUNDREQUESTUPDATE;

        if (source->voice && !RwaObjectRefGetUInt32(source->voice, rwaVOICEPLAYING, rwaATTRIBUTEGET, NULL)) {
            request = rwaSOUNDREQUESTSTOP;
        }
        _rwaSoundManagerRequest(source, request);
    }
    source->flags &= ~rwaSOUNDFLAGOWNRATE;
    return object;
}

// FUNCTION: 0x001FB0F0
static void *SoundDefaultParams(void *unused, void *params)
{
    ((RwaSoundParams *)params)->flags = 0;
    return unused;
}

// FUNCTION: 0x001FB100
void RwaSoundPlay(RwaSound *sound, RwBool play)
{
    if (play) {
        _rwaSoundManagerRequest(&sound->source, rwaSOUNDREQUESTPLAY);
        sound->source.time = _rwaSoundManagerTime;
    } else {
        _rwaSoundManagerRequest(&sound->source, rwaSOUNDREQUESTSTOP);
    }
}

// FUNCTION: 0x001FB140
void RwaSoundSetWave(RwaSound *sound, RwaWave *wave)
{
    if (sound->source.wave) {
        sound->source.wave = NULL;
    }
    if (wave) {
        sound->source.wave = wave;
        if (!(sound->source.flags & rwaSOUNDFLAGOWNRATE)) {
            sound->source.frequency = (RwReal)wave->targetFormat.sampleRate;
        }
    }
    if (sound->source.voice) {
        RwaObjectRefSetPointer(sound->source.voice, rwaVOICEWAVE, rwaATTRIBUTESET, sound->source.wave);
    }
}

// FUNCTION: 0x001FB1A0
void RwaSoundSetMixLevels(RwaSound *sound, RwaMixLevels *mixLevels)
{
    sound->source.mixLevels = mixLevels;
    if (sound->source.voice) {
        RwaObjectRefSetPointer(sound->source.voice, rwaVOICEMIXLEVELS, rwaATTRIBUTESET, mixLevels);
    }
}

// FUNCTION: 0x001FB1D0
static void *SoundAttrSetPriority(RwaObject *object, RwInt32 index, void *value)
{
    ((RwaSound *)object)->source.priority = (RwUInt8)(*(const RwReal *)value * 255.0f);
    return object;
}

// FUNCTION: 0x001FB1F0
static void *SoundAttrGetPriority(RwaObject *object, RwInt32 index, void *value)
{
    *(RwReal *)value = ((RwaSound *)object)->source.priority * (1.0f / 255.0f);
    return object;
}

// FUNCTION: 0x001FB210
static void *SoundAttrSetPriorityWeight(RwaObject *object, RwInt32 index, void *value)
{
    ((RwaSound *)object)->source.priorityWeight = (RwUInt8)(*(const RwReal *)value * 255.0f);
    return object;
}

// FUNCTION: 0x001FB230
static void *SoundAttrGetPriorityWeight(RwaObject *object, RwInt32 index, void *value)
{
    *(RwReal *)value = ((RwaSound *)object)->source.priorityWeight * (1.0f / 255.0f);
    return object;
}

// FUNCTION: 0x001FB250
static void *SoundAttrSetPosition(RwaObject *object, RwInt32 index, void *value)
{
    RwaSound *sound = (RwaSound *)object;

    sound->source.position = *(const RwV3d *)value;
    if (sound->source.voice) {
        RwaObjectRefSet(sound->source.voice, rwaVOICEPOSITION, rwaATTRIBUTESET, value);
    }
    return object;
}

// FUNCTION: 0x001FB290
void *_rwaSoundGetPosition(RwaObject *object, RwInt32 index, void *value)
{
    *(RwV3d *)value = ((RwaSound *)object)->source.position;
    return object;
}

// FUNCTION: 0x001FB2B0
static void *SoundAttrSetVelocity(RwaObject *object, RwInt32 index, void *value)
{
    RwaSound *sound = (RwaSound *)object;

    sound->source.velocity = *(const RwV3d *)value;
    if (sound->source.voice) {
        RwaObjectRefSet(sound->source.voice, rwaVOICEVELOCITY, rwaATTRIBUTESET, value);
    }
    return object;
}

// FUNCTION: 0x001FB2F0
static void *SoundAttrSetListenerRelativePos(RwaObject *object, RwInt32 index, void *value)
{
    RwaSound *sound = (RwaSound *)object;

    sound->source.listenerRelativePos = *(const RwV3d *)value;
    if (sound->source.voice) {
        RwaObjectRefSet(sound->source.voice, rwaVOICELISTENERRELATIVEPOS, rwaATTRIBUTESET, value);
    }
    return object;
}

// FUNCTION: 0x001FB330
static void *SoundAttrSetListenerRelativeVel(RwaObject *object, RwInt32 index, void *value)
{
    RwaSound *sound = (RwaSound *)object;

    sound->source.listenerRelativeVel = *(const RwV3d *)value;
    if (sound->source.voice) {
        RwaObjectRefSet(sound->source.voice, rwaVOICELISTENERRELATIVEVEL, rwaATTRIBUTESET, value);
    }
    return object;
}

// FUNCTION: 0x001FB370
void *_rwaSoundGetListenerRelativeVel(RwaObject *object, RwInt32 index, void *value)
{
    *(RwV3d *)value = ((RwaSound *)object)->source.listenerRelativeVel;
    return object;
}

// FUNCTION: 0x001FB390
static void *SoundAttrSetMinDistance(RwaObject *object, RwInt32 index, void *value)
{
    RwaSound *sound = (RwaSound *)object;

    sound->source.minDistance = *(const RwReal *)value;
    if (sound->source.voice) {
        RwaObjectRefSetReal(sound->source.voice, rwaVOICEMINDISTANCE, rwaATTRIBUTESET, *(const RwReal *)value);
    }
    return object;
}

// FUNCTION: 0x001FB3C0
static void *SoundAttrGetMinDistance(RwaObject *object, RwInt32 index, void *value)
{
    *(RwReal *)value = ((RwaSound *)object)->source.minDistance;
    return object;
}

// FUNCTION: 0x001FB3D0
static void *SoundAttrSetMaxDistance(RwaObject *object, RwInt32 index, void *value)
{
    RwaSound *sound = (RwaSound *)object;

    sound->source.maxDistance = *(const RwReal *)value;
    if (sound->source.voice) {
        RwaObjectRefSetReal(sound->source.voice, rwaVOICEMAXDISTANCE, rwaATTRIBUTESET, *(const RwReal *)value);
    }
    return object;
}

// FUNCTION: 0x001FB400
static void *SoundAttrGetMaxDistance(RwaObject *object, RwInt32 index, void *value)
{
    *(RwReal *)value = ((RwaSound *)object)->source.maxDistance;
    return object;
}

// FUNCTION: 0x001FB420
static void *SoundAttrSetFrequency(RwaObject *object, RwInt32 index, void *value)
{
    RwaSound *sound = (RwaSound *)object;

    sound->source.frequency = *(const RwReal *)value;
    if (sound->source.voice) {
        RwaObjectRefSetReal(sound->source.voice, rwaVOICEFREQUENCY, rwaATTRIBUTESET, *(const RwReal *)value);
    }
    return object;
}

// FUNCTION: 0x001FB450
static void *SoundAttrGetFrequency(RwaObject *object, RwInt32 index, void *value)
{
    *(RwReal *)value = ((RwaSound *)object)->source.frequency;
    return object;
}

// FUNCTION: 0x001FB460
static void *SoundAttrSetVolume(RwaObject *object, RwInt32 index, void *value)
{
    RwaSound *sound = (RwaSound *)object;

    sound->source.volume = (RwUInt8)(*(const RwReal *)value * 255.0f);
    if (sound->source.voice) {
        RwaObjectRefSetReal(sound->source.voice, rwaVOICEVOLUME, rwaATTRIBUTESET, *(const RwReal *)value);
    }
    return object;
}

// FUNCTION: 0x001FB4A0
static void *SoundAttrGetVolume(RwaObject *object, RwInt32 index, void *value)
{
    *(RwReal *)value = ((RwaSound *)object)->source.volume * (1.0f / 255.0f);
    return object;
}

// FUNCTION: 0x001FB4C0
static void *SoundAttrPlay(RwaObject *object, RwInt32 index, void *value)
{
    RwaSound *sound = (RwaSound *)object;

    if (*(const RwBool *)value) {
        _rwaSoundManagerRequest(&sound->source, rwaSOUNDREQUESTPLAY);
        sound->source.time = _rwaSoundManagerTime;
    } else {
        _rwaSoundManagerRequest(&sound->source, rwaSOUNDREQUESTSTOP);
    }
    return object;
}

// FUNCTION: 0x001FB500
static void *SoundAttrGetPlaying(RwaObject *object, RwInt32 index, void *value)
{
    *(RwBool *)value = (((RwaSound *)object)->source.flags & rwaSOUNDFLAGPLAYING) != 0;
    return object;
}

// FUNCTION: 0x001FB520
static void *SoundAttrSetPlayPosition(RwaObject *object, RwInt32 index, void *value)
{
    RwaSound *sound = (RwaSound *)object;

    sound->source.playPosition = *(const RwUInt32 *)value;
    if (sound->source.voice) {
        RwaObjectRefSetUInt32(sound->source.voice, rwaVOICEPLAYPOSITION, rwaATTRIBUTESET, *(const RwUInt32 *)value);
    }
    return object;
}

// FUNCTION: 0x001FB550
static void *SoundAttrGetPlayPosition(RwaObject *object, RwInt32 index, void *value)
{
    RwaSound *sound = (RwaSound *)object;

    sound->source.playPosition = (sound->source.voice && (sound->source.flags & rwaSOUNDFLAGPLAYING))
        ? RwaObjectRefGetUInt32(sound->source.voice, rwaVOICEPLAYPOSITION, rwaATTRIBUTEGET, NULL)
        : sound->source.playPosition;
    *(RwUInt32 *)value = sound->source.playPosition;
    return object;
}

// FUNCTION: 0x001FB5A0
static void *SoundAttrSetLooped(RwaObject *object, RwInt32 index, void *value)
{
    RwaSound *sound = (RwaSound *)object;

    if (*(const RwBool *)value) {
        sound->source.flags |= rwaSOUNDFLAGLOOPED;
    } else {
        sound->source.flags &= ~rwaSOUNDFLAGLOOPED;
    }
    if (sound->source.voice) {
        RwaObjectRefSetUInt32(sound->source.voice, rwaVOICELOOPED, rwaATTRIBUTESET, *(const RwBool *)value);
    }
    return object;
}

// FUNCTION: 0x001FB5E0
static void *SoundAttrGetLooped(RwaObject *object, RwInt32 index, void *value)
{
    *(RwBool *)value = (((RwaSound *)object)->source.flags & rwaSOUNDFLAGLOOPED) != 0;
    return object;
}

// FUNCTION: 0x001FB600
static void *SoundAttrSetWave(RwaObject *object, RwInt32 index, void *value)
{
    RwaSoundSetWave((RwaSound *)object, (RwaWave *)value);
    return object;
}

// FUNCTION: 0x001FB620
static void *SoundAttrSetPan(RwaObject *object, RwInt32 index, void *value)
{
    RwaSound *sound = (RwaSound *)object;

    sound->source.pan = (RwInt8)(*(const RwReal *)value * 127.0f);
    if (sound->source.voice) {
        RwaObjectRefSetReal(sound->source.voice, rwaVOICEPAN, rwaATTRIBUTESET, *(const RwReal *)value);
    }
    return object;
}

// FUNCTION: 0x001FB660
static void *SoundAttrGetPan(RwaObject *object, RwInt32 index, void *value)
{
    *(RwReal *)value = ((RwaSound *)object)->source.pan * (1.0f / 127.0f);
    return object;
}

// FUNCTION: 0x001FB680
static void *SoundAttrGet2D(RwaObject *object, RwInt32 index, void *value)
{
    *(RwBool *)value = FALSE;
    return object;
}

// FUNCTION: 0x001FB690
static void *SoundAttrSetSendLevel(RwaObject *object, RwInt32 index, void *value)
{
    RwaSound *sound = (RwaSound *)object;

    sound->source.sendLevel = (RwUInt8)(*(const RwReal *)value * 255.0f);
    if (sound->source.voice) {
        RwaObjectRefSetReal(sound->source.voice, rwaVOICESENDLEVEL, rwaATTRIBUTESET, *(const RwReal *)value);
    }
    return object;
}

// FUNCTION: 0x001FB6D0
static void *SoundAttrGetSendLevel(RwaObject *object, RwInt32 index, void *value)
{
    *(RwReal *)value = ((RwaSound *)object)->source.sendLevel * (1.0f / 255.0f);
    return object;
}

// FUNCTION: 0x001FB6F0
static void *SoundAttrSetMixLevels(RwaObject *object, RwInt32 index, void *value)
{
    RwaSound     *sound = (RwaSound *)object;
    RwaMixLevels *mixLevels = (RwaMixLevels *)value;

    sound->source.mixLevels = mixLevels;
    if (sound->source.voice) {
        RwaObjectRefSetPointer(sound->source.voice, rwaVOICEMIXLEVELS, rwaATTRIBUTESET, mixLevels);
    }
    return object;
}

// FUNCTION: 0x001FB720
static void SoundClassSetUp(RwaClass *cls)
{
    RwaClassSetID(cls, &rwaUUIDSoundClass, NULL);
    cls->size = sizeof(RwaSound) - sizeof(RwaObject);
    RwaClassSetAlignment(cls);
    cls->construct = SoundConstruct;
    cls->destruct = SoundDestruct;
    cls->beginFrame = SoundBeginFrame;
    cls->defaultParams = SoundDefaultParams;
    cls->paramsSize = sizeof(RwaSoundParams);
}

// FUNCTION: 0x001FB960
RwaClass *_rwaSoundClassOpen(void)
{
    RwaClass     *cls;
    RwaInterface *interfaceDef;

    cls = RwaClassCreate(_rwaRootClass, rwaCLASSFLAGHASATTRIBUTES | rwaCLASSFLAGHASPINS, &soundClass, &soundAttributes, &soundPins,
                         rwMEMHINTDUR_EVENT | rwaID_SOUND);
    if (!cls) {
        return NULL;
    }
    SoundClassSetUp(cls);
    if (!RwaClassSetAttributes(cls, soundSetTable, 17, soundGetTable, 18)) {
        RwaClassDestroy(cls);
        return NULL;
    }
    interfaceDef = _rwaSoundInterfaceOpen();
    if (!interfaceDef) {
        RwaClassDestroy(cls);
        return NULL;
    }
    RwaClassSetInterface(cls, interfaceDef);
    soundClassOpen = TRUE;
    return cls;
}
