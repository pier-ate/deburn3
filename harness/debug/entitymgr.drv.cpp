// Harness driver for src/debug/entitymgr.cpp.
// h13v: the real d3d8ltcg.lib, as in the whole-program link (0x1A9C50 203 -> 81: CreateVertexBuffer2 expands).
// The game's own inliner thresholds; T56 and T60 score the same in every function (tsweep.py).
// HARNESS-LINK: xgraphicsltcg.lib d3d8ltcg.lib xboxkrnl.lib /FORCE:UNRESOLVED
// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"
extern const float g_k3A5FF0;     // 0x003A5FF0 (rdataconst.h)
extern const float g_k3A5FF4;     // 0x003A5FF4 (rdataconst.h)
#include "core/inobject.h"
#include "debug/entitymgr.h"
#include "app/racetask.h"
#include "assets/idlist.h"
#include "game/racers.h"
#include "game/raceobj.h"
#include "game/input.h"
#include "render/graphicsmgr.h"
#include "world/staticworld.h"
#include "world/worldstream.h"
#include "vehicle/netsnapshot.h"
#include "common/pin.h"
#include "common/align.h"
#include "rw/rwcore.h"
#include "world/environment.h"
#include "net/netsession_min.h"         // g_netSession
#include <new>
#include "gamemodes/statustable_aae48.h"
#include "frontend/fefade.h"
CFeFade g_feFade;                     // 0x00557880 (tools/partmember.py)
void *volatile harness_escape_g_feFade[] = { &g_feFade };
__declspec(align(16)) char g_statusTableStorage[0x9F8];   // 0x003F9CC0 (tools/partmember.py)
#pragma comment(linker, "/alternatename:?g_statusTable@@3UC_vt_003AAE48@@A=?g_statusTableStorage@@3PADA")
void *volatile harness_escape_g_statusTable[] = { &g_statusTable };

int __stdcall WorldSectionAt(CWorldStream *stream, const CVec4 *pos);   // vehicle/vehiclesim.h declares it as char
volatile int g_sink;
struct SDebugTriBuffer;
void __stdcall EntityMgr_DrawMeshLists(CMeshRenderer *renderer, int mode);   // 0x1AD350
void __stdcall EntityMgr_AddDebugQuad(SDebugTriBuffer *buf, const CVec4 *colour0, const CVec4 *p1, const CVec4 *p2,
                                      const CVec4 *p3, const CVec4 *p4, const CVec4 *colour1,
                                      const CVec4 *colour2, const CVec4 *colour3);   // 0x1AB650
extern D3DSurface *g_effectTarget, *g_effectSavedTarget;

__declspec(align(16)) char g_entityMgrStorage[0x150000];
CGraphicsManager g_graphicsManager;
CEnvironment g_environment;
CB3Game g_game;
#define g_numLocalRacers IN_OBJECT(g_world, 0x12b7c0, int *)  // 0x0073A1C0
#define g_meshRenderer IN_OBJECT(g_world, 0x12adb0, CMeshRenderer *)  // 0x007397B0
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_effectTarget
void *volatile harness_escape[] = { &g_graphicsManager, &g_game.trackList, &g_game, &g_session,
                                    &g_numLocalRacers, &g_hudHidden, &g_noFrontEndReturn, &g_fe_5A3759,
                                    &g_streamIndex, &g_meshRenderer, &g_environment, &g_effectSavedTarget, g_entityMgrStorage };

typedef int (SVehicleFlags::*PFN_Flags)();
PIN_METHOD(SVehicleFlags, Func_1A98D0, PFN_Flags);
typedef bool (SVehicleFlags::*PFN_Flags2)();
PIN_METHOD(SVehicleFlags, Func_1A98C0, PFN_Flags2);
typedef SVehicleFlags *(SVehicleFlags::*PFN_Self)();
PIN_METHOD(SVehicleFlags, Func_1A9C40, PFN_Self);
PIN_FUNC(VehicleDistanceQSortCallback);
PIN_FUNC(WorldSectionAt);

// 0x1AACB0 EntityMgr_StartRace: called by CTaskLink::StartRace 0x17450 with the counts read from its data
// (numA [esi+0xA8] on the stack, numOpponents [esi+0xB0] in ECX, numB [esi+0xAC] in EDX).
void __stdcall EntityMgr_StartRace(CB3World *mgr, int numB, int numOpponents, int numA);
#define g_racerInfo4CFAD0 IN_OBJECT(g_game, 0x28930, char (*)[6 * 0x24])  // 0x004CFAD0
CNetSession g_netSession;
void *volatile harness_escapeStart[] = { g_racerInfo4CFAD0, &g_netSession };
struct SStartRaceCounts { int pad[0x2A]; int numA, numB, numOpponents; };

// m1l: BeginFrame 0x1AE2A0's callers in the game's order: first 0x134D0, whose stack is not 8-aligned at the call (Prepare
// 0x1AE340 therefore realigns itself), then the realigning 0x1A6A0 / 0x1AD00 / 0x20B30 (the last one also calls
// BeginReplayFrame), which give BeginFrame its aligned entry. Both orders and both kinds are needed.
extern "C" __declspec(dllexport) void HarnessEntry1A()
{
    ((CB3World *)g_entityMgrStorage)->BeginFrame();
    g_sink = 1;
}
extern "C" __declspec(dllexport) void HarnessEntry1B()
{
    ALIGN_PROVIDER();
    ((CB3World *)g_entityMgrStorage)->BeginFrame();
    ((CB3World *)g_entityMgrStorage)->BeginReplayFrame();
    g_sink = 2;
}

extern "C" __declspec(dllexport) void HarnessEntry(SVehicleFlags *v, CWorldStream *ws, const CVec4 *pos,
                                                   const short *name, void *buf, void *task, CgsID id)
{
    CB3World *mgr = (CB3World *)g_entityMgrStorage;
    const SStartRaceCounts *counts = (const SStartRaceCounts *)task;
    EntityMgr_StartRace(mgr, counts->numB, counts->numOpponents, counts->numA);
    g_sink = v->Func_1A98D0();
    // 0x1a98f0: eax=mgr, ecx=name
    EntityMgr_SetName(mgr, name);
    g_sink = EntityMgr_ClearBuffers(buf);
    EntityMgr_Clock(mgr);
    g_sink = WorldSectionAt(ws, pos);
    EntityMgr_RetireLate(mgr);
    EntityMgr_RenderStream(task);
    EntityMgr_SetTrack(mgr, id);
    new (g_entityMgrStorage) SEntityLayout;
    DrawLightChainA(ws, (int)name, (int)buf, g_sink != 0);
    DrawLightChainB(ws, (int)name, (int)buf, g_sink == 2);
    EntityMgr_DrawDebugBuffer(mgr);
    EntityMgr_RenderStreamLit(ws);                                      // 0x1ae45c: push edi (stream)
    EntityMgr_RenderRaceCars(mgr, (int)(intptr_t)name, (int)(intptr_t)buf);   // 0x1ae49a: push ebx; push ebx; push edi
    EntityMgr_ResetEffects(mgr);
    WorldStream_CullBlocks(ws);
    EntityMgr_DrawMeshLists(&g_meshRenderer, (int)(intptr_t)task);      // 0x40166: push mode; push g_meshRenderer
    // 0x1ada27: this=renderer on the stack, fov and the reflected list pushed, list=EDI
    g_meshRenderer.RenderWater(pos->x, (CMeshGroupList *)task, (CMeshGroupList *)buf);
    // 0x1ae1e5: table=EDI, numLinks/base/offs pushed
    ((SCrashPropTable *)buf)->Draw((char)(intptr_t)task, (short)(intptr_t)name, (const signed char *)pos);
    RenderStreamDecals(ws);                                             // 0x1ae4ae: push stream
    RenderStreamCube(ws);                                               // 0x3fcb4: push stream
    EntityMgr_AddDebugQuad((SDebugTriBuffer *)buf, pos, pos + 1, pos + 2, pos + 3, pos + 4, pos + 5, pos + 6, pos + 7);   // 0x1abec2: ecx = colour, edi = buffer
}

// 0x1AA990 EntityMgr_Release: mgr=EAX (callers 0x5E3xx in gameobj.cpp: mov eax, offset g_world; call).
void EntityMgr_Release(CB3World *mgr);
extern "C" __declspec(dllexport) void HarnessEntry2()
{
    EntityMgr_Release((CB3World *)g_entityMgrStorage);
}
// 0x1A9C50: CB3Game::Init (0x15C6A) pushes &g_world (this on the stack, ret 4).
extern "C" __declspec(dllexport) void HarnessEntry4()
{
    ((CB3World *)g_entityMgrStorage)->Construct();
}
// 0x1AA720: CB3Game::UpdateCurrent 0x17083 pushes &g_world (this on the stack, ret 4; p561).
// esc163: the game caller 0x17060 is aligned (push ecx pad), so the call comes from an aligned helper.
static __declspec(noinline) void UpdateCurrentAligned()
{
    ALIGN_PROVIDER();
    ((CB3World *)g_entityMgrStorage)->Update();
}
extern "C" __declspec(dllexport) void HarnessEntry9()
{
    UpdateCurrentAligned();
}
// 0x1AA100 CB3World::Prepare: CB3Game::Update 0x16958 (push &g_world; call; test al,al).
// esc163: Update 0x165F0 is aligned in the game, so the call comes from an aligned helper.
bool __stdcall EntityMgr_LoadStep(CB3World *mgr);
static __declspec(noinline) void FrameStepAligned()
{
    ALIGN_PROVIDER();
    g_sink = EntityMgr_LoadStep((CB3World *)g_entityMgrStorage);
}
extern "C" __declspec(dllexport) void HarnessEntry5()
{
    FrameStepAligned();
}
#include "ai/airoad.h"
#include "world/worldenv.h"
#include "gamemodes/modec.h"
// esc312: re-escaped g_raceState (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
// i2v: g_localCountA too (the game keeps BuildWalls' count store above its load: 0x1AC430 8 -> 0)
void *volatile harness_escapeWalls[] = { &g_raceState, &g_localCountA };
// 0x1AC430 BuildWalls: called by 0x1AB820 (this=ESI, player pushed).
struct SDebugWallBuffer { void BuildWalls(int player); void GatherWalls(int player); };
typedef void (SDebugWallBuffer::*PFN_GatherWalls)(int player);
PIN_METHOD(SDebugWallBuffer, GatherWalls, PFN_GatherWalls);     // i2v: plain thiscall in the game (this=ECX, ret 4)
extern "C" __declspec(dllexport) void HarnessEntry6(void *buf, int player)
{
    ((SDebugWallBuffer *)buf)->BuildWalls(player);
}
// 0x1AB820 GatherWalls: PlayerCar update 0x117870 (push player; ecx = car+0x1590).
extern "C" __declspec(dllexport) void HarnessEntry7(void *buf, int player)
{
    ((SDebugWallBuffer *)buf)->GatherWalls(player);
}
// 0x1AE6F0 EntityMgrSetLobbyCursor: FeLoaderSlot3 0x14D20 pushes (cursor, &g_world); ret 8.
void __stdcall EntityMgrSetLobbyCursor(CB3World *mgr, int cursor);
PIN_FUNC(EntityMgrSetLobbyCursor);      // p592: keep the all-stack (ret 8) convention (unpinned, LTCG took mgr into ECX)
extern "C" __declspec(dllexport) void HarnessEntry8(int cursor)
{
    EntityMgrSetLobbyCursor((CB3World *)g_entityMgrStorage, cursor);
}
extern "C" __declspec(dllexport) void HarnessEntry3()
{
    EntityMgr_Release((CB3World *)g_entityMgrStorage);
}
