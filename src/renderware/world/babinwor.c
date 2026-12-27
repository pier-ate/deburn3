/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/world/babinwor.c: worlds in streams. The game links only the module and the rights
 * chunks of worlds and sectors; it never reads or writes a world itself.
 */
#include "renderware/rpworld.h"
#include "renderware/rprights.h"

// GLOBAL: 0x0036D60C
static const char rcsid[] = "@@(#)$Id: //RenderWare/RW36Active/rwsdk/world/babinwor.c#2 $";

// GLOBAL: 0x0041B30C
static RwUInt32 lastSeenSectRightsPluginId = 0;
// GLOBAL: 0x0041B310
static RwUInt32 lastSeenWorldRightsPluginId = 0;
// GLOBAL: 0x0041B314
static RwUInt32 lastSeenSectExtraData = 0;
// GLOBAL: 0x0041B318
static RwUInt32 lastSeenWorldExtraData = 0;
// GLOBAL: 0x0041B31C
static RwModuleInfo binaryWorldModule = {0, 0};

// FUNCTION: 0x001F0970
RwStream *_rpReadWorldRights(RwStream *stream, RwInt32 binaryLength, void *object, RwInt32 offset, RwInt32 size)
{
    RpRightsRead(stream, binaryLength, lastSeenWorldRightsPluginId, lastSeenWorldExtraData);
}

// FUNCTION: 0x001F09B0
RwStream *_rpWriteWorldRights(RwStream *stream, RwInt32 binaryLength, const void *object, RwInt32 offset, RwInt32 size)
{
    const RpWorld *world = (const RpWorld *)object;

    RpRightsWrite(stream, world->pipeline);
}

// FUNCTION: 0x001F09F0
RwStream *_rpReadSectRights(RwStream *stream, RwInt32 binaryLength, void *object, RwInt32 offset, RwInt32 size)
{
    RpRightsRead(stream, binaryLength, lastSeenSectRightsPluginId, lastSeenSectExtraData);
}

// FUNCTION: 0x001F0A30
RwStream *_rpWriteSectRights(RwStream *stream, RwInt32 binaryLength, const void *object, RwInt32 offset, RwInt32 size)
{
    const RpWorldSector *sector = (const RpWorldSector *)object;

    RpRightsWrite(stream, sector->pipeline);
}

// FUNCTION: 0x001F0A70
RwInt32 _rpSizeSectRights(const void *object, RwInt32 offset, RwInt32 size)
{
    const RxPipeline *pipe = ((const RpWorldSector *)object)->pipeline;

    RpRightsSize(pipe);
}

// FUNCTION: 0x001F0A90
void *_rpBinaryWorldClose(void *instance, RwInt32 offset, RwInt32 size)
{
    binaryWorldModule.numInstances--;
    return instance;
}

// FUNCTION: 0x001F0AA0
void *_rpBinaryWorldOpen(void *instance, RwInt32 offset, RwInt32 size)
{
    binaryWorldModule.numInstances++;
    return instance;
}
