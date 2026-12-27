/*
 * RenderWare Audio, core: UUIDs and the id (UUID and name) that every object starts with.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 */
#include "renderware/audio/rwabase.h"

// GLOBAL: 0x0041C530
static RwaFreeList uuidFreeList = {0};
// GLOBAL: 0x0041C554
static RwBool uniqueIDOpen = 0;

// FUNCTION: 0x001FE270
RwInt32 RwaUUIDCompare(const RwUUID *a, const RwUUID *b)
{
    if (a == b) {
        return 0;
    }
    return memcmp(a, b, sizeof(RwUUID));
}

// FUNCTION: 0x001FE2A0
void _rwaUUIDSwapEndian(RwUUID *uuid)
{
    RwUUID  swapped;
    RwUInt8 *dst = (RwUInt8 *)&swapped;

    _rwaSwapEndian(&dst, &uuid->data1, sizeof(uuid->data1));
    _rwaSwapEndian(&dst, &uuid->data2, sizeof(uuid->data2));
    _rwaSwapEndian(&dst, &uuid->data3, sizeof(uuid->data3));
    memcpy(dst, uuid->data4, sizeof(uuid->data4));
    *uuid = swapped;
}

// FUNCTION: 0x001FE320
void _rwaChunkHeaderSwapEndian(RwaChunkHeader *header)
{
    RwaChunkHeader swapped;
    RwUInt8       *dst = (RwUInt8 *)&swapped;

    _rwaSwapEndian(&dst, &header->type, sizeof(header->type));
    _rwaSwapEndian(&dst, &header->length, sizeof(header->length));
    _rwaSwapEndian(&dst, &header->version, sizeof(header->version));
    *header = swapped;
}

// FUNCTION: 0x001FE380
RwBool _rwaUniqueIDOpen(void)
{
    if (RwaFreeListCreate(sizeof(RwUUID), 8, 8, 0, &uuidFreeList, rwMEMHINTDUR_GLOBAL | rwaID_UNIQUEID)) {
        uniqueIDOpen = TRUE;
        return TRUE;
    }
    return FALSE;
}

// FUNCTION: 0x001FE3B0
void _rwaUniqueIDClose(void)
{
    RwaFreeListDestroy(&uuidFreeList);
    uniqueIDOpen = FALSE;
}

// FUNCTION: 0x001FE3D0
void RwaUniqueIDInitialize(RwaUniqueID *id)
{
    id->flags = 0;
    id->name = NULL;
    id->uuid = NULL;
}

// FUNCTION: 0x001FE3E0
const RwUUID *_rwaUUIDCopy(const RwUUID *src, RwUUID *dst, RwBool swapEndian)
{
    *dst = *src;
    if (swapEndian) {
        _rwaUUIDSwapEndian(dst);
    }
    return src;
}

/* The game's own mistake: the test for the second string has <= 'A' where the one for the first has >= 'A', so capital letters of the
   second string are not masked (which changes nothing) and digits are (which makes '0' .. '9' of b differ from those of a). */
// FUNCTION: 0x001FE420
// NONMATCHING: 86 bytes for 83, 16 rows: the game keeps a in edx and b in esi and copies the first character al -> cl.
// Tried: one macro for both characters, one variable for both, two (rwa1).
RwInt32 _rwaStrnicmp(const RwChar *a, const RwChar *b, RwInt32 n)
{
    do {
        RwChar c, ca;

        c = *a;
        if ((c >= 'a' || c >= 'A') && (c <= 'z' || c <= 'Z')) {
            c &= 0xDF;
        }
        ca = c;
        c = *b;
        if ((c >= 'a' || c <= 'A') && (c <= 'z' || c <= 'Z')) {
            c &= 0xDF;
        }
        if (ca != c) {
            return ca - c;
        }
        a++;
        b++;
    } while (--n);
    return 0;
}

// FUNCTION: 0x001FE480
RwaUniqueID *RwaUniqueIDSetName(RwaUniqueID *id, RwChar *name)
{
    if (id->name && (id->flags & rwaUNIQUEIDOWNSNAME)) {
        RwaFree(id->name);
        id->flags &= ~rwaUNIQUEIDOWNSNAME;
    }
    id->name = name;
    id->flags &= ~rwaUNIQUEIDOWNSNAME;
    return id;
}

// FUNCTION: 0x001FE4C0
RwaUniqueID *RwaUniqueIDSetUUID(RwaUniqueID *id, const RwUUID *uuid)
{
    if (id->uuid && (id->flags & rwaUNIQUEIDOWNSUUID)) {
        RwaFreeListFree(&uuidFreeList, (void *)id->uuid);
        id->flags &= ~rwaUNIQUEIDOWNSUUID;
    }
    id->uuid = uuid;
    id->flags &= ~rwaUNIQUEIDOWNSUUID;
    return id;
}

// FUNCTION: 0x001FE500
RwaUniqueID *RwaUniqueIDDeinitialize(RwaUniqueID *id)
{
    if (id->uuid && (id->flags & rwaUNIQUEIDOWNSUUID)) {
        RwaFreeListFree(&uuidFreeList, (void *)id->uuid);
        id->flags &= ~rwaUNIQUEIDOWNSUUID;
    }
    if (id->name && (id->flags & rwaUNIQUEIDOWNSNAME)) {
        RwaFree(id->name);
        id->flags &= ~rwaUNIQUEIDOWNSNAME;
    }
    return id;
}
