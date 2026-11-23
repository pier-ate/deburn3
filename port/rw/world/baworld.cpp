// PC port: RenderWare world/baworld.c -- RpWorldPluginAttach.
//
// PORT REPLACEMENT, not a decompilation: the Xbox function (RW 0x001ED200) attaches the world plugin's engine
// modules (0x501-0x50B: worlds, sectors, materials, geometry, atomics, clumps, lights, the world pipelines) and
// their object plugins. The game calls it at start-up but never creates a world, clump, atomic or geometry
// (docs/research/pc-port.md "Census"), so the port attaches nothing. Port the real attach first if game code
// starts using RpWorld.
#include "../rwport.h"

RwBool RpWorldPluginAttach() { return 1; }
