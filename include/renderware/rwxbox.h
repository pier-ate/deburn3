/*
 * RenderWare Graphics 3.6 (RW36Active) for Xbox: what the driver (driver/xbox/xb*.c) shares with the platform's pipelines.
 *
 * Written from the game's code. The names of the public RenderWare interface are not known
 * for this part, so all names here are descriptions (those of the caches are the ones include/rw/rwcore.h uses for the game's code).
 */
#ifndef RENDERWARE_RWXBOX_H
#define RENDERWARE_RWXBOX_H

#include <xtl.h>

#include "rwcore.h"

/* ---- the state caches (driver/xbox/xbcache.c) --------------------------------------------------------------------- */

/*
 * The driver keeps the wanted value of every state. A state is either set at once, when its value differs, or put on a list that
 * RwXbFlushRenderStates works off before the next drawing call. (RwXbSetRenderStateNow in xbcache.c sets without comparing.)
 */
/* GLOBAL: 0x0075D4A0 */
extern DWORD g_rwXbRenderState[D3DRS_MAX];
/* GLOBAL: 0x0075DB80 */
extern RwBool g_rwXbRenderStateDirty[D3DRS_MAX];
/* GLOBAL: 0x0075DE20 */
extern RwUInt32 g_rwXbRenderStateList[D3DRS_MAX];
/* GLOBAL: 0x0075DB60 */
extern RwUInt32 g_rwXbRenderStateNumDirty;

/* GLOBAL: 0x0075D740 */
extern DWORD g_rwXbStageState[D3DTSS_MAX][D3DTSS_MAXSTAGES];
/* GLOBAL: 0x0075D960 */
extern RwBool g_rwXbStageStateDirty[D3DTSS_MAX][D3DTSS_MAXSTAGES];
/* GLOBAL: 0x0075D2A0 */
extern RwUInt32 g_rwXbStageStateList[D3DTSS_MAX][D3DTSS_MAXSTAGES];
/* GLOBAL: 0x0075D940 */
extern RwUInt32 g_rwXbStageStateNumDirty[D3DTSS_MAXSTAGES];

/* at once */
#define RwXbSetRenderStateMacro(state, value)                                                       \
    do {                                                                                            \
        if (g_rwXbRenderState[state] != (DWORD)(value)) {                                           \
            g_rwXbRenderState[state] = (DWORD)(value);                                              \
            D3DDevice_SetRenderState((state), (DWORD)(value));                                      \
        }                                                                                           \
    } while (0)

/* a plain block: with do .. while (0) around it _rxXbDefaultRender (0x1F5190) loads its constants elsewhere */
#define RwXbSetStageStateMacro(stage, type, value)                                                  \
    {                                                                                               \
        if (g_rwXbStageState[type][stage] != (DWORD)(value)) {                                      \
            g_rwXbStageState[type][stage] = (DWORD)(value);                                         \
            D3DDevice_SetTextureStageState((stage), (type), (DWORD)(value));                        \
        }                                                                                           \
    }

/* with the next flush */
#define RwXbQueueRenderStateMacro(state, value)                                                     \
    do {                                                                                            \
        if (!g_rwXbRenderStateDirty[state]) {                                                       \
            g_rwXbRenderStateDirty[state] = TRUE;                                                   \
            g_rwXbRenderStateList[g_rwXbRenderStateNumDirty] = (state);                             \
            g_rwXbRenderStateNumDirty++;                                                            \
        }                                                                                           \
        g_rwXbRenderState[state] = (DWORD)(value);                                                  \
    } while (0)

#define RwXbQueueStageStateMacro(stage, type, value)                                                \
    do {                                                                                            \
        if (!g_rwXbStageStateDirty[type][stage]) {                                                  \
            g_rwXbStageStateDirty[type][stage] = TRUE;                                              \
            g_rwXbStageStateList[g_rwXbStageStateNumDirty[stage]][stage] = (type);                  \
            g_rwXbStageStateNumDirty[stage]++;                                                      \
        }                                                                                           \
        g_rwXbStageState[type][stage] = (DWORD)(value);                                             \
    } while (0)

// EXTERN: 0x001D7040
void RwXbFlushRenderStates(void);

/* ---- shaders and textures (driver/xbox/xbrendst.c) ---------------------------------------------------------------- */

// EXTERN: 0x001DABA0
void RwXbSetVertexShader(DWORD handle);
// EXTERN: 0x001DABC0
DWORD RwXbGetVertexShader(void);
// EXTERN: 0x001DABD0
void RwXbSetPixelShader(DWORD handle);
/* the texture of a stage with its filter and address modes; NULL: none */
// EXTERN: 0x001D9D40
void RwXbSetTexture(RwTexture *texture, RwUInt32 stage);

/* ---- video memory (driver/xbox/xbmemory.c) ------------------------------------------------------------------------ */

/* vertex buffers of the driver's own heap */
// EXTERN: 0x001E4460
D3DVertexBuffer *RwXbVertexBufferCreate(RwUInt32 size);
// EXTERN: 0x001E3E60
void RwXbVertexBufferDestroy(D3DVertexBuffer *vertexBuffer);
/* a pointer to new memory for a buffer whose old memory the device still reads */
// EXTERN: 0x001E46D0
BYTE *RwXbVertexBufferLockDiscard(D3DVertexBuffer *vertexBuffer, RwUInt32 size);

#endif
