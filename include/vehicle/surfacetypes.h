// What the triangles of the track's collision are made of: the type in the low byte of a surface id (CSurfaceId, vehicle/collidingbody.h).
#ifndef VEHICLE_SURFACETYPES_H
#define VEHICLE_SURFACETYPES_H

// The names and numbers are the game's own (g_surfaceNames in vehicle/entitytable.cpp, "eCS_RoadTarmac" ..).
enum ESurfaceType
{
    SURFACE_NONE                    = 0,
    SURFACE_ROAD_TARMAC             = 1,
    SURFACE_ROAD_CONCRETE           = 2,
    SURFACE_ROAD_CHEVRONS           = 3,
    SURFACE_ROAD_DIRT               = 4,
    SURFACE_ROAD_GRAVEL             = 5,
    SURFACE_ROAD_COBBLES            = 6,
    SURFACE_ROAD_SNOWY_COBBLES      = 7,
    SURFACE_ROAD_PAVING             = 8,
    SURFACE_ROAD_RUMBLE_STRIP       = 9,
    SURFACE_ROAD_METAL_GRILLE       = 10,
    SURFACE_ROAD_SNOW               = 11,
    SURFACE_OFFLINE_TARMAC          = 12,   // "offline": beside the road
    SURFACE_OFFLINE_CONCRETE        = 13,
    SURFACE_OFFLINE_DIRT            = 14,
    SURFACE_OFFLINE_GRASS           = 15,
    SURFACE_OFFLINE_GRAVEL          = 16,
    SURFACE_OFFLINE_PAVEMENT        = 17,
    SURFACE_OFFLINE_SAND            = 18,
    SURFACE_OFFLINE_SNOW            = 19,
    SURFACE_OFFLINE_RUMBLE_STRIP    = 20,
    SURFACE_WALL_DIRT_BANK          = 21,
    SURFACE_WALL_RAILINGS           = 22,
    SURFACE_WALL_ARMCO              = 23,
    SURFACE_WALL_STONE              = 24,
    SURFACE_WALL_HEDGE              = 25,
    SURFACE_WALL_WOOD_FENCE         = 26,
    SURFACE_WALL_CHAIN_FENCE        = 27,
    SURFACE_WALL_CORRUGATED_METAL   = 28,
    SURFACE_WALL_BILLBOARDS         = 29,
    SURFACE_WALL_BARRIERS           = 30,
    SURFACE_WALL_TREES              = 31,
    SURFACE_GAME_CHEVRONS           = 32,
    SURFACE_INVISIBLE               = 33,
    SURFACE_CAMERA_COLLISION_ONLY   = 34,
    SURFACE_SHADOW                  = 35,
    SURFACE_DRIVE_COLLIDE_ONLY      = 36,   // stops a car that drives, not a wreck
    SURFACE_FOLIAGE                 = 37,
    SURFACE_CRASH_RAMP              = 38
};

#endif
