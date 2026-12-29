/*
 * RenderWare Audio, core: the types of attribute values.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 */
// RWMATCH-FLAGS: /O2 /G6
#include "renderware/audio/rwaobject.h"
#include "renderware/audio/rwauuid.h"

/* a free list for the values of one size */
typedef struct ValueFreeList {
    RwaFreeList *freeList;
    RwUInt32     size;
} ValueFreeList;

/* a row of the table of types that the library starts with */
typedef struct TypeDesc {
    RwChar       *name;                 /* +0x00 */
    RwUInt32      kind;                 /* +0x04 */
    RwUInt32      size;                 /* +0x08 */
    const void   *values;               /* +0x0C, the smallest and the largest value */
    const RwUUID *uuid;                 /* +0x10 */
    const RwUUID *base;                 /* +0x14 */
    RwaTypeInfo  *type;                 /* +0x18, where it goes */
    void         *storage;              /* +0x1C, where its two values go */
} TypeDesc;                             /* 0x20 */

#define NUMVALUESIZES 5
#define NUMTYPES      15

// GLOBAL: 0x0036DFA0
const RwUUID rwaUUIDTypeUInt8 = {0x6D23AD3F, 0x339E, 0x495E, {0x91, 0x8D, 0x33, 0x13, 0xA8, 0x2D, 0xE3, 0xF7}};
// GLOBAL: 0x0036DFB0
const RwUUID rwaUUIDTypeInt8 = {0xFA38E91C, 0x41CD, 0x496A, {0xB3, 0xCB, 0xCF, 0x27, 0xF1, 0x37, 0x6C, 0xE7}};
// GLOBAL: 0x0036DFC0
const RwUUID rwaUUIDTypeUInt16 = {0x66ACDEEE, 0xD01E, 0x41CA, {0x8B, 0x68, 0x39, 0x98, 0xAB, 0x6C, 0x0E, 0x5C}};
// GLOBAL: 0x0036DFD0
const RwUUID rwaUUIDTypeInt16 = {0x1FA3D753, 0xD63C, 0x4CD9, {0xA5, 0x54, 0x06, 0xFE, 0x6C, 0x9A, 0xE9, 0x72}};
// GLOBAL: 0x0036DFE0
const RwUUID rwaUUIDTypeUInt32 = {0x2BB5DC2F, 0xBC08, 0x4CAF, {0xB9, 0xE6, 0x4D, 0x62, 0xEE, 0x2F, 0xB3, 0xBE}};
// GLOBAL: 0x0036DFF0
const RwUUID rwaUUIDTypeInt32 = {0xB587511A, 0x9B95, 0x46BF, {0xAD, 0x19, 0x5F, 0xFA, 0x22, 0x80, 0x6E, 0x05}};
// GLOBAL: 0x0036E000
const RwUUID rwaUUIDTypeUInt64 = {0x519BECE7, 0x4982, 0x42D5, {0x96, 0x87, 0xE4, 0x8C, 0xC4, 0x5C, 0x51, 0x5F}};
// GLOBAL: 0x0036E010
const RwUUID rwaUUIDTypeInt64 = {0xA4BE9E52, 0x0CE2, 0x4C01, {0x83, 0x94, 0xFC, 0xB4, 0x97, 0x7A, 0x6E, 0x5D}};
// GLOBAL: 0x0036E020
const RwUUID rwaUUIDTypeReal = {0x5195A8A5, 0x91DD, 0x4DB3, {0xBA, 0x75, 0x97, 0xA8, 0xFC, 0xEC, 0x73, 0x79}};
// GLOBAL: 0x0036E030
const RwUUID rwaUUIDTypeV2d = {0x8427D6BE, 0xF551, 0x4F5C, {0x9B, 0xCC, 0x2C, 0x3F, 0x99, 0x9F, 0xC2, 0x87}};
// GLOBAL: 0x0036E040
const RwUUID rwaUUIDTypeV3d = {0x808B62EF, 0xE2B6, 0x496A, {0xBD, 0x7A, 0xA3, 0x83, 0x33, 0xF2, 0xF3, 0x06}};
// GLOBAL: 0x0036E050
const RwUUID rwaUUIDTypeBool = {0x0DD9C91A, 0x1A92, 0x45C9, {0xA6, 0xA6, 0x26, 0x94, 0xDE, 0xC7, 0xB3, 0x72}};
// GLOBAL: 0x0036E060
const RwUUID rwaUUIDTypePointer = {0x2B2E61B9, 0xF455, 0x4D35, {0x96, 0xD2, 0x49, 0xF9, 0x5B, 0xB4, 0x55, 0xE9}};
// GLOBAL: 0x0036E070
const RwUUID rwaUUIDTypeMatrix = {0x0BE256AB, 0xBCBD, 0x4720, {0x88, 0x66, 0x7C, 0x70, 0x30, 0x29, 0x48, 0xF4}};
// GLOBAL: 0x0036E080
const RwUUID rwaUUIDTypeWave = {0xDF239C5A, 0x86D6, 0x4248, {0xAA, 0x7A, 0xCB, 0x95, 0xBC, 0x1F, 0xCA, 0x43}};
/* the next two are read by nobody in the game; the first is the wave's UUID once more */
// GLOBAL: 0x0036E090
const RwUUID rwaUUIDType36E090 = {0xDF239C5A, 0x86D6, 0x4248, {0xAA, 0x7A, 0xCB, 0x95, 0xBC, 0x1F, 0xCA, 0x43}};
// GLOBAL: 0x0036E0A0
const RwUUID rwaUUIDType36E0A0 = {0x7BF22C5A, 0xBF59, 0x456C, {0x9E, 0x15, 0x0A, 0xBD, 0xB7, 0xE3, 0x49, 0xE1}};

// GLOBAL: 0x0041C1C0
static RwaFreeList valueFreeList4 = {0};
// GLOBAL: 0x0041C1E4
static RwaFreeList valueFreeList16 = {0};
// GLOBAL: 0x0041C208
static RwUInt32 v3dStorage[2] = {0};
// GLOBAL: 0x0041C210
static RwaFreeList valueFreeList1 = {0};
// GLOBAL: 0x0041C234
static RwUInt32 v2dStorage[2] = {0};
// GLOBAL: 0x0041C23C
static RwUInt32 matrixStorage[2] = {0};
// GLOBAL: 0x0041C248
static RwaTypeInfo types[NUMTYPES] = {0};
// GLOBAL: 0x0041C4A0
static RwUInt32 pointerStorage[2] = {0};
// GLOBAL: 0x0041C4A8
static RwUInt32 boolStorage[2] = {0};
// GLOBAL: 0x0041C4B0
static RwBool typesClosing = 0;
// GLOBAL: 0x0041C4B4
static RwUInt32 waveStorage[2] = {0};
// GLOBAL: 0x0041C4BC
static RwaFreeList typeFreeList = {0};
// GLOBAL: 0x0041C4E0
static RwaFreeList valueFreeList8 = {0};
// GLOBAL: 0x0041C504
static RwaFreeList valueFreeList2 = {0};
// GLOBAL: 0x0041C528
static RwBool typesOpen = 0;

/* The ranges of the types. A row of typeDescs names a range (values) and the place its type copies it to (storage). For the numbers both are
   the same address, so the copy changes nothing; the bool's range is copied to boolStorage. */
// GLOBAL: 0x003C1DD0
static RwUInt32 realRange[2] = {0x00800000, 0x7F7FFFFF};        /* FLT_MIN, FLT_MAX: not the smallest number */
// GLOBAL: 0x003C1DD8
static RwBool boolRange[2] = {FALSE, TRUE};
// GLOBAL: 0x003C1DE0
static RwInt8 int8Range[2] = {-128, 127};
// GLOBAL: 0x003C1DE4
static RwUInt8 uint8Range[2] = {0, 0xFF};
// GLOBAL: 0x003C1DE8
static RwInt16 int16Range[2] = {-32768, 32767};
// GLOBAL: 0x003C1DEC
static RwUInt16 uint16Range[2] = {0, 0xFFFF};
// GLOBAL: 0x003C1DF0
static RwInt32 int32Range[2] = {(RwInt32)0x80000000, 0x7FFFFFFF};
// GLOBAL: 0x003C1DF8
static RwUInt32 uint32Range[2] = {0, 0xFFFFFFFF};
// GLOBAL: 0x003C1E00
static RwUInt32 int64Range[2][2] = { {0, 0x80000000}, {0xFFFFFFFF, 0x7FFFFFFF}};
// GLOBAL: 0x003C1E10
static RwUInt32 uint64Range[2][2] = { {0, 0}, {0xFFFFFFFF, 0xFFFFFFFF}};

// GLOBAL: 0x003C1E20
static ValueFreeList valueFreeLists[NUMVALUESIZES] = {
    {&valueFreeList1, 1}, {&valueFreeList2, 2}, {&valueFreeList4, 4}, {&valueFreeList8, 8}, {&valueFreeList16, 16},
};

// GLOBAL: 0x003C1E48
static TypeDesc typeDescs[NUMTYPES] = {
    {NULL, rwaTYPEKINDREAL, 4, realRange, &rwaUUIDTypeReal, NULL, &types[0], realRange},
    {NULL, rwaTYPEKINDINT8, 1, int8Range, &rwaUUIDTypeInt8, NULL, &types[1], int8Range},
    {NULL, rwaTYPEKINDUINT8, 1, uint8Range, &rwaUUIDTypeUInt8, NULL, &types[2], uint8Range},
    {NULL, rwaTYPEKINDINT16, 2, int16Range, &rwaUUIDTypeInt16, NULL, &types[3], int16Range},
    {NULL, rwaTYPEKINDUINT16, 2, uint16Range, &rwaUUIDTypeUInt16, NULL, &types[4], uint16Range},
    {NULL, rwaTYPEKINDINT32, 4, int32Range, &rwaUUIDTypeInt32, NULL, &types[5], int32Range},
    {NULL, rwaTYPEKINDUINT32, 4, uint32Range, &rwaUUIDTypeUInt32, NULL, &types[6], uint32Range},
    {NULL, rwaTYPEKINDINT64, 8, int64Range, &rwaUUIDTypeInt64, NULL, &types[7], int64Range},
    {NULL, rwaTYPEKINDUINT64, 8, uint64Range, &rwaUUIDTypeUInt64, NULL, &types[8], uint64Range},
    {NULL, rwaTYPEKINDSTRUCT, sizeof(RwV2d), NULL, &rwaUUIDTypeV2d, &rwaUUIDTypeUInt8, &types[9], v2dStorage},
    {NULL, rwaTYPEKINDSTRUCT, sizeof(RwV3d), NULL, &rwaUUIDTypeV3d, &rwaUUIDTypeUInt8, &types[10], v3dStorage},
    {NULL, rwaTYPEKINDDERIVED, 0, boolRange, &rwaUUIDTypeBool, &rwaUUIDTypeInt32, &types[11], boolStorage},
    {NULL, rwaTYPEKINDPOINTER, 0, NULL, &rwaUUIDTypePointer, NULL, &types[12], pointerStorage},
    {NULL, rwaTYPEKINDSTRUCT, sizeof(RwMatrix), NULL, &rwaUUIDTypeMatrix, &rwaUUIDTypePointer, &types[13], matrixStorage},
    {NULL, rwaTYPEKINDSTRUCT, 0x5C, NULL, &rwaUUIDTypeWave, &rwaUUIDTypePointer, &types[14], waveStorage},
};

// GLOBAL: 0x00764110
RwaTypeList _rwaTypeList;

// FUNCTION: 0x001FD9A0
void *_rwaTypeValueAlloc(RwUInt32 kind)
{
    RwUInt32 size = _rwaTypeValueGetSize(kind);
    RwUInt32 i;

    for (i = 0; i < NUMVALUESIZES; i++) {
        if (valueFreeLists[i].size == size) {
            return RwaFreeListAlloc(valueFreeLists[i].freeList, rwMEMHINTDUR_EVENT | rwaID_TYPE);
        }
    }
    return NULL;
}

// FUNCTION: 0x001FD9E0
void _rwaTypeValueFree(void *value, RwUInt32 kind)
{
    RwUInt32 size = _rwaTypeValueGetSize(kind);
    RwUInt32 i;

    for (i = 0; i < NUMVALUESIZES; i++) {
        if (valueFreeLists[i].size == size) {
            RwaFreeListFree(valueFreeLists[i].freeList, value);
            return;
        }
    }
}

// FUNCTION: 0x001FDA20
static void TypeFreeValues(RwaTypeInfo *type)
{
    if (!(type->flags & rwaTYPEINFOFLAGSTATICVALUES)) {
        if (type->minValue) {
            _rwaTypeValueFree(type->minValue, type->kind);
        }
        if (type->maxValue) {
            _rwaTypeValueFree(type->maxValue, type->kind);
        }
    }
}

/* With withDerived FALSE and a type based on this one the loop does not end. */
// FUNCTION: 0x001FDA50
void _rwaTypeDestroy(RwaTypeInfo *type, RwBool withDerived)
{
    RwaTypeInfo *derived;

    while ((derived = _rwaTypeListFindBase(&_rwaTypeList, type)) != NULL) {
        if (withDerived == TRUE) {
            _rwaTypeDestroy(derived, withDerived);
        }
    }
    if (!(type->flags & rwaTYPEINFOFLAGSTATIC)) {
        RwaFreeListFree(&typeFreeList, type);
    }
    _rwaTypeListRemove(&_rwaTypeList, type);
    RwaUniqueIDDeinitialize(&type->id);
    TypeFreeValues(type);
}

// FUNCTION: 0x001FDAF0
void _rwaTypeClose(void)
{
    RwaTypeInfo *type;
    RwUInt32     i;

    typesClosing = TRUE;
    while ((type = _rwaTypeListGet(&_rwaTypeList, 0)) != NULL) {
        _rwaTypeDestroy(type, TRUE);
    }
    _rwaTypeListInitialize(&_rwaTypeList);
    RwaFreeListDestroy(&typeFreeList);
    for (i = NUMVALUESIZES; i > 0; i--) {
        RwaFreeListDestroy(valueFreeLists[i - 1].freeList);
    }
    typesOpen = FALSE;
}

// FUNCTION: 0x001FDB80
RwaTypeRef *RwaTypeResolve(RwaTypeRef *ref)
{
    if (ref->isUUID == TRUE) {
        RwaTypeInfo *type = _rwaTypeListFindUUID(&_rwaTypeList, (const RwUUID *)ref->type);

        if (!type) {
            return NULL;
        }
        ref->type = type;
        ref->isUUID = FALSE;
    }
    return ref;
}

/* minValue, maxValue: copied, either may be NULL; storage: the caller's place for both copies, or NULL */
// FUNCTION: 0x001FDBB0
RwaTypeInfo *_rwaTypeCreate(RwUInt32 kind, const void *minValue, const void *maxValue, RwaTypeInfo *type, void *storage)
{
    RwUInt32 size = _rwaTypeValueGetSize(kind);

    if (!type) {
        type = (RwaTypeInfo *)RwaFreeListAlloc(&typeFreeList, rwMEMHINTDUR_EVENT | rwaID_TYPE);
        type->flags = 0;
    } else {
        type->flags = rwaTYPEINFOFLAGSTATIC;
    }
    type->minValue = NULL;
    type->maxValue = NULL;
    if (storage) {
        type->flags |= rwaTYPEINFOFLAGSTATICVALUES;
        if (minValue) {
            type->minValue = storage;
            if (maxValue) {
                type->maxValue = (RwUInt8 *)storage + _rwaTypeValueGetSize(kind);
            }
        } else if (maxValue) {
            type->maxValue = storage;
        }
    } else {
        if (minValue) {
            type->minValue = _rwaTypeValueAlloc(kind);
            if (!type->minValue) {
                TypeFreeValues(type);
            }
        }
        if (maxValue) {
            type->maxValue = _rwaTypeValueAlloc(kind);
            if (!type->maxValue) {
                if (!(type->flags & rwaTYPEINFOFLAGSTATIC)) {
                    RwaFreeListFree(&typeFreeList, type);
                }
                TypeFreeValues(type);
            }
        }
    }
    if (minValue) {
        memcpy(type->minValue, minValue, size);
    }
    if (maxValue) {
        memcpy(type->maxValue, maxValue, size);
    }
    RwaUniqueIDInitialize(&type->id);
    type->kind = kind;
    type->base = NULL;
    _rwaTypeListAdd(&_rwaTypeList, type);
    return type;
}

// FUNCTION: 0x001FDCF0
RwaTypeInfo *_rwaTypeCreatePointer(const RwaTypeInfo *base, RwaTypeInfo *inPlace, void *storage)
{
    RwaTypeInfo *type;

    if (base) {
        type = _rwaTypeCreate(rwaTYPEKINDPOINTER, base->minValue, base->maxValue, inPlace, storage);
        if (!type) {
            return NULL;
        }
        type->base = base;
        return type;
    }
    return _rwaTypeCreate(rwaTYPEKINDPOINTER, NULL, NULL, inPlace, storage);
}

/* A value that is not given is to come from the base or the base's base. The loops do not do that: they look at the same type each time
   and use inPlace as their variable. With both values given, as in the only call, nothing of it runs. */
// FUNCTION: 0x001FDDA0
RwaTypeInfo *_rwaTypeCreateDerived(const void *minValue, const void *maxValue, const RwaTypeInfo *base, RwaTypeInfo *inPlace,
                                   void *storage)
{
    RwUInt32     kind = base->kind;
    RwaTypeInfo *type;

    while (!minValue && inPlace) {
        minValue = base->minValue;
        inPlace = (RwaTypeInfo *)base->base;
    }
    while (!maxValue && inPlace) {
        maxValue = base->maxValue;
        inPlace = (RwaTypeInfo *)base->base;
    }
    type = _rwaTypeCreate(kind, minValue, maxValue, inPlace, storage);
    if (!type) {
        return NULL;
    }
    type->base = base;
    type->kind |= rwaTYPEKINDDERIVED;
    return type;
}

static RwaTypeInfo *TypeCreateStruct(RwUInt32 size, RwaTypeInfo *inPlace, void *storage, const RwaTypeInfo *base)
{
    RwUInt32     minValue = 0;
    RwUInt32     kind = rwaTYPEKINDSTRUCT;
    RwUInt32     maxValue = size;
    RwaTypeInfo *type;

    type = _rwaTypeCreate(kind, &minValue, &maxValue, inPlace, storage);
    if (!type) {
        return NULL;
    }
    if (base) {
        kind = base->kind | rwaTYPEKINDDERIVED;
        type->base = base;
    }
    type->kind |= kind;
    return type;
}

// FUNCTION: 0x001FDE10
TypeDesc *_rwaTypeRegister(TypeDesc *descs, RwUInt32 num)
{
    RwUInt32 i;

    for (i = 0; i < num; i++) {
        TypeDesc    *desc = &descs[i];
        RwaTypeInfo *type;

        if (desc->kind == rwaTYPEKINDSTRUCT) {
            type = TypeCreateStruct(desc->size, desc->type, desc->storage, _rwaTypeListFindUUID(&_rwaTypeList, desc->base));
        } else if (desc->kind == rwaTYPEKINDDERIVED) {
            RwaTypeInfo *base = _rwaTypeListFindUUID(&_rwaTypeList, desc->base);
            RwUInt32     size = _rwaTypeValueGetSize(base->kind);

            type = _rwaTypeCreateDerived(desc->values, (const RwUInt8 *)desc->values + size, base, desc->type, desc->storage);
        } else if (desc->kind == rwaTYPEKINDPOINTER) {
            type = _rwaTypeCreatePointer(desc->base ? _rwaTypeListFindUUID(&_rwaTypeList, desc->base) : NULL, desc->type,
                                         desc->storage);
        } else {
            type = _rwaTypeCreate(desc->kind, desc->values, (const RwUInt8 *)desc->values + desc->size, desc->type, desc->storage);
        }
        if (!type) {
            goto failed;
        }
        RwaUniqueIDSetUUID(&type->id, desc->uuid);
        RwaUniqueIDSetName(&type->id, desc->name);
    }
    return descs;

failed:
    for (; i > 0; i--) {
        _rwaTypeDestroy(_rwaTypeListFindUUID(&_rwaTypeList, descs[i - 1].uuid), TRUE);
    }
    return NULL;
}

// FUNCTION: 0x001FDFA0
RwBool _rwaTypeOpen(void)
{
    RwUInt32 i;

    _rwaTypeListInitialize(&_rwaTypeList);
    for (i = 0; i < NUMVALUESIZES; i++) {
        /* a list that could not be made does not end the function: it would begin again with the second */
        if (!RwaFreeListCreate(valueFreeLists[i].size, 8, 8, 0, valueFreeLists[i].freeList, rwMEMHINTDUR_GLOBAL | rwaID_TYPE)) {
            for (; i > 0; i--) {
                RwaFreeListDestroy(valueFreeLists[i - 1].freeList);
            }
        }
    }
    typesClosing = FALSE;
    typesOpen = TRUE;
    if (RwaFreeListCreate(sizeof(RwaTypeInfo), 16, 8, 0, &typeFreeList, rwMEMHINTDUR_GLOBAL | rwaID_TYPE)) {
        if (_rwaTypeRegister(typeDescs, NUMTYPES)) {
            return TRUE;
        }
        RwaFreeListDestroy(&typeFreeList);
    }
    for (; i > 0; i--) {
        RwaFreeListDestroy(valueFreeLists[i - 1].freeList);
    }
    typesOpen = FALSE;
    return FALSE;
}
