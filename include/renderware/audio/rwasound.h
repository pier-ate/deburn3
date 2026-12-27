/*
 * RenderWare Audio: sounds and the manager that gives them voices; the interfaces of voice, device and sound.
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
#include "renderware/audio/rwamix.h"

/* ---- references (core/rwaobjectref.c) ---------------------------------------------------------------------------------------------- */

/* An object as seen through one interface. The object counts its references behind its private data (rwaOBJECTFLAGUSERWORD) and goes with
   the last one. The sound manager's voices are such references. */
typedef struct RwaObjectRef {
    RwaObject         *object;          /* +0x00 */
    RwaImplementation *implementation;  /* +0x04, NULL if the class has no interface and none was asked for */
    RwLLLink           link;            /* +0x08, all references: 0x41B820 */
    RwUInt32           flags;           /* +0x10, rwaOBJECTREFFLAG* */
    RwUInt32           refCount;        /* +0x14, users of this structure besides the first */
} RwaObjectRef;                         /* 0x18 */

#define rwaOBJECTREFFLAGUSERMEMORY 1    /* the structure is the caller's */
#define rwaOBJECTREFFLAGKEEPOBJECT 2    /* the object is not destroyed with its last reference; every new reference has it */

typedef struct RwaObjectRefParams {
    RwUInt32      objectFlags;          /* +0x00, 2 by default; not read by RwaObjectRefCreate: the flags of an object made for it? */
    void         *pad04;                /* +0x04, 0; not read */
    void         *pad08;                /* +0x08, 0; not read */
    RwaMallocFn   mallocFn;             /* +0x0C, memory for the implementation */
    RwUInt32      hint;                 /* +0x10, second argument of mallocFn */
    RwaObjectRef *inPlace;              /* +0x14, the caller's memory for the reference */
} RwaObjectRefParams;                   /* 0x18 */

/* what RwaObjectRefDestroy needs from the caller and gives back to it */
typedef struct RwaObjectRefMemory {
    void              *callBack;        /* +0x00, for RwaObjectDestroy */
    void              *data;            /* +0x04 */
    RwaObjectRef      *ref;             /* +0x08, out: the reference that ended */
    RwaImplementation *implementation;  /* +0x0C, out: its implementation, if this was the last user */
} RwaObjectRefMemory;                   /* 0x10 */

/* which of an interface's two tables the slot belongs to. The functions take it (third parameter) and do not use it. */
#define rwaATTRIBUTESET 1
#define rwaATTRIBUTEGET 2

// EXTERN: 0x001FB9E0
RwBool        _rwaObjectRefOpen(void);
// EXTERN: 0x001FBC40
void          _rwaObjectRefClose(void);
/* interfaceDef NULL: the one of the object's class; params may be NULL */
// EXTERN: 0x001FBC90
RwaObjectRef *RwaObjectRefCreate(RwaObject *object, RwaInterface *interfaceDef, const RwaObjectRefParams *params);
/* one user less; memory may be NULL */
// EXTERN: 0x001FBA20
void          RwaObjectRefDestroy(RwaObjectRef *ref, RwaObjectRefMemory *memory);
/* Attributes through a reference: the slot's function is called with (object, the slot's index, value). Results: the reference, NULL if
   the slot's function failed. The setters by value and by pointer check for a NULL reference first. */
// EXTERN: 0x001FBAE0
RwaObjectRef *RwaObjectRefSet(RwaObjectRef *ref, RwUInt32 slot, RwUInt32 table, void *value);
// EXTERN: 0x001FBB10
RwaObjectRef *RwaObjectRefGet(RwaObjectRef *ref, RwUInt32 slot, RwUInt32 table, void *value);
/* By value. The game has one function: the linker folds equal ones, and the callers pass floats as floats and integers as integers. */
// EXTERN: 0x001FBB40
RwaObjectRef *RwaObjectRefSetReal(RwaObjectRef *ref, RwUInt32 slot, RwUInt32 table, RwReal value);
// EXTERN: 0x001FBB40
RwaObjectRef *RwaObjectRefSetUInt32(RwaObjectRef *ref, RwUInt32 slot, RwUInt32 table, RwUInt32 value);
/* the pointer itself is passed on */
// EXTERN: 0x001FBB70
RwaObjectRef *RwaObjectRefSetPointer(RwaObjectRef *ref, RwUInt32 slot, RwUInt32 table, void *value);
/* the value is the result; ok may be NULL */
// EXTERN: 0x001FBBB0
RwUInt32      RwaObjectRefGetUInt32(RwaObjectRef *ref, RwUInt32 slot, RwUInt32 table, RwBool *ok);
// EXTERN: 0x001FBBF0
void         *RwaObjectRefGetPointer(RwaObjectRef *ref, RwUInt32 slot, RwUInt32 table, RwBool *ok);

/* ---- sounds (core/rwasound.c) ------------------------------------------------------------------------------------------------------- */

typedef struct RwaSoundSource {
    RwLLLink   link;                    /* +0x00 (0x28 of the sound), in RwaSoundManager.active or .idle */
    RwV3d      position;                /* +0x08 (0x30) */
    RwV3d      velocity;                /* +0x14 (0x3C) */
    RwV3d      up;                      /* +0x20 (0x48), of the cone; the same offsets as RwaListener's, whose getters are shared */
    RwV3d      at;                      /* +0x2C (0x54) */
    RwaObjectRef *voice;                /* +0x38 (0x60), while the sound has one; W the manager; NULL = attributes are only kept */
    RwaWave   *wave;                    /* +0x3C (0x64) */
    RwaMixLevels *mixLevels;            /* +0x40 (0x68), handed to the voice; never read by the sound */
    RwUInt32   playPosition;            /* +0x44 (0x6C), samples */
    RwUInt32   startPosition;           /* +0x48 (0x70), where it goes on when it has lost its voice (flag 8); W 0 when it begins to play */
    RwUInt32   time;                    /* +0x4C (0x74), RwaSoundManager.time of the last play or loss of the voice */
    RwReal     frequency;               /* +0x50 (0x78), 22050 by default, the wave's rate unless rwaSOUNDFLAGOWNRATE */
    RwReal     minDistance;             /* +0x54 (0x7C), 1 */
    RwReal     maxDistance;             /* +0x58 (0x80), 10000 */
    RwUInt8    priority;                /* +0x5C (0x84), 0x7F; attribute is 0..1 */
    RwUInt8    volume;                  /* +0x5D (0x85), 0xFF */
    RwUInt8    sendLevel;               /* +0x5E (0x86) */
    RwUInt8    priorityWeight;          /* +0x5F (0x87), 0x7F: how much priority counts against loudness; R SoundComputeAudibility */
    RwUInt8    audibility;              /* +0x60 (0x88), W 0x7F, then 1FC130 every frame: what the manager sorts by */
    RwUInt8    numVoices;               /* +0x61 (0x89), 1 while it plays: the voices it needs; summed up in RwaSoundManager.numNeeded */
    RwUInt8    flags;                   /* +0x62 (0x8A), rwaSOUNDFLAG* */
    RwInt8     pan;                     /* +0x63 (0x8B), -127..127 */
} RwaSoundSource;                       /* 0x64 */

#define rwaSOUNDFLAGACTIVE  0x01        /* in the manager's list of sounds that are to be heard */
#define rwaSOUNDFLAGPLAYING 0x02
#define rwaSOUNDFLAGLOOPED  0x04
#define rwaSOUNDFLAGHOLD    0x08        /* its position does not move on while it has no voice; it starts again at startPosition */
#define rwaSOUNDFLAGSTOP    0x10        /* stops when it loses its voice */
#define rwaSOUNDFLAGPARAMS  0x18        /* from the creation parameters */
#define rwaSOUNDFLAGOWNRATE 0x20        /* the next wave does not set the frequency; cleared every frame. Nothing in the game sets it */

typedef struct RwaSound {
    RwaObject      object;              /* +0x00 */
    RwaSoundSource source;              /* +0x28 */
} RwaSound;                             /* 0x8C */

typedef struct RwaSoundParams {
    RwUInt32 flags;                     /* +0x00, rwaSOUNDFLAGPARAMS, 0 by default */
} RwaSoundParams;                       /* 0x04 */

// EXTERN: 0x001FAFA0
RwaSound *RwaSoundCreate(RwaObject *parent, RwaSoundParams *params, RwUInt32 flags, RwaObjectAllocFn alloc, void *data);
// EXTERN: 0x001FB960
RwaClass *_rwaSoundClassOpen(void);
// EXTERN: 0x001FAFD0
RwBool    _rwaSoundClassClose(void);
// EXTERN: 0x001FB100
void      RwaSoundPlay(RwaSound *sound, RwBool play);
// EXTERN: 0x001FB140
void      RwaSoundSetWave(RwaSound *sound, RwaWave *wave);
// EXTERN: 0x001FB1A0
void      RwaSoundSetMixLevels(RwaSound *sound, RwaMixLevels *mixLevels);

// EXTERN: 0x00207DF0
RwaInterface *_rwaSoundInterfaceOpen(void);
// EXTERN: 0x00207E40
RwBool        _rwaSoundInterfaceClose(void);

/* ---- the sound manager (core/rwasoundmgr.c) ------------------------------------------------------------------------------------------ */

typedef enum RwaSoundRequest {
    rwaSOUNDREQUESTPLAY = 0,
    rwaSOUNDREQUESTSTOP = 1,            /* now */
    rwaSOUNDREQUESTUPDATE = 2           /* only a new audibility */
} RwaSoundRequest;

/* the time in milliseconds, counted since the manager was opened */
// GLOBAL: 0x0041B880
extern RwUInt32 _rwaSoundManagerTime;

// EXTERN: 0x001FBDA0
RwBool _rwaSoundManagerOpen(void);
// EXTERN: 0x001FBDE0
void   _rwaSoundManagerClose(void);
/* moves the time on */
// EXTERN: 0x001FBDF0
void   _rwaSoundManagerTick(void);
/* the device (it must have the device interface) and all voices the sounds may use */
// EXTERN: 0x001FBE70
RwBool RwaSoundManagerSetVoices(RwaObject *device, RwaObject **voices, RwUInt32 numVoices);
/* a new sound; TRUE */
// EXTERN: 0x001FC030
RwBool _rwaSoundManagerAdd(RwaSound *sound);
/* gives the voices to the sounds that are heard best */
// EXTERN: 0x001FC3A0
void   _rwaSoundManagerUpdate(void);
// EXTERN: 0x001FC690
void   _rwaSoundManagerRequest(RwaSoundSource *source, RwaSoundRequest request);

/* ---- the 3D voice interface (core/rwaif3dvoice.c) and the voice interface (core/rwaifvoice.c) ------------------------------------------ */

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
    rwaVOICEMIXLEVELS = 14              /* (pointer) RwaMixLevels */
} RwaVoice3DSlot;
/* the same attributes in the table to get: one more, "is the wave not positional" (RwBool), stands at 13 */
#define rwaVOICEGET2D        13
#define rwaVOICEGETSENDLEVEL 14
#define rwaVOICEGETMIXLEVELS 15

// GLOBAL: 0x0036DC8C
extern const RwUUID rwaUUIDSoundClass;

// GLOBAL: 0x0036DCAC
extern const RwUUID rwaUUID3DVoiceInterface;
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

// GLOBAL: 0x0036DD7C
extern const RwUUID rwaUUIDVoiceInterface;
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

// EXTERN: 0x001FC810
RwaInterface *_rwa3DVoiceInterfaceOpen(void);
// EXTERN: 0x001FC860
RwBool        _rwa3DVoiceInterfaceClose(void);
// EXTERN: 0x001FC870
RwaInterface *_rwaVoiceInterfaceOpen(void);
// EXTERN: 0x001FC8C0
RwBool        _rwaVoiceInterfaceClose(void);

/* ---- the device interface (core/rwaifdevice.c) --------------------------------------------------------------------------------------- */

typedef enum RwaDeviceSetSlot {
    rwaDEVICESETVOLUME = 0,             /* (RwReal) */
    rwaDEVICESETLISTENER = 1,           /* (pointer) RwaPhysListener; the Xbox device keeps it at 0x30 */
    rwaDEVICESETI3DL2LISTENER = 2,      /* (pointer) DSI3DL2LISTENER */
    rwaDEVICESETSPEAKERS = 3,           /* (RwInt32); the Xbox device does nothing */
    rwaDEVICESET4 = 4,                  /* (pointer); the Xbox device does nothing, and there is no attribute to get it */
    rwaDEVICESETVOICES = 5              /* (pointer) RwaDeviceVoices */
} RwaDeviceSetSlot;

typedef enum RwaDeviceGetSlot {
    rwaDEVICEGETVOLUME = 0,             /* (RwReal) */
    rwaDEVICEGETLISTENER = 1,           /* (pointer) RwaPhysListener: RwaSoundManagerSetVoices hands it to the search for a listener */
    rwaDEVICEGETI3DL2LISTENER = 2,      /* (pointer) DSI3DL2LISTENER */
    rwaDEVICEGETSPEAKERS = 3,           /* (RwInt32) speaker configuration, from DirectSound's caps */
    rwaDEVICEGETFREEVOICE = 4           /* (pointer) RwaObjectRef: a voice that does not play */
} RwaDeviceGetSlot;

/* the value of rwaDEVICESETVOICES; also read by 24D5E0 */
typedef struct RwaDeviceVoices {
    RwUInt32       numVoices;           /* +0x00 */
    RwaObjectRef **voices;              /* +0x04 */
} RwaDeviceVoices;                      /* 0x08 */

// GLOBAL: 0x0036DEBC
extern const RwUUID rwaUUIDDeviceInterface;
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
extern const RwUUID rwaUUIDDeviceSet5;
// GLOBAL: 0x0036DF5C
extern const RwUUID rwaUUIDDeviceSetSoundList;
// GLOBAL: 0x0036DF6C
extern const RwUUID rwaUUIDDeviceGetSoundList;

// EXTERN: 0x001FC8D0
RwaInterface *_rwaDeviceInterfaceOpen(void);
// EXTERN: 0x001FC920
RwBool        _rwaDeviceInterfaceClose(void);

/* ---- the sound interface (stream/rwaifsound.c): the 3D voice's attributes and two of its own --------------------------------------------- */

// GLOBAL: 0x0036E848
extern const RwUUID rwaUUIDSoundInterface;
// GLOBAL: 0x0036E858
extern const RwUUID rwaUUIDSoundSetPriority;
// GLOBAL: 0x0036E868
extern const RwUUID rwaUUIDSoundGetPriority;
// GLOBAL: 0x0036E878
extern const RwUUID rwaUUIDSoundSetPriorityWeight;
// GLOBAL: 0x0036E888
extern const RwUUID rwaUUIDSoundGetPriorityWeight;

#endif /* RENDERWARE_AUDIO_RWASOUND_H */
