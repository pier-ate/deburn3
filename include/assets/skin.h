// CSkinData: per-vertex two-bone skinning of a small point set (collision / attachment points of
// a vehicle model). Placeholder names; the object is reached through EBX (0x12EB29: model+0x1060).
#ifndef ASSETS_SKIN_H
#define ASSETS_SKIN_H

#include "core/vec4.h"
#include "core/matrix.h"

struct CSkinWeight                      // 12 bytes
{
    float         weight[2];            // +0x0
    unsigned char bone[2];              // +0x8
    char          pad[2];
};

struct CSkinData
{
    char           pad00[8];
    CVec4         *points;              // +0x08 bind-pose positions
    char           pad0c[4];
    CSkinWeight   *weights;             // +0x10
    unsigned char  flags;               // +0x14 bit 1: skinned
    char           pad15[3];
    unsigned char  numPoints;           // +0x18

    bool Skin(CVec4 *out, const CMatrix *bones);   // 0x00156AB0 (this=EBX, ret 8)
};

extern const CVec4 g_vecX;              // 0x003F8110
extern const CVec4 g_vecY;              // 0x003F8120
extern const CVec4 g_vecZ;              // 0x003F8130
extern CVec4 g_vecOrigin;               // 0x004A1F70

#endif
