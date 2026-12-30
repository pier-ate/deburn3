// Stand-in for CInstancedMesh::Setup (0x3A740) for src/world/entitymgr.cpp (batch p466_dbg):
// this=EDI, vb=EAX, mode=ECX, rotate=BL, box/type/nearDist/farDist/spin on the stack (ret 0x14).
#include <xtl.h>
#include "render/instancedmesh.h"
#include "core/conv.h"

static void (*volatile g_setupFp)();
static volatile int g_setupSink;
static volatile bool g_setupFlag;

void CInstancedMesh::Setup(void *vb, int mode, const SMeshBox &box, int *type, float nearDist, float farDist,
                         float spin, bool rotate)
{
    CONV_STACK(box);
    CONV_STACK(type);
    CONV_STACK(nearDist);
    CONV_STACK(farDist);
    CONV_STACK(spin);
    vertexBuffer = vb;
    rangeMode = mode;
    nearSq = nearDist;
    farSq = farDist;
    hasMatrix = rotate;
    int local = (int)type[1];
    g_setupFp();
    this->type = type;
    g_setupFlag = rotate;
    g_setupSink = local;
    g_setupSink = local + 1;
    g_setupSink = local + 2;
    g_setupSink = local + 3;
    g_setupFp();
    nearSq = spin;
    g_setupFlag = rotate;
    g_setupSink = local + 4;
    g_setupSink = local + 5;
    g_setupSink = local + 6;
    g_setupSink = local + 7;
    g_setupFp();
    corners[0] = box.min;
    g_setupFlag = rotate;
    g_setupSink = local + 8;
    g_setupSink = local + 9;
    g_setupSink = local + 10;
}
