// CHull: a convex collision hull (vertices, face planes, triangles, edges). It only points at its parts, which belong to somebody else:
// the file of a car's model, a car that has its own copy, or a loose part or a prop, for which MakeBox makes a box
// (vehicle/rigidbody.cpp, vehicle/propphysics.cpp).
#ifndef ASSETS_HULL_H
#define ASSETS_HULL_H

struct CMatrix;

struct CHullVec                      // 16 bytes; w is the plane distance for planes
{
    float x, y, z, w;

    CHullVec() {}
    CHullVec(float ax, float ay, float az, float aw) : x(ax), y(ay), z(az), w(aw) {}    // must stay a constructor: start-up code fills the axes below
    CHullVec &Set(float ax, float ay, float az) { x = ax; y = ay; z = az; return *this; }
    CHullVec &Set(const CHullVec &v) { x = v.x; y = v.y; z = v.z; return *this; }
};

// A face: three indices into the vertices.
struct CHullTri
{
    unsigned char a, b, c;
    CHullTri &Set(unsigned char aa, unsigned char ab, unsigned char ac) { a = aa; b = ab; c = ac; return *this; }
};

// An edge: two indices into the vertices.
struct CHullEdge
{
    unsigned char a, b;
    CHullEdge &Set(unsigned char aa, unsigned char ab) { a = aa; b = ab; return *this; }
};

// The hull; it only points at its parts.
struct CHull
{
    CHullTri      *tris;                // +0x00
    CHullVec      *planes;              // +0x04 one per triangle
    CHullVec      *verts;               // +0x08
    CHullEdge     *edges;               // +0x0C
    void          *weights;                 // +0x10 the bones that move each vertex, only in the hull of a car that deforms (CSkinData::weights, assets/skin.h)
    int            flags;                 // +0x14 bit 1: weights is there (CSkinData::flags)
    unsigned char  numVerts;            // +0x18
    unsigned char  numTris;             // +0x19
    unsigned char  numEdges;            // +0x1A

    void MakeBox(const CHullVec &mn, const CHullVec &mx);   // 0x00156510 (this=EAX, mn=EDX, mx=ECX)
    void DrawDebug(const CMatrix *model, bool labels);      // 0x00156D50 (this=ESI, model=EAX, ret 4): the edges
};

// Unit axis directions (0x004130C0, 16 bytes apart).
extern CHullVec g_axisNegZ;             // 0x004130C0
extern CHullVec g_axisPosX;             // 0x004130D0
extern CHullVec g_axisNegX;             // 0x004130E0
extern CHullVec g_axisPosZ;             // 0x004130F0
extern CHullVec g_axisPosY;             // 0x00413100
extern CHullVec g_axisNegY;             // 0x00413110

#endif
