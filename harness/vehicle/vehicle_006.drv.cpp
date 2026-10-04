// Harness driver for src/vehicle/vehicle_006.cpp.
#include "vehicle/entitytable.h"
#include "vehicle/debugdisplay.h"
#include "assets/skeldebug.h"
#include "common/conv.h"
#include "debugdraw_standins.h"

// g_debugDisplay5A7F9C: defined in src/vehicle/vehicle_006.cpp (tools/datadefs.py)
struct CContact { CEntitySlot *a, *b; char pad08[0x30 - 8]; };
CContact g_contacts[64];
float g_debugPlaneY;
void DrawEntityBoxes();
int g_numEntities, g_numContacts, g_numSlotsC, g_maxEntities, g_maxContacts, g_maxSlotsC, g_maxMaskA, g_maxMaskB;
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

extern "C" __declspec(dllexport) void HarnessEntry(char *base, CCarObject *car, CDebugDisplay *dbg)
{
    // 0x13EB3: lea eax,[esi+0x710]; call 0x116080
    ResetDebugDisplay((CDebugDisplay *)(base + 0x710));
    UpdateDebugMaxima();
    DrawEntityBoxes();
    // 0x13FC2: push esi; call 0x116270 (esi = app + 0x710)
    ((CDebugDisplay *)(base + 0x710))->DrawSkeletons();
    // 0x1061BA: movsx eax, byte [ecx+0x19BC]; push 0x64B310; call 0x115FC0
    ((CEntityTable *)0x64B310)->ResetRacerSlot(*(signed char *)((char *)car + 0x19BC));
}
