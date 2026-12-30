// esc416: the real bodies of CTrafficCar::LeaveLightQueues 0x1A06F0 and CTrafficCar::LeaveLane 0x1A0600 (both MATCH in
// src/world/trafficsystem.cpp; keep in step). Both are call-free leaves (game write sets eax,ecx,edx and
// xmm0,eax,ecx,edx): callers keep values in XMM2/ECX/EDX across them (esc414: 0x1A6B40), which an opaque g_fp()
// stand-in forbids (xmmclobber MORE!). The including driver defines g_trafficSystem, g_trafficCars[254] and
// g_laneCars (declared in traffic/trafficcar.h and world/trafficsystem.h).
#pragma once
#include "traffic/trafficcar.h"
#include "world/trafficsystem.h"
#include "common/conv.h"

// 0x1A06F0: this on the stack, ret 4.
void CTrafficCar::Unlink()
{
    CONV_STACK_THIS();
    for (int i = 0; i < g_trafficSystem.m_data->numLights; i++) {
        CTrafficLight *light = &g_trafficSystem.m_lights[i];
        for (int lane = 0; lane < light->m_lanes->numLanes; lane++) {
            if (light->m_queued[lane] == m_49) {
                light->m_queued[lane] = 0xFF;
                return;
            }
        }
    }
}
// 0x1A0600: this in EAX.
bool CTrafficCar::Clear()
{
    CTrafficCar *self = (CTrafficCar *)this;
    unsigned char *laneCars = g_laneCars;
    CTrafficPath *path = GetTrafficPath(m_path);
    if (self->carFollowing != 0xFF)
        GetTrafficCar(self->carFollowing)->carInFront = self->carInFront;
    if (self->carInFront != 0xFF)
        GetTrafficCar(self->carInFront)->carFollowing = self->carFollowing;
    else
        path->firstCar = self->carFollowing;
    int count = path->curve.m_table->count;
    int start = (int)m_30;
    if (start >= count)
        start = count - 1;
    for (int i = start; i >= 0; i--) {
        if (laneCars[path->laneBase + i] != self->m_49)
            break;
        if (self->carInFront != 0xFF)
            laneCars[path->laneBase + i] = self->carInFront;
        else
            laneCars[path->laneBase + i] = 0xFF;
    }
    int j = path->curve.m_table->count - 1;
    if (laneCars[path->laneBase + j] == self->m_49)
        laneCars[path->laneBase + j] = 0xFF;
    for (j--; j >= 0; j--) {
        if (laneCars[path->laneBase + j] == self->m_49)
            laneCars[path->laneBase + j] = laneCars[path->laneBase + j + 1];
    }
    self->carInFront = 0xFF;
    self->carFollowing = 0xFF;
    self->m_1C = 0.0f;
    return true;
}
