// Harness driver for src/vehicle/vehicle_006.cpp.
#include "vehicle/entitytable.h"
#include "vehicle/debugdisplay.h"
#include "assets/skeldebug.h"
#include "common/conv.h"
#include "debugdraw_standins.h"
#include "game/racers.h"
#include "vehicle/vehiclesim.h"
#include "world/worldstream.h"
#include "physics/physicsdebug.h"
#include "render/graphicsmgr.h"
#include "core/random.h"
#include "common/pin.h"
#include "fx/fxtypes.h"

// g_debugDisplay5A7F9C: defined in src/vehicle/vehicle_006.cpp (tools/datadefs.py)
SFxContactRec g_fxContactTable[64];     // 0x00731FC0; g_fxContacts (0x731FC4) is its +4 view (fx/fxtypes.h, esc564)
int g_fxContactCount;                   // 0x00734FA0
float g_debugPlaneY;
void DrawEntityBoxes();
int g_numEntities, g_hudCarCount, g_maxEntities, g_maxContacts, g_maxSlotsC, g_maxMaskA, g_maxMaskB;
unsigned __int64 g_maskA, g_maskB;
CEntitySlot g_entitySlots[64];
void UpdateDebugMaxima();

// 0x156D50: this=ESI, model=EAX, labels on the stack (ret 4).
void CSkeleton::DrawDebug(const CMatrix *model, bool labels)
{
    CONV_STACK(labels);
    g_ddSink = (int)model;
    g_ddFp();
    g_ddSink = numBones;
    g_ddFp();
    g_ddSink = numLinks;
}

// 0x156F20: five stack arguments, callee-pop.
struct CDebugMesh { int x; };
void __stdcall DrawMeshNormals(CDebugMesh *mesh, const CMatrix *model, const CVec4 *normals,
                               const CVec4 *verts, bool labels)
{
    CONV_STACK(mesh); CONV_STACK(model); CONV_STACK(normals); CONV_STACK(verts); CONV_STACK(labels);
    g_ddSink = (int)mesh + (int)model + (int)normals + (int)verts + labels;
    g_ddFp();
}

// ---- DrawStreamDebug (0x116CB0) stand-ins ----
CRaceState g_raceState;
CWorldStream g_worldStreams[8];
CGraphicsManager g_graphicsManager;
CRandom g_random478A38;
int g_debugVertCount, g_debugVertCountB;
char g_debugVerts[0x400];
float g_debugColour[4];                 // 0x5A7F90
float g_breakerRandScale = 1.0f;        // 0x54F46C
// esc336: escaped again (esc305 had removed them as DIRECT-RW; 0x116520 went 88 -> 123 without them).
void *volatile g_streamDbgEscape[] = { &g_raceState, g_worldStreams, &g_graphicsManager, &g_random478A38,
                                       &g_debugVertCountB, g_debugVerts, g_debugColour };
// h16v: g_debugVertCount is not escaped: with its address stored here 0x116A10 loaded the count before the 0.0254
// constant (6); without it 0 as in the whole-program link, nothing else in the TU changes.
static volatile int g_wsSink;
static void (*volatile g_wsFp)();
int __stdcall WorldSectionAt(CWorldStream *stream, const CVec4 *pos)       // 0x1AD4A0 (ret 8)
{
    CONV_STACK(stream); CONV_STACK(pos);
    g_wsSink = (int)stream + (int)pos;
    g_wsFp();
    return g_wsSink;
}
void __stdcall WalkMesh(int mesh, void *pos, void *fn, void *ctx)           // 0x1AFF70 (ret 0x10)
{
    CONV_STACK(mesh); CONV_STACK(pos); CONV_STACK(fn); CONV_STACK(ctx);
    g_wsSink = mesh + (int)pos + (int)fn + (int)ctx;
    g_wsFp();
}
static void __fastcall ConstSink(int a, const void *b) { g_wsSink = a + (int)b; }
PIN_FUNC(ConstSink);
extern "C" void __fastcall D3DDevice_SetVertexShaderConstant4(int reg, const void *data)   // 0x34F8F0 (reg=ECX, data=EDX)
{
    ConstSink(reg, data);
    g_wsFp();
}
extern "C" void RwXbDrawWithState(int mode, int b, int a, int size)         // 0x1D7D50 (cdecl, outside LTCG)
{
    g_wsSink = mode + b + a + size;
    g_wsFp();
}
PIN_FUNC(RwXbDrawWithState);
void BeginDebugDraw()            { g_wsSink = 11; g_wsFp(); }
void BindShadowTexture(void *t)  { g_wsSink = (int)t; g_wsFp(); }
void ResetAlphaBlend()           { g_wsSink = 12; g_wsFp(); }
void DrawStreamDebug(CDebugDisplay *d);

// ResetRacerSlot has two game call sites (0x1061BA in 0x106150, 0x11FEA8 in 0x11FE90), both
// push 0x64B310 with the slot index in EAX; one driver site lets LTCG specialise it (esc156).
__declspec(noinline) void ResetSlotSiteA(CCarObject *car)
{
    // 0x1061BA: movsx eax, byte [ecx+0x19BC]; push 0x64B310; call 0x115FC0
    ((CEntityTable *)0x64B310)->ResetRacerSlot(*(signed char *)((char *)car + 0x19BC));
}
__declspec(noinline) void ResetSlotSiteB(char *owner)
{
    // 0x11FEA8: mov eax,[edi+0x13F4]; movsx eax, byte [eax+0x19BC]; push 0x64B310; call 0x115FC0
    CCarObject *car = *(CCarObject **)(owner + 0x13F4);
    ((CEntityTable *)0x64B310)->ResetRacerSlot(*(signed char *)((char *)car + 0x19BC));
}

extern "C" __declspec(dllexport) void HarnessEntry(char *base, CCarObject *car, CDebugDisplay *dbg)
{
    // 0x13EB3: lea eax,[esi+0x710]; call 0x116080
    ResetDebugDisplay((CDebugDisplay *)(base + 0x710));
    UpdateDebugMaxima();
    DrawEntityBoxes();
    DrawStreamDebug((CDebugDisplay *)(base + 0x710));   // 0x13FDC: mov eax,esi
    // 0x13FC2: push esi; call 0x116270 (esi = app + 0x710)
    ((CDebugDisplay *)(base + 0x710))->DrawSkeletons();
    ResetSlotSiteA(car);
    ResetSlotSiteB(base);
}
