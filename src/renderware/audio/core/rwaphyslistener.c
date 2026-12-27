/*
 * RenderWare Audio, core: the class of the listener that the sound hardware has.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 */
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

// FUNCTION: 0x001F7AF0
// NONMATCHING: 6 rows, scheduling only: where the last three stores and a pop stand among the x87 instructions (rwa1)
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
// NONMATCHING: 4 rows, scheduling only: the same as ListenerSetUp in rwalistener.c, what was tried is said there (rwa1)
static void *PhysListenerSetUp(RwaObject *object, RwInt32 index, void *value)
{
    RwaPhysListener *listener = (RwaPhysListener *)object;
    RwV3d           *up = &listener->up;

    *up = *(const RwV3d *)value;
    RwaV3dCrossProductLocals(&listener->right, &listener->up, &listener->at);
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
// NONMATCHING: 12 rows, order of factors and scheduling; see ListenerSetUp in rwalistener.c (rwa1)
static void *PhysListenerSetAt(RwaObject *object, RwInt32 index, void *value)
{
    RwaPhysListener *listener = (RwaPhysListener *)object;
    RwV3d           *at = &listener->at;

    *at = *(const RwV3d *)value;
    RwaV3dCrossProductLocals(&listener->right, &listener->up, &listener->at);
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
