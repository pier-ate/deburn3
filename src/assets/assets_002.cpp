// Box hull builder (config/tu_split.csv tu 419, 0x156510-0x156AB0).
#include "assets/hull.h"

// FUNCTION: 0x00156510
// Eight corners, two triangles per face with their planes, twelve edges.
void CHull::MakeBox(const CHullVec &mn, const CHullVec &mx)
{
    f14 = 0;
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
