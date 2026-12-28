// The picture in a cell of a table: what DrawFeIcon (0x1C4320) and FeDrawIconTextAt (0x1C4A00) are given.
#ifndef CG1_FEICONDATA_H
#define CG1_FEICONDATA_H

#include "core/vec2.h"
#include "core/vec4.h"

struct CTexture;
// A piece of a texture (uv0 to uv1) with its size on the screen; pivot is the point of it that is put at the cell's place.
struct CFeIconData
{
    CVec4     colour;                   // +0x00
    CVec2     size;                     // +0x10
    CVec2     pivot;                    // +0x18
    CVec2     uv0;                      // +0x20
    CVec2     uv1;                      // +0x28
    CTexture *texture;                  // +0x30
};

#endif
