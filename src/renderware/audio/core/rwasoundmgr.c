/*
 * RenderWare Audio, core: the sound manager. It has all voices of the device and gives them, every frame, to the sounds that are heard
 * best.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 */
#include "renderware/audio/rwasound.h"
#include "renderware/audio/rwalistener.h"

/* sounds that play, with a voice or without one for now; those that are heard least first */
// GLOBAL: 0x0041B850
RwLinkList _rwaActiveSounds = {0};
/* all others */
// GLOBAL: 0x0041B858
RwLinkList _rwaIdleSounds = {0};
/* one for each of the voices of RwaSoundManagerSetVoices */
// GLOBAL: 0x0041B860
static RwaObjectRef **voiceRefs = NULL;
// GLOBAL: 0x0041B864
static RwBool managerOpen = FALSE;
// GLOBAL: 0x0041B868
static RwBool voicesSet = FALSE;
// GLOBAL: 0x0041B86C
static RwaObjectRef *deviceRef = NULL;
// GLOBAL: 0x0041B870
static RwaPhysListener *physListener = NULL;
// GLOBAL: 0x0041B874
static RwUInt32 numVoiceRefs = 0;
// GLOBAL: 0x0041B878
static RwUInt32 numActive = 0;
/* voices that all active sounds need together */
// GLOBAL: 0x0041B87C
static RwUInt32 numNeeded = 0;
// GLOBAL: 0x0041B880
RwUInt32 _rwaSoundManagerTime = 0;
// GLOBAL: 0x0041B884
static RwUInt32 lastTicks = 0;

#define SOUNDTIME(source) ((source)->time = _rwaSoundManagerTime)

// FUNCTION: 0x001FBDA0
RwBool _rwaSoundManagerOpen(void)
{
    rwLinkListInitialize(&_rwaIdleSounds);
    managerOpen = TRUE;
    rwLinkListInitialize(&_rwaActiveSounds);
    _rwaSoundClassOpen();
    return TRUE;
}

// FUNCTION: 0x001FBDE0
void _rwaSoundManagerClose(void)
{
    _rwaSoundClassClose();
    managerOpen = FALSE;
}

/* Moves the time on by what the processor's clock has counted since the last call, in whole milliseconds: the fraction is lost every time.
   The first call takes the clock as it stands, since lastTicks is still 0. */
// FUNCTION: 0x001FBDF0
void _rwaSoundManagerTick(void)
{
    RwUInt32 now = _rwaTimerGetTicks();
    RwUInt32 frequency = _rwaTimerGetFrequency();
    RwUInt32 ticks = now - lastTicks;

    if (now < lastTicks) {
        ticks--;
    }
    _rwaSoundManagerTime += (RwUInt32)((RwReal)ticks / (RwReal)frequency * 1000.0f);
    lastTicks = now;
}

/* a RwaMallocFn that takes the memory from one block: hint is the address of the pointer to what is left of it */
// FUNCTION: 0x001FBE60
static void *SoundManagerMalloc(size_t size, RwUInt32 hint)
{
    RwUInt8 **memory = (RwUInt8 **)hint;
    RwUInt8  *result = *memory;

    *memory = result + size;
    return result;
}

/* the parts of the block of RwaSoundManagerSetVoices. A structure, not four locals: those the compiler adds up as one expression. */
typedef struct SoundManagerSizes {
    RwUInt32 refs;                      /* the references to the device and the voices */
    RwUInt32 table;                     /* voiceRefs */
    RwUInt32 device;                    /* the implementation behind the device's reference */
    RwUInt32 voice;                     /* the one implementation that the voices' references share; with the size of a RwaInterface in place
                                           of the smaller RwaImplementation, which only wastes a few bytes */
} SoundManagerSizes;

/* Makes the references to the device and the voices, all in one block, gives the device the list of its voices, and asks it for its listener,
   which must be set by now. All voices are of one class: the first one's implementation serves the others too (RwaImplementationCreate). */
// FUNCTION: 0x001FBE70
RwBool RwaSoundManagerSetVoices(RwaObject *device, RwaObject **voices, RwUInt32 numVoices)
{
    RwaInterface *deviceInterface = RwaInterfaceFind(&rwaUUIDDeviceInterface);
    RwaInterface *voiceInterface = RwaInterfaceFind(&rwaUUID3DVoiceInterface);
    SoundManagerSizes sizes;
    RwUInt32          size;
    RwaObjectRef     *block;

    sizes.table = numVoices * sizeof(RwaObjectRef *);
    sizes.device = (deviceInterface->numSet + deviceInterface->numGet) * sizeof(RwaSlot) + sizeof(RwaImplementation);
    sizes.voice = (voiceInterface->numSet + voiceInterface->numGet) * sizeof(RwaSlot) + sizeof(RwaInterface);
    sizes.refs = (numVoices + 1) * sizeof(RwaObjectRef);
    size = sizes.refs;
    size += sizes.voice;
    size += sizes.device;
    size += sizes.table;
    block = (RwaObjectRef *)RwaMalloc(size, rwMEMHINTDUR_EVENT | rwaID_VOICE);
    if (block) {
        RwaObjectRefParams params;
        RwUInt8           *memory;      /* SoundManagerMalloc moves it on */
        RwUInt8           *next;
        RwUInt32           i;
        RwBool             created = TRUE;

        params.objectFlags = 2;
        params.pad08 = NULL;
        params.pad04 = NULL;
        params.mallocFn = SoundManagerMalloc;
        params.hint = (RwUInt32)&memory;
        params.inPlace = block;
        memory = (RwUInt8 *)(block + 1);
        deviceRef = RwaObjectRefCreate(device, deviceInterface, &params);
        if (!deviceRef) {
            RwaFree(block);
            return FALSE;
        }
        next = memory;
        voiceRefs = (RwaObjectRef **)next;
        next += sizes.table;
        for (i = 0; i < numVoices; i++) {
            RwaObjectRef *ref;

            params.inPlace = (RwaObjectRef *)next;
            memory = next + sizeof(RwaObjectRef);
            ref = RwaObjectRefCreate(voices[i], voiceInterface, &params);
            voiceRefs[i] = ref;
            if (!ref) {
                while (i) {
                    RwaObjectRefDestroy(voiceRefs[--i], NULL);
                }
                RwaObjectRefDestroy(deviceRef, NULL);
                created = FALSE;
                break;
            }
            next = memory;
        }
        if (created) {
            RwaDeviceVoices deviceVoices;

            voicesSet = TRUE;
            numVoiceRefs = numVoices;
            deviceVoices.numVoices = numVoices;
            deviceVoices.voices = voiceRefs;
            RwaObjectRefSetPointer(deviceRef, rwaDEVICESETVOICES, rwaATTRIBUTESET, &deviceVoices);
            physListener = (RwaPhysListener *)RwaObjectRefGetPointer(deviceRef, rwaDEVICEGETLISTENER, rwaATTRIBUTEGET, NULL);
            return TRUE;
        }
        numVoiceRefs = 0;
        deviceRef = NULL;
    }
    return FALSE;
}

// FUNCTION: 0x001FC030
RwBool _rwaSoundManagerAdd(RwaSound *sound)
{
    RwaSoundSource *source = &sound->source;

    rwLLLinkInitialize(&source->link);
    rwLinkListAddLLLink(&_rwaIdleSounds, &source->link);
    source->flags &= ~rwaSOUNDFLAGACTIVE;
    return TRUE;
}

/* the sound stops, and its voice is free again */
// FUNCTION: 0x001FC070
static void SoundStop(RwaSoundSource *source)
{
    if (source->flags & rwaSOUNDFLAGACTIVE) {
        RwaObjectRef *voice;

        rwLinkListRemoveLLLink(&source->link);
        voice = source->voice;
        if (voice) {
            if (RwaObjectRefGetUInt32(voice, rwaVOICEPLAYING, rwaATTRIBUTEGET, NULL)) {
                RwaObjectRefSetUInt32(voice, rwaVOICEPLAYING, rwaATTRIBUTESET, FALSE);
            }
            RwaObjectRefSetPointer(voice, rwaVOICEWAVE, rwaATTRIBUTESET, NULL);
            RwaObjectRefSetPointer(voice, rwaVOICEMIXLEVELS, rwaATTRIBUTESET, NULL);
            source->voice = NULL;
        }
        rwLinkListAddLLLink(&_rwaIdleSounds, &source->link);
        numActive--;
        numNeeded -= source->numVoices;
        source->playPosition = source->startPosition;
        source->flags &= ~(rwaSOUNDFLAGACTIVE | rwaSOUNDFLAGPLAYING);
        source->audibility = 0;
        source->numVoices = 0;
    }
}

/* How well the sound is heard: from its loudness and its priority, weighted by priorityWeight; 0 if it cannot be heard at all, whatever its
   priority. Then its place in the list of the active sounds, into which this also puts it. A sound without a position counts as full volume as
   soon as its volume is not 0. */
// FUNCTION: 0x001FC130
static void SoundUpdateAudibility(RwaSoundSource *source)
{
    RwLLLink *link;
    RwReal    audibility;
    RwReal    gain;
    RwReal    after;
    RwReal    before;

    source->audibility = 0;
    if (source->volume > 0) {
        if (source->wave->flags & rwaWAVEFLAGPOSITIONAL) {
            RwaSoundPlace place;
            RwaSoundHeard heard;

            place.position = source->position;
            place.velocity = source->velocity;
            place.minDistance = source->minDistance;
            place.maxDistance = source->maxDistance;
            /* the second argument is meant to be the sound, but the subtraction counts in objects; nobody reads it */
            _rwaListenerFindNearest(physListener, (RwaObject *)source - sizeof(RwaSoundSource), &place, &heard, 0, rwaHEARROLLOFF);
            source->listenerRelativePos = place.position;
            source->listenerRelativeVel = place.velocity;
            gain = (RwReal)source->volume * (1.0f / 255.0f);
            gain *= heard.rolloff;
        } else {
            gain = 1.0f;
        }
        if (gain > 0.0f) {
            RwReal priority = (RwReal)source->priority * (1.0f / 255.0f);
            RwReal weight = (RwReal)source->priorityWeight * (1.0f / 255.0f);

            source->audibility = (RwUInt8)((1.0f - weight) * (gain * 255.0f) + priority * weight * 255.0f);
        }
    }
    if (source->flags & rwaSOUNDFLAGACTIVE) {
        link = &source->link;
        audibility = (RwReal)source->audibility * (1.0f / 255.0f);
        /* only a goto gives the game's loop */
search:
        {
            RwLLLink *next = link->next;
            RwLLLink *prev = link->prev;

            if (next == rwLinkListGetTerminator(&_rwaActiveSounds)) {
                after = 2.0f;
            } else {
                after = (RwReal)rwLLLinkGetData(next, RwaSoundSource, link)->audibility * (1.0f / 255.0f);
            }
            if (prev == rwLinkListGetTerminator(&_rwaActiveSounds)) {
                before = -1.0f;
            } else {
                before = (RwReal)rwLLLinkGetData(prev, RwaSoundSource, link)->audibility * (1.0f / 255.0f);
            }
            if (audibility > after) {
                link = next;
                goto search;
            }
            if (audibility < before) {
                link = prev;
                goto search;
            }
        }
        if (link != &source->link) {
            rwLinkListRemoveLLLink(&source->link);
            source->link.prev = link->prev;
            source->link.next = link;
            link->prev->next = &source->link;
            link->prev = &source->link;
        }
    } else {
        rwLinkListRemoveLLLink(&source->link);
        link = rwLinkListGetFirstLLLink(&_rwaActiveSounds);
        while (link != rwLinkListGetTerminator(&_rwaActiveSounds)) {
            if (source->audibility < rwLLLinkGetData(link, RwaSoundSource, link)->audibility) {
                break;
            }
            link = rwLLLinkGetNext(link);
        }
        if (link == rwLinkListGetTerminator(&_rwaActiveSounds)) {
            source->link.prev = _rwaActiveSounds.link.prev;
            source->link.next = rwLinkListGetTerminator(&_rwaActiveSounds);
            _rwaActiveSounds.link.prev->next = &source->link;
            _rwaActiveSounds.link.prev = &source->link;
        } else {
            source->link.prev = link->prev;
            source->link.next = link;
            link->prev->next = &source->link;
            link->prev = &source->link;
        }
    }
    source->flags |= rwaSOUNDFLAGACTIVE;
}

/* Once a frame, from the sound heard least to the one heard best: as many sounds as there are voices too few lose theirs, or stay without one;
   only their play position moves on, and one that comes to its end that way stops. The others get a free voice if they have none; if the
   device has none free yet, they try again in the next frame. */
// FUNCTION: 0x001FC3A0
void _rwaSoundManagerUpdate(void)
{
    RwLLLink       *link;
    RwLLLink       *next;
    RwaSoundSource *source;
    RwaObjectRef   *voice;
    RwInt32         count;
    RwUInt32        numSamples;
    RwUInt32        elapsed;

    if (deviceRef) {
        count = 0;
        link = rwLinkListGetFirstLLLink(&_rwaActiveSounds);
        while (link != rwLinkListGetTerminator(&_rwaActiveSounds)) {
            source = rwLLLinkGetData(link, RwaSoundSource, link);
            next = rwLLLinkGetNext(link);
            voice = source->voice;
            if (count < (RwInt32)(numNeeded - numVoiceRefs)) {
                /* there are not enough voices for this one */
                if (source->flags & rwaSOUNDFLAGSTOP) {
                    SoundStop(source);
                } else if (voice) {
                    if (source->flags & rwaSOUNDFLAGHOLD) {
                        source->playPosition = source->startPosition;
                    } else {
                        source->playPosition = RwaObjectRefGetUInt32(voice, rwaVOICEPLAYPOSITION, rwaATTRIBUTEGET, NULL);
                    }
                    RwaObjectRefSetUInt32(voice, rwaVOICEPLAYING, rwaATTRIBUTESET, FALSE);
                    RwaObjectRefSetPointer(voice, rwaVOICEWAVE, rwaATTRIBUTESET, NULL);
                    RwaObjectRefSetPointer(source->voice, rwaVOICEMIXLEVELS, rwaATTRIBUTESET, NULL);
                    source->time = _rwaSoundManagerTime;
                    source->voice = NULL;
                }
                if ((source->flags & rwaSOUNDFLAGACTIVE) && !(source->flags & rwaSOUNDFLAGHOLD)) {
                    /* it goes on without a voice */
                    numSamples = RwaWaveGetSamplesFromBytes(&source->wave->format, source->wave->format.dataSize);
                    elapsed = _rwaSoundManagerTime - source->time;
                    source->playPosition += (RwUInt32)((RwReal)elapsed * source->frequency * 0.001f);
                    if (source->playPosition >= numSamples) {
                        if (source->flags & rwaSOUNDFLAGLOOPED) {
                            for (; source->playPosition >= numSamples; source->playPosition -= numSamples) {
                            }
                        } else {
                            SoundStop(source);
                            source->voice = NULL;
                        }
                    }
                    source->time = _rwaSoundManagerTime;
                }
            } else if (!voice) {
                voice = (RwaObjectRef *)RwaObjectRefGetPointer(deviceRef, rwaDEVICEGETFREEVOICE, rwaATTRIBUTEGET, NULL);
                source->voice = voice;
                if (voice) {
                    RwaObjectRefSetPointer(voice, rwaVOICEWAVE, rwaATTRIBUTESET, source->wave);
                    RwaObjectRefSetReal(voice, rwaVOICEFREQUENCY, rwaATTRIBUTESET, source->frequency);
                    RwaObjectRefSetReal(voice, rwaVOICEVOLUME, rwaATTRIBUTESET, (RwReal)source->volume * (1.0f / 255.0f));
                    RwaObjectRefSetUInt32(voice, rwaVOICELOOPED, rwaATTRIBUTESET, (source->flags & rwaSOUNDFLAGLOOPED) >> 2);
                    if (!(source->flags & rwaSOUNDFLAGHOLD)) {
                        RwaObjectRefSetUInt32(voice, rwaVOICEPLAYPOSITION, rwaATTRIBUTESET, source->playPosition);
                    }
                    /* -127 .. 127, but the attribute is -1 .. 1 */
                    RwaObjectRefSetReal(voice, rwaVOICEPAN, rwaATTRIBUTESET, (RwReal)source->pan);
                    RwaObjectRefSet(voice, rwaVOICEPOSITION, rwaATTRIBUTESET, &source->position);
                    RwaObjectRefSet(voice, rwaVOICEVELOCITY, rwaATTRIBUTESET, &source->velocity);
                    RwaObjectRefSetReal(voice, rwaVOICEMINDISTANCE, rwaATTRIBUTESET, source->minDistance);
                    RwaObjectRefSetReal(voice, rwaVOICEMAXDISTANCE, rwaATTRIBUTESET, source->maxDistance);
                    RwaObjectRefSetReal(voice, rwaVOICESENDLEVEL, rwaATTRIBUTESET, (RwReal)source->sendLevel * (1.0f / 255.0f));
                    RwaObjectRefSetUInt32(voice, rwaVOICEPLAYING, rwaATTRIBUTESET, TRUE);
                    RwaObjectRefSetPointer(voice, rwaVOICEMIXLEVELS, rwaATTRIBUTESET, source->mixLevels);
                }
            }
            count += source->numVoices;
            link = next;
        }
    }
}

/* From the beginning, also if it plays already. The voice comes with the next _rwaSoundManagerUpdate. The sound must have its wave. */
// FUNCTION: 0x001FC640
static void SoundPlay(RwaSoundSource *source)
{
    if (source->flags & rwaSOUNDFLAGACTIVE) {
        SoundStop(source);
    }
    SoundUpdateAudibility(source);
    source->numVoices = 1;
    source->flags |= rwaSOUNDFLAGPLAYING;
    source->startPosition = 0;
    numNeeded++;
    numActive++;
}

// FUNCTION: 0x001FC690
void _rwaSoundManagerRequest(RwaSoundSource *source, RwaSoundRequest request)
{
    switch (request) {
    case rwaSOUNDREQUESTPLAY:
        SoundPlay(source);
        break;
    case rwaSOUNDREQUESTSTOP:
        SoundStop(source);
        break;
    case rwaSOUNDREQUESTUPDATE:
        if (source->flags & rwaSOUNDFLAGACTIVE) {
            SoundUpdateAudibility(source);
        }
        break;
    }
}
