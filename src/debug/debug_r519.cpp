// CB3World, the object at 0x0060EA00: construction, loading, the race's start and update (0x1A98F0-0x1AB5F0; B3World.cpp on the PS2).
// Part of entitymgr.cpp until q22x (row 519 of config/xcu/row_functions.csv).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"

// The file's own constants, in the game's order (row 519 of config/xcu/header_profiles.csv).
const float krEntityRange       = 20.0f;                                // no reader found
const float krRaceTimeLimit     = 1800.0f;                              // 0x003A5FF0 half an hour
const float krLongRaceTimeLimit = 2400.0f;                              // 0x003A5FF4
inline float UnplacedConstants519(float r) { return r * krEntityRange; }
#include "core/inobject.h"
#include <string.h>
#include "core/rdataconst.h"
#include <stddef.h>
#include <xtl.h>
#include "ai/airoad.h"
#include "world/worldenv.h"
#include "vehicle/vehiclesim.h"
#include "core/conv.h"
#include "debug/entitymgr.h"
#include "debug/entitymgr_types.h"
#include "debug/entitylayout.h"
#include <new>
#include "app/racetask.h"
#include "assets/idlist.h"
#include "cg1/cgsid.h"
#include "cg1/raceclock.h"
#include "game/racers.h"
#include "game/raceobj.h"
#include "game/input.h"
#include "render/graphicsmgr.h"
#include "world/staticworld.h"
#include "world/worldstream.h"
#include "vehicle/netsnapshot.h"
#include "race/flowrecord.h"
#include "world/environment.h"
#include "render/lightvolume.h"
#include "cg1/math_001.h"
#include "physics/physicsdebug.h"
#include "rw/rwcore.h"
#include "app/feloadtask.h"
#include "gamemodes/modec.h"
#include "game/eventrequest.h"
#include "frontend/feview.h"
#include "net/netsession_min.h"         // g_netSession
#include "gamemodes/statustable_aae48.h"

template <class T>
static __forceinline T &Field(void *base, int offset)
{
    return *(T *)((char *)base + offset);
}

// Offsets inside the entity manager (0x60EA00).
enum
{
    kMgrName        = 0x1984,       // wchar_t[16]
    kMgrNumRacers   = 0x12B7C0,
    kMgrRacers      = 0x12B7D0,     // CRacer[], stride 0x27E0
    kMgrNumViews    = 0x12B79C,
    kMgrViews       = 0x12B7A8,     // pointers to per-view records (+0x18F8 = begin-frame flag)
};
#define g_meshRenderer IN_OBJECT(g_world, 0x12adb0, CMeshRenderer *)  // 0x007397B0 (g_flowRecords[2])
#define g_numLocalRacers IN_OBJECT(g_world, 0x12b7c0, int *)  // 0x0073A1C0
#include "render/water.h"
#include "gamemodes/gamemode.h"
#include <math.h>
#include "core/maths.h"
#include <stdlib.h>
#include "race/playerflow.h"
#include "render/radialblur.h"
#include "vehicle/vehiclesim.h"
#include "game/locks.h"
#include "world/trafficnet.h"
#include "world/worldenv.h"
#include "ai/aiavoidance.h"
#include "vehicle/vehiclemodel.h"
#include "physics/corona.h"
#include "render/flare.h"
#include "hud/hudwidget.h"
#include <math.h>
#include "audio/audiogame.h"
#include "vehicle/raceresults.h"
#include "world/trackbloom.h"
#include "cg1/unicode.h"
#define g_audioGame40E120 IN_OBJECT(g_vehicleAudioMgr, 0, CAudioGame *)  // 0x0040E120
#define g_raceMode4D5370 IN_OBJECT(g_game, 0x2e1d0, void **)  // 0x004D5370 (g_game's current mode)
#define g_mode4D4290 IN_OBJECT(g_game, 0x2d0f0, char (*)[])  // 0x004D4290
#include "core/textbank.h"                                      // g_textBank 0x004D532C
#include "world/worldenv.h"
#include "hud/hudwidget.h"
#include "audio/audiogame.h"
#include "world/trackbloom.h"
#define g_audioGame40E120 IN_OBJECT(g_vehicleAudioMgr, 0, CAudioGame *)  // 0x0040E120
#define g_flow4CFB20 IN_OBJECT(g_game, 0x28980, char (*)[])  // 0x004CFB20 (player flows, stride 0xC50)
#include "vehicle/surfaces.h"
#include "camera/cameratuning.h"
#include "world/texanim.h"
#include "physics/corona.h"
#include "render/water.h"
#include "fx/racertags.h"
#include "vehicle/vehiclemodelset.h"
#include "app/appstate.h"
#include "cg1/twod.h"
#include <math.h>
#include "render/water.h"                                                           // RenderEnvCube 0x0003FA20, RenderLobbyCube 0x0003FEE0
#include "world/trafficnet.h"                                      // RenderTraffic 0x001A4710 (src/world/trafficmodels.cpp)
#include "score/scoreshadow.h"
#include "core/vec2.h"

// FUNCTION: 0x001a98f0
// Copies a wide-character name (15 characters at most, always terminated) into the manager.
void EntityMgr_SetName(CB3World *mgr, const short *src)
{
    short *dst = &Field<short>(mgr, kMgrName);
    short *end = dst + 15;
    *dst = *src;
    while (dst < end) {
        if (*src == 0)
            return;
        src++;
        dst++;
        *dst = *src;
    }
    *end = 0;
}
// The header's CEntTypeE (opaque bytes) constructs the body in place through this.
inline void EntityMgr_InitBuffers(void *p)
{
    ((SEntTypeEBody *)p)->SEntTypeEBody::SEntTypeEBody();
}

// FUNCTION: 0x001a9930 ??0SEntityLayout@@QAE@XZ
SEntityLayout::SEntityLayout()
{
}

// q30x: the cars' virtual functions, written out (vehicle/cartables.h says why).
extern const SPropCarTable g_vtPropCar40 = {                                        // 0x003B1108
    CAR_SLOT(CVtCar::Func_106D00), CAR_SLOT(CVtCar::ResetTarget), CAR_SLOT(CVtCar::Arm), CAR_SLOT(CVtCar::SetFlagAndReset),
    CAR_SLOT(CVtCar::Func_1072A0), CAR_SLOT(SVehicleFlags::Func_1A98C0) };
extern const SPropCarTable g_vtPropCar20 = {                                        // 0x003B1120
    CAR_SLOT(CVehicle::Func_11A330), CAR_SLOT(CVehicle::ClearTarget), CAR_SLOT(CVtCar::Arm), CAR_SLOT(CVtCar::Reset),
    CAR_SLOT(CVehicle::Func_11A490), CAR_SLOT(SVehicleFlags::Func_1A98C0) };
extern const SCarTable g_vtCarBase = {                                              // 0x003B1188
    CAR_SLOT(CVehicle::CrashStep), CAR_SLOT(SCarNoSlot::None), CAR_SLOT(C_vt_003B1188::Arm), CAR_SLOT(C_vt_003B1188::Reset),
    CAR_FREE(CarGatherContacts), CAR_SLOT(SVehicleFlags::Func_1A98D0) };
extern const SPoolCarTable g_vtPoolCar = {                                          // 0x003B11EC
    CAR_FREE(PoolCarUpdate), CAR_SLOT(C_vt_003B11EC::Func_1213A0), CAR_SLOT(C_vt_003B1188::Arm), CAR_SLOT(C_vt_003B11EC::Func_1213B0),
    CAR_FREE(CarGatherContacts), CAR_SLOT(SVehicleFlags::Func_1A98D0) };

// ---- 0x1A99F0: the constructor of the manager's CEntTypeE block (this=EBX; 0xEE950 bytes at +0x3C910) ----
// Only the embedded vehicle-record classes are constructed: 2 + 5 + 5 + 0x40 objects of one wheel-bearing
// base class (vtable 0x3B1188 while its arrays are built), then 0x20 + 0x40 plain vtable-only records.
// 0x1A9C40 (return this) is the element constructor handed to the vector constructor iterator.
// FUNCTION: 0x001a99f0 ??0SEntTypeEBody@@QAE@XZ (this=EBX; the member arrays are declared in debug/entitymgr_types.h)
SEntTypeEBody::SEntTypeEBody()
{
}

// FUNCTION: 0x001a9c40
SVehicleFlags *SVehicleFlags::Func_1A9C40()
{
    return this;
}

// ---- light-volume / debug-draw helpers (0x1AABD0-0x1AD797; placeholder names) ----
extern D3DSurface *g_effectTarget;              // 0x004A1D04 (render/render_004.cpp)

struct CVehicleBank;
void __stdcall Func_110280(CVehicleBank *bank);         // 0x00110280 (src/vehicle/surfaces.cpp)
void BuildEffectDome(int pass);                         // 0x00032020 (src/render/render_004.cpp)
extern CB3EffectsManager g_effectsManager;                                  // 0x005A9A00
extern D3DVertexBuffer *g_effectVB;                     // 0x004A1CF8
extern int   g_effectDrawArg;                           // 0x004A1CFC
extern int   g_effectDrawArg2;                          // 0x004A1D00
extern char  g_45BC18[];                                // 0x0045BC18 (placeholder)
extern char  g_45C698[];                                // 0x0045C698 (placeholder)
extern int   g_45D120;                                  // 0x0045D120 (placeholder)
extern int   g_45D124;                                  // 0x0045D124 (placeholder)
struct IEntReset { virtual void Reset() = 0; };         // the object at +0x12B260, slot 0

// FUNCTION: 0x001a9c50 ?Construct@CB3World@@QAEXXZ (h13v 203 -> 0: the harness links the real d3d8ltcg.lib (203 -> 81); `late`, `track` and `snap` are named sub-object pointers, which keeps their stores in source order; ResetAIDriver takes the car's index and ignores it, which keeps the loop counters the game counts up although nothing reads them (17 -> 0). Before:frame 0x24 vs ours 0x14 and zero-register homes: the game keeps two zero registers (ESI before the ResetAll call, EDI after it, the loop counters on the stack) where ours reuses ESI/EDI and keeps the counters in registers; ours also schedules the 0x12b258/0x12b25c zero stores before the 0x12b164/0x12b250 stores; the game inlines D3DDevice_CreateVertexBuffer2 (XMemAlloc at 0x1A9F98) where the harness stands it in as a call; tried: 1 compile only, written from the disassembly)
void CB3World::Construct()
{
    CONV_STACK_THIS();
    char *m = (char *)this;
    char *track = m + 0x12B790;             // the loaded track's id and the car counts
    Field<int>(track, 0x00) = 0;
    Field<int>(track, 0x04) = 0;
    Field<char>(track, 0x08) = 0;
    Field<char>(track, 0x09) = 0;
    Field<int>(track, 0x0C) = 0;
    Field<int>(track, 0x14) = 0;
    Field<char>(m, 0x12ADB0) = 0;
    Field<int>(m, 0x12ADB4) = 0;
    Field<int>(m, 0x12ADBC) = 0;
    Field<int>(m, 0x12ADB8) = 1;            // g_flowRecords[2] state (0x7397B8)
    ((CWorldStream *)(m + 0x12ADC8))->Reset();
    ((CWorldStream *)(m + 0x12AF94))->Reset();
    memset(m + 0x12B170, 0, 0x13 * 4);
    memset(m + 0x12B1BC, 0, 0x23 * 4);
    int *late = &Field<int>(m, 0x12B258);
    Field<char>(m, 0x12B164) = 1;
    Field<int>(m, 0x12B250) = 1;
    late[0] = 0;
    late[1] = 0;
    ((CB3TrafficSystem *)(m + 0x4DE0))->ResetAll();
    Field<float>(m, 0x3C864) = 0.25f;
    Field<float>(m, 0x3C868) = 0.6f;
    Field<float>(m, 0x3C86C) = 0.6f;
    Field<float>(m, 0x3C870) = 0.6f;
    Field<float>(m, 0x3C874) = 0.6f;
    Field<float>(m, 0x3C878) = 0.0833f;                 // .rdata 0x3B17C0
    Field<float>(m, 0x3C87C) = 1.0f;
    Field<char>(m, 0x3C860) = 0;
    Field<int>(m, 0x3C880) = 0;
    Field<char>(m, 0x3C2F4) = 0;
    Field<int>(m, 0x3C2F0) = 0;
    char *snap = m + 0x3C8E8;               // the snapshot buffer
    int lock = g_statusTable.m_rec064.TryAcquire(g_statusTable.mode);
    Field<int>(m, 0x3C900) = lock;
    int pad = g_statusTable.m_rec064.size;
    Field<int>(m, 0x3C8EC) = lock;
    Field<int>(m, 0x3C8F0) = lock;
    Field<int>(m, 0x3C8F4) = lock;
    Field<int>(snap, 0x00) = 0;
    Field<int>(snap, 0x10) = pad;
    Field<int>(snap, 0x14) = 0;
    Field<int>(m, 0x3C904) = 0;
    Field<int>(m, 0x3C908) = 0;
    Field<char>(m, 0x3C90C) = 0;
    Func_110280((CVehicleBank *)(m + 0x3C910));
    ((CB3GameData *)(m + 0x1265C0))->Reset();
    IEntReset *ent = (IEntReset *)(m + 0x12B260);
    Field<int>(m, 0x128C74) = 0;
    Field<int>(m, 0x128C78) = 0;
    Field<int>(m, 0x128C7C) = 0;
    Field<short>(m, 0x128C84) = 0;
    Field<char>(m, 0x128C86) = 0;
    Field<int>(m, 0x128C80) = 0;
    Field<int>(m, 0x128C8C) = 0;
    Field<int>(m, 0x128C88) = 0;
    ent->Reset();
    ((CFlowRecord *)(m + 0x128D10))->Setup();
    ((CFlowRecord *)(m + 0x129D60))->Setup();
    Field<int>(m, 0x12B7A8) = 0;
    Field<int>(m, 0x12B7AC) = 0;
    Field<int>(m, 0x12B7B0) = 0;
    Field<int>(m, 0x12B7B4) = 0;
    Field<int>(m, 0x12B7B8) = 0;
    Field<int>(m, 0x12B7BC) = 0;
    for (int i = 0; i < 0x40; i++)
        Field<int>(m, 0x2C + i * 8) = i;
    Field<int>(m, 0x12B7C0) = 1;
    Field<int>(m, 0x12B7C4) = 0;
    Field<int>(m, 0x12B7C8) = 0;
    Field<char>(m, 0x144333) = 0;
    Field<char>(m, 0x144332) = 0;
    Field<char>(m, 0x144380) = 0;
    Field<char>(m, 0x144381) = 0;
    for (int i = 0; i < 2; i++) {
        char *r = m + 0x12B7D0 + i * 0x27E0;
        Field<int>(r, 0x27D0) = i;
        ResetAIDriver((CB3AICar *)r, i);
        Field<int>(r, 0x1920) = 0;
        Field<char>(r, 0x27D9) = 0;
        Field<char *>(r, 0x1348) = r + 0x2480;
    }
    for (int i = 0; i < 5; i++) {
        char *a = m + 0x130790 + i * 0x2470;
        ResetAIDriver((CB3AICar *)a, i);
    }
    for (int i = 0; i < 5; i++) {
        char *d = m + 0x13BDC0 + i * 0x1AB0;
        ResetModelState((CB3AICar *)d);
        Field<int>(d, 0x1A9C) = i;
        Field<int>(d, 0x1920) = 2;
        Field<int>(d, 0x1A98) = 0;
    }
    Field<int>(m, 0x144334) = -1;
    Field<int>(m, 0x144338) = -1;
    Field<int>(m, 0x14433C) = -1;
    Field<int>(m, 0x144340) = -1;
    Field<int>(m, 0x144344) = -1;
    g_effectsManager.Construct();
    g_45D120 = 0x540;
    g_45D124 = 0;
    g_effectVB = D3DDevice_CreateVertexBuffer2(0x41C0);
    g_effectDrawArg = (int)g_45BC18;
    g_effectDrawArg2 = (int)g_45C698;
    BuildEffectDome(1);
    BuildEffectDome(0);
    g_effectTarget = D3DDevice_CreateSurface2(0x40, 0x20, D3DUSAGE_RENDERTARGET, D3DFMT_A8R8G8B8);
    InitFlareQuad();
    CVec4 &dir = Field<CVec4>(&g_environment, 0x80);    // the sun direction, normalised in place
    dir.x = 1.0f;
    dir.y = 1.0f;
    dir.z = 1.0f;
    g_environment.m_130 = -1;
    Field<int>(&g_environment, 0x140) = 1;
    Field<int>(&g_environment, 0x148) = 0;
    dir.Normalise();
    Field<int>(m, 0x00) = 0;
    Field<int>(m, 0x04) = 0;
    Field<int>(m, 0x08) = 0;
    Field<int>(m, 0x0C) = 0;
    Field<int>(m, 0x10) = 0;
    Field<int>(m, 0x14) = g_frameCount;
    Field<int>(m, 0x18) = 1;
    Field<int>(m, 0x24) = 1;
    Field<char>(m, 0x28) = 0;
    Field<float>(m, 0x1C) = 0.0f;
    Field<float>(m, 0x20) = 0.0f;
    g_hudManager.Construct();
    Field<int>(m, 0x144384) = 1;
}
struct SCrashTableInit;
struct SStreamCopy;
struct CTrafficWorldView;
bool __stdcall Func_10C5F0(SCrashTableInit *table);             // 0x0010C5F0
bool Func_18CBC0(SStreamCopy *self);                            // 0x0018CBC0 (self=EAX)
bool ResetEntityTable(CVehicleBank *bank);                      // 0x00110420 (bank=EBX; returns true)
void __stdcall UpdateTrafficSections(CTrafficWorldView *world, int a, int b);   // 0x001A28B0
bool __stdcall FxInit17EE00(CB3EffectsManager *fx);                     // 0x0017EE00
bool EntityMgr_LoadRaceFlow();                                  // 0x00167220 (not decompiled)
bool EntityMgr_ResetPlayerFlow(void *flow);                     // 0x001674B0 (flow=ESI; race_003.cpp; returns true)
void EntityMgr_ComputeBounds(CB3World *mgr);                  // 0x001AB1A0 (mgr=EAX; not decompiled)
#define g_racerNames4CFAD4 IN_OBJECT(g_game, 0x28934, short (*)[])  // 0x004CFAD4 (stride 0x24 bytes)
#define g_flow4CFB20 IN_OBJECT(g_game, 0x28980, char (*)[])  // 0x004CFB20 (player flows, stride 0xC50)
#define g_name57C398 IN_OBJECT(g_netSession, 0x9a18, char (*)[])  // 0x0057C398
extern char  g_name3B1268[];                                    // 0x003B1268
struct IFlowNotify { virtual void S0(); virtual void S1(); virtual void S2(); virtual void Notify(int a, int b) = 0; };
struct IViewPrepare { virtual bool Prepare() = 0; };
struct IEntResetB { virtual void S0(); virtual void Finish() = 0; };
struct IViewOwner { virtual void S0(); virtual void S1(); virtual const char *Name() = 0; };

static __forceinline void SetViewName(char *view, const char *utf8)
{
    Utf8ToUnicode(utf8, (UTF16 *)(view + 0x1984), 0x10);
}

struct SLoadCounter                     // CB3World +0x3C8E8 (placeholder names)
{
    int      m_0;
    unsigned m_4;                       // current
    unsigned m_8;                       // last
    unsigned m_C;                       // peak
    int      m_10[3];
    int      m_1C, m_20;
    char     m_24;
};

// FUNCTION: 0x001aa100 ?EntityMgr_LoadStep@@YG_NPAVCB3World@@@Z (h18v 6 -> MATCH)
// h15v: the player count and table are g_netSession's members (0x1AA1C0, 0x1AA1D2); as globals of their own they scored 103 in the
// whole-program link, where a store through a player pointer could not change the count. Now 6 there too.
// h13v 368 -> 6: the track test (0x12B790) written out at each use, not a bool local; Start(true) / Start(false) in
// two arms; the five -1 -> 0 fields one by one; SetViewName expanded; the peak and busy fields of the 0x3C8E8 counter
// through pointers. Left: the last-value store (0x3C8F0) one row early (41 orders tried) and address-only rows.
// Callee stand-ins: harness/debug/entitymgr.prepare.cpp. esc163: entry pushes now as the game's (all four before the
// g_feFlag test) with both alignment halves: CONV_ALIGN_NEED() here AND the aligned driver caller FrameStepAligned
// (game caller 0x165F0 is ALIGNED); either alone stays 377. EntityMgr_ComputeBounds is realign16, not W, so it does
// not make this NEED. The two 0x12B790 tests as one CgsID (64-bit) compare give the game's `mov [790]; or [794]`
// order: 377 -> 368.
bool __stdcall EntityMgr_LoadStep(CB3World *mgr)
{
    CONV_ALIGN_NEED();
    char *m = (char *)mgr;
    if (g_feFade.m_carSlotsWait)
        return false;
    int &state = Field<int>(m, 0x144384);
    switch (state) {
    case 1: case 0x17: case 0x18:
        ((IFlowNotify *)g_flow4CFB20)->Notify(0xE, 0);
        ((IFlowNotify *)(g_flow4CFB20 + 0xC50))->Notify(0xE, 0);
        ((CRaceClock *)m)->Init();
        Field<int>(m, 0x12B7A0) = 0;
        state = 2;
    case 2:
        state = 3;
    case 3:
        if (!((CB3GameData *)(m + 0x1265C0))->Prepare())
            return false;
        state = 4;
    case 4:
        if (!g_audioGame40E120.Func_13EA20())
            return false;
        state = 5;
    case 5:
        for (int i = 0; i < g_netSession.m_numPlayers; i++)
            if (g_netSession.m_players[i])
                ((char *)g_netSession.m_players[i])[0x5D5] = 1;
        for (int i = Field<int>(m, 0x12B7A0); i < Field<int>(m, 0x12B79C); i++) {
            IViewPrepare *v = Field<IViewPrepare *>(m, 0x12B7A8 + Field<int>(m, 0x12B7A0) * 4);
            if (!v->Prepare())
                return false;
            Field<int>(m, 0x12B7A0)++;
        }
        state = 6;
    case 6:
        if (Field<CgsID>(m, 0x12B790) == 0) {
            if (g_raceMode4D5370 != (void *)g_mode4D4290) {
                char *a = m + 0x130790, *b = m + 0x132C00;
                Field<char *>(m, 0x12B7AC) = b;
                Field<char *>(m, 0x12B7A8) = a;
                a[0x19BC] = 0;
                Field<char *>(m, 0x12B7AC)[0x19BC] = 1;
            }
            goto finish;
        }
        ((CRaceResults *)(m + 0x126B50))->Init();
        if (Field<char>(m, 0x144380)) {
            Field<char>(m, 0x12DFA9) = 1;
            Field<char>(m, 0x130789) = 1;
        }
        state = 7;
    case 7:
        if (!g_environment.LoadStep())
            return false;
        state = 8;
    case 8: {
        int sum = 0;
        for (int i = 0; i < Field<int>(m, 0x12B760); i++) {
            char *e = m + 0x22C + i * 0x4C;
            char *src = Field<char *>(e, 0);
            Field<short>(e, 4) = (short)sum;
            Field<unsigned char>(e, 0x48) = 0;
            Field<unsigned char>(e, 0x49) = 0;
            Field<unsigned char>(e, 0x46) = 0xFF;
            Field<unsigned char>(e, 0x47) = (unsigned char)i;
            sum += Field<int>(src, 0x10);
        }
        state = 9;
    }
    case 9:
        if (!UpdateTrackBloom((CTrackBloom *)(m + 0x12ADB0)))
            return false;
        state = 0xA;
    case 0xA:
        state = 0xB;
    case 0xB:
        state = 0xC;
    case 0xC:
        if (!Func_10C5F0((SCrashTableInit *)(m + 0x3C2E8)))
            return false;
        state = 0xD;
    case 0xD:
        if (!((CB3TrafficSystem *)(m + 0x4DE0))->UpdateLoad())
            return false;
        state = 0xE;
    case 0xE:
        if (!EntityMgr_LoadRaceFlow())
            return false;
        state = 0xF;
    case 0xF:
        if (!((CStreamPool *)(m + 0x12B160))->Open(Field<CgsID>(m, 0x12B790)))
            return false;
        state = 0x10;
    case 0x10:
        if (g_numLocalRacers == 2) {
            if (!((CWorldStream *)(m + 0x12ADC8))->Start(true, 0))
                return false;
        } else {
            if (!((CWorldStream *)(m + 0x12ADC8))->Start(false, 0))
                return false;
        }
        state = 0x11;
    case 0x11:
        if (g_numLocalRacers == 2 && !((CWorldStream *)(m + 0x12AF94))->Start(true, 1))
            return false;
        Field<char>(m, 0x12B164) = 0;
        state = 0x12;
    case 0x12:
        if (!Func_18CBC0((SStreamCopy *)(m + 0x128C74)))
            return false;
        state = 0x13;
    default:
        break;
    }
finish:
    {
        SLoadCounter *c = (SLoadCounter *)(m + 0x3C8E8);
        unsigned *peak = &c->m_C;
        char flag = Field<char>(m, 0x144332);
        int *busy = &c->m_1C;
        *busy = 0;
        // h18v: the last value is stored in each arm; the game's one store sits between the compare and the branch
        if (c->m_4 > *peak) {
            c->m_8 = c->m_4;
            *peak = c->m_4;
        } else
            c->m_8 = c->m_4;
        if (!flag) {
            *peak = c->m_4;
            c->m_20 = 0;
        }
        c->m_24 = flag;
    }
    ((IEntResetB *)(m + 0x12B260))->Finish();
    Field<char>(m, 0x144333) = Field<char>(m, 0x144332);
    Field<int>(m, 0x12B78C) = 0;
    for (int i = 0; i < Field<int>(m, 0x12B79C); i++) {
        char *view = Field<char *>(m, 0x12B7A8 + i * 4);
        switch (Field<int>(view, 0x1920)) {
        case 0:
            if (g_fe_5A3759)
                SetViewName(view, g_name57C398);
            else
                EntityMgr_SetName((CB3World *)view, g_racerNames4CFAD4 + Field<int>(view, 0x27D0) * 0x12);
            break;
        case 1: {
            // text ids 0x2FC.. (the bank's string table at +0x0C, 0xBF0 bytes in)
            EntityMgr_SetName((CB3World *)view,
                              (const short *)g_textBank->strings[i - Field<int>(m, 0x12B7C0) + 0x2FC]);
            break;
        }
        case 2:
            SetViewName(view, Field<IViewOwner *>(view, 0x1A98)->Name());
            break;
        case 3:
            SetViewName(view, g_name3B1268);
            break;
        }
    }
    if (Field<CgsID>(m, 0x12B790) != 0) {           // a track is loaded
        ResetEntityTable((CVehicleBank *)(m + 0x3C910));
        g_hudManager.Setup();
    }
    for (int i = 0; i < g_netSession.m_numPlayers; i++)
        if (g_netSession.m_players[i])
            ((char *)g_netSession.m_players[i])[0x5D5] = 0;
    if (Field<CgsID>(m, 0x12B790) != 0) {
        int a = 0;
        if (Field<int>(m, 0x126B20))
            a = Field<int>(Field<char *>(m, 0x126B2C), 0x3EC);
        UpdateTrafficSections((CTrafficWorldView *)(m + 0x4DE0), (int)(m + 0x126948), a);
    }
    FxInit17EE00(&g_effectsManager);
    if (Field<int>(m, 0x144334) == -1)
        Field<int>(m, 0x144334) = 0;
    if (Field<int>(m, 0x144338) == -1)
        Field<int>(m, 0x144338) = 0;
    if (Field<int>(m, 0x14433C) == -1)
        Field<int>(m, 0x14433C) = 0;
    if (Field<int>(m, 0x144340) == -1)
        Field<int>(m, 0x144340) = 0;
    if (Field<int>(m, 0x144344) == -1)
        Field<int>(m, 0x144344) = 0;
    if (Field<CgsID>(m, 0x12B790) != 0)
        for (int i = 0; i < Field<int>(m, 0x12B7C0); i++)
            EntityMgr_ResetPlayerFlow(g_flow4CFB20 + i * 0xC50);
    Field<int>(m, 0x12B7A4) = 0;
    for (int i = 0; i < Field<int>(m, 0x12B79C); i++)
        if (Field<int>(Field<char *>(m, 0x12B7A8 + i * 4), 0x16C8))
            Field<int>(m, 0x12B7A4)++;
    EntityMgr_ComputeBounds(mgr);
    state = 0x17;
    return true;
}
void TrafficUpdate_1A20F0(void *traffic);                       // 0x001A20F0 (traffic=EBX; not decompiled)
void __stdcall EntityBankUpdate_110AF0(void *bank, float dt);   // 0x00110AF0 (ret 8; not decompiled)
void __stdcall FxUpdate_1839E0(CB3EffectsManager *fx);                  // 0x001839E0 (fx=EBX and on the stack, ret 4; not decompiled)
void FxContactsAddAll();                                        // 0x0017AAC0 (src/fx/fx_001.cpp)
struct CRetireView;                                             // defined in vehicle/surfaces.cpp
void RetireFinishedSlots(CRetireView *bank);                    // 0x00111850 (bank=ESI; vehicle/surfaces.cpp)
struct IEntUpdate { virtual void v0(); virtual void Update(); };   // the entities at +0x12B7A8, slot 1

// Paused: keeps one player's pads' timestamps current (the game expands it once per player, AL = 0 then 1).
static __forceinline void EntityMgr_TouchPads(char player)
{
    CPad *pads[kNumPads];
    g_game.input.GetPads(pads, player);
    CPad **p = pads;
    for (int i = 0; i < kNumPads; i++, p++)
        if (*p)
            Field<float>(*p, 0x184) = g_timeNow;
}
void EntityMgr_Clock(CB3World *mgr);
void EntityMgr_RetireLate(CB3World *mgr);

// FUNCTION: 0x001aa720 ?Update@CB3World@@ (h13v 181 -> MATCH: `bool paused = a || b; if (paused) .. else ..` lays the paused block first, where `if (a || b)` and its inverse both lay it second; TouchPads expanded twice; the callee stand-ins have the game's conventions (entitymgr.updcallees.cpp), CEnvironment::Update this=EBX. History: p561 promoted draft from the disassembly; esc163: CONV_ALIGN_NEED() here + the aligned driver caller UpdateCurrentAligned (game caller 0x17060 pads) = the game's entry pushes (235 -> 224; either half alone 235); GetPads / CEnvironment::Update / CTexAnimator::Update stand-ins (harness/debug/entitymgr.update.cpp, were undefined externals) 224 -> 203; pointer-walk pad loop 183; 64-bit `!Field<__int64>(0x12B790)` test gives the game's `mov edx,[790]; or edx,[794]` (an int `a | b` loads 794 first in either order) 181. Left: this in EBX (game EBP) because the CEnvironment::Update stand-in takes ESI (game EBX: two live volatiles did not move it); the game unrolls the 2-player pad loop (AL = 0 then 1; an inline helper called twice gives that shape but scores 191) and lays the paused block first (an inverted `if` compiles the same); best score 181)
void CB3World::Update()
{
    CONV_STACK_THIS();
    CONV_ALIGN_NEED();
    char *m = (char *)this;
    bool paused = Field<char>(m, 0x144331) || Field<char>(m, 0x144330);
    if (paused) {
        // Keep the pads' timestamps current.
        EntityMgr_TouchPads(0);
        EntityMgr_TouchPads(1);
    } else {
        g_environment.Update(Field<float>(m, 0x1C));
        ((CTexAnimator *)0)->Update((CTexAnimOwner *)(m + 0x12ADB0));
    }
    if (!Field<CgsID>(m, 0x12B790))
        return;
    if (g_game.feLocalPlayer == -1)
        EntityMgr_Clock(this);
    if (Field<char>(m, 0x144331) || Field<char>(m, 0x144330))
        return;
    for (int i = 0; i < Field<int>(m, 0x12B79C); i++)
        Field<IEntUpdate *>(m, 0x12B7A8 + i * 4)->Update();
    UpdateRaceResults((CRaceResults *)(m + 0x126B50));
    TrafficUpdate_1A20F0(m + 0x4DE0);
    ((CB3GameData *)(m + 0x1265C0))->Update();
    EntityBankUpdate_110AF0(m + 0x3C910, Field<float>(m, 0x1C));
    g_effectsManager.EndUpdate();
    for (int i = 0; i < Field<int>(m, 0x12B79C); i++)
        Field<SFxCrashCarEx *>(m, 0x3C98C + i * 0x30)->UpdateEffects(&g_effectsManager);
    for (int i = 0; i < Field<int>(m, 0x12359C); i++)
        FxCrashUpdate(&g_effectsManager, Field<SFxCrashCar *>(m, 0x123490 + i * 4));
    FxUpdate_1839E0(&g_effectsManager);
    g_effectsManager.Func_17F360();
    ((CFlowRecord *)(m + 0x128D10))->Func_164FB0(Field<float>(m, 0x1C));
    ((CFlowRecord *)(m + 0x129D60))->Func_164FB0(Field<float>(m, 0x1C));
    FxContactsAddAll();
    RetireFinishedSlots((CRetireView *)(m + 0x3C910));
    EntityMgr_RetireLate(this);
}

// FUNCTION: 0x001aa920
void EntityMgr_Clock(CB3World *mgr)
{
    bool ready = ((CWorldStream *)((char *)mgr + 0x12ADC8))->Follow();
    if (g_numLocalRacers == 2) {
        if (!((CWorldStream *)((char *)mgr + 0x12AF94))->Follow())
            ready = false;
    }
    bool waiting = !ready;
    Field<bool>(mgr, 0x144331) = waiting;
    CRaceClock *clock = (CRaceClock *)mgr;
    if (waiting) {
        if (clock->m_running) {
            clock->Update();
            clock->m_running = false;
        }
    } else if (!Field<bool>(mgr, 0x144330) && !clock->m_running) {
        clock->Update();
        clock->m_running = true;
    }
}
struct CPlayerFlow;
void CPlayerFlow_Stop(CPlayerFlow *f);                          // 0x00167AA0 (f=ESI; src/race/race_003.cpp)
void __stdcall TrafficReset_1A1E10(void *traffic);              // 0x001A1E10 (traffic on the stack; not decompiled)
extern int g_replayCameraBase;  // 0x0047A134
#define g_raceCamData47A134 IN_OBJECT(g_replayCameraBase, 0, char **)  // 0x0047A134 (src/race/race_003.cpp)
extern int   g_raceCamStep;                                     // 0x0047A12C
extern int   g_5B93A4, g_5C74F4, g_5D5644, g_5E3794, g_5E38BC;  // 0x005B93A4.. (placeholders)
extern int   g_5E39AC, g_5E3A9C, g_5E3B8C, g_5E3C7C, g_5E3D6C;  // ..0x005E3D6C
struct IEntRelease { virtual void v0(); virtual void v1(); virtual void Release(); };   // the entities at +0x12B7A8, slot 2

// FUNCTION: 0x001aa990 EntityMgr_Release (CB3World::Release; mgr=EAX)
// Releases the world: stops the clock, releases the live entities and the environment; with a track loaded
// also the player flows, the race camera data, the track bloom, the streams, the entity pools and traffic,
// the lighting, the HUD and the game audio.
void EntityMgr_Release(CB3World *mgr)
{
    char *m = (char *)mgr;
    Field<int>(m, 0x144384) = 0x18;
    CRaceClock *clock = (CRaceClock *)m;
    if (clock->m_running) {
        clock->Update();
        clock->m_running = false;
    }
    for (int i = 0; i < Field<int>(m, 0x12B79C); i++)
        Field<IEntRelease *>(m, 0x12B7A8 + i * 4)->Release();
    for (int i = 0; i < 6; i++)
        Field<int>(m, 0x12B7A8 + i * 4) = 0;
    Field<int>(m, 0x12B79C) = 0;
    Field<int>(m, 0x12B7A4) = 0;
    ((CB3GameData *)(m + 0x1265C0))->Shutdown();
    if (!(Field<int>(m, 0x12B794) | Field<int>(m, 0x12B790)))
        return;
    for (int i = 0; i < Field<int>(m, 0x12B7C0); i++)
        CPlayerFlow_Stop((CPlayerFlow *)(g_flow4CFB20 + i * 0xC50));
    if (g_raceCamData47A134) {
        UnregisterCamTuning(g_raceCamData47A134 + 0x2C30);
        g_statusTable.m_rec054.busy = 2;
        g_raceCamStep = 0;
        g_raceCamData47A134 = 0;
    }
    if (g_statusTable.mode == 2)
        g_statusTable.m_rec814.busy = 2;
    else
        g_statusTable.m_rec354.busy = 2;
    Field<int>(m, 0x128C74) = 0;
    Field<int>(m, 0x128C78) = 0;
    Field<int>(m, 0x128C7C) = 0;
    Field<short>(m, 0x128C84) = 0;
    Field<char>(m, 0x128C86) = 0;
    Field<int>(m, 0x128C80) = 0;
    Field<int>(m, 0x128C8C) = 0;
    Field<int>(m, 0x128C88) = 0;
    ResetTrackBloom((CTrackBloom *)(m + 0x12ADB0));
    ((CWorldStream *)(m + 0x12ADC8))->Stop();
    ((CWorldStream *)(m + 0x12AF94))->Stop();
    ((CStreamPool *)(m + 0x12B160))->Close();
    Field<int>(m, 0x12B258) = 0;
    Field<int>(m, 0x12B25C) = 0;
    Field<int>(m, 0x12B790) = 0;
    Field<int>(m, 0x12B794) = 0;
    Field<char>(m, 0x12B798) = 0;
    Field<char>(m, 0x12B799) = 0;
    ReleasePools((CPoolTableView *)(m + 0x3C910));
    TrafficReset_1A1E10(m + 0x4DE0);
    for (int i = 0; i < Field<int>(m, 0x12B760); i++) {
        Field<char>(m, 0x274 + i * 0x4C) = 0;
        Field<char>(m, 0x275 + i * 0x4C) = 0;
        Field<unsigned char>(m, 0x272 + i * 0x4C) = 0xFF;
        Field<unsigned char>(m, 0x273 + i * 0x4C) = 0xFF;
        Field<short>(m, 0x230 + i * 0x4C) = 0;
    }
    g_environment.ResetLighting();
    g_5B93A4 = 0; g_5C74F4 = 0; g_5D5644 = 0; g_5E3794 = 0; g_5E38BC = 0;
    g_5E39AC = 0; g_5E3A9C = 0; g_5E3B8C = 0; g_5E3C7C = 0; g_5E3D6C = 0;
    g_hudManager.Shutdown();
    g_audioGame40E120.Release();
}
extern D3DSurface *g_effectSavedTarget;         // 0x004A1D08
extern D3DSurface *g_effectSavedTarget;                             // 0x004A1D08

// FUNCTION: 0x001aabd0
// Frees the tuning slots and resets the effect render targets (this=ESI).
void EntityMgr_ResetEffects(CB3World *mgr)
{
    for (int i = 0; i < 6; i++) {               // (p8x)
        g_tuningBank.m_slots[i] = 0;
        g_tuningBank.m_af8[i] = 0;
    }
    Field<char>(mgr, 0x126B49) = 0;
    Field<char>(mgr, 0x126B4A) = 0;
    Field<int>(mgr, 0x126B3C) = 9;
    Field<int>(mgr, 0x126B40) = 3;
    Field<char>(mgr, 0x126B4B) = 0;
    g_statusTable.m_rec064.busy = 2;
    Field<int>(&g_environment, 0x140) = 0x19;
#pragma inline_depth(0)     // the game calls the library's function here (0x1AABD0 159 -> 0 with d3d8ltcg.lib linked)
    if (g_effectTarget)
        D3DResource_Release((D3DResource *)g_effectTarget);
    if (g_effectSavedTarget)
        D3DResource_Release((D3DResource *)g_effectSavedTarget);
#pragma inline_depth()
    Field<char>(mgr, 0x129D59) = 0;
    Field<char>(mgr, 0x12ADA9) = 0;
    Field<int>(mgr, 0x12ADB8) = 0x19;
    if (Field<CgsID>(mgr, 0x12B790) != 0) {
        Field<int>(mgr, 0x12ADD8) = 0x19;
        Field<int>(mgr, 0x12AFA4) = 0x19;
        Field<int>(mgr, 0x12B250) = 0x19;
    }
}

// ---- 0x1AACB0: the race's entity list (mgr=EAX, numOpponents=ECX, numB=EDX, numA on the stack, ret 4) ----
#define g_racerInfo4CFAD0 IN_OBJECT(g_game, 0x28930, char (*)[])  // 0x004CFAD0 (stride 0x24; the racer names are at +4)

struct SRaceEntityList                 // CB3World +0x12B79C
{
    int   count;                        // +0x12B79C
    int   m_7a0;
    int   m_7a4;                        // +0x12B7A4
    char *list[6];                      // +0x12B7A8 the live entities (player cars, opponents, network cars)
    int   numA;                         // +0x12B7C0 player cars used
    int   numB;                         // +0x12B7C4 opponents used
    int   numNet;                       // +0x12B7C8 network cars used
};

// FUNCTION: 0x001aacb0
// Fills the live entity list: numA player cars (+0x12B7D0, stride 0x27E0) then numB opponents (+0x130790,
// stride 0x2470); in a network race one entry per session player (local car or a network car at +0x13BDC0).
void __stdcall EntityMgr_StartRace(CB3World *mgr, int numB, int numOpponents, int numA)
{
    char *m = (char *)mgr;
    SRaceEntityList &e = Field<SRaceEntityList>(m, 0x12B79C);
    e.numA = 0;
    e.numB = 0;
    e.numNet = 0;
    e.count = 0;
    e.m_7a4 = 0;
    if (numOpponents > 0) {
        e.count = g_netSession.m_numPlayers;
        for (int i = 0; i < e.count; i++) {
            if (g_netSession.m_players[i]) {
                e.list[i] = m + 0x13BDC0 + e.numNet * 0x1AB0;
                e.numNet++;
            } else {
                char *local = m + 0x12B7D0;
                e.list[i] = local;
                Field<char *>(local, 0x2470) = g_racerInfo4CFAD0;
            }
            e.list[i][0x19BC] = (char)i;
        }
        e.numA = numA;
    } else {
        while (e.count < numB + numA) {
            if (e.numA < numA) {
                e.list[e.count] = m + 0x12B7D0 + e.numA * 0x27E0;
                Field<char *>(e.list[e.count], 0x2470) = g_racerInfo4CFAD0 + e.numA * 0x24;
                e.numA++;
            } else if (e.numB < numB) {
                e.list[e.count] = m + 0x130790 + e.numB * 0x2470;
                e.numB++;
            }
            int slot = e.count;
            e.list[slot][0x19BC] = (char)slot;
            e.count++;
        }
    }
    for (int i = e.count; i < 6; i++)
        e.list[i] = 0;
}

// FUNCTION: 0x001aae30
void __stdcall EntityMgr_SetTrack(CB3World *mgr, CgsID track)
{
    Field<CgsID>(mgr, 0x12B790) = track;
    if (track != 0) {
        char name[16];
        CgsIDToString(track, name);
        Field<bool>(mgr, 0x12B799) = name[3] == 'M';
        Field<bool>(mgr, 0x12B798) = g_game.trackList.IsEnabled(track);
        bool v;
        if (g_game.trackList.Find(track) < 0)
            v = true;
        else
            v = g_game.trackList.enabled[g_game.trackList.Find(track) + 0x80] != 0;
        Field<bool>(mgr, 0x12B79A) = v;
    }
}

// FUNCTION: 0x001aaee0
// Sort callback: descending by the float at +4.
int __cdecl VehicleDistanceQSortCallback(const void *a, const void *b)
{
    if (((const float *)a)[1] > ((const float *)b)[1])
        return -1;
    return 1;
}
extern char g_blurSlotTable[];                                      // 0x004D6C90
struct CModelDrawView;
void DrawModel(CModelDrawView *m);                                  // 0x18DE00 (vehiclemodel.cpp; m=ESI)
struct SCarDrawSort { char *car; float dist; };
struct SVec4Raw { int x, y, z, w; };   // dword-wise copy of the camera position (no SSE load)
int __stdcall WorldSectionAt(CWorldStream *stream, const CVec4 *pos);

// FUNCTION: 0x001aaf00 ?EntityMgr_RenderRaceCars@@YGXPAVCB3World@@HH@Z
// Draws the race cars for one view: picks the visible cars (the player's own car only while its flow can
// continue), drops the ones in hidden world sections or not in view, sorts them by distance to the camera,
// samples their section lighting and draws them with the model blur set up. The second loop tests the
// first loop's count and re-reads the field at the bottom (`n = count` in the increment: the game's shape).
void __stdcall EntityMgr_RenderRaceCars(CB3World *mgr, int player, int view)
{
    char *m = (char *)mgr;
    SCarDrawSort list[6];
    int n = Field<int>(m, 0x12B79C);
    for (int i = 0; i < n; i++) {
        char *car = Field<char *>(m, 0x12B7A8 + i * 4);
        if (Field<int>(car, 0x1920) != 0)
            list[i].car = car;
        else if (Field<int>(car, 0x27D0) != player)
            list[i].car = car;
        else
            list[i].car = g_playerFlows[player].CanContinue() ? car : 0;
    }
    for (int i = 0; i < n; n = Field<int>(m, 0x12B79C), i++) {
        char *car = list[i].car;
        if (!car)
            continue;
        CWorldStream *stream = (CWorldStream *)(m + view * 0x1CC + 0x12ADC8);
        Field<signed char>(car, 0x6A) = (signed char)WorldSectionAt(stream, (const CVec4 *)(car + 0x40));
        int section = Field<signed char>(list[i].car, 0x6A);
        if (!Field<char>(stream, 0x44))
            continue;
        if (section == -1) {
            list[i].car = 0;
            continue;
        }
        for (int j = 0; j < 0x11; j++) {
            if (Field<int>(stream, 0xC4 + j * 4) == Field<int>(stream, 0x17C + section * 4)) {
                if ((Field<unsigned char>(stream, 0x58 + j * 2) & 3) == 0)
                    list[i].car = 0;
                break;
            }
        }
    }
    for (int i = 0; i < Field<int>(m, 0x12B79C); i++) {
        char *car = list[i].car;
        if (!car)
            continue;
        PrepareTrafficView(car + 0x10, car + 0x90);
        car = list[i].car;
        if (!Field<char>(car, 0x6B) && !Field<char>(car, 0x10B2))
            list[i].car = 0;
    }
    __declspec(align(16)) SVec4Raw camRaw = Field<SVec4Raw>(Field<char *>(g_graphicsManager.m_currentView, 0x68), 0x30);
    const CVec4 &camPos = *(const CVec4 *)&camRaw;
    n = Field<int>(m, 0x12B79C);
    for (int i = 0; i < n; i++) {
        char *car = list[i].car;
        if (car)
            list[i].dist = LengthSq(Vec4Sub(Field<CVec4>(car, 0x40), camPos));
        else
            list[i].dist = 0.0f;
    }
    qsort(list, n, 8, VehicleDistanceQSortCallback);
    for (int i = 0; i < Field<int>(m, 0x12B79C); i++) {
        char *car = list[i].car;
        if (!car)
            continue;
        char *vs = m + view * 0x1CC + 0x12ADC8;
        if (Field<char>(vs, 0x44) && Field<signed char>(car, 0x6A) >= 0) {
            CWorldStream *ls = &g_worldStreams[Field<int>(vs, 0x1C)];
            ls->SampleLight(Field<signed char>(car, 0x6A), (const CVec4 *)(car + 0x40), (SLight *)(car + 0x6C), 20.0f);
        }
    }
    SetupModelBlur((SModelBlurLights *)g_blurSlotTable);
    // matching: the draw loop counts in `view`'s slot (dead by now), as the game does; a fresh counter
    // swaps the ECX/ESI reloads after CanContinue (score 6)
    for (view = 0; view < Field<int>(m, 0x12B79C); view++)
        if (list[view].car)
            DrawModel((CModelDrawView *)list[view].car);
    ResetBlurDeviceState();
}

// ---- 0x1AB1A0: the world bounds (mgr=EAX) ----
// FUNCTION: 0x001ab1a0
// Bounds of the track's AI points: the highest index used by the 0x12B778 segments (16 bytes each, a list of
// ushort pairs at +0 and a count-1 at +0xC) bounds the points at +0x12B774 (16 bytes each). Min at +0x144360, max
// at +0x144370, centre at +0x144350.
void EntityMgr_ComputeBounds(CB3World *mgr)
{
    CONV_ALIGN16_OBJ();
    char *m = (char *)mgr;
#define BOUNDS_MIN Field<CVec4>(m, 0x144360)       // written out at each use, as the game reads them
#define BOUNDS_MAX Field<CVec4>(m, 0x144370)
    if (Field<int>(m, 0x12B778) > 0) {
        int top = 0;
        for (int k = 0; k < Field<int>(m, 0x12B778); k++) {
            char *seg = Field<char *>(m, 0x12B768) + k * 0x10;
            for (int n = 0; n < Field<unsigned short>(seg, 0xC) + 1; n++) {
                top = Field<unsigned short *>(seg, 0)[n * 2] > top ? Field<unsigned short *>(seg, 0)[n * 2] : top;
                top = Field<unsigned short *>(seg, 0)[n * 2 + 1] > top ? Field<unsigned short *>(seg, 0)[n * 2 + 1] : top;
            }
        }
        const CVec4 &first = Field<CVec4 *>(m, 0x12B774)[0];
        CVec4 *lo = &BOUNDS_MIN;
        CVec4 *hi = &BOUNDS_MAX;
        lo->v = first.v;
        hi->v = first.v;
        for (int i = 1; i <= top; i++) {            // the compiler unrolls this by four
            const CVec4 *p = &Field<CVec4 *>(m, 0x12B774)[i];
            if (p->x > BOUNDS_MAX.x)
                BOUNDS_MAX.x = p->x;
            if (p->y > BOUNDS_MAX.y)
                BOUNDS_MAX.y = p->y;
            if (p->z > BOUNDS_MAX.z)
                BOUNDS_MAX.z = p->z;
            if (p->x < BOUNDS_MIN.x)
                BOUNDS_MIN.x = p->x;
            if (p->y < BOUNDS_MIN.y)
                BOUNDS_MIN.y = p->y;
            if (p->z < BOUNDS_MIN.z)
                BOUNDS_MIN.z = p->z;
        }
    }
    float two = 2.0f;
    __m128 div = _mm_load_ps1(&two);
    Field<CVec4>(m, 0x144350).v = _mm_div_ps(_mm_add_ps(BOUNDS_MIN.v, BOUNDS_MAX.v), div);
#undef BOUNDS_MIN
#undef BOUNDS_MAX
}

// FUNCTION: 0x001ab560
// Late in a race (past 1800 s, 2400 s with the front-end flag) retires every racer that hasn't finished.
void EntityMgr_RetireLate(CB3World *mgr)
{
    float limit = krRaceTimeLimit;
    if (g_fe_5A3759)
        limit = krLongRaceTimeLimit;
    if (!Field<bool>(mgr, 0x144333) && Field<float>(mgr, 0x20) > limit) {
        for (int i = 0; i < Field<int>(mgr, kMgrNumRacers); i++) {
            CRacer *racer = (CRacer *)((char *)mgr + kMgrRacers + i * 0x27E0);
            if (Field<int>(racer, 0x10D8) == 0) {
                Field<short>(racer, 0x10D0) = 6 - Field<short>(racer, 0x27D0);
                racer->Retire(2);
                Field<float>(racer, 0x16DC) = Field<float>(mgr, 0x20);
            }
        }
    }
}

CB3World g_world;                                        // 0x0060EA00
#ifdef B3_MVP
// The TU's .CRT$XCU entry (0x2CB2E0): `mov esi, &g_world; call 0x1A9930`. The original constructor
// (and 0x1A99F0, whose vector-constructor-iterator calls use the trivial ctor 0x1A9C40) only stores the
// vtables below. MVP: SEntityLayout's compiler vtables are not the game's, so the initialiser stores the
// original ones (the extern "C" vtbl_<hex> symbols resolve into the .rdata blob).
typedef const void *const VtblArray[];
extern "C" VtblArray vtbl_3B1108, vtbl_3B1120, vtbl_3B1138, vtbl_3B1160, vtbl_3B11A0, vtbl_3B11C8, vtbl_3B11EC, vtbl_3B1204, vtbl_3B122C, vtbl_3B1240;
static void SetVtables(char *base, int count, int stride, const void *const *vt)
{
    for (int i = 0; i < count; i++)
        *(const void *const **)(base + i * stride) = vt;
}
static struct SEntityMgrInit
{
    SEntityMgrInit()
    {
        char *m = (char *)&g_world;
        char *e = m + 0x3C910;
        SetVtables(e + 0x1CB80, 2, 0x4AD0, vtbl_3B1160);
        SetVtables(e + 0x26120, 5, 0x1580, vtbl_3B1240);
        SetVtables(e + 0x2CCA0, 5, 0x1560, vtbl_3B1138);
        SetVtables(e + 0x33780, 0x40, 0x2430, vtbl_3B11EC);
        SetVtables(e + 0xC4380, 0x20, 0x780, vtbl_3B1120);
        SetVtables(e + 0xD3380, 0x40, 0x4E0, vtbl_3B1108);
        SetVtables(m + 0x12B260, 1, 0, vtbl_3B122C);
        SetVtables(m + 0x12B7D0, 2, 0x27E0, vtbl_3B11A0);
        SetVtables(m + 0x130790, 5, 0x2470, vtbl_3B1204);
        SetVtables(m + 0x13BDC0, 5, 0x1AB0, vtbl_3B11C8);
    }
} s_entityMgrInit;
#elif defined(_M_IX86) && _MSC_VER < 1400
// q17x: the file's start-up entry 0x2CB2E0: `mov esi, &g_world; call 0x1A9930`. g_world's class has no constructor here, so
// it is run in place. (The PC port runs it in port/platform/xcu.cpp.)
static struct SEntityMgrInit
{
    SEntityMgrInit() { new (&g_world) SEntityLayout; }
} s_entityMgrInit;
#endif  // B3_MVP
