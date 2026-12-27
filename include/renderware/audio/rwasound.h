/*
 * RenderWare Audio: sounds and the manager that gives them voices.
 *
 * Written from the game's code; no source of this file is known. Every name in it is a guess after what the code does.
 *
 * A sound is what the application plays; it has no voice of the hardware until the manager (core/rwasoundmgr.c) gives it one, each frame
 * to those that are heard best. The manager works on RwaSoundSource, the sound's private data, not on the object.
 */
#ifndef RENDERWARE_AUDIO_RWASOUND_H
#define RENDERWARE_AUDIO_RWASOUND_H

#include "renderware/audio/rwalistener.h"
#include "renderware/audio/rwawave.h"

/* An object as seen through one interface, with a count of its own (core/rwaobjectref.c). The sound manager's voices are such references.
   Members from RwaObjectRefCreate (1FBC90) and RwaObjectRefDestroy (1FBA20). */
typedef struct RwaObjectRef {
    RwaObject         *object;          /* +0x00 */
    RwaImplementation *implementation;  /* +0x04, NULL if the class has no interface and none was asked for */
    RwLLLink           link;            /* +0x08, all references: 0x41B820 */
    RwUInt32           flags;           /* +0x10, 1 the caller's memory, 2 the object is not destroyed with the last reference */
    RwUInt32           refCount;        /* +0x14, users besides the first */
} RwaObjectRef;                         /* 0x18 */

typedef struct RwaSoundSource {
    RwLLLink   link;                    /* +0x00 (0x28 of the sound), all sounds: 0x41B858 */
    RwV3d      position;                /* +0x08 (0x30) */
    RwV3d      velocity;                /* +0x14 (0x3C) */
    RwV3d      up;                      /* +0x20 (0x48), of the cone; the same offsets as RwaListener's, whose getters are shared */
    RwV3d      at;                      /* +0x2C (0x54) */
    RwaObjectRef *voice;                /* +0x38 (0x60), while the sound has one; W the manager; NULL = attributes are only kept */
    RwaWave   *wave;                    /* +0x3C (0x64) */
    void      *output;                  /* +0x40 (0x68), handed to the voice as attribute 14 */
    RwUInt32   playPosition;            /* +0x44 (0x6C) */
    RwUInt32   time;                    /* +0x48 (0x70), W 0 when it begins to play */
    RwUInt32   frame;                   /* +0x4C (0x74), the manager's frame (0x41B880) of the last play / stop */
    RwReal     frequency;               /* +0x50 (0x78), 22050 by default, the wave's rate unless flag 0x20 */
    RwReal     minDistance;             /* +0x54 (0x7C), 1 */
    RwReal     maxDistance;             /* +0x58 (0x80), 10000 */
    RwUInt8    priority;                /* +0x5C (0x84), 0x7F; attribute is 0..1 */
    RwUInt8    volume;                  /* +0x5D (0x85), 0xFF */
    RwUInt8    sendLevel;               /* +0x5E (0x86) */
    RwUInt8    attribute87;             /* +0x5F (0x87), 0x7F */
    RwUInt8    audibility;              /* +0x60 (0x88), W 0x7F, then 1FC130 every frame: what the manager sorts by */
    RwUInt8    request;                 /* +0x61 (0x89), W 1 with play */
    RwUInt8    flags;                   /* +0x62 (0x8A), rwaSOUNDFLAG* */
    RwInt8     pan;                     /* +0x63 (0x8B), -127..127 */
} RwaSoundSource;                       /* 0x64 */

#define rwaSOUNDFLAG1       0x01        /* cleared when created; has been given to the manager */
#define rwaSOUNDFLAGPLAYING 0x02
#define rwaSOUNDFLAGLOOPED  0x04
#define rwaSOUNDFLAGPARAMS  0x18        /* from the creation parameters */
#define rwaSOUNDFLAGOWNRATE 0x20        /* the next wave does not set the frequency; cleared by 1FB0A0 */

typedef struct RwaSound {
    RwaObject      object;              /* +0x00 */
    RwaSoundSource source;              /* +0x28 */
} RwaSound;                             /* 0x8C */

/* Attributes of a voice as the sound sets them (RwaObjectRefSet and its relatives): the slots of the 3D voice interface (0x36DCAC). The
   first six are missing in the plain voice interface (0x36DD7C). Type of the value in brackets. */
typedef enum RwaVoice3DSlot {
    rwaVOICEPOSITION = 0,               /* (RwV3d) */
    rwaVOICEVELOCITY = 1,               /* (RwV3d) */
    rwaVOICEUP = 2,                     /* (RwV3d) */
    rwaVOICEAT = 3,                     /* (RwV3d) */
    rwaVOICEMINDISTANCE = 4,            /* (RwReal) */
    rwaVOICEMAXDISTANCE = 5,            /* (RwReal) */
    rwaVOICEFREQUENCY = 6,              /* (RwReal) */
    rwaVOICEVOLUME = 7,                 /* (RwReal) */
    rwaVOICEPLAYING = 8,                /* (RwBool) */
    rwaVOICEPLAYPOSITION = 9,           /* (RwUInt32) */
    rwaVOICELOOPED = 10,                /* (RwBool) */
    rwaVOICEWAVE = 11,                  /* (pointer) RwaWave */
    rwaVOICEPAN = 12,                   /* (RwReal) */
    rwaVOICESENDLEVEL = 13,             /* (RwReal) */
    rwaVOICEOUTPUT = 14                 /* (pointer) */
} RwaVoice3DSlot;

/* source: what to do with it */
#define rwaSOUNDREQUESTPLAY 0
#define rwaSOUNDREQUESTSTOP 1           /* now */
#define rwaSOUNDREQUEST2    2           /* only a new audibility */

// EXTERN: 0x001FB100
void      RwaSoundPlay(RwaSound *sound, RwBool play);
// EXTERN: 0x001FB140
void      RwaSoundSetWave(RwaSound *sound, RwaWave *wave);
// EXTERN: 0x001FB1A0
void      RwaSoundSetOutput(RwaSound *sound, void *output);
/* Attributes through a reference: the slot's function is called with (object, the slot's index, value). numValues is not used by any of
   the functions; the calls seen pass 1. Results: the reference, NULL if the slot's function failed. The setters by value and by pointer
   check for a NULL reference first. */
// EXTERN: 0x001FBAE0
RwaObjectRef *RwaObjectRefSet(RwaObjectRef *ref, RwUInt32 slot, RwUInt32 numValues, const void *value);
// EXTERN: 0x001FBB10
RwaObjectRef *RwaObjectRefGet(RwaObjectRef *ref, RwUInt32 slot, RwUInt32 numValues, void *value);
/* value: any 4 bytes; its address is passed on */
// EXTERN: 0x001FBB40
RwaObjectRef *RwaObjectRefSetValue(RwaObjectRef *ref, RwUInt32 slot, RwUInt32 numValues, RwReal value);
/* the pointer itself is passed on */
// EXTERN: 0x001FBB70
RwaObjectRef *RwaObjectRefSetPointer(RwaObjectRef *ref, RwUInt32 slot, RwUInt32 numValues, void *value);
/* the value is the result, whatever its type; ok may be NULL */
// EXTERN: 0x001FBBB0
RwUInt32      RwaObjectRefGetValue(RwaObjectRef *ref, RwUInt32 slot, RwUInt32 numValues, RwBool *ok);

#endif /* RENDERWARE_AUDIO_RWASOUND_H */
