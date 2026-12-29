// The two axles at the head of every traffic vehicle: CB3TrafficVehicle +0x00 the front one, +0x30 the rear one. Traffic drives
// without physics: the vehicle moves its axles, each is set down on the lane under it (a quad between two points of the lane's
// edges), and the vehicle's matrix is made from the two. A trailer on the road uses only the rear one: its front hangs on the hitch
// (UpdateTrailerPosition, traffic/trafficvehicle.cpp).
#ifndef WORLD_TRAFFICAXLE_H
#define WORLD_TRAFFICAXLE_H

#include "core/vec4.h"
#include "world/trafficlight.h"

struct CB3TrafficVehicle;

// The axle's four edge-vertex indices. Must stay a union with a name of its own: the compiler copies a nameless one member by
// member, the shorts and then the pair again (0x1A8A59).
union STrafficQuad
{
    unsigned short v[4];
    unsigned int   pair[2];
};

// One axle: a point of the car that is kept on the road.
struct __declspec(align(16)) CTrafficAxle      // 0x30 bytes
{
    CVec4          m_pos;               // +0x00 (w: the wheels' radius, its height above the road)
    CVec4          m_dir;               // +0x10 the road's normal; at the start of a search the vehicle's own up
    STrafficQuad   m_quad;              // +0x20 edge vertices of points k and k+1 (left, right)
    CVec4         *m_points;            // +0x28 the points of the lanes' edges, one table for all lanes
    short          m_point;             // +0x2C k, -1 = not on the path
    unsigned char  m_path;              // +0x2E index into g_trafficPaths, 0xFF = none
    unsigned char  m_driver;            // +0x2F index into g_trafficDrivers

    void Attach(const CB3TrafficVehicle *driver);  // 0x0019DBF0 (this=EAX, driver=ECX)
    bool Advance();                             // 0x0019DC60 (this=EAX)
    bool Probe();                               // 0x0019DDF0 (this=ESI)
    void Follow(const CVec4 *target);           // 0x0019DFD0 (this=ESI, target on the stack)

    // Off every path.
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
