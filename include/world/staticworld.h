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

// A texture slot of a material (0x14 bytes).
struct CTexSlot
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
};

// A material: up to three textures.
struct CMaterial                        // 0x70 bytes
{
    char          pad00[0x20];
    CTexSlot      slots[3];             // +0x20, +0x34, +0x48
    char          pad5C[0x62 - 0x5C];
    unsigned char flags;                // +0x62 MATERIAL_*
    char          pad63[0x70 - 0x63];

    void Relocate()
    {
        slots[0].Relocate();
        if (flags & MATERIAL_SLOT1)
            slots[1].Relocate();
        if (flags & MATERIAL_SLOT2)
            slots[2].Relocate();
    }
};

// One piece of a mesh.
struct CMeshPart                        // 0x90 bytes
{
    char  pad00[0x88];
    char *data;                         // +0x88 relative to the part
    char  pad8C[0x90 - 0x8C];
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

// One mesh group (0x60 bytes).
struct CMeshGroup
{
    char       pad00[0x40];
    CMeshBatch batch;                   // +0x40
    char      *data;                    // +0x54 relative to the owning list (0 = none)
    char       pad58[0x60 - 0x58];
};

// The renderer for static meshes (e.g. 0x7397B0).
struct CMeshRenderer
{
    void RenderGroup(CMeshGroup *group);    // 0x001AD050 (this on the stack, group=EBX, ret 4)
    // 0x0019B1B0 (this on the stack, list=EDI, ret 4). Must stay a member of CMeshRenderer, not
    // of the list, for the call at 0x1AE27C.
    void RenderList(struct CMeshGroupList *list);
    // 0x001AD120 (this, fov, refl on the stack, list=EDI, ret 0xC): the stream's water groups.
    void RenderWater(float fov, struct CMeshGroupList *list, struct CMeshGroupList *refl);
};

// A counted array of mesh groups (8 bytes).
struct CMeshGroupList
{
    short       count;                  // +0x00
    short       pad02;
    CMeshGroup *groups;                 // +0x04 relative to the list

    void Relocate();                    // 0x0019B4A0 (this=ESI)
};

// A water type (0x28 bytes), indexed by a water group's data (RenderWater).
struct CWaterType
{
    char          pad00[0x1C];
    float         scroll;                 // +0x1C UV scroll
    char          pad20[0x25 - 0x20];
    unsigned char flags;                  // +0x25 (2 = scrolls)
    char          pad26[0x28 - 0x26];
};

struct CStaticInstance                  // 0x28 bytes
{
    char   pad00[0xC];
    char **refs;                        // +0x0C relative to the instance; entries too
    char   pad10;
    char   numRefs;                     // +0x11
    char   pad12[0x28 - 0x12];
};

// A packed texture block (cg1/packedtexture.h): Relocate is CPackedTexture::Fixup (0x001C8E20,
// this=ECX, src/cg1/movie/packedtexture.cpp).
struct CWorldObject
{
    void Relocate() { ((CPackedTexture *)this)->Fixup(); }
};

// The static world block (header of the loaded file).
struct CStaticWorld
{
    char             pad00[8];
    CStaticInstance *instances;         // +0x08
    short            numInstances;      // +0x0C
    short            pad0E;
    char            *data10;            // +0x10
    char             pad14[2];
    short            numObjects;        // +0x16
    CWorldObject   **objects;           // +0x18
    short            numListsA;         // +0x1C
    short            numListsD;         // +0x1E
    short            numListsB;         // +0x20
    short            numListsC;         // +0x22
    CMeshGroupList  *listsA;            // +0x24
    CMeshGroupList  *listsD;            // +0x28
    CMeshGroupList  *listsB;            // +0x2C
    CMeshGroupList  *listsC;            // +0x30
    short            numMaterialsA;     // +0x34
    short            numMaterialsB;     // +0x36
    CMaterial       *materialsA;        // +0x38
    CMaterial       *materialsB;        // +0x3C
    char             pad40[4];
    char            *data44;            // +0x44
    char            *data48;            // +0x48
    char           **tablesA;           // +0x4C numTables entries (0 = none)
    char          ***tablesB;           // +0x50 numTables tables of numMaterialsB entries
    short            numTables;         // +0x54
    short            pad56;
    char            *data58;            // +0x58
    char            *data5C;            // +0x5C

    void Relocate();                    // 0x0019B4E0 (this=EDI)
};

#endif
