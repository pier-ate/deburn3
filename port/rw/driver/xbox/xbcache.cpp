// PC port: RenderWare driver/xbox/xbcache.c -- the deferred D3D render-state and texture-stage-state caches the
// game writes through RwXbSetRenderState / RwXbSetStageState (include/rw/rwcore.h inlines), and their defaults.
#include "xbdriver.h"

#include <xtl.h>

// The caches (g_rwXbRenderState 0x0075D4A0 .. g_rwXbStageTexture 0x0075DB70) are declared by the game in
// include/rw/rwcore.h with their Xbox addresses: absolute symbols, shared with the game's other names for them
// (g_rsCount, g_rsValueTab[0x42], g_rsQueuedTab[0x42], g_2dBoundTexture, g_rwBoundTexture, g_rwXbStageTexture1, g_blurSlot*).
extern void *s_stageTextureRw[4];         // RW 0x0041AA34 the RwRaster bound per stage

// Sets a state in both the cache and D3D (start-up: the cache must agree with the device).
static void SetRS(RwUInt32 state, RwUInt32 value)
{
    g_rwXbRenderState[state] = value;
    D3DDevice_SetRenderStateNotInline((D3DRENDERSTATETYPE)state, value);
}
static void SetTSS(RwUInt32 stage, RwUInt32 type, RwUInt32 value)
{
    g_rwXbStageState[type][stage] = value;
    D3DDevice_SetTextureStageStateNotInline(stage, (D3DTEXTURESTAGESTATETYPE)type, value);
}

static const RwUInt32 kOne = 0x3F800000;   // 1.0f as a state value

// RenderWare's render-state defaults, in the order the driver sets them.
static const RwUInt32 kRenderStateDefaults[][2] = {
    {0x39, 0x203},  {0x3A, 0x204},  {0x3B, 0},      {0x3C, 0},      {0x3D, 0},      {0x3E, 0x302},
    {0x3F, 0x303},  {0x40, 1},      {0x41, 1},      {0x42, 0x1D01}, {0x43, 0x01010101}, {0x44, 0x1E00},
    {0x45, 0x1E00}, {0x46, 0x207},  {0x47, 0},      {0x48, 0xFFFFFFFF}, {0x49, 0xFFFFFFFF}, {0x4A, 0x8006},
    {0x4B, 0},      {0x4C, 4},      {0x4D, 0},      {0x4E, 0},      {0x4F, 0},      {0x50, 0},
    {0x51, 0},      {0x5C, 0},      {0x5D, 3},      {0x5E, 0},      {0x5F, kOne},   {0x60, kOne},
    {0x61, 0},      {0x62, 0},      {0x63, 0},      {0x64, 0},      {0x65, 0},      {0x66, 0},
    {0x67, 0},      {0x68, 0},      {0x69, 1},      {0x6A, 2},      {0x6B, 1},      {0x6C, 2},
    {0x6D, 0},      {0x6E, 0},      {0x6F, 0},      {0x70, 0},      {0x71, 0},      {0x72, 0},
    {0x73, 0},      {0x74, kOne},   {0x75, 0},      {0x76, 0},      {0x77, 0},      {0x78, kOne},
    {0x79, kOne},   {0x7A, kOne},   {0x7B, kOne},   {0x7C, 0},      {0x7D, kOne},   {0x89, 0},
    {0x8A, 0xFFFFFFFF}, {0x8B, 0x1B02}, {0x8C, 0x1B02}, {0x8D, 0},  {0x8E, 0},      {0x8F, 1},
    {0x90, 0},      {0x91, 0x1E00}, {0x92, 0x901},  {0x93, 0x900},  {0x94, 0},      {0x95, 0},
    {0x96, 0},      {0x97, 0},      {0x98, 1},      {0x99, 0xFFFFFFFF}, {0x9C, 0x200}, {0x9D, kOne},
    {0x9F, 1},      {0xA0, 0},      {0xA1, 1},      {0xA2, 1},      {0xA3, 0},      {0xA4, 0},
    {0xA5, 0},
};

// Texture-stage defaults (type, stage 0 value, stages 1-3 value; type 0x1C is the stage's own coordinate set).
static const RwUInt32 kStageDefaults[][3] = {
    {0x0C, 2, 1}, {0x0D, 1, 1}, {0x0E, 0, 0}, {0x0F, 1, 1}, {0x10, 2, 1}, {0x11, 1, 1}, {0x12, 0, 0},
    {0x13, 1, 1}, {0x14, 1, 1}, {0x15, 0, 0}, {0x00, 1, 1}, {0x01, 1, 1}, {0x02, 1, 1}, {0x03, 2, 2},
    {0x04, 2, 2}, {0x05, 0, 0}, {0x06, 0, 0}, {0x07, 0, 0}, {0x08, 1, 1}, {0x09, 0, 0}, {0x0A, 0, 0},
    {0x0B, 0, 0}, {0x16, 0, 0}, {0x17, 0, 0}, {0x19, 0, 0}, {0x18, 0, 0}, {0x1A, 0, 0}, {0x1B, 0, 0},
    {0x1C, 0, 0}, {0x1D, 0xFF000000, 0xFF000000}, {0x1E, 0, 0},
};

// RW 0x001D7180: reset both caches to RenderWare's defaults and push them to D3D.
void _rwXbCacheOpen()
{
    memset(g_rwXbRenderStateDirty, 0, sizeof(RwUInt32) * 0xA6);
    memcpy(g_rwXbRenderState, D3D__RenderState, sizeof(RwUInt32) * 0xA6);
    g_rwXbRenderStateNumDirty = 0;
    for (const auto &rs : kRenderStateDefaults)
        SetRS(rs[0], rs[1]);

    // multisampling: D3DRS_MULTISAMPLEMODE-type states 0x7E / 0x9A / 0x9B follow the back buffer's type
    RwUInt32 a = 1, b = 0;
    switch (_RwXbDevice.mode.multiSampleType) {
    case 0x1021: a = 2; b = 1; break;
    case 0x1121: a = 4; b = 1; break;
    case 0x1022: a = 2; b = 2; break;
    case 0x1222: case 0x1233: a = 5; b = 2; break;
    case 0x2012: case 0x2021: case 0x2022: a = 2; break;
    case 0x2222: case 0x2233: a = 5; break;
    default: break;
    }
    SetRS(0x7E, a);
    SetRS(0x9A, b);
    SetRS(0x9B, b);

    for (int stage = 0; stage < 4; stage++) {
        g_rwXbStageStateNumDirty[stage] = 0;
        for (int type = 0; type < 32; type++) {
            g_rwXbStageState[type][stage] = D3D__TextureState[stage][type];
            g_rwXbStageStateDirty[type][stage] = 0;
        }
    }
    for (RwUInt32 stage = 0; stage < 4; stage++)
        for (const auto &d : kStageDefaults)
            SetTSS(stage, d[0], d[0] == 0x1C ? stage : stage == 0 ? d[1] : d[2]);
    for (RwUInt32 stage = 0; stage < 4; stage++) {
        D3DDevice_SetTexture(stage, 0);
        g_rwXbStageTexture[stage] = 0;
        s_stageTextureRw[stage] = 0;
    }
}

// RW 0x001D7040 (the game's RwXbFlushRenderStates): send the dirty render states and texture-stage states that
// differ from D3D's own copies, then the stage textures that changed since the last flush.
extern "C" void RwXbFlushRenderStates()
{
    for (RwInt32 i = 0; i < g_rwXbRenderStateNumDirty; i++) {
        RwUInt32 state = g_rwXbRenderStateList[i];
        if (g_rwXbRenderState[state] != D3D__RenderState[state])
            D3DDevice_SetRenderStateNotInline((D3DRENDERSTATETYPE)state, g_rwXbRenderState[state]);
        g_rwXbRenderStateDirty[state] = 0;
    }
    g_rwXbRenderStateNumDirty = 0;
    for (RwUInt32 stage = 0; stage < 4; stage++) {
        for (RwInt32 i = 0; i < g_rwXbStageStateNumDirty[stage]; i++) {
            RwUInt32 type = g_rwXbStageStateList[i][stage];
            if (g_rwXbStageState[type][stage] != D3D__TextureState[stage][type])
                D3DDevice_SetTextureStageStateNotInline(stage, (D3DTEXTURESTAGESTATETYPE)type,
                                                        g_rwXbStageState[type][stage]);
            g_rwXbStageStateDirty[type][stage] = 0;
        }
        g_rwXbStageStateNumDirty[stage] = 0;
    }
    for (RwUInt32 stage = 0; stage < 4; stage++) {
        void *t = g_rwXbStageTexture[stage];
        if (s_stageTextureRw[stage] != t) {
            s_stageTextureRw[stage] = t;
            D3DDevice_SetTexture(stage, (D3DBaseTexture *)t);
        }
    }
}

// The draw entry points: flush the caches, then draw. Game names: LightDraw (0x001D7D10, indexed),
// RwXbDrawPrim (0x001D7D30), RwXbDrawWithState (0x001D7D50, vertices from memory).
// RW 0x001D7D10
extern "C" void LightDraw(int primType, int vertexCount, int indices)
{
    RwXbFlushRenderStates();
    D3DDevice_DrawIndexedVertices((D3DPRIMITIVETYPE)primType, (UINT)vertexCount, (const WORD *)(size_t)indices);
}
// RW 0x001D7D30
extern "C" void RwXbDrawPrim(int primType, int startVertex, int vertexCount)
{
    RwXbFlushRenderStates();
    D3DDevice_DrawVertices((D3DPRIMITIVETYPE)primType, (UINT)startVertex, (UINT)vertexCount);
}
// RW 0x001D7D50
extern "C" void RwXbDrawWithState(int primType, int vertexCount, int data, int stride)
{
    RwXbFlushRenderStates();
    D3DDevice_DrawVerticesUP((D3DPRIMITIVETYPE)primType, (UINT)vertexCount, (const void *)(size_t)data, (UINT)stride);
}
