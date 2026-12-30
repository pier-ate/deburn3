/*
 * RenderWare Audio: listeners.
 *
 * Written from the game's code; no source of this file is known. Every name in it is a guess after what the code does.
 *
 * RwaListener is what the application places in its world (one per player); the listener manager keeps them in a list. RwaPhysListener is the
 * one listener of the sound hardware, with DirectSound's three global factors. To let several players hear one set of loudspeakers, every
 * sound is moved: its place is worked out in the axes of the RwaListener chosen for it, the nearest or a set one, and that is where the
 * RwaPhysListener, which can stay at the origin, hears it.
 */
#ifndef RENDERWARE_AUDIO_RWALISTENER_H
#define RENDERWARE_AUDIO_RWALISTENER_H

#include "renderware/audio/rwaobject.h"

typedef struct RwaListener {
    RwaObject object;                   /* +0x00 */
    RwLLLink  link;                     /* +0x28, W RwaListenerAdd; ListenerDestruct (rwalistener.c) takes it out of the list */
    RwV3d     position;                 /* +0x30, R _rwaListenerFindNearest; it and the four below: R ListenerTransform (rwalistenmgr.c) */
    RwV3d     velocity;                 /* +0x3C */
    RwV3d     up;                       /* +0x48 */
    RwV3d     at;                       /* +0x54 */
    RwV3d     right;                    /* +0x60, up x at; what lies there is heard on the left */
    RwUInt32  dirty;                    /* +0x6C, rwaLISTENERDIRTY*; the library only sets it, and never looks at it */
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
    RwReal    rolloffFactor;            /* +0x64, W the attributes, and the game itself; all three: R _rwaPhysListenerHear, DeviceEndFrame (20AF70) */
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
    RwReal angle;                       /* +0x08, 0 in front, growing towards the listener's `right` vector up to two pi: pi / 2 is
                                           the left speakers' side (VoicePan, 0x20B8F0). This and the rest: rwaHEARDIRECTION */
    RwReal right;                       /* +0x0C, 0 along the listener's `right` vector, 1 opposite; changed for mono and headphones */
    RwReal front;                       /* +0x10, 0 in front, 1 behind */
} RwaSoundHeard;                        /* 0x14 */

#define rwaHEARROLLOFF   1
#define rwaHEARDOPPLER   2
#define rwaHEARDIRECTION 4

/* added to the square of the distance between sound and listener when the nearest is looked for */
typedef RwReal (*RwaListenerDistanceCallBack)(void *data, RwaListener *listener);

/* Which listener _rwaListenerFindNearest takes. With any other value, as 1 at the start, it takes none, and the place stays as it was given. */
#define rwaLISTENERSELECTSET     2      /* the one of RwaListenerSetCurrent; the game with one listener (0x1CA1E0) */
#define rwaLISTENERSELECTNEAREST 3      /* the game with two */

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
/* Turns place into the axes of the listener that the selection gives (not always the nearest), and then asks _rwaPhysListenerHear. */
// EXTERN: 0x001F79B0
void             _rwaListenerFindNearest(RwaPhysListener *physListener, void *data, RwaSoundPlace *place, RwaSoundHeard *heard,
                                         RwUInt32 speakers, RwUInt32 what);
/* RwaDeviceParams.speakers and RwaDeviceData.speakers (rwavoice.h) */
#define rwaSPEAKERSSTEREO       1
#define rwaSPEAKERSMONO         2
#define rwaSPEAKERSHEADPHONES   3               /* DeviceEndFrame (rwadevice.c) switches them on; no code sets this value */
#define rwaSPEAKERSSURROUND     4               /* Dolby Surround */
#define rwaSPEAKERSDIGITAL      5               /* Dolby Digital */

/* speakers is the device's rwaSPEAKERS*. Mono: RwaSoundHeard.right is always 0.5; headphones: (right + 0.5) / 2 */
// EXTERN: 0x001F7BC0
void             _rwaPhysListenerHear(RwaPhysListener *listener, RwaSoundPlace *place, RwaSoundHeard *heard, RwUInt32 speakers,
                                      RwUInt32 what);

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

/* defined in core/rwasound.c: a sound has its position (0x30) and listenerRelativeVel (0x54) where a listener has position and at */
// EXTERN: 0x001FB290
void            *_rwaSoundGetPosition(RwaObject *object, RwInt32 index, void *value);
// EXTERN: 0x001FB370
void            *_rwaSoundGetListenerRelativeVel(RwaObject *object, RwInt32 index, void *value);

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
