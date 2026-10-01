// Minimal RenderWare 3.x core declarations (the game links an internal RW 3.6 build; there is no
// SDK, so only what decompiled code calls is declared, with RW's real names where the evidence
// supports them). RenderWare is C with cdecl entry points (code at 0x1D7030-0x20F9AE).
#ifndef RW_RWCORE_MIN_H
#define RW_RWCORE_MIN_H

typedef float          RwReal;
typedef int            RwInt32;
typedef unsigned int   RwUInt32;
typedef unsigned char  RwUInt8;

typedef struct RwV3d { RwReal x, y, z; } RwV3d;

extern "C" {

// 0x001DBB70: sqrt(x*x + y*y + z*z) of one 12-byte vector, returned on x87. Name from the RW API
// (rwcore.h: `RwReal RwV3dLength(const RwV3d *in)`); the body is the SSE sqrtss version.
RwReal RwV3dLength(const RwV3d *in);

// 0x001DABA0 / 0x001DABD0: RenderWare Xbox driver's cached shader setters. Each compares with the
// current handle (0x0041AAB8 / 0x0041AABC) and only then calls D3DDevice_SetVertexShader /
// D3DDevice_SetPixelShader. 0x001DABC0 returns the current vertex shader. RW names unknown.
void RwXbSetVertexShader(RwUInt32 handle);
void RwXbSetPixelShader(RwUInt32 handle);

// 0x001D7040: applies the dirty render states (list 0x0075DE20) that differ from D3D's own copy
// (0x0035FB58) through D3DDevice_SetRenderState. RW name unknown.
void RwXbFlushRenderStates();

}

// ---------------------------------------------------------------------------------------------
// RenderWare Xbox driver: deferred D3D state caches. Setting a state stores the value and, the
// first time the state changes before a flush, appends it to a dirty list; the driver applies the
// list before drawing. Game code sets them through header inlines/macros, so they appear inlined
// everywhere (e.g. 0x43020). The RW names of these globals and setters are not known; the names
// here are descriptive. Addresses:
//   render states:        value 0x0075D4A0, dirty flag 0x0075DB80, list 0x0075DE20, count 0x0075DB60
//   texture stage states: value 0x0075D740 [type][stage], dirty 0x0075D960 [type][stage],
//                         list 0x0075D2A0 [n][stage], count 0x0075D940 [stage]
//   0x0075DB70 [4]: per-stage texture (cleared without a D3D call by 0x43280)
extern "C" {
extern RwUInt32 g_rwXbRenderState[168];
extern RwUInt32 g_rwXbRenderStateDirty[168];
extern RwUInt32 g_rwXbRenderStateList[168];
extern RwInt32  g_rwXbRenderStateNumDirty;
extern RwUInt32 g_rwXbStageState[34][4];
extern RwUInt32 g_rwXbStageStateDirty[32][4];
extern RwUInt32 g_rwXbStageStateList[106][4];
extern RwInt32  g_rwXbStageStateNumDirty[4];
extern void    *g_rwXbStageTexture[4];
}

inline void RwXbSetRenderState(RwUInt32 state, RwUInt32 value)
{
    if (!g_rwXbRenderStateDirty[state]) {
        g_rwXbRenderStateDirty[state] = 1;
        g_rwXbRenderStateList[g_rwXbRenderStateNumDirty] = state;
        g_rwXbRenderStateNumDirty++;
    }
    g_rwXbRenderState[state] = value;
}

inline void RwXbSetStageState(RwUInt32 stage, RwUInt32 type, RwUInt32 value)
{
    if (!g_rwXbStageStateDirty[type][stage]) {
        g_rwXbStageStateDirty[type][stage] = 1;
        g_rwXbStageStateList[g_rwXbStageStateNumDirty[stage]++][stage] = type;
    }
    g_rwXbStageState[type][stage] = value;
}

#endif
