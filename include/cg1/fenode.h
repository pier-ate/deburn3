// Front-end 2D library: sprite nodes (config/tu_split.csv, render2d_005, 0x1C0F50-0x1C57C0).
// A node's payload (node+8 in the block, see feheap.h's CFeBlock) is a CFeNode. Names are placeholders.
#ifndef CG1_FENODE_H
#define CG1_FENODE_H

#include "core/vec2.h"
#include "core/vec4.h"
#include "frontend/feheap.h"


struct CFeNode
{
    CVec2        pos;                   // +0x00
    CVec2        size;                  // +0x08
    CVec4        colour;                // +0x10
    CVec2        savedPos;              // +0x20
    CVec2        savedSize;             // +0x28
    CVec4        savedColour;           // +0x30
    CFeBlockList kids;                  // +0x40 {pool, first child}
    CFeNode     *parent;                // +0x48

    void FreeChildren();                // 0x001C1740 (this=ECX, recursive)
    void ApplyClip(const CVec2 *clip);  // 0x001C1670 (this=ECX, ret 4)
};

struct CFeSpriteDef;
void FeFreeRootSprite(CFeSpriteDef *node);  // 0x001C1610 (node=EAX)

// The owner of a root node (+0x14): 0x1C17A0 saves the node's rectangle and clips its children.
struct CFeNodeOwner
{
    char     m_pad00[0x14];
    CFeNode *m_root;                    // +0x14
    void SaveRect();                    // 0x001C17A0 (this=EDI)
};

// Icon draw data of the online cells (0x1C4A00): colour, size, pivot, uvs and texture.
struct CTexture;
struct CFeIconData
{
    CVec4     colour;                   // +0x00
    CVec2     size;                     // +0x10
    CVec2     pivot;                    // +0x18
    CVec2     uv0;                      // +0x20
    CVec2     uv1;                      // +0x28
    CTexture *texture;                  // +0x30
};
// 0x001C4A00: cell text draw callback; out gets the size the icon sprite ended up with.
void FeDrawIconTextAt(CVec2 *out, int unused, CFeIconData *data);

#endif
