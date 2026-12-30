// The particle trails' camera history (0x005492B0): per view 18 camera matrices with the time each was taken.
// Written and read by lensflare.cpp (0x38200, 0x367C0); the effects manager's set-up (0x17EE00, effectsmanager.cpp) stamps
// every entry with the world time.
#ifndef RENDER_TRAILCAMHIST_H
#define RENDER_TRAILCAMHIST_H
#include "core/vec4.h"

// Where a player's camera was at one moment. DrawLightTrails draws each flying spark as a line through the places where it stood on
// the screen at these moments.
struct STrailCamHist
{
    CVec4 row[4];                       // +0x00 camera matrix rows
    float time;                         // +0x40
};
extern STrailCamHist g_trailCamHist[2][18];    // 0x005492B0 (0x5A0 per view)
#endif
