// The picture in a cell of a table: what DrawFeIcon (0x1C4320) and FeGetIconSize (0x1C4A00) are given.
#ifndef CG1_FEICONDATA_H
#define CG1_FEICONDATA_H

#include "core/vec2.h"
#include "core/vec4.h"

class CGtTexture;
// A piece of a texture (uv0 to uv1) and the size at which the table shows it. pivot (0 to 1 in both directions) is a point of the
// picture and of the cell, which are put on each other: (0.5, 0.5) centres the picture, (0, 0) puts it at the top left.
struct CFeIconData
{
    CVec4     colour;                   // +0x00
    CVec2     size;                     // +0x10
    CVec2     pivot;                    // +0x18
    CVec2     uv0;                      // +0x20
    CVec2     uv1;                      // +0x28
    CGtTexture *texture;                  // +0x30
};

#endif
