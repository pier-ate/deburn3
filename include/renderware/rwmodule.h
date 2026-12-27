/*
 * RenderWare Graphics 3.6 (RW36Active) for Xbox: what the engine calls to open and close the core's modules (src/badevice.c).
 * A module is registered as a plugin of the engine; its open function gets the offset of its globals in the engine block.
 */
#ifndef RENDERWARE_RWMODULE_H
#define RENDERWARE_RWMODULE_H

#include "rwcore.h"

void *_rwErrorOpen(void *instance, RwInt32 offset, RwInt32 size);
void *_rwErrorClose(void *instance, RwInt32 offset, RwInt32 size);
void *_rwVectorOpen(void *instance, RwInt32 offset, RwInt32 size);
void *_rwVectorClose(void *instance, RwInt32 offset, RwInt32 size);
void *_rwColorOpen(void *instance, RwInt32 offset, RwInt32 size);
void *_rwColorClose(void *instance, RwInt32 offset, RwInt32 size);
void *_rwMatrixOpen(void *instance, RwInt32 offset, RwInt32 size);
void *_rwMatrixClose(void *instance, RwInt32 offset, RwInt32 size);
void *_rwFrameOpen(void *instance, RwInt32 offset, RwInt32 size);
void *_rwFrameClose(void *instance, RwInt32 offset, RwInt32 size);
void *_rwStreamModuleOpen(void *instance, RwInt32 offset, RwInt32 size);
void *_rwStreamModuleClose(void *instance, RwInt32 offset, RwInt32 size);
void *_rwCameraOpen(void *instance, RwInt32 offset, RwInt32 size);
void *_rwCameraClose(void *instance, RwInt32 offset, RwInt32 size);
void *_rwImageOpen(void *instance, RwInt32 offset, RwInt32 size);
void *_rwImageClose(void *instance, RwInt32 offset, RwInt32 size);
void *_rwRasterOpen(void *instance, RwInt32 offset, RwInt32 size);
void *_rwRasterClose(void *instance, RwInt32 offset, RwInt32 size);
void *_rwTextureOpen(void *instance, RwInt32 offset, RwInt32 size);
void *_rwTextureClose(void *instance, RwInt32 offset, RwInt32 size);
void *_rwRenderPipelineOpen(void *instance, RwInt32 offset, RwInt32 size);
void *_rwRenderPipelineClose(void *instance, RwInt32 offset, RwInt32 size);
void *_rwChunkGroupOpen(void *instance, RwInt32 offset, RwInt32 size);
void *_rwChunkGroupClose(void *instance, RwInt32 offset, RwInt32 size);
void *_rwIm3DOpen(void *instance, RwInt32 offset, RwInt32 size);
void *_rwIm3DClose(void *instance, RwInt32 offset, RwInt32 size);
void *_rwResourcesOpen(void *instance, RwInt32 offset, RwInt32 size);
void *_rwResourcesClose(void *instance, RwInt32 offset, RwInt32 size);

/*
 * Functions that do nothing here; the linker folded them with equal functions elsewhere, so their files are not known.
 * _rwPipeAttach returns TRUE.
 */
// EXTERN: 0x00020CD0
void _rwStringClose(void);
// EXTERN: 0x00020CD0
void _rwFileSystemClose(void);
// EXTERN: 0x001E8760
RwBool _rwPipeAttach(void);

/* driver/xbox/xbdevice.c: the plugins of the driver */
// EXTERN: 0x001DD760
RwBool _rwDeviceRegisterPlugin(void);

#endif
