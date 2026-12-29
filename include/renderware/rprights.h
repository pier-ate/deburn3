/*
 * RenderWare Graphics 3.6 (RW36Active) for Xbox: the "rights" chunk of worlds, sectors and materials in streams. It names the plugin
 * whose pipeline draws the object, and that plugin's extra data; the plugin's rights callback runs once the object is read.
 *
 * Each of the three files has the same functions; the macros are ours, the originals' are unknown.
 */
#ifndef RENDERWARE_RPRIGHTS_H
#define RENDERWARE_RPRIGHTS_H

#include "rwstream.h"

#define rpRIGHTSSIZE ((RwInt32)(sizeof(RwUInt32) * 2))

/* older streams have the plugin's id only. What the two variables get is read by nothing in the game: the functions that read whole
   objects from a stream are not linked into it */
#define RpRightsRead(stream, binaryLength, lastPluginId, lastExtraData)                             \
    if (!RwStreamReadInt32((stream), (RwInt32 *)&(lastPluginId), sizeof(RwUInt32))) {               \
        return NULL;                                                                                \
    }                                                                                               \
    if ((binaryLength) == rpRIGHTSSIZE &&                                                           \
        !RwStreamReadInt32((stream), (RwInt32 *)&(lastExtraData), sizeof(RwUInt32))) {              \
        return NULL;                                                                                \
    }                                                                                               \
    return (stream)

#define RpRightsWrite(stream, pipe)                                                                 \
    if (!RwStreamWriteInt32((stream), (const RwInt32 *)&(pipe)->pluginId, sizeof(RwUInt32))) {      \
        return NULL;                                                                                \
    }                                                                                               \
    if (!RwStreamWriteInt32((stream), (const RwInt32 *)&(pipe)->pluginData, sizeof(RwUInt32))) {    \
        return NULL;                                                                                \
    }                                                                                               \
    return (stream)

#define RpRightsSize(pipe)                                                                          \
    if ((pipe) != NULL && (pipe)->pluginId != 0) {                                                  \
        return rpRIGHTSSIZE;                                                                        \
    }                                                                                               \
    return 0

#endif
