/*
 * RenderWare Audio, core: the class of listeners that the application places in its world.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 */
// RWMATCH-FLAGS: /O2 /Ob1 /G6
#include "renderware/audio/rwalistener.h"
#include "renderware/audio/rwauuid.h"

static void *ListenerSetPosition(RwaObject *object, RwInt32 index, void *value);
static void *ListenerSetVelocity(RwaObject *object, RwInt32 index, void *value);
static void *ListenerSetMatrix(RwaObject *object, RwInt32 index, void *value);
static void *ListenerSetUp(RwaObject *object, RwInt32 index, void *value);
static void *ListenerSetAt(RwaObject *object, RwInt32 index, void *value);
static void *ListenerGetMatrix(RwaObject *object, RwInt32 index, void *value);
static void *ListenerGetRight(RwaObject *object, RwInt32 index, void *value);

// GLOBAL: 0x003C1158
static RwaAttribute listenerSetTable[] = {
    {{&rwaUUIDListenerSetPosition, NULL, 0}, {&rwaUUIDTypeV3d, TRUE}, ListenerSetPosition},
    {{&rwaUUIDListenerSetVelocity, NULL, 0}, {&rwaUUIDTypeV3d, TRUE}, ListenerSetVelocity},
    {{&rwaUUIDListenerSetMatrix, NULL, 0}, {&rwaUUIDTypeMatrix, TRUE}, ListenerSetMatrix},
    {{&rwaUUIDListenerSetUp, NULL, 0}, {&rwaUUIDTypeV3d, TRUE}, ListenerSetUp},
    {{&rwaUUIDListenerSetAt, NULL, 0}, {&rwaUUIDTypeV3d, TRUE}, ListenerSetAt},
};

// GLOBAL: 0x003C11D0
static RwaAttribute listenerGetTable[] = {
    {{&rwaUUIDListenerGetPosition, NULL, 0}, {&rwaUUIDTypeV3d, TRUE}, _rwaSoundGetPosition},
    {{&rwaUUIDListenerGetVelocity, NULL, 0}, {&rwaUUIDTypeV3d, TRUE}, _rwaListenerGetVelocity},
    {{&rwaUUIDListenerGetMatrix, NULL, 0}, {&rwaUUIDTypeMatrix, TRUE}, ListenerGetMatrix},
    {{&rwaUUIDListenerGetUp, NULL, 0}, {&rwaUUIDTypeV3d, TRUE}, _rwaListenerGetUp},
    {{&rwaUUIDListenerGetAt, NULL, 0}, {&rwaUUIDTypeV3d, TRUE}, _rwaSoundGetAt},
    {{&rwaUUIDListenerGetRight, NULL, 0}, {&rwaUUIDTypeV3d, TRUE}, ListenerGetRight},
};

// GLOBAL: 0x0041B4D0
static RwaClass listenerClass = {0};
// GLOBAL: 0x0041B52C
static RwLinkList listenerPins = {0};
// GLOBAL: 0x0041B534
static RwaAttributeSet listenerAttributes = {0};
// GLOBAL: 0x0041B54C
static RwBool listenerClassOpen = 0;

// FUNCTION: 0x001F7150
RwaListener *RwaListenerCreate(RwaObject *parent, RwUInt32 flags, RwaObjectAllocFn alloc, void *data)
{
    return (RwaListener *)RwaObjectCreate(&listenerClass, parent, flags, NULL, alloc, data);
}

// FUNCTION: 0x001F7180
RwBool _rwaListenerClassClose(void)
{
    if (listenerClassOpen) {
        if (!_rwaListenerInterfaceClose()) {
            return FALSE;
        }
        listenerClassOpen = FALSE;
    }
    return RwaClassDestroy(&listenerClass);
}

// FUNCTION: 0x001F71B0
static RwaObject *ListenerConstruct(RwaObject *object, RwaObject *parent, void *params, RwaObjectAllocFn alloc, void *data)
{
    RwaListener *listener = (RwaListener *)object;
    RwV3d        v;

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
    listener->dirty = rwaLISTENERDIRTYPOSITION | rwaLISTENERDIRTYVELOCITY | rwaLISTENERDIRTYUP;
    return object;
}

// FUNCTION: 0x001F7270
static void ListenerDestruct(RwaObject *object, void *callBack, void *data)
{
    RwaListener *listener = (RwaListener *)object;

    if (rwLLLinkAttached(&listener->link)) {
        rwLinkListRemoveLLLink(&listener->link);
    }
}

// FUNCTION: 0x001F7290
static void *ListenerSetPosition(RwaObject *object, RwInt32 index, void *value)
{
    RwaListener *listener = (RwaListener *)object;

    listener->position = *(const RwV3d *)value;
    listener->dirty |= rwaLISTENERDIRTYPOSITION;
    return object;
}

// FUNCTION: 0x001F72C0
static void *ListenerSetVelocity(RwaObject *object, RwInt32 index, void *value)
{
    RwaListener *listener = (RwaListener *)object;

    listener->velocity = *(const RwV3d *)value;
    listener->dirty |= rwaLISTENERDIRTYVELOCITY;
    return object;
}

// FUNCTION: 0x001F72F0
void *_rwaListenerGetVelocity(RwaObject *object, RwInt32 index, void *value)
{
    *(RwV3d *)value = ((RwaListener *)object)->velocity;
    return object;
}

// FUNCTION: 0x001F7310
static void *ListenerSetMatrix(RwaObject *object, RwInt32 index, void *value)
{
    RwaListener    *listener = (RwaListener *)object;
    const RwMatrix *matrix = (const RwMatrix *)value;

    listener->up = matrix->up;
    listener->at = matrix->at;
    listener->right = matrix->right;
    listener->dirty |= rwaLISTENERDIRTYAT | rwaLISTENERDIRTYUP;
    return object;
}

// FUNCTION: 0x001F7370
static void *ListenerGetMatrix(RwaObject *object, RwInt32 index, void *value)
{
    RwaListener *listener = (RwaListener *)object;
    RwMatrix    *matrix = (RwMatrix *)value;

    matrix->up = listener->up;
    matrix->at = listener->at;
    matrix->right = listener->right;
    return object;
}

// FUNCTION: 0x001F73C0
// NONMATCHING: 4 rows, scheduling only: the game has two loads (up.z, at.x) one row later, behind a pop and the store of dirty (rwa1)
// Tried: the cross product as macro, inline function, with brackets, every order of the factors, locals, pointers to the vectors.
static void *ListenerSetUp(RwaObject *object, RwInt32 index, void *value)
{
    RwaListener *listener = (RwaListener *)object;
    RwV3d       *up = &listener->up;

    *up = *(const RwV3d *)value;
    RwaV3dCrossProductLocals(&listener->right, &listener->up, &listener->at);
    listener->dirty |= rwaLISTENERDIRTYUP;
    return object;
}

// FUNCTION: 0x001F7420
void *_rwaListenerGetUp(RwaObject *object, RwInt32 index, void *value)
{
    *(RwV3d *)value = ((RwaListener *)object)->up;
    return object;
}

// FUNCTION: 0x001F7440
// NONMATCHING: 12 rows, order of factors and scheduling; see ListenerSetUp (rwa1). Tried: nine forms of the product (macros, inline functions,
// a vector for the result), the copy through a pointer or the member, dirty before or behind it, 270 forms; 20 sets of compiler flags (rwaA).
static void *ListenerSetAt(RwaObject *object, RwInt32 index, void *value)
{
    RwaListener *listener = (RwaListener *)object;
    RwV3d       *at = &listener->at;

    *at = *(const RwV3d *)value;
    RwaV3dCrossProductLocals(&listener->right, &listener->up, &listener->at);
    listener->dirty |= rwaLISTENERDIRTYAT;
    return object;
}

// FUNCTION: 0x001F74A0
static void *ListenerGetRight(RwaObject *object, RwInt32 index, void *value)
{
    *(RwV3d *)value = ((RwaListener *)object)->right;
    return object;
}

// FUNCTION: 0x001F74C0
static void ListenerClassSetUp(RwaClass *cls)
{
    RwaClassSetID(cls, &rwaUUIDListenerClass, NULL);
    cls->size = sizeof(RwaListener) - sizeof(RwaObject);
    RwaClassSetAlignment(cls);
    cls->construct = ListenerConstruct;
    cls->destruct = ListenerDestruct;
    cls->paramsSize = 0;
}

// FUNCTION: 0x001F7700
RwaClass *_rwaListenerClassOpen(void)
{
    RwaClass     *cls;
    RwaInterface *interfaceDef;

    cls = RwaClassCreate(_rwaRootClass, rwaCLASSFLAGHASATTRIBUTES | rwaCLASSFLAGHASPINS, &listenerClass, &listenerAttributes,
                         &listenerPins, rwMEMHINTDUR_EVENT | rwaID_OBJECT);
    if (!cls) {
        return NULL;
    }
    ListenerClassSetUp(cls);
    if (!RwaClassSetAttributes(cls, listenerSetTable, 5, listenerGetTable, 6)) {
        RwaClassDestroy(cls);
        return NULL;
    }
    interfaceDef = _rwaListenerInterfaceOpen();
    if (!interfaceDef) {
        RwaClassDestroy(cls);
        return NULL;
    }
    RwaClassSetInterface(cls, interfaceDef);
    listenerClassOpen = TRUE;
    return cls;
}
