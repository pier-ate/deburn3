// Vehicle/collision debug display. One instance lives inside the application
// object at 0x004A4B90 + 0x710 (app/appstate.h's `debug` bytes, 0x1EE0 bytes). The per-frame
// debug pass 0x13FB0 tests the flag bytes and calls the draw functions of debugdisplay.cpp,
// trackdebugdraw.cpp and hulldebugdraw.cpp in src/vehicle. The finished game clears the flags once and never sets one (they belonged
// to a debug menu that is not in it), so nothing of this is ever seen.
#ifndef VEHICLE_DEBUGDISPLAY_H
#define VEHICLE_DEBUGDISPLAY_H

#include "core/matrix.h"

struct CCarEntity;

// A plain three-float point, as stored by the collision debug buffers.
struct CDebugPoint
{
    float x, y, z;
};

// Collision triangles recorded for one car during a frame (0xD84 bytes). Nothing in the finished game records any, nor hulls below.
struct CDebugTriList
{
    CDebugPoint   v[288];               // +0x000 three per triangle; v[3*count..] is the pending one
    unsigned int  count;                // +0xD80
};

// A collision hull (CHull, assets/hull.h), only the fields that DrawHulls reads.
struct CDebugHull
{
    char          pad00[8];
    CVec4        *verts;                // +0x08
    char          pad0C[0x18 - 0x0C];
    unsigned char numVerts;             // +0x18
};

// One transformed hull to draw (0x70 bytes).
struct CDebugHullEntry
{
    CMatrix        matrix;              // +0x00
    CDebugHull    *hull;                // +0x40
    unsigned char  numTris;             // +0x44
    char           pad45[0x70 - 0x45];
};

// CDebugDisplay::trackColourMode: which of the track's triangles are shown. The names are the game's (g_collisionFilterNames in
// vehicle/entitytable.cpp: "Driving Collision Only" ..).
enum ETrackFilter
{
    TRACKFILTER_ALL      = 0,
    TRACKFILTER_DRIVING  = 1,           // what a driving car hits (PlayerContactCallback)
    TRACKFILTER_CRASHING = 2,           // what a wreck hits (CollectSurfaceCallback)
    TRACKFILTER_CAMERA   = 3            // what stops the crash cameras (FlowKindCallback)
};

// Which overlays are on, and what they have collected to draw this frame. For the members without a name no reader was found,
// except for looseHitWorldAsBoxes and looseHitEachOtherAsBoxes.
struct CDebugDisplay
{
    bool            enabled;            // +0x00
    bool            b01;                // +0x01
    bool            b02;                // +0x02
    bool            b03;                // +0x03
    bool            showHullNumbers;      // +0x04 (passed to CHull::DrawDebug)
    bool            b05;                // +0x05
    bool            showTrack;             // +0x06 the track mesh near the first racer (DrawStreamDebug 0x116CB0)
    bool            showHullPass;             // +0x07 the bodies' hulls and normals (DrawBodyHulls 0x116270)
    bool            showEntityBoxes;             // +0x08 the bodies' rectangles (DrawEntityBoxes 0x116310)
    bool            b09;                // +0x09
    bool            trackRandomColours;      // +0x0A with showTrack: a random colour per surface, not one by its kind
    bool            b0B;                // +0x0B
    bool            showCollisionTris;  // +0x0C -> 0x116E30
    bool            b0D;                // +0x0D
    bool            b0E;                // +0x0E
    bool            b0F;                // +0x0F
    bool            showHulls;          // +0x10 -> 0x1170B0
    bool            b11;                // +0x11
    bool            looseHitWorldAsBoxes;                // +0x12 always true: loose parts and props hit the world as boxes (BodyContactStep)
    bool            looseHitEachOtherAsBoxes;                // +0x13 always true: ... and each other as boxes, not hulls (entitytable.cpp)
    int             trackColourMode;                // +0x14 ETrackFilter: what StreamDebugCallbackLines leaves out
    float           f18;                // +0x18 (reset to 1.5)
    float           f1C;                // +0x1C (reset to 0.3)
    int             i20;                // +0x20
    int             i24;                // +0x24
    int             i28;                // +0x28
    int             i2C;                // +0x2C (reset to 150)
    CDebugTriList   tris[2];            // +0x0030
    CCarEntity     *triCars[2];         // +0x1B38
    unsigned int    numTriCars;         // +0x1B40
    char            pad1B44[0x1B50 - 0x1B44];
    CDebugHullEntry hulls[8];           // +0x1B50
    unsigned int    numHulls;           // +0x1ED0

    void DrawBodyHulls();               // 0x00116270 (this on the stack, ret 4)
    void DrawCollisionTris();           // 0x00116E30 (this on the stack, ret 4)
    void DrawHulls();                   // 0x001170B0 (this on the stack, ret 4)
};

// 0x00116080 (vehicle/debugdisplay): this in EAX. Declared as a free function in app/appstate.h.
void ResetDebugDisplay(CDebugDisplay *d);
#include "core/vec4.h"
extern CVec4 g_debugColour;             // 0x005A7F90 (xyz random per surface id)
#define g_debugAlpha g_debugColour.w    // 0x005A7F9C (reset to 5/6)

#endif
