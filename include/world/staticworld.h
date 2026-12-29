// The part of the track that is always in memory ("<track>static.dat"): mesh groups
// and materials loaded as one block. Every pointer in the block is stored as an offset from some
// base and fixed up once after loading.
#ifndef WORLD_STATICWORLD_H
#define WORLD_STATICWORLD_H

#include "cg1/packedtexture.h"         // CPackedTexture::Fixup (CWorldObject::Relocate)

// A reference to resource data. The offset is relative to the reference itself; unless the type
// bits (0x70000) say 2, only the low 28 bits are an address (the top bits are flags).
struct CDataRef                         // 8 bytes
{
    unsigned flags;                     // +0x0
    unsigned data;                      // +0x4

    void Relocate()
    {
        unsigned p = data + (unsigned)this;
        if ((flags & 0x70000) != 0x20000)
            p &= 0x0FFFFFFF;
        data = p;
    }
};

// One mesh of a CSceneryKind (0x14 bytes): a vertex buffer with the arguments of its draw. The same record as SMeshBuffer
// (render/instancedmesh.h), where `extra` is the address of the indices; "slot" below is a place in CSceneryKind::meshes.
struct CSceneryMesh
{
    CDataRef ref;                       // +0x00
    int      pad08[2];
    char    *extra;                     // +0x10 relative to the slot

    void Relocate()
    {
        ref.Relocate();
        extra += (int)this;
    }
};

enum
{
    MATERIAL_SLOT1 = 1,                 // slot 1 present
    MATERIAL_SLOT2 = 2,                 // slot 2 present
    MATERIAL_SPINS = 4,                 // turns about z (`spin`)
};

// A kind of scenery that is drawn many times (world/entitymgr.cpp): its box and up to three meshes. The
// materials of the meshes are CStaticInstance records.
struct CSceneryKind                        // 0x70 bytes
{
    float         box[8];               // +0x00 a SMeshBox: max, min
    CSceneryMesh      meshes[3];             // +0x20 near mesh, +0x34 far mesh, +0x48 mesh in reflections
    short         meshMaterial[3];      // +0x5C the material of each mesh (index into CStaticWorld::instances)
    union
    {
        unsigned char  flags;           // +0x62 MATERIAL_*
        signed char    flagsSigned;
        unsigned short flagsWord;
    };
    float         nearDistance;         // +0x64 the near mesh is drawn up to here
    float         farDistance;          // +0x68 nothing is drawn beyond
    float         spin;                 // +0x6C turns about z per second (MATERIAL_SPINS)

    void Relocate()
    {
        meshes[0].Relocate();
        if (flags & MATERIAL_SLOT1)
            meshes[1].Relocate();
        if (flags & MATERIAL_SLOT2)
            meshes[2].Relocate();
    }
};

// One piece of a mesh.
struct CMeshPart                        // 0x90 bytes
{
    float corners[8][4];                // +0x00 the corners of its box (the frustum test)
    int   primitive;                    // +0x80 the three arguments of the draw (LightDraw)
    int   count;                        // +0x84
    char *data;                         // +0x88 the indices; relative to the part
    char  next;                         // +0x8C next part of the same material in the block (-1 ends the chain)
    char  pad8D[3];
};

// The pieces that share a piece of resource data.
struct CMeshBatch                       // 0x14 bytes
{
    CDataRef   ref;                     // +0x00
    int        pad08;
    CMeshPart *parts;                   // +0x0C relative to the batch
    short      numParts;                // +0x10
    short      pad12;

    void Relocate();                    // 0x0019B440 (this=ECX)
};

// One mesh group (0x60 bytes): a piece of the track that is drawn or left out as a whole.
struct CMeshGroup
{
    char       pad00[0x40];
    CMeshBatch batch;                   // +0x40
    char      *data;                    // +0x54 relative to the owning list (0 = none)
    char       pad58[0x60 - 0x58];
};

struct CStaticWorld;
// The renderer for static meshes (0x7397B0): the same object as CB3StaticTrack (world/statictrack.h), which loads what is drawn here.
struct CMeshRenderer
{
    int           pad00;
    CStaticWorld *world;                // +0x04 the track in memory (0x7397B4, also g_streamIndex)

    void RenderGroup(CMeshGroup *group);    // 0x001AD050 (this on the stack, group=EBX, ret 4)
    // 0x0019B1B0 (this on the stack, list=EDI, ret 4). Must stay a member of CMeshRenderer, not
    // of the list, for the call at 0x1AE27C.
    void RenderList(struct CMeshGroupList *list);
    // 0x001AD120 (this, height, refl on the stack, list=EDI, ret 0xC): the stream's water groups. `height` is that of the water.
    void RenderWater(float height, struct CMeshGroupList *list, struct CMeshGroupList *refl);
};

// A counted array of mesh groups (8 bytes).
struct CMeshGroupList
{
    short       count;                  // +0x00
    short       pad02;
    CMeshGroup *groups;                 // +0x04 relative to the list

    void Relocate();                    // 0x0019B4A0 (this=ESI)
};

enum
{
    STATIC_MATERIAL_ASCENDING = 0x10,   // its instances are drawn from the first block to the last, not in reverse
    STATIC_MATERIAL_SCROLLS = 0x200,    // the texture moves (water)
};

// A material of the track: the shader type and its textures (CInstancedMesh::SetType takes one).
// CTexAnim (world/texanim.h) is the same record for a material whose texture changes.
struct CStaticInstance                  // 0x28 bytes
{
    int    type;                        // +0x00
    char   pad04[0xC - 0x4];
    char **refs;                        // +0x0C the textures; relative to the instance, entries too
    char   pad10;
    char   numRefs;                     // +0x11
    char   pad12[0x1C - 0x12];
    float  scroll;                      // +0x1C texture scroll
    char   pad20[0x24 - 0x20];
    unsigned short flags;               // +0x24 STATIC_MATERIAL_*
    char   pad26[0x28 - 0x26];
};

// A packed texture block (cg1/packedtexture.h): Relocate is CPackedTexture::Fixup (0x001C8E20,
// this=ECX, src/cg1/render2d/packedtexture.cpp).
struct CWorldObject
{
    void Relocate() { ((CPackedTexture *)this)->Fixup(); }
};

// DrawTrackMeshLists: which of the garage's mesh lists to draw (CStaticWorld::firstListMode1 and ..2 divide them).
enum EGarageLists
{
    GARAGELISTS_BEFORE_CAR = 0,
    GARAGELISTS_AFTER_CAR  = 1,
    GARAGELISTS_LAST       = 2          // after those
};

// The static world block (header of the loaded file). SStreamIndex (world/worldstream.h) is a second view of it, for the streamer; its
// m_propKinds is kindOfProp here, not propKinds. CTexAnimSet (world/texanim.h) is a second view of its head, for the moving textures:
// movingInstances is its `active`, a list of shorts with the numbers of the instances whose texture moves, numMovingInstances its
// `numActive`.
// What data5C is is not known.
struct CStaticWorld
{
    char             pad00[8];
    CStaticInstance *instances;         // +0x08
    short            numInstances;      // +0x0C
    short            numMovingInstances;    // +0x0E
    char            *movingInstances;   // +0x10
    signed char      firstListMode1;    // +0x14 DrawTrackMeshLists: mode 0 draws groupLists below this one,
    signed char      firstListMode2;    // +0x15 mode 1 the ones below this, mode 2 the rest
    short            numObjects;        // +0x16
    CWorldObject   **objects;           // +0x18
    short            numGroupLists;         // +0x1C
    short            numBlurredLists;         // +0x1E
    short            numWaterLists;         // +0x20
    short            numReflectedLists;         // +0x22
    CMeshGroupList  *groupLists;            // +0x24
    CMeshGroupList  *blurredLists;            // +0x28
    CMeshGroupList  *waterLists;            // +0x2C
    CMeshGroupList  *reflectedLists;            // +0x30
    short            numSceneryKinds;     // +0x34
    short            numPropKinds;     // +0x36
    CSceneryKind       *sceneryKinds;        // +0x38
    CSceneryKind       *propKinds;        // +0x3C
    char             pad40[4];
    char            *kindOfProp;        // +0x44 [type of prop] what it is made of, an EPropSound (audio/trackaudio.h)
    char            *propMatrices;      // +0x48
    char           **propCounts;        // +0x4C numSections entries (0 = none)
    char          ***propLists;         // +0x50 numSections tables of numPropKinds entries
    short            numSections;       // +0x54
    short            pad56;
    char            *sections;          // +0x58
    char            *data5C;            // +0x5C

    void Relocate();                    // 0x0019B4E0 (this=EDI)
};

#endif
