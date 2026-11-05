// The two lane trackers ("axles") at the head of every traffic driver (CB3TrafficVehicle +0x00 and
// +0x30; world_009/world_010, 0x19DBF0-0x19E160). Each one keeps a point and direction on the
// lane surface by intersecting a short vertical probe with the quad of lane-edge vertices around
// it, walking the path's edge list as the car moves. Placeholder names.
#ifndef WORLD_TRAFFICAXLE_H
#define WORLD_TRAFFICAXLE_H

#include "core/vec4.h"
#include "world/trafficlight.h"

struct CB3TrafficVehicle;

// What CB3TrafficVehicle::m_10c points to when the driver follows a scripted lane: the start point
// and path (TODO(merge): type m_10c in traffic/trafficcar.h).
struct SScriptedLane
{
    char           pad00[0x5C];
    short          point;               // +0x5C
    unsigned char  path;                // +0x5E
};

// The axle's four edge-vertex indices. A named union, not an anonymous one: CTrafficAxle's implicit copy
// moves it as two dwords (0x1A8A59-0x1A8A62), and VC7.1 copies an ANONYMOUS union member by member
// (word moves for the shorts, then dword moves for the pair: both emitted, esc448).
union STrafficQuad
{
    unsigned short v[4];
    unsigned int   pair[2];
};

struct __declspec(align(16)) CTrafficAxle      // 0x30 bytes
{
    CVec4          m_pos;               // +0x00 (w: height above the surface)
    CVec4          m_dir;               // +0x10 surface normal
    STrafficQuad   m_quad;              // +0x20 edge vertices of points k and k+1 (left, right)
    CVec4         *m_points;            // +0x28 the path's vertices
    short          m_point;             // +0x2C k, -1 = not on the path
    unsigned char  m_path;              // +0x2E index into g_trafficPaths, 0xFF = none
    unsigned char  m_driver;            // +0x2F index into g_trafficDrivers

    void Attach(const CB3TrafficVehicle *driver);  // 0x0019DBF0 (this=EAX, driver=ECX)
    bool Advance();                             // 0x0019DC60 (this=EAX)
    bool Probe();                               // 0x0019DDF0 (this=ESI)
    void Follow(const CVec4 *target);           // 0x0019DFD0 (this=ESI, target on the stack)

    // Off every path (inlined twice in CB3TrafficVehicle::Setup 0x1A7210).
    void Reset()
    {
        m_path = 0xFF;
        m_point = -1;
        m_driver = 0xFF;
        m_quad.v[0] = 0xFFFF;
        m_quad.v[1] = 0xFFFF;
        m_quad.v[2] = 0xFFFF;
        m_quad.v[3] = 0xFFFF;
        m_points = 0;
        m_pos.x = 0.0f;
        m_pos.y = 0.0f;
        m_pos.z = 0.0f;
        m_pos.w = 0.0f;
        m_dir.x = 0.0f;
        m_dir.y = 1.0f;
        m_dir.z = 0.0f;
    }
};

// 0x001B2230 (seg=EAX, v0=ECX, the rest on the stack): intersects the segment seg[0]..seg[1] with
// the triangle v0 v1 v2; t is the fraction along the segment.
bool IntersectSegmentTriangle(const CVec4 *seg, const CVec4 *v0, const CVec4 *v1, const CVec4 *v2,
                              float *t, float *u, float *v);

#endif
