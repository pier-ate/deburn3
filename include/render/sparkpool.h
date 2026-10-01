// Ballistic point-particle pool (400 particles in blocks of 4), embedded at +0x1890 in the
// object whose emitter loop is at 0x182F63 (call at 0x1830E9). Names are placeholders.
#ifndef RENDER_SPARKPOOL_H
#define RENDER_SPARKPOOL_H

#include <xtl.h>
#include "rw/rwcore_min.h"

struct CSparkConfig
{
    char  _pad0[0x48];
    float gravity;                  // +0x48 (negative: y up)
    float restitution;              // +0x4C
};

struct CSpark                       // 0x20 bytes
{
    RwV3d pos;                      // +0x00
    float landY;                    // +0x0C: y just after the first bounce (or the start y)
    RwV3d vel;                      // +0x10
    float landVelY;                 // +0x1C
};

struct CSparkBlock                  // 0x90 bytes
{
    float  startTime[4];            // +0x00
    CSpark spark[4];                // +0x10
};

enum { kMaxSparks = 400 };

struct CSparkPool
{
    char          _pad0[0x10];
    CSparkBlock   blocks[kMaxSparks / 4];   // +0x0010
    char          _pad3850[0xE110 - 0x3850];
    CSparkConfig *config;                   // +0xE110
    void         *texture;                  // +0xE114: bound to stage 3 while drawing
    char          _padE118[0xE120 - 0xE118];
    DWORD         pointSize;                // +0xE120 (float bits, for D3DRS_POINTSIZE)
    int           next;                     // +0xE124
    char          _padE128[0xE12C - 0xE128];
    int           blendMode;                // +0xE12C: 0 alpha, 1 additive

    // 0x43FC0: pos EAX, vel EDI, height XMM5; this and time on the stack (ret 8).
    void Add(const RwV3d &pos, const RwV3d &vel, float height, float time);
};

void DrawSparkList(CSparkPool *pool);   // 0x44170 (pool in EBX): writes the push buffer directly
void DrawSparks(CSparkPool *pool);      // 0x44860 (cdecl)
void EndSparks();                       // 0x44A20

// The usual D3D idiom for float render states.
inline DWORD FtoDW(float f) { return *(DWORD *)&f; }

#endif
