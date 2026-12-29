/*
 * RenderWare Audio, core: the class of the listener that the sound hardware has.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 */
// RWMATCH-FLAGS: /O2 /Ob1 /G6
#include "renderware/audio/rwalistener.h"
#include "renderware/audio/rwauuid.h"

static void *PhysListenerSetPosition(RwaObject *object, RwInt32 index, void *value);
static void *PhysListenerGetPosition(RwaObject *object, RwInt32 index, void *value);
static void *PhysListenerSetVelocity(RwaObject *object, RwInt32 index, void *value);
static void *PhysListenerGetVelocity(RwaObject *object, RwInt32 index, void *value);
static void *PhysListenerSetMatrix(RwaObject *object, RwInt32 index, void *value);
static void *PhysListenerGetMatrix(RwaObject *object, RwInt32 index, void *value);
static void *PhysListenerSetUp(RwaObject *object, RwInt32 index, void *value);
static void *PhysListenerGetUp(RwaObject *object, RwInt32 index, void *value);
static void *PhysListenerSetAt(RwaObject *object, RwInt32 index, void *value);
static void *PhysListenerGetAt(RwaObject *object, RwInt32 index, void *value);
static void *PhysListenerGetRight(RwaObject *object, RwInt32 index, void *value);
static void *PhysListenerSetDopplerFactor(RwaObject *object, RwInt32 index, void *value);
static void *PhysListenerSetDistanceFactor(RwaObject *object, RwInt32 index, void *value);
static void *PhysListenerGetDistanceFactor(RwaObject *object, RwInt32 index, void *value);
static void *PhysListenerSetRolloffFactor(RwaObject *object, RwInt32 index, void *value);

const RwUUID rwaUUIDPhysListenerClass = {0x5F84D81F, 0x02EF, 0x4B39, {0x92, 0x3D, 0x7C, 0x9D, 0x4E, 0xB2, 0x29, 0x23}};
/* pi / 2 (guess: the audio library's pi and angles are constants like this one in rwavoice.c too); no code reads it */
// GLOBAL: 0x0036DBBC
static const RwReal halfPi = 1.57079633f;

// GLOBAL: 0x003C1268
static RwaAttribute physListenerSetTable[] = {
    RWAATTRIBUTEROW(rwaUUIDPhysListenerSetPosition, rwaUUIDTypeV3d, PhysListenerSetPosition),
    RWAATTRIBUTEROW(rwaUUIDPhysListenerSetVelocity, rwaUUIDTypeV3d, PhysListenerSetVelocity),
    RWAATTRIBUTEROW(rwaUUIDPhysListenerSetMatrix, rwaUUIDTypeMatrix, PhysListenerSetMatrix),
    RWAATTRIBUTEROW(rwaUUIDPhysListenerSetUp, rwaUUIDTypeV3d, PhysListenerSetUp),
    RWAATTRIBUTEROW(rwaUUIDPhysListenerSetAt, rwaUUIDTypeV3d, PhysListenerSetAt),
    RWAATTRIBUTEROW(rwaUUIDPhysListenerSetDopplerFactor, rwaUUIDTypeReal, PhysListenerSetDopplerFactor),
    RWAATTRIBUTEROW(rwaUUIDPhysListenerSetDistanceFactor, rwaUUIDTypeReal, PhysListenerSetDistanceFactor),
    RWAATTRIBUTEROW(rwaUUIDPhysListenerSetRolloffFactor, rwaUUIDTypeReal, PhysListenerSetRolloffFactor),
};

// GLOBAL: 0x003C1328
static RwaAttribute physListenerGetTable[] = {
    RWAATTRIBUTEROW(rwaUUIDPhysListenerGetPosition, rwaUUIDTypeV3d, PhysListenerGetPosition),
    RWAATTRIBUTEROW(rwaUUIDPhysListenerGetVelocity, rwaUUIDTypeV3d, PhysListenerGetVelocity),
    RWAATTRIBUTEROW(rwaUUIDPhysListenerGetMatrix, rwaUUIDTypeMatrix, PhysListenerGetMatrix),
    RWAATTRIBUTEROW(rwaUUIDPhysListenerGetUp, rwaUUIDTypeV3d, PhysListenerGetUp),
    RWAATTRIBUTEROW(rwaUUIDPhysListenerGetAt, rwaUUIDTypeV3d, PhysListenerGetAt),
    RWAATTRIBUTEROW(rwaUUIDPhysListenerGetRight, rwaUUIDTypeV3d, PhysListenerGetRight),
    RWAATTRIBUTEROW(rwaUUIDPhysListenerGetDopplerFactor, rwaUUIDTypeReal, _rwaPhysListenerGetDopplerFactor),
    RWAATTRIBUTEROW(rwaUUIDPhysListenerGetDistanceFactor, rwaUUIDTypeReal, PhysListenerGetDistanceFactor),
    RWAATTRIBUTEROW(rwaUUIDPhysListenerGetRolloffFactor, rwaUUIDTypeReal, _rwaPhysListenerGetRolloffFactor),
};

// GLOBAL: 0x0041B568
static RwLinkList physListenerPins = {0};
// GLOBAL: 0x0041B570
static RwaClass physListenerClass = {0};
// GLOBAL: 0x0041B5CC
static RwaAttributeSet physListenerAttributes = {0};
// GLOBAL: 0x0041B5E4
static RwBool physListenerClassOpen = 0;

// FUNCTION: 0x001F7A90
RwaPhysListener *RwaPhysListenerCreate(RwUInt32 flags, RwaObjectAllocFn alloc, void *data)
{
    return (RwaPhysListener *)RwaObjectCreate(&physListenerClass, NULL, flags, NULL, alloc, data);
}

// FUNCTION: 0x001F7AC0
RwBool _rwaPhysListenerClassClose(void)
{
    if (physListenerClassOpen) {
        if (!_rwaPhysListenerInterfaceClose()) {
            return FALSE;
        }
        physListenerClassOpen = FALSE;
    }
    return RwaClassDestroy(&physListenerClass);
}

/* At the origin, looking along z. dirty: 0x7B is every bit but rwaLISTENERDIRTYAT; rwaLISTENERDIRTYUP alone already sends the whole
   orientation. */
// FUNCTION: 0x001F7AF0
static RwaObject *PhysListenerConstruct(RwaObject *object, RwaObject *parent, void *params, RwaObjectAllocFn alloc, void *data)
{
    RwaPhysListener *listener = (RwaPhysListener *)object;
    RwV3d            v;

    v.x = 0.0f;
    v.y = 0.0f;
    v.z = 0.0f;
    listener->position = v;
    listener->velocity = v;
    listener->at.x = 0.0f;
    listener->at.y = 0.0f;
    listener->at.z = 1.0f;
    v.x = 0.0f;
    v.y = 1.0f;
    v.z = 0.0f;
    listener->up = v;
    RwaV3dCrossProduct(&listener->right, &listener->up, &listener->at);
    listener->dopplerFactor = 1.0f;
    listener->distanceFactor = 1.0f;
    listener->rolloffFactor = 10.0f;
    listener->dirty = 0x7B;
    return object;
}

/* <math.h> declares it for C++ only, as an inline function; the linker took the game code's copy */
// EXTERN: 0x00175A00
float acosf(float x);

#define HEARMAXSPEED     150.0f    /* metres a second; positive when listener and sound move apart */
#define HEARSPEEDOFSOUND 340.0f
#define HEARTINY         0.00001f
#define HEARTWOPI        6.28318548f

/* What the listener hears of a sound at that place: Doppler factor, volume by distance, direction. Between the two distances the volume falls
   from 1 to 0, with d = distance - minDistance as (range - d) / (range + d * rolloffFactor): along a straight line with a factor of 0, the
   more steeply at first the larger the factor. For the direction the height of the sound does not count: the y of `at` stands in for it.
   speakers is the device's rwaSPEAKERS*; mono and headphones change heard->right. */
// FUNCTION: 0x001F7BC0
void _rwaPhysListenerHear(RwaPhysListener *listener, RwaSoundPlace *place, RwaSoundHeard *heard, RwUInt32 speakers, RwUInt32 what)
{
    RwV3d  direction;
    RwReal distance, value;     /* one variable for two purposes, or its place in the frame is another */

    RwV3dSubMacro(&direction, &place->position, &listener->position);
    _rwaV3dLength(&distance, &direction);

    if (what & rwaHEARDOPPLER) {
        if (distance != 0.0f) {
            RwV3d  unit;
            RwV3d  velocity;
            RwReal speed, sound;

            RwV3dNormalize(&unit, &direction);
            RwV3dSubMacro(&velocity, &place->velocity, &listener->velocity);
            speed = RwV3dDotProductMacro(&unit, &velocity) * listener->dopplerFactor;
            if (speed > HEARMAXSPEED) {
                speed = HEARMAXSPEED;
            } else if (speed < -HEARMAXSPEED) {
                speed = -HEARMAXSPEED;
            }
            sound = listener->distanceFactor * HEARSPEEDOFSOUND;
            heard->doppler = sound / (sound + speed);
        } else {
            heard->doppler = 1.0f;
        }
    }

    if (what & rwaHEARROLLOFF) {
        if (distance > place->maxDistance) {
            heard->rolloff = 0.0f;
        } else if (distance < place->minDistance) {
            heard->rolloff = 1.0f;
        } else {
            RwReal range;

            distance = distance - place->minDistance;
            range = place->maxDistance - place->minDistance;
            value = distance * listener->rolloffFactor;
            if (value < 0.00001 && range < HEARTINY) {
                range = HEARTINY;
            }
            heard->rolloff = (range - distance) / (value + range);
        }
    }

    if (what & rwaHEARDIRECTION) {
        RwV3d side;

        direction.y = listener->at.y;
        if (direction.x == 0.0f && direction.y == 0.0f && direction.z == 0.0f) {
            direction = listener->at;
        } else {
            RwV3dNormalize(&direction, &direction);
        }

        heard->right = 0.5f - RwV3dDotProductMacro(&direction, &listener->right) * 0.5f;
        heard->right = heard->right < 0.0f ? 0.0f : heard->right > 1.0f ? 1.0f : heard->right;
        heard->front = 0.5f - RwV3dDotProductMacro(&direction, &listener->at) * 0.5f;
        heard->front = heard->front < 0.0f ? 0.0f : heard->front > 1.0f ? 1.0f : heard->front;

        value = RwV3dDotProductMacro(&direction, &listener->at);
        if (value > 1.0f) {
            value = 1.0f;
        } else if (value < -1.0f) {
            value = -1.0f;
        }
        heard->angle = acosf(value);
        RwaV3dCrossProduct(&side, &direction, &listener->at);
        if (RwV3dDotProductMacro(&side, &listener->up) > 0.0f) {
            heard->angle = HEARTWOPI - heard->angle;
        }

        switch (speakers) {
        case rwaSPEAKERSMONO:
            heard->right = (heard->right - 0.5f) * 0.0f + 0.5f;
            break;

        case rwaSPEAKERSHEADPHONES:
            heard->right = (heard->right - 0.5f + 1.0f) * 0.5f;
            break;
        }
    }
}

// FUNCTION: 0x001F7F60
static void *PhysListenerSetPosition(RwaObject *object, RwInt32 index, void *value)
{
    RwaPhysListener *listener = (RwaPhysListener *)object;

    listener->position = *(const RwV3d *)value;
    listener->dirty |= rwaLISTENERDIRTYPOSITION;
    return object;
}

// FUNCTION: 0x001F7F90
static void *PhysListenerGetPosition(RwaObject *object, RwInt32 index, void *value)
{
    *(RwV3d *)value = ((RwaPhysListener *)object)->position;
    return object;
}

// FUNCTION: 0x001F7FB0
static void *PhysListenerSetVelocity(RwaObject *object, RwInt32 index, void *value)
{
    RwaPhysListener *listener = (RwaPhysListener *)object;

    listener->velocity = *(const RwV3d *)value;
    listener->dirty |= rwaLISTENERDIRTYVELOCITY;
    return object;
}

// FUNCTION: 0x001F7FE0
static void *PhysListenerGetVelocity(RwaObject *object, RwInt32 index, void *value)
{
    *(RwV3d *)value = ((RwaPhysListener *)object)->velocity;
    return object;
}

// FUNCTION: 0x001F8000
static void *PhysListenerSetMatrix(RwaObject *object, RwInt32 index, void *value)
{
    RwaPhysListener *listener = (RwaPhysListener *)object;
    const RwMatrix  *matrix = (const RwMatrix *)value;

    listener->up = matrix->up;
    listener->at = matrix->at;
    listener->right = matrix->right;
    listener->dirty |= rwaLISTENERDIRTYAT | rwaLISTENERDIRTYUP;
    return object;
}

// FUNCTION: 0x001F8060
static void *PhysListenerGetMatrix(RwaObject *object, RwInt32 index, void *value)
{
    RwaPhysListener *listener = (RwaPhysListener *)object;
    RwMatrix        *matrix = (RwMatrix *)value;

    matrix->up = listener->up;
    matrix->at = listener->at;
    matrix->right = listener->right;
    return object;
}

// FUNCTION: 0x001F80B0
static void *PhysListenerSetUp(RwaObject *object, RwInt32 index, void *value)
{
    RwaPhysListener *listener = (RwaPhysListener *)object;

    listener->up = *(const RwV3d *)value;
    RwaV3dCrossProduct(&listener->right, &listener->up, &listener->at);
    listener->dirty |= rwaLISTENERDIRTYUP;
    return object;
}

// FUNCTION: 0x001F8110
static void *PhysListenerGetUp(RwaObject *object, RwInt32 index, void *value)
{
    *(RwV3d *)value = ((RwaPhysListener *)object)->up;
    return object;
}

// FUNCTION: 0x001F8130
static void *PhysListenerSetAt(RwaObject *object, RwInt32 index, void *value)
{
    RwaPhysListener *listener = (RwaPhysListener *)object;

    listener->at = *(const RwV3d *)value;
    RwaV3dCrossProduct(&listener->right, &listener->up, &listener->at);
    listener->dirty |= rwaLISTENERDIRTYAT;
    return object;
}

// FUNCTION: 0x001F8190
static void *PhysListenerGetAt(RwaObject *object, RwInt32 index, void *value)
{
    *(RwV3d *)value = ((RwaPhysListener *)object)->at;
    return object;
}

// FUNCTION: 0x001F81B0
static void *PhysListenerGetRight(RwaObject *object, RwInt32 index, void *value)
{
    *(RwV3d *)value = ((RwaPhysListener *)object)->right;
    return object;
}

/* the bits of the three factors in dirty: 0x10 rolloff, 0x20 Doppler, 0x40 distance */
// FUNCTION: 0x001F81D0
static void *PhysListenerSetDopplerFactor(RwaObject *object, RwInt32 index, void *value)
{
    ((RwaPhysListener *)object)->dopplerFactor = *(const RwReal *)value;
    ((RwaPhysListener *)object)->dirty |= 0x20;
    return object;
}

// FUNCTION: 0x001F81F0
void *_rwaPhysListenerGetDopplerFactor(RwaObject *object, RwInt32 index, void *value)
{
    *(RwReal *)value = ((RwaPhysListener *)object)->dopplerFactor;
    return object;
}

// FUNCTION: 0x001F8200
static void *PhysListenerSetDistanceFactor(RwaObject *object, RwInt32 index, void *value)
{
    ((RwaPhysListener *)object)->distanceFactor = *(const RwReal *)value;
    ((RwaPhysListener *)object)->dirty |= 0x40;
    return object;
}

// FUNCTION: 0x001F8220
static void *PhysListenerGetDistanceFactor(RwaObject *object, RwInt32 index, void *value)
{
    *(RwReal *)value = ((RwaPhysListener *)object)->distanceFactor;
    return object;
}

// FUNCTION: 0x001F8230
static void *PhysListenerSetRolloffFactor(RwaObject *object, RwInt32 index, void *value)
{
    ((RwaPhysListener *)object)->rolloffFactor = *(const RwReal *)value;
    ((RwaPhysListener *)object)->dirty |= 0x10;
    return object;
}

// FUNCTION: 0x001F8250
void *_rwaPhysListenerGetRolloffFactor(RwaObject *object, RwInt32 index, void *value)
{
    *(RwReal *)value = ((RwaPhysListener *)object)->rolloffFactor;
    return object;
}

// FUNCTION: 0x001F8260
static void PhysListenerClassSetUp(RwaClass *cls)
{
    RwaClassSetID(cls, &rwaUUIDPhysListenerClass, NULL);
    cls->size = sizeof(RwaPhysListener) - sizeof(RwaObject);
    RwaClassSetAlignment(cls);
    cls->construct = PhysListenerConstruct;
    cls->paramsSize = 0;
    cls->objectsPerBlock = 1;
}

// FUNCTION: 0x001F84A0
RwaClass *_rwaPhysListenerClassOpen(void)
{
    RwaClass     *cls;
    RwaInterface *interfaceDef;

    cls = RwaClassCreate(_rwaRootClass, rwaCLASSFLAGHASATTRIBUTES | rwaCLASSFLAGHASPINS, &physListenerClass, &physListenerAttributes,
                         &physListenerPins, rwMEMHINTDUR_EVENT | rwaID_OBJECT);
    if (!cls) {
        return NULL;
    }
    PhysListenerClassSetUp(cls);
    if (!RwaClassSetAttributes(cls, physListenerSetTable, 8, physListenerGetTable, 9)) {
        RwaClassDestroy(cls);
        return NULL;
    }
    interfaceDef = _rwaPhysListenerInterfaceOpen();
    if (!interfaceDef) {
        RwaClassDestroy(cls);
        return NULL;
    }
    RwaClassSetInterface(cls, interfaceDef);
    physListenerClassOpen = TRUE;
    return cls;
}
