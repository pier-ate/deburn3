// PC port partial override of src/render/trackmesh.cpp (docs/research/pc-port.md "Port build"; "Graphics settings":
// Scenery detail).
//
// CInstancedMesh::Setup 0x3A740 takes the range test of the instanced scenery's draws: RenderStreamDecals 0x1ADD60 sets
// up each scenery type (g_streamIndex + 0x38 records, 0x70 bytes) with its near mesh (mode 1 when the type has a far
// model, else 0) and then its far model (mode 2), passing the record's +0x64 (the switch distance) and +0x68 (the draw
// distance) squared. DrawInstanceBlock 0x3A840 then draws an instance of a mode-1 mesh only within the switch
// distance, of a mode-2 mesh only beyond it, and nothing beyond the draw distance. The member cannot be redefined
// after the class (include/render/instancedmesh.h), so the original is renamed here and port/render/postfx.cpp defines
// the real member, which moves the switch distance out (2x, or to the draw distance) before calling it.
#define Setup(vb, mode, box, type, nearSq, farSq, turns, rotate) Setup_Xbox(vb, mode, box, type, nearSq, farSq, turns, rotate)
#include PORT_ORIGINAL_TU
#undef Setup

void PortInstancedMeshSetupXbox(CInstancedMesh *lv, void *vb, int mode, const SMeshBox &box, int *type, float nearSq,
                              float farSq, float turnsPerSecond, bool rotate)
{
    lv->Setup_Xbox(vb, mode, box, type, nearSq, farSq, turnsPerSecond, rotate);
}
