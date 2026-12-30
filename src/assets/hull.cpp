// Builds the collision hull of a box.
#include "core/consts/barrier.h"

const float krMetresPerSecToMph = 2.2369363f;                           // the four have no reader in this file

#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"
#include "core/consts/objectaxes.h"     // the file has a third set of axes, 0x00413090
#include "assets/hull.h"

// The file's own constants, in the game's order.
const float krHullValueA     = 50.0f;                                   // the meaning is not known
const float krHullValueB     = 0.01f;                                   // the meaning is not known
const float krVideoFrameTime = 0.033366702f;                            // 1.001 / 30, one frame of a 29.97 Hz picture

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants415(float r) { return r * krMetresPerSecToMph + r * krHullValueA + r * krHullValueB + r * krVideoFrameTime; }

// FUNCTION: 0x00156510
// Eight corners, two triangles per face with their planes, 18 edges (the box's twelve and a diagonal per face).
void CHull::MakeBox(const CHullVec &mn, const CHullVec &mx)
{
    flags = 0;
    verts[0].Set(mn.x, mx.y, mx.z);
    verts[1].Set(mx.x, mx.y, mx.z);
    verts[2].Set(mx.x, mx.y, mn.z);
    verts[3].Set(mn.x, mx.y, mn.z);
    verts[7].Set(mn.x, mn.y, mx.z);
    verts[6].Set(mx.x, mn.y, mx.z);
    verts[5].Set(mx.x, mn.y, mn.z);
    verts[4].Set(mn.x, mn.y, mn.z);
    numVerts = 8;

    planes[0].Set(g_axisNegY);
    planes[1].Set(g_axisPosY);
    planes[2].Set(g_axisNegZ);
    planes[3].Set(g_axisPosX);
    planes[4].Set(g_axisPosZ);
    planes[5].Set(g_axisNegX);
    planes[6].Set(g_axisNegZ);
    planes[7].Set(g_axisPosX);
    planes[8].Set(g_axisPosZ);
    planes[9].Set(g_axisNegX);
    planes[10].Set(g_axisPosY);
    planes[11].Set(g_axisNegY);
    planes[0].w = 0.0f - mn.y;
    planes[1].w = mx.y;
    planes[2].w = 0.0f - mn.z;
    planes[3].w = mx.x;
    planes[4].w = mx.z;
    planes[5].w = 0.0f - mn.x;
    planes[6].w = 0.0f - mn.z;
    planes[7].w = mx.x;
    planes[8].w = mx.z;
    planes[9].w = 0.0f - mn.x;
    planes[10].w = mx.y;
    planes[11].w = 0.0f - mn.y;

    numTris = 12;
    tris[0].Set(4, 5, 6);
    tris[1].Set(0, 1, 2);
    tris[2].Set(3, 2, 5);
    tris[3].Set(2, 1, 6);
    tris[4].Set(1, 0, 7);
    tris[5].Set(0, 3, 4);
    tris[6].Set(3, 5, 4);
    tris[7].Set(2, 6, 5);
    tris[8].Set(1, 7, 6);
    tris[9].Set(0, 4, 7);
    tris[10].Set(0, 2, 3);
    tris[11].Set(4, 6, 7);

    edges[0].Set(0, 1);
    edges[1].Set(1, 2);
    edges[2].Set(2, 3);
    edges[3].Set(3, 0);
    edges[4].Set(0, 2);
    edges[5].Set(4, 5);
    edges[6].Set(5, 6);
    edges[7].Set(6, 7);
    edges[8].Set(7, 4);
    edges[9].Set(4, 6);
    edges[10].Set(0, 7);
    edges[11].Set(1, 6);
    edges[12].Set(2, 5);
    edges[13].Set(3, 4);
    edges[14].Set(0, 4);
    edges[15].Set(3, 5);
    edges[16].Set(2, 6);
    edges[17].Set(1, 7);
    numEdges = 18;
}

// ==== data this file owns ====
CHullVec g_axisNegZ(0.0f, 0.0f, -1.0f, 0.0f);            // 0x004130c0
CHullVec g_axisPosX(1.0f, 0.0f, 0.0f, 0.0f);             // 0x004130d0
CHullVec g_axisNegX(-1.0f, 0.0f, 0.0f, 0.0f);            // 0x004130e0
CHullVec g_axisPosZ(0.0f, 0.0f, 1.0f, 0.0f);             // 0x004130f0
CHullVec g_axisPosY(0.0f, 1.0f, 0.0f, 0.0f);             // 0x00413100
CHullVec g_axisNegY(0.0f, -1.0f, 0.0f, 0.0f);            // 0x00413110
// ==== end of data ====
