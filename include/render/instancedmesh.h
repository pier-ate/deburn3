// The drawing of one mesh of the track many times: street furniture, near trees and the props a crash knocks over
// (src/render/trackmesh.cpp, meshinstances.cpp). The object holds what DrawMeshInstances and DrawMeshInstancesLit need to cull and
// draw one mesh: the eight corners of its box, a matrix, its distances and its material. For the road and the water only SetType is used.
// There is one object, at 0x00549E50, which Setup 0x3A740 fills for each mesh. The names of the class and of its functions are ours.
#ifndef RENDER_INSTANCEDMESH_H
#define RENDER_INSTANCEDMESH_H

#include "core/vec4.h"
#include "core/matrix.h"

// The bounding box of a mesh.
struct SMeshBox
{
    CVec4 max;                          // +0x00
    CVec4 min;                          // +0x10
};

// A mesh's vertex buffer with the arguments of its draw (CInstancedMesh::vertexBuffer points to one).
struct SMeshBuffer
{
    int resource[3];                    // +0x00 the D3DVertexBuffer
    int count;                          // +0x0C number of indices
    int indices;                        // +0x10 their address
};

// CInstancedMesh::rangeMode
enum EMeshRange
{
    MESHRANGE_BOTH = 0,
    MESHRANGE_NEAR = 1,                 // only up to the near distance: the detailed mesh
    MESHRANGE_FAR  = 2                  // only beyond it: the coarse mesh
};
// The kind of a material, the first number of its type record (SetType chooses the shaders by it). The names of 6, 7, 8
// and 10 say what their pixel shaders do (render/shaderdata.inc).
enum ETrackMaterial
{
    TRACKMATERIAL_TINTED          = 1,  // tinted by the light of the place
    TRACKMATERIAL_CAMERA_TINTED   = 2,  // the same, probably by the direction it is seen from (its shader gets the camera's row 0, to the left)
    TRACKMATERIAL_SCREEN          = 3,  // with the picture of the scene as second texture, fixed to the screen
    TRACKMATERIAL_LINES           = 4,  // thin dark lines without a texture, blended in (not added); probably cables
    TRACKMATERIAL_NONE            = 5,  // nothing is set
    TRACKMATERIAL_TEXTURE_ALPHA   = 6,  // like a plain one, but its alpha comes from the texture
    TRACKMATERIAL_TINTED_FLAT     = 7,  // tinted like 1, but with the same alpha everywhere
    TRACKMATERIAL_INSTANCE_COLOUR = 8,  // the texture times the colour of the instance: its vertices have no colour
    TRACKMATERIAL_24_BYTE         = 9,  // its vertices have 24 bytes
    TRACKMATERIAL_TEXTURE_LIGHT   = 10  // the light of the place is added where the texture's alpha lets it
};
// The flags of a type record that set render states.
enum ETrackMaterialFlag
{
    TRACKMATERIALF_BLEND      = 0x001,
    TRACKMATERIALF_ALPHA_KILL = 0x002,  // no pixel where the texture's alpha is 0
    TRACKMATERIALF_ALPHA_TEST = 0x010,
    TRACKMATERIALF_TWO_SIDED  = 0x020,
    TRACKMATERIALF_SCROLLS    = 0x200,  // the texture moves
    TRACKMATERIALF_NO_Z_WRITE = 0x400
};

// The mesh to draw, with its box and its distances.
struct __declspec(align(16)) CInstancedMesh
{
    CVec4  corners[8];                  // +0x00 min, +z, +x+z, +x, then the same +y
    CMatrix matrix;                     // +0x80 spin about z (when hasMatrix)
    bool   hasMatrix;                   // +0xC0
    char   _padC1[3];
    int   *type;                        // +0xC4 *type is an ETrackMaterial
    void  *vertexBuffer;                // +0xC8
    int    rangeMode;                   // +0xCC EMeshRange
    float  nearSq;                      // +0xD0
    float  farSq;                       // +0xD4

    void SetBox(const SMeshBox &box);  // 0x38C60 (this in EAX, box in ECX)
    void SetType(int *type);            // 0x393C0 (this in EAX, type in ESI)
    void SetTypeB(int *type);           // 0x3A3C0 (this in EAX, type in ESI; sibling of SetType)
    void Setup(void *vb, int mode, const SMeshBox &box, int *type, float nearSq, float farSq,
               float turnsPerSecond, bool rotate);  // 0x3A740 (this=EDI vb=EAX mode=ECX rotate=BL, ret 0x14)
};

// 0x00038C60 (src/render/trackmesh.cpp). Must stay inline in this header, for Setup.
// The box's eight corners: the bottom face min, +z, +x+z, +x, then the top face (+y).
inline void CInstancedMesh::SetBox(const SMeshBox &box)
{
    CVec4 size = Vec4Sub(box.max, box.min);
    __m128 zero = _mm_setzero_ps();
    corners[0] = box.min;
    CVec4 dx(zero);
    CVec4 dz(zero);
    CVec4 dy(zero);
    dx.x = size.x;
    dy.y = size.y;
    dz.z = size.z;
    corners[1] = Vec4Add(box.min, dz);
    corners[3] = Vec4Add(box.min, dx);
    corners[2] = Vec4Add(corners[1], dx);
    corners[4] = Vec4Add(corners[0], dy);
    corners[5] = Vec4Add(corners[1], dy);
    corners[6] = Vec4Add(corners[2], dy);
    corners[7] = Vec4Add(corners[3], dy);
}

// The render states for the track (trackmesh.cpp): Render_Begin before it is drawn, ResetTrackPassStates after it, and those of
// the two passes of the water, the mirrored sky (SetMirroredSkyPassStates) and the waves.
void ResetTrackPassStates();     // 0x39140
void SetMirroredSkyPassStates();       // 0x39D60
void SetWaterPassStates();      // 0x39F60
void Render_Begin();             // 0x38D10

#endif
