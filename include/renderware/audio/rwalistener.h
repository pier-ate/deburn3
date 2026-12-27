/*
 * RenderWare Audio: listeners.
 *
 * Written from the game's code; no source of this file is known. Every name in it is a guess after what the code does.
 *
 * RwaListener is what the application places in its world (one per player); the listener manager keeps them in a list and gives each
 * voice the one it hears best. RwaPhysListener is the listener of the sound hardware, with DirectSound's three global factors.
 */
#ifndef RENDERWARE_AUDIO_RWALISTENER_H
#define RENDERWARE_AUDIO_RWALISTENER_H

#include "renderware/audio/rwaobject.h"

typedef struct RwaListener {
    RwaObject object;                   /* +0x00 */
    RwLLLink  link;                     /* +0x28, W RwaListenerAdd / Remove */
    RwV3d     position;                 /* +0x30, R ListenerToView (rwalistenmgr.c) */
    RwV3d     velocity;                 /* +0x3C, R ListenerToView */
    RwV3d     up;                       /* +0x48 */
    RwV3d     at;                       /* +0x54 */
    RwV3d     right;                    /* +0x60, up x at */
    RwUInt32  dirty;                    /* +0x6C, rwaLISTENERDIRTY*; never read in the listener's own file */
} RwaListener;                          /* 0x70 */

#define rwaLISTENERDIRTYPOSITION 0x01
#define rwaLISTENERDIRTYVELOCITY 0x02
#define rwaLISTENERDIRTYAT       0x04
#define rwaLISTENERDIRTYUP       0x08

typedef struct RwaPhysListener {
    RwaObject object;                   /* +0x00 */
    RwV3d     position;                 /* +0x28 */
    RwV3d     velocity;                 /* +0x34 */
    RwV3d     up;                       /* +0x40 */
    RwV3d     at;                       /* +0x4C */
    RwV3d     right;                    /* +0x58 */
    /* which factor is which: by the order of the three calls' targets among DSOUND's functions, which stand in alphabetical order
       (2F714C distance, 2F7170 Doppler, 2F7194 orientation, 2F71DE position, 2F7213 rolloff, 2F7237 velocity) */
    RwReal    rolloffFactor;            /* +0x64, W the attributes; R DeviceEndFrame (20AF70) */
    RwReal    dopplerFactor;            /* +0x68 */
    RwReal    distanceFactor;           /* +0x6C */
    RwUInt32  dirty;                    /* +0x70, rwaLISTENERDIRTY*, 0x10 rolloff, 0x20 Doppler, 0x40 distance; R DeviceEndFrame */
} RwaPhysListener;                      /* 0x74 */

/* where a sound is; R _rwaPhysListenerHear. _rwaListenerFindNearest turns position, velocity and at into the listener's axes. */
typedef struct RwaSoundPlace {
    RwV3d  position;                    /* +0x00 */
    RwV3d  velocity;                    /* +0x0C */
    RwV3d  at;                          /* +0x18 */
    RwReal minDistance;                 /* +0x24, full volume up to here */
    RwReal maxDistance;                 /* +0x28, silence from here on */
} RwaSoundPlace;                        /* 0x2C */

/* what a listener hears of it; W _rwaPhysListenerHear, each member only if it is asked for */
typedef struct RwaSoundHeard {
    RwReal rolloff;                     /* +0x00, volume 0..1 (rwaHEARROLLOFF) */
    RwReal doppler;                     /* +0x04, factor for the frequency (rwaHEARDOPPLER) */
    RwReal angle;                       /* +0x08, 0 in front, to the right, up to two pi (this and the rest: rwaHEARDIRECTION) */
    RwReal right;                       /* +0x0C, 0 on the right, 1 on the left; with two and three speakers changed after that */
    RwReal front;                       /* +0x10, 0 in front, 1 behind */
} RwaSoundHeard;                        /* 0x14 */

#define rwaHEARROLLOFF   1
#define rwaHEARDOPPLER   2
#define rwaHEARDIRECTION 4

/* added to the square of the distance between sound and listener when the nearest is looked for */
typedef RwReal (*RwaListenerDistanceCallBack)(void *data, RwaListener *listener);

/* which listener _rwaListenerFindNearest takes */
#define rwaLISTENERSELECTSET     2      /* the one of RwaListenerSetCurrent */
#define rwaLISTENERSELECTNEAREST 3      /* 1, the value at the start, takes none */

// EXTERN: 0x001F7780
RwBool           _rwaListenerManagerOpen(void);
// EXTERN: 0x001F77B0
void             _rwaListenerManagerClose(void);
// EXTERN: 0x001F77C0
void             RwaListenerAdd(RwaListener *listener);
// EXTERN: 0x001F7800
void             RwaListenerSetSelection(RwUInt32 selection);
/* only a listener that was added */
// EXTERN: 0x001F7810
void             RwaListenerSetCurrent(RwaListener *listener);
/* changes place! */
// EXTERN: 0x001F79B0
void             _rwaListenerFindNearest(RwaPhysListener *physListener, void *data, RwaSoundPlace *place, RwaSoundHeard *heard,
                                         RwUInt32 numSpeakers, RwUInt32 what);
/* numSpeakers 2 and 3: changes of RwaSoundHeard.right */
// EXTERN: 0x001F7BC0
void             _rwaPhysListenerHear(RwaPhysListener *listener, RwaSoundPlace *place, RwaSoundHeard *heard, RwUInt32 numSpeakers,
                                      RwUInt32 what);
/* as RwV3dDotProductMacro, but with every term in brackets, which the compiler adds in another order */
#define RwaV3dDotProduct(a, b) ((((a)->x * (b)->x) + ((a)->y * (b)->y)) + ((a)->z * (b)->z))
/* with 7 bits of precision */
// EXTERN: 0x001FFE00
void             _rwaV3dLength(RwReal *length, const RwV3d *v);

// EXTERN: 0x001F7150
RwaListener     *RwaListenerCreate(RwaObject *parent, RwUInt32 flags, RwaObjectAllocFn alloc, void *data);
// EXTERN: 0x001F7700
RwaClass        *_rwaListenerClassOpen(void);
// EXTERN: 0x001F7180
RwBool           _rwaListenerClassClose(void);
/* attribute functions that other classes share, because the member stands at the same offset */
// EXTERN: 0x001F72F0
void            *_rwaListenerGetVelocity(RwaObject *object, RwInt32 index, void *value);
// EXTERN: 0x001F7420
void            *_rwaListenerGetUp(RwaObject *object, RwInt32 index, void *value);

/* defined in core/rwasound.c: the sound's position and at vector stand where a listener has them (0x30, 0x54) */
// EXTERN: 0x001FB290
void            *_rwaSoundGetPosition(RwaObject *object, RwInt32 index, void *value);
// EXTERN: 0x001FB370
void            *_rwaSoundGetAt(RwaObject *object, RwInt32 index, void *value);

// EXTERN: 0x001F7A90
RwaPhysListener *RwaPhysListenerCreate(RwUInt32 flags, RwaObjectAllocFn alloc, void *data);
// EXTERN: 0x001F84A0
RwaClass        *_rwaPhysListenerClassOpen(void);
// EXTERN: 0x001F7AC0
RwBool           _rwaPhysListenerClassClose(void);
/* any word at 0x68 / 0x64 of any object: other classes' tables use them too */
// EXTERN: 0x001F81F0
void            *_rwaPhysListenerGetDopplerFactor(RwaObject *object, RwInt32 index, void *value);
// EXTERN: 0x001F8250
void            *_rwaPhysListenerGetRolloffFactor(RwaObject *object, RwInt32 index, void *value);

// EXTERN: 0x001FFF20
RwaInterface    *_rwaListenerInterfaceOpen(void);
// EXTERN: 0x001FFF70
RwBool           _rwaListenerInterfaceClose(void);
// EXTERN: 0x001FFF80
RwaInterface    *_rwaPhysListenerInterfaceOpen(void);
// EXTERN: 0x001FFFD0
RwBool           _rwaPhysListenerInterfaceClose(void);

#endif /* RENDERWARE_AUDIO_RWALISTENER_H */
