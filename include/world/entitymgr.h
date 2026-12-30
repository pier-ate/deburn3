// The world object at 0x0060EA00 (constructed by 0x1A9930), which the game calls the entity manager: it owns the cars, the traffic,
// the event and the loaded track. Here are its clock and the functions of b3world.cpp and entitymgr.cpp that work on it; the class itself is CB3World.
#ifndef WORLD_ENTITYMGR_H
#define WORLD_ENTITYMGR_H

#include "core/inobject.h"
#define g_frameTime IN_OBJECT(g_world, 0x1c, float *)  // 0x0060EA1C (+0x1C) frame time, seconds
#define g_worldTime IN_OBJECT(g_world, 0x20, float *)  // 0x0060EA20 (+0x20) world clock


// ---- src/world/entitymgr.cpp ----
#include "core/defs.h"
class CB3World;
struct CIdList;
// The tests of a body's place in the world, slot 5 of the vehicle classes' vtables (this=ECX).
struct SStreamedBody
{
    char pad000[0x216];
    char m_streamSection;
    char pad217[0x1352 - 0x217];
    char m_wheelsCollided;
    int  IsCarOutsideStream();              // 0x1A98D0 (the cars' classes; it also asks for m_wheelsCollided, but that is always 1)
    bool IsOutsideStream();                 // 0x1A98C0 (the loose parts and props, vtables 0x3B1108 and 0x3B1120)
};
// The linker folded the empty constructors of all kinds of records into one: the arrays of records in the cars and in the
// network players are built with it.
struct SEmptyRecord
{
    SEmptyRecord *EmptyConstructor();       // 0x1A9C40 (returns this)
};
struct CRacer;
void  SetRacerName(CRacer *racer, const short *src);        // 0x1A98F0 (racer=EAX, src=ECX) 15-char wide name copy
void  UpdateWorldTrack(CB3World *mgr);                            // 0x1AA920 (mgr=ESI) moves the streamed track along with the players; the race's clock waits for it
void  RetireLateRacers(CB3World *mgr);                       // 0x1AB560 (mgr=EDI) retire racers past the time limit
void  RenderBlurredSection(void *task);                          // 0x1AE200 (task=ESI)
void  __stdcall SetWorldTrackID(CB3World *mgr, CgsID track);  // 0x1AAE30
int   __cdecl   VehicleDistanceQSortCallback(const void *a, const void *b);     // 0x1AAEE0 sort callback (descending field +4)
bool  PrepareWrongWayWall(void *buf);                           // 0x1AB5F0 (buf=EDX)

void EntityMgr_InitBuffers(void *p);        // 0x1A99F0 (p=EBX)
// 0x1A9930, the constructor of the whole manager object: SEntityLayout in world/entitylayout.h.

// ---- drawing the track and the cars ----
class CWorldStream;
void __stdcall DrawMeshPartsA(CWorldStream *ws, int link, int material, bool all);   // 0x1AD510
void __stdcall DrawMeshPartsB(CWorldStream *ws, int link, int material, bool all);   // 0x1AD5E0
struct CB3WrongWayWall;
void RenderWrongWayWall(CB3WrongWayWall *walls);                // 0x1ACD20 (walls=EAX)
void DestructWorld(CB3World *mgr);                             // 0x1AABD0 (mgr=ESI)
void WorldStream_CullBlocks(void *self);                                  // 0x1AD6B0 (self=EAX)
void __stdcall RenderWorldRaceCars(CB3World *mgr, int player, int view);   // 0x1AAF00 (stack, ret 0xC)
void __stdcall RenderTrackStream(CWorldStream *stream);           // 0x1AD7A0 (stack, ret 4)

// The track's sections, once for a face of the environment cube and once for the decals.
class CWorldStream;
void __stdcall RenderStreamCube(CWorldStream *stream);                    // 0x1ADA40 (stack, ret 4)
void __stdcall RenderStreamDecals(CWorldStream *stream);                // 0x1ADD60 (stack, ret 4)

// The crash-prop table (0x737674): matrices plus, per stream section, the props still standing.
struct CMatrix;
// SCrashProp::state.
enum EPropState
{
    PROPSTATE_STANDING = 0,             // at the roadside, as the track has it
    PROPSTATE_LOOSE    = 1,             // a prop of `loose`: knocked over, it moves
    PROPSTATE_GONE     = 2              // not drawn: the one at the roadside that was knocked over
};
struct SCrashProp { unsigned short matrix; unsigned char type; unsigned char state; };
struct SCrashPropTable
{
    int            lock;                // +0x00 the memory for the tables, or 0 (filled by CopyWorldStreamIndex 0x18CBC0)
    CMatrix       *mats;                // +0x04 (0x40 bytes each)
    unsigned char *kinds;               // +0x08 [type]
    int            looseCount;          // +0x0C
    unsigned short numMats;             // +0x10
    unsigned char  typeCount;           // +0x12
    char           pad13;
    unsigned char **counts;             // +0x14 [section][type] props standing
    SCrashProp  ***lists;               // +0x18 [section][type] -> props
    SCrashProp     loose[32];           // +0x1C
    // 0x1ACE00 (this=EDI, numLinks/base/offs on the stack, ret 0xC)
    void Draw(char numLinks, short base, const signed char *offs);
};

#endif
