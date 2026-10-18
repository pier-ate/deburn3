// Harness driver for src/world/world_013.cpp.
#include "world/roadnet.h"
#include "world/trafficlight.h"

CRoadNode      g_roadNodes[64];
CRoadNetwork   g_roadNet;
CTrafficCar    g_trafficCars[64];
CTrafficLights g_trafficLights;
CRoadNode     *g_out[4];
int            g_sink;

CTrafficPath   g_trafficPaths[64];
CTraffic       g_traffic;
unsigned char *g_laneCars;

struct CWorldStub
{
    char          m_pad[0x117CC];
    CTrafficLight m_lights[32];
    char          m_pad2[0x363AF - 0x117CC - 32 * 0x18];
    unsigned char m_numLights;
};
CWorldStub g_worldStub;

extern "C" __declspec(dllexport) void HarnessEntry(CRoadNetwork *net, const CJunction *j, int pos, float now,
                                                   CTraffic *traffic, CTrafficPath *path, CTrafficCar *car, int k)
{
    // 0x1A0BB0: path and car pushed, result tested.
    CTrafficCar *n = traffic->NearestNeighbour(path, car);
    if (n)
        g_sink += n->path;
    // 0x1A0DF0: param = (float)k + ...; path in EAX.
    CTrafficCar *c = path->CarNear((float)k + car->pathParam);
    if (c)
        g_sink += c->path;

    // 0x1A3532: both lookups on one junction, outputs in locals.
    int pointA, posA, pointB, posB;
    g_out[0] = net->FindLinkAtOrBefore(j, pos, &pointA, &posA);
    g_out[1] = net->FindLinkAfter(j, pos, &pointB, &posB);
    g_sink += pointA + posA + pointB + posB;

    // 0x1A2683: update every light.
    CTrafficLight *light = g_worldStub.m_lights;
    for (int i = 0; i < g_worldStub.m_numLights; i++, light++)
        light->Update(now);
}
