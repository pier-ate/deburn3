/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/world/pipe/p2/xbox/native.c: instanced geometries and world sectors in streams.
 *
 * Written from the game's code. The functions' names are the ones the world plugin's extension callbacks know
 * (world/baworobj.c); the two static functions are named after what they do.
 */
#include "renderware/rpxbox.h"
#include "renderware/rwstream.h"

// GLOBAL: 0x0036D740
static const char rcsid[] = "@@@@(#)$Id: //RenderWare/RW36Active/rwsdk/world/pipe/p2/xbox/native.c#1 $";

/* the platform in the stream */
// GLOBAL: 0x0036D78C
static const RwInt32 nativePlatform = 5;

#define NATIVEVERSION       0x36003
#define NATIVEOLDESTVERSION 0x34000

/* the resource entry of an instanced object: the header with the instances and their indices, then the vertices */
// FUNCTION: 0x001F1250
static RwStream *_rpNativeWrite(RwStream *stream, RxXboxResEntry *repEntry, RwUInt32 flags)
{
    if (flags & rpGEOMETRYNATIVE) {
        RxXboxResEntryHeader *header = &repEntry->header;
        RwUInt32              vertexSize = header->stride * header->numVertices;
        RwUInt32              size = header->size + vertexSize + sizeof(nativePlatform);
        RxXboxInstanceData   *instance;
        D3DVertexBuffer      *vertexBuffer;
        void                 *vertices;

        if (_rwStreamWriteVersionedChunkHeader(stream, rwID_STRUCT, size, NATIVEVERSION, 0xFFFF) == NULL) {
            return NULL;
        }
        if (RwStreamWrite(stream, &nativePlatform, sizeof(nativePlatform)) == NULL) {
            return NULL;
        }

        /* the indices lie in the entry; in the stream they are found from its start */
        for (instance = header->begin; instance != header->end; instance++) {
            instance->indexBuffer = (RxVertexIndex *)((RwUInt32)instance->indexBuffer - (RwUInt32)repEntry);
        }
        if (RwStreamWrite(stream, header, header->size) == NULL) {
            return NULL;
        }
        for (instance = header->begin; instance != header->end; instance++) {
            instance->indexBuffer = (RxVertexIndex *)((RwUInt32)instance->indexBuffer + (RwUInt32)repEntry);
        }

        vertexBuffer = header->vertexBuffer;
        vertices = D3DVertexBuffer_Lock2(vertexBuffer, 0);
        if (RwStreamWrite(stream, vertices, vertexSize) == NULL) {
            return NULL;
        }
    }
    return stream;
}

/* NULL: the stream does not hold what it should. 0x3050D: rwMEMHINTDUR_EVENT and the id of the pipelines' module, as in xbpipe.c */
// FUNCTION: 0x001F1310
static RxXboxResEntry *_rpNativeRead(RwStream *stream, RwResEntry **repEntry, const RpMesh *mesh)
{
    RwInt32               size = 0;
    RwUInt32              version;
    RwInt32               platform;
    RxXboxResEntry       *entry;
    RxXboxResEntryHeader *header;
    RxXboxInstanceData   *instance;
    RwUInt16              numMeshes;
    void                 *vertices;

    if (!RwStreamFindChunk(stream, rwID_STRUCT, NULL, &version)) {
        return NULL;
    }
    if (version < NATIVEOLDESTVERSION || version > NATIVEVERSION) {
        RwError error;

        error.pluginID = rwID_WORLDPLUGIN;
        error.errorCode = _rwerror(E_RW_BADVERSION);
        RwErrorSet(&error);
        return NULL;
    }
    if (RwStreamRead(stream, &platform, sizeof(platform)) != sizeof(platform)) {
        return NULL;
    }
    if (platform != nativePlatform) {
        return NULL;
    }

    if (RwStreamRead(stream, &size, sizeof(size)) != sizeof(size)) {
        return NULL;
    }
    *repEntry = (RwResEntry *)RwMalloc(size + sizeof(RwResEntry), 0x3050D);
    (*repEntry)->link.next = NULL;
    (*repEntry)->link.prev = NULL;
    (*repEntry)->size = size;
    (*repEntry)->owner = NULL;
    (*repEntry)->ownerRef = NULL;
    (*repEntry)->destroyNotify = _rxXbResEntryDestroyNotify;

    entry = (RxXboxResEntry *)*repEntry;
    header = &entry->header;
    header->size = size;
    size -= sizeof(header->size);
    if (RwStreamRead(stream, &header->serialNumber, size) != (RwUInt32)size) {
        return NULL;
    }

    instance = (RxXboxInstanceData *)(header + 1);
    header->begin = instance;
    for (numMeshes = header->numMeshes; numMeshes != 0; numMeshes--) {
        instance->material = mesh->material;
        instance->indexBuffer = (RxVertexIndex *)((RwUInt32)instance->indexBuffer + (RwUInt32)entry);
        instance->vertexShader = 0;
        instance++;
        mesh++;
    }
    header->end = instance;

    size = header->stride * header->numVertices;
    header->vertexBuffer = RwXbVertexBufferCreate(size);
    if (header->vertexBuffer == NULL) {
        return NULL;
    }
    vertices = D3DVertexBuffer_Lock2(header->vertexBuffer, 0);
    return RwStreamRead(stream, vertices, size) == (RwUInt32)size ? entry : NULL;
}

// FUNCTION: 0x001F14A0
RwStream *_rpGeometryNativeWrite(RwStream *stream, const RpGeometry *geometry)
{
    RwUInt32 flags = geometry->flags;

    return _rpNativeWrite(stream, (RxXboxResEntry *)geometry->repEntry, flags);
}

// FUNCTION: 0x001F14C0
RpGeometry *_rpGeometryNativeRead(RwStream *stream, RpGeometry *geometry)
{
    return _rpNativeRead(stream, &geometry->repEntry, (const RpMesh *)(geometry->mesh + 1)) != NULL ? geometry : NULL;
}

/* the bytes of the chunk, its header and the platform included */
// FUNCTION: 0x001F14F0
RwInt32 _rpGeometryNativeSize(const RpGeometry *geometry)
{
    const RxXboxResEntry *entry = (const RxXboxResEntry *)geometry->repEntry;
    RwUInt32              flags = geometry->flags;
    RwInt32               size = 0;

    if ((flags & rpGEOMETRYNATIVE) && entry != NULL) {
        size = entry->header.stride * entry->header.numVertices + entry->header.size + 12 + sizeof(nativePlatform);
    }
    return size;
}

// FUNCTION: 0x001F1520
RwStream *_rpWorldSectorNativeWrite(RwStream *stream, const RpWorldSector *sector)
{
    return _rpNativeWrite(stream, (RxXboxResEntry *)sector->repEntry, RpWorldSectorGetWorld(sector)->flags);
}

// FUNCTION: 0x001F1550
RpWorldSector *_rpWorldSectorNativeRead(RwStream *stream, RpWorldSector *sector)
{
    return _rpNativeRead(stream, &sector->repEntry, (const RpMesh *)(sector->mesh + 1)) != NULL ? sector : NULL;
}

// FUNCTION: 0x001F1580
RwInt32 _rpWorldSectorNativeSize(const RpWorldSector *sector)
{
    const RpWorld        *world = RpWorldSectorGetWorld(sector);
    const RxXboxResEntry *entry = (const RxXboxResEntry *)sector->repEntry;
    RwUInt32              flags = world->flags;
    RwInt32               size = 0;

    if ((flags & rpGEOMETRYNATIVE) && entry != NULL) {
        size = entry->header.stride * entry->header.numVertices + entry->header.size + 12 + sizeof(nativePlatform);
    }
    return size;
}
