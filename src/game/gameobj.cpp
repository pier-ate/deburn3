// Game object TU (provisional; config/tu_split.csv tu 6, 0x15510-0x17750, .CRT$XCU segment 0).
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
#include "core/consts/layout.h"
#include "core/consts/oldnames.h"
#include "core/inobject.h"
#include "frontend/toursetup.h"
#include "game/raceobj.h"
#include "game/gameobj.h"
#include "core/conv.h"
#include "app/racetask.h"
#include "audio/soundmgr.h"
#include "cg1/frametimer.h"
#include "cg1/raceclock.h"
#include "cg1/statemachine.h"
#include "cg1/wstring.h"
#include <new>
#include "gamemodes/modec.h"
#include "input/options.h"
#include "net/netsession_min.h"
#include "rw/rwcore.h"
#include "app/appstate.h"
#include "audio/musicstream.h"
#include "audio/vehicleaudiomgr.h"
#include "core/loadqueue.h"
#include "debug/entitymgr.h"
#include "frontend/menuflow.h"
#include "race/playerflow.h"
#include "render/graphicsmgr.h"
#include "gamemodes/modes007.h"
#include <string.h>
#include "game/eventrequest.h"
#include "game/racers.h"
#include "camera/cartables.h"
#include "frontend/online/screens_C_vt_003ABECC.h"
#include "world/worldenv.h"
#include "game/statustable.h"
#include "gamemodes/statustable_aae48.h"    // C_vt_003AAE48::V00 / Update, called directly
#include "game/savegame.h"
#include "core/valuedb.h"
#include "render/eatrax.h"
#include "cg1/twod.h"
#include "cg1/frametimer.h"
#include "frontend/loadscreen.h"
#include "frontend/screenmgr.h"
#include "game/locks.h"
#include "frontend/screenload.h"
#include "app/feloadtask.h"
#include "camera/relocdata.h"
#include "render/water.h"
#include "render/radialblur.h"
#include "ai/aituning.h"

// The file's own constants, in the game's order (row 8 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
extern const char *const g_globalFileNames[9] = { "Data/GlobalEn.bin", "Data/GlobalDu.bin", "Data/GlobalSp.bin", "Data/GlobalSw.bin", "Data/GlobalUs.bin", "Data/GlobalJa.bin", "Data/GlobalFr.bin", "Data/GlobalGe.bin", "Data/GlobalIt.bin" }; // 0x00383E6C, by language: no reader found (0x7A4C0's names are its own)
extern const char *const g_headFileNames[9] = { "Data/HeadEn.bin", "Data/HeadDu.bin", "Data/HeadSp.bin", "Data/HeadSw.bin", "Data/HeadUs.bin", "Data/HeadJa.bin", "Data/HeadFr.bin", "Data/HeadGe.bin", "Data/HeadIt.bin" }; // 0x00383E90

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants8(float r) { return r * krPopupWidth; }
class CSaveDevice { public: int Reset(); };      // 0x1B4310 (cg1/savedevice.h needs <xtl.h>)
struct SRecords;
bool ResetRecords(SRecords *records);           // 0x0001EE50 (profile/profile_002.cpp)
void CheckVehicleDb();                          // 0x00157680 (assets/assets_008.cpp)
void UpdateDebugMaxima();                       // 0x00116110 (vehicle/vehicle_006.cpp)
void RegisterBoostBarTuning();                  // 0x0017A0F0 (score/boostbar.cpp)
void RegisterRumbleTuning();                    // 0x0001F7C0 (input/rumbletuning.cpp)

#ifndef B3_MVP
CB3Game g_game;                        // 0x004A71A0, constructed by this TU's .CRT$XCU segment 0
#else
// MVP boot build (tools/mvplink.py): g_game stays in the original .data/.bss blob, so that the ~105
// globals declared inside it (g_loadQueue = g_game+0x7C3C, g_fileDevice = +0x7BFC, ...) are the same storage.
extern CB3Game g_game;                 // 0x004A71A0
#endif

// Vtable addresses of the embedded objects (Xbox image addresses, defined by the classes' TUs).
extern "C" const void *const vtbl_3A9044[];
extern "C" const void *const vtbl_3A9048[];
extern "C" const void *const vtbl_3A9154[];
extern "C" const void *const vtbl_3A9170[];
extern "C" const void *const vtbl_3A9280[];
extern "C" const void *const vtbl_3A9384[];
extern "C" const void *const vtbl_3A9398[];
extern "C" const void *const vtbl_3A939C[];
extern "C" const void *const vtbl_3A93BC[];
extern "C" const void *const vtbl_3A93D0[];
extern "C" const void *const vtbl_3A93E8[];
extern "C" const void *const vtbl_3A94F4[];
extern "C" const void *const vtbl_3A94F8[];
extern "C" const void *const vtbl_3A94FC[];
extern "C" const void *const vtbl_3A9510[];
extern "C" const void *const vtbl_3A9514[];
extern "C" const void *const vtbl_3A9528[];
extern "C" const void *const vtbl_3A962C[];
extern "C" const void *const vtbl_3A964C[];
extern "C" const void *const vtbl_3A9650[];
extern "C" const void *const vtbl_3A975C[];
extern "C" const void *const vtbl_3A9770[];
extern "C" const void *const vtbl_3A987C[];
extern "C" const void *const vtbl_3A98A0[];
extern "C" const void *const vtbl_3A99A8[];
extern "C" const void *const vtbl_3A9AB8[];
extern "C" const void *const vtbl_3A9ACC[];
extern "C" const void *const vtbl_3A9AEC[];
extern "C" const void *const vtbl_3A9B04[];
extern "C" const void *const vtbl_3A9B18[];
extern "C" const void *const vtbl_3A9C28[];
extern "C" const void *const vtbl_3A9C3C[];
extern "C" const void *const vtbl_3A9C40[];
extern "C" const void *const vtbl_3A9D4C[];
extern "C" const void *const vtbl_3A9D50[];
extern "C" const void *const vtbl_3A9E5C[];
extern "C" const void *const vtbl_3A9E7C[];
extern "C" const void *const vtbl_3A9EA0[];
extern "C" const void *const vtbl_3A9FA4[];
extern "C" const void *const vtbl_3A9FB8[];
extern "C" const void *const vtbl_3AA0C4[];
extern "C" const void *const vtbl_3AA0D8[];
extern "C" const void *const vtbl_3AA0DC[];
extern "C" const void *const vtbl_3AA0E0[];
extern "C" const void *const vtbl_3AA0F8[];
extern "C" const void *const vtbl_3AA118[];
extern "C" const void *const vtbl_3AA130[];
extern "C" const void *const vtbl_3AA240[];
extern "C" const void *const vtbl_3AAE18[];
#define VT(off, id)     (*reinterpret_cast<const void *const **>(p + (off)) = vtbl_##id)

// Raw field access for CB3Game members that are still padding in game/raceobj.h.
template <typename T> static inline T &RaceField(CB3Game *race, unsigned off)
{
    return *reinterpret_cast<T *>(reinterpret_cast<char *>(race) + off);
}
extern "C" void __stdcall MmFreeContiguousMemory(void *p);      // 0x001CFF7A import thunk (xboxkrnl #171)

// The music stream inside the sound manager (g_musicPlayer + 8).
static inline CMusicStream *MusicStream() { return reinterpret_cast<CMusicStream *>(reinterpret_cast<char *>(&g_soundMgr) + 0x62D8 + 8); }


// A COMDAT in the game (extern inline): its callers treat it as clobber-all in the whole-program link, which 0x146FA0
// needs there (h2h; 0x15510 matches either way).
// FUNCTION: 0x00015510
extern inline __declspec(noinline) int CRandomGen::Next()
{
    m_a = (m_a << 16) + (m_a >> 16);
    m_a += m_b;
    m_b += m_a;
    return m_a;
}

// FUNCTION: 0x00015530
void CViewSlot::SetName(const UTF16 *name)
{
    // WStrNCpy(m_name, name, 9) inlined (cg1/wstring.h's out-of-line copy is not used here).
    UTF16 *dst = m_name;
    UTF16 *last = dst + 9 - 1;
    *dst = *name;
    while (dst < last) {
        if (*name == 0)
            return;
        *++dst = *++name;
    }
    *last = 0;
}

// ---- Tiny vtable slot bodies (p138_tiny, p142_tiny; owners in gamemodes/gamemode.h, gamemodes/modes007.h
// and race/playerflow.h; vtables and slots in the header comments) ----

// FUNCTION: 0x00015560 ?Init@CPlayerFlow@@UAEXHPBUCStateEntry@@PAUCStateClock@@@Z
void CPlayerFlow::Init(int context, const CStateEntry *table, CStateClock *clock)
{
    CStateMachine::Init(context, table, clock);
}

// FUNCTION: 0x00015570
// Slot 2 of every F03 vtable (the state machine owners share it).
void CStateMachine::Update()
{
    if (m_current)
        m_current->OnMessage(STATEMSG_UPDATE, m_context, 0, 0);
}

// FUNCTION: 0x00015590 ?ScoreFlags@CB3GameMode@@UAEHXZ
int CB3GameMode::ScoreFlags() { return -1; }

// FUNCTION: 0x000155a0 ?GetBoostEarnScale@CB3GameMode@@UAEMXZ
float CB3GameMode::GetBoostEarnScale() { return 1.0f; }

// FUNCTION: 0x000155b0 ?SlotActive@CModeCOnline@@UAEEH@Z
unsigned char CModeCOnline::SlotActive(int) { return false; }

// FUNCTION: 0x000155c0 ?BothKindZero@CB3GameMode@@UAE_NPBUCRacer@@0@Z
bool CB3GameMode::BothKindZero(const CRacer *, const CRacer *) { return true; }

// FUNCTION: 0x000155d0 ?V66@CModeSlots@@UAE_NXZ
bool CModeSlots::V66() { return m_40 == 2; }

// ---- p142_tiny ----

// FUNCTION: 0x000155e0 ?V36@CModeCOnline@@UAEHXZ
int CModeCOnline::V36() { return 7; }

// FUNCTION: 0x000155f0 ?V66@C_vt_003A9170@@UAE_NXZ
bool C_vt_003A9170::V66() { return m_40 == 3; }

// FUNCTION: 0x00015600 ?V37@CB3GameMode@@UAEHXZ
int CB3GameMode::V37() { return 6; }

// FUNCTION: 0x00015610 ?V41@C_vt_003A9170@@UAE_NXZ
bool C_vt_003A9170::V41() { return m_40 == 1 || m_40 == 4; }

// FUNCTION: 0x00015630 ?V10@C_vt_003A9EA0@@UAEHXZ
int C_vt_003A9EA0::V10() { return 13; }

// FUNCTION: 0x00015640 ?V10@C_vt_003A9280@@UAEHXZ
int C_vt_003A9280::V10() { return 15; }

// FUNCTION: 0x00015650 ?V38@C_vt_003A93E8@@UAE_NXZ
bool C_vt_003A93E8::V38() { return g_tourSetup.cars > 1; }

// FUNCTION: 0x00015660 ?V10@C_vt_003A9B18@@UAEHXZ
int C_vt_003A9B18::V10() { return 8; }

// FUNCTION: 0x00015670 ?V54@CModeCOnline@@UAEXXZ
void CModeCOnline::V54() { m_49 = true; }

// FUNCTION: 0x00015680 ?V55@CModeCOnline@@UAEXXZ
void CModeCOnline::V55() { m_4a = true; }

// FUNCTION: 0x00015690 ?Slot13@C_vt_003A9528@@UAEHXZ
int C_vt_003A9528::Slot13() { return 16; }

// FUNCTION: 0x000156a0 ?Slot13@C_vt_003AA240@@UAEHXZ
int C_vt_003AA240::Slot13() { return 17; }

// FUNCTION: 0x000156b0 ?V15@C_vt_003A9048@@UAEHXZ
int C_vt_003A9048::V15() { return 18; }

// FUNCTION: 0x000156c0 ?V58@CModeCStates@@UAEHXZ
int CModeCStates::V58() { return m_68; }

// FUNCTION: 0x000156d0 ?Slot13@C_vt_003A9280@@UAEHXZ
int C_vt_003A9280::Slot13() { return 19; }

// FUNCTION: 0x000156e0 ?V62@C_vt_003A9280@@UAEHXZ
int C_vt_003A9280::V62() { return m_64; }

// FUNCTION: 0x000156f0 ?V59@CModeCStates@@UAEXH@Z
void CModeCStates::V59(int value) { m_68 += value; }

// FUNCTION: 0x00015700 ?Slot13@C_vt_003A98A0@@UAEHXZ
int C_vt_003A98A0::Slot13() { return 20; }

// FUNCTION: 0x00015710 ?V62@C_vt_003A98A0@@UAEHXZ
int C_vt_003A98A0::V62() { return m_6c; }

// FUNCTION: 0x00015720 ?V58@C_vt_003A98A0@@UAEHXZ
int C_vt_003A98A0::V58() { return m_70; }

// FUNCTION: 0x00015730 ?V59@C_vt_003A98A0@@UAEXH@Z
void C_vt_003A98A0::V59(int value) { m_70 += value; }

// FUNCTION: 0x00015740 ?V61@C_vt_003A98A0@@UAE_NXZ
bool C_vt_003A98A0::V61() { return m_11e; }

// FUNCTION: 0x00015750
// Out-of-line copy of the RW Xbox driver's render-state setter (rw/rwcore.h's inline).
// f39e: `extern inline` (a COMDAT, esc514/esc516), as the copy of an inline is in the game: the body writes only
// ECX, yet CLightVolume::SetTypeB 0x3A3C0 reloads EDX between its two calls (`mov edx,ebx` at 0x3A437 and 0x3A443).
// As a plain function the whole-program link kept EDX across the first call (0x3A3C0 link score 49).
extern inline __declspec(noinline) void RwXbSetRenderStateOOL(unsigned state, unsigned value)
{
    RwXbSetRenderState(state, value);
}

// esc582: a polymorphic base whose constructor installs its own vtable, which every derived constructor
// below overwrites. The base store is dead (the game has none), but it is still in the code while VC
// folds addresses and schedules, and only it gives 0x15790's layout: the pad walk keeps its last
// `add eax,0x120` unfolded and the epilogue's `pop edi` stays after the +0x2E068 store (19 -> MATCH).
// The base's real vtable is unknown (the store never reaches the binary); 0 stands in for it.
struct SVtBase
{
    const void *const *vt;
    SVtBase() { vt = 0; }
};
struct SPadVtSlot : SVtBase
{
    char pad[0x11C];
    SPadVtSlot() { vt = vtbl_3A9B04; }
};
struct SPadVtBlock
{
    SPadVtSlot pads[4];
    SPadVtBlock() : pads() {}
};
// The object at +0x2E070 (vtable 0x3A962C).
struct STail2E070 : SVtBase
{
    STail2E070() { vt = vtbl_3A962C; }
};
// The task object at +0x2CE68 (vtable 0x3A9E7C).
struct STask2CE68
{
    const void *const *vt;
    char pad04[0x260];
    char m_264;                         // +0x264
    char pad265[3];
    int  m_268;                         // +0x268
    char pad26c[0xC];
    int  m_278;                         // +0x278
    STask2CE68()
    {
        vt = vtbl_3A9E7C;
        m_278 = 4;
        m_268 = 0;
        m_264 = 0;
    }
};

// FUNCTION: 0x00015790
// esc582: 19 -> MATCH. The pad slots and the +0x2E070 object derive from SVtBase, whose constructor's
// vtable store is dead: with it the last `add eax,0x120` of the pad walk stays unfolded (19 -> 8) and the
// epilogue's `pop edi` lands after the +0x2E068 store (8 -> 0). esc337 (48 -> 19): the pads are a member
// array of a class with an inline ctor (SPadVtBlock, constructed by an explicit `->SPadVtBlock::SPadVtBlock()`
// call: the compiler's own member-array loop gives the game's peeled pointer walk; placement `new` adds a
// null test, with or without a throw() spec (40-44)), and the +0x2CE68 object is an inline ctor (vt, m_278,
// m_268, m_264: keeps the game's store order).
// Constructor of the game object g_game (called from its .CRT$XCU initialiser, this=ESI): installs
// the vtables of the embedded task/mode objects. Not a real constructor in this tree (CB3Game stays
// trivially constructible so that harnesses can define g_game).

CB3Game *ConstructRaceObj(CB3Game *self)
{
    char *p = reinterpret_cast<char *>(self);
    {
        reinterpret_cast<SPadVtBlock *>(p + 0x7104)->SPadVtBlock::SPadVtBlock();
    }
    VT(0x83F0, 3A9FA4);
    {
        CPlayerFlowStorage *(CPlayerFlowStorage::*ctor)() = &CPlayerFlowStorage::Construct;
        for (int i = 0; i < 2; i++)
            (reinterpret_cast<CPlayerFlowStorage *>(p + 0x28980 + i * 0xC50)->*ctor)();
    }
    reinterpret_cast<STask2CE68 *>(p + 0x2CE68)->STask2CE68::STask2CE68();
    VT(0x2D0F0, 3A9154);
    VT(0x2D2C0, 3A9AEC);
    VT(0x2D430, 3A9ACC);
    VT(0x2D5F8, 3A939C);
    VT(0x2D7C8, 3A9E5C);
    VT(0x2D9A0, 3A9770);
    VT(0x2D9EC, 3A9048);
    VT(0x2DA38, 3A9D50);
    VT(0x2DA88, 3A99A8);
    VT(0x2DAFC, 3A9170);
    VT(0x2DB54, 3A9C40);
    VT(0x2DBAC, 3A9650);
    VT(0x2DC04, 3A93E8);
    VT(0x2DC5C, 3AA130);
    VT(0x2DCB4, 3A9FB8);
    VT(0x2DD00, 3A9B18);
    VT(0x2DD74, 3A9528);
    VT(0x2DDD8, 3AA240);
    VT(0x2DE5C, 3A9EA0);
    VT(0x2DED0, 3A9280);
    VT(0x2DF44, 3A98A0);
    VT(0x2E068, 3A987C);
    reinterpret_cast<STail2E070 *>(p + 0x2E070)->STail2E070::STail2E070();
    VT(0x2E0D0, 3AA0F8);
    return self;
}

// The current task seen through the typed interface of app/racetask.h (raceobj.h's CLink declares
// its slot 1 as void).
static inline CTaskLink *TaskOf(CB3Game *race)
{
    return reinterpret_cast<CTaskLink *>(race->current);
}

// FUNCTION: 0x00015900 ?Construct@CPlayerFlowStorage@@
// (esc253, from ddc's lead: the 0x930 x4 array as an explicit pointer walk with a trailing dead `q += 0x50`; the
// walk keeps the game's ECX pointer and stops 3A9AEC being hoisted into EDX. Was 57.)
// Sets the vtables of the two per-player flow objects (the CPlayerFlow constructor's inlined member
// constructors; this=ECX). Raw stores: the member classes are not typed yet (MERGE ITEM).
CPlayerFlowStorage *CPlayerFlowStorage::Construct()
{
    char *p = reinterpret_cast<char *>(this);
    VT(0x0, 3AA0E0);
    VT(0x70, 3A9514);
    VT(0x100, 3A9D4C);
    VT(0x120, 3A9C3C);
    VT(0x138, 3A94F4);
    VT(0x158, 3A9398);
    VT(0x190, 3AA0DC);
    VT(0x1A8, 3AA0D8);
    VT(0x1C8, 3AAE18);
    VT(0x1E0, 3A964C);
    VT(0x200, 3A9510);
    VT(0x218, 3A94F8);
    VT(0x238, 3A9044);
    VT(0x250, 3A9AEC);
    VT(0x2F0, 3A94FC);
    {
        char *q = p + 0x370;
        for (int i = 0; i < 2; i++, q += 0x28)
            *reinterpret_cast<const void *const **>(q) = vtbl_3A9C28;
    }
    {
        char *q = p + 0x3C0;
        for (int i = 0; i < 5; i++, q += 0x40)
            *reinterpret_cast<const void *const **>(q) = vtbl_3A975C;
    }
    {
        char *q = p + 0x500;
        for (int i = 0; i < 2; i++, q += 0x20)
            *reinterpret_cast<const void *const **>(q) = vtbl_3AA118;
    }
    {
        char *q = p + 0x540;
        for (int i = 0; i < 2; i++, q += 0x1F0)
            *reinterpret_cast<const void *const **>(q) = vtbl_3A93D0;
    }
    VT(0x920, 3AA0C4);
    {
        char *q = p + 0x930;
        *reinterpret_cast<const void *const **>(q) = vtbl_3A9AEC;
        q += 0x50;
        *reinterpret_cast<const void *const **>(q) = vtbl_3A9AEC;
        q += 0x50;
        *reinterpret_cast<const void *const **>(q) = vtbl_3A9AEC;
        *reinterpret_cast<const void *const **>(q + 0x50) = vtbl_3A9AEC;
        q += 0x50;
    }
    VT(0xAB0, 3A9384);
    VT(0xABC, 3A9384);
    VT(0xAD0, 3A9514);
    VT(0xB60, 3A9AB8);
    VT(0xB90, 3A975C);
    VT(0xBD0, 3A93BC);
    return this;
}

// The TU's .CRT$XCU segment 0 (0x257580): `mov esi, &g_game; call 0x15790`, then atexit(0x2CC1F0). In the game both are
// g_game's own: its constructor, and the destructor the compiler makes from its members, of which only the loader task's
// packet buffer (+0x2CE68 + 0x264) has one. CB3Game stays trivially constructible and destructible here (see above; 82
// harness files define g_game), so both are spelled out. MVP: without the constructor the embedded task objects have no
// vtables (CB3Game::Init calls their Reset).
// q1x: the call of atexit is the first start-up function LTCG cannot run at link time. It stands in front of every other file's, so
// the header constants of all files stay start-up code, as in the game (docs/research/header-constants.md rule 5).
static struct SRaceObjInit
{
    SRaceObjInit() { ConstructRaceObj(&g_game); }
    ~SRaceObjInit() { reinterpret_cast<SFeLoaderData *>(&g_frontEnd)->m_buffer.~CFeStreamBuffer(); }
} s_raceObjInit;

// Globals of the race-object constructor's callees whose owners are not decompiled yet (placeholder names).
struct SThreadHandle { void *handle; unsigned id; };
extern SThreadHandle g_threads[4];      // 0x0049FA54 (duplicated pseudo-handle + id of the main thread)
extern int          g_idBlock[31];      // 0x00420BE0 (FillInvalidIds block)
extern int          g_frameCountNext;   // 0x004A1EB8 (g_frameCount + 4)
extern bool         g_flag3F7B14;       // 0x003F7B14
extern int          g_frameInterval;    // 0x0049C11C 20 (50 Hz) or 16 frames per second step
extern int          g_499E48;           // 0x00499E48
extern int          g_profileResets;    // 0x0044CFC0 (g_profile+4)
extern char         g_profileBuf44CB20[];       // 0x0044CB20 (esc287: was misnamed g_saveJob.m_clustersFree = 0x44CB18)
extern char         g_eaTraxMem[];      // 0x0045B9E0
extern const CStateEntry g_menuStateTable[];    // 0x0038A8F0
#define g_stateClock IN_OBJECT(g_game, 0x7040, CStateClock *)  // 0x004AE1E0
void FillInvalidIds(int *p);            // 0x13B20 (src/app/app_001.cpp)
// Placement construction without the null check (the game constructs the queue in place).
inline void *operator new(size_t, void *p, int) throw() { return p; }
inline void operator delete(void *, void *, int) throw() {}
struct CSlotZero { virtual void Reset(); };     // the embedded objects' slot 0
#define RESET_AT(off)   reinterpret_cast<CSlotZero *>(p + (off))->Reset()
extern CB3World   g_world;        // 0x0060EA00

// FUNCTION: 0x00015a60
// (matched esc293: InitSpriteView declared `__stdcall (nodeCount, totalSize, ...)`, unpinned. History:
// esc287: 12 -> 6, only InitSpriteView's ECX/EDX set-up order left, and that
// is esc268's pending twod.h merge item (`__stdcall InitSpriteView(nodeCount, totalSize, ...)`, unpinned, body
// homing totalSize=ECX): MATCH in the scratch harness build/agent_esc287/go with it; fixed here: the 0x2AE38 id
// is the CRandomGen (0x15510) state, stored through a CRandomGen pointer m_b first (the game's hi-first order,
// pushes in place), the three this=EAX stand-ins unfolded, g_profile = 0x44CB20 (was 0x44CB18, a misnamed
// extern: behaviour fix, also in LoadStep). Earlier, sv57_10: 21 -> 13 by g_frameCount = 0 inside each g_pal50Hz arm + CFrameTimer *timer local; left: CgsID 0x2AE38 halves stored lo-first (two int stores hi-first = 25, worse), lea queue EAX vs EDX, InitSpriteView ecx/edx setup order; best score 13. esc91: score 66 -> 21.Members for every field the game schedules freely (esc87 rule); the callee-saved pushes (push esi/edi) sit right after the last char*-aliased store above them, so 0x2E20A and the id stay RaceField stores (members let the pushes rise to the top). Left: id stored lo-then-hi (game hi-then-lo; split int stores move hi above push esi), g_frameCount store above `lea esi/push ebx`, CLoadQueue ctor this=EAX (game EDX; its own NONMATCHING in core/loadqueue.cpp, real body used as the stand-in), InitSpriteView's ECX/EDX set-up order; esc222: idHi/idLo member stores hi-first (18: push edi rises above both), idHi member + RaceField<int> lo (17: hi above push esi); a pinned __fastcall sink taking the ctor's `this` as 2nd arg in the CLoadQueue stand-in still gives this=EAX (no change))
// Initialises the game object: clears its flags, remembers the main thread, constructs the singletons
// (status table, options, load queue, graphics manager, app state, net session, entity manager, menu
// flow, save job, value database) and resets the embedded mode objects and both player flows.
void CB3Game::Init()
{
    char *p = reinterpret_cast<char *>(this);
    b2E209 = false;
    b2E208 = false;
    flag = true;
    b2E21D = false;
    b2E21E = false;
    b2E188 = true;
    globalTxdLoaded = false;
    globalTxdBuf = 0;
    textBankLoaded = false;
    headBankLoaded = false;
    *reinterpret_cast<int *>(vehicleList + 4) = 0;
    vehicleListLoaded = false;
    trackList.count = 0;
    trackListLoaded = false;
    RaceField<bool>(this, 0x2E20A) = false;
    CRandomGen *rng = reinterpret_cast<CRandomGen *>(p + 0x2AE38);
    rng->m_b = 0x02B9D6F8;
    rng->m_a = (int)0xFD462907;
    bootState = 1;
    g_threads[0].handle = 0;
    g_threads[1].handle = 0;
    g_threads[2].handle = 0;
    g_threads[3].handle = 0;
    g_threads[0].id = GetCurrentThreadId();
    DuplicateHandle(0, (void *)-2, 0, &g_threads[0].handle, 0, 0, 0);
    g_statusTable.C_vt_003AAE48::V00();     // 0x22F60, direct
    reinterpret_cast<CGameOptions *>(p + 0x7000)->Reset();
    g_frameCountNext = 0;
    g_flag3F7B14 = true;
    CFrameTimer *timer = reinterpret_cast<CFrameTimer *>(p + 0x2E198);
    if (g_pal50Hz) {
        g_frameCount = 0;
        g_frameInterval = 20;
        g_frameStep = 0.02f;
        timer->Init(20.0f, 0.0f);
    } else {
        g_frameCount = 0;
        g_frameInterval = 16;
        g_frameStep = 0.0166666675f;        // 1/60 (0x3C888889 at 0x3B1838; esc208: was 0.0166667f)
        timer->Init(1000.0f / 60.0f, 0.0f);
    }
    frameCount7054 = g_frameCount;
    clock7040[0] = 0;
    clock7040[1] = 0;
    clock7040[2] = 0;
    clock7040[3] = 0;
    clock7040[4] = 0;
    clock7058 = 1;
    clock7064 = 1;
    clock7068 = false;
    frameStep705C = 0.0f;
    clock7060 = 0.0f;
    FillInvalidIds(g_idBlock);
    g_idBlock[0] = 0;
    g_idBlock[4] = 0;
    g_idBlock[1] = 0;
    g_idBlock[9] = 0;
    g_idBlock[2] = 0;
    g_idBlock[3] = 0;
    g_idBlock[5] = 0;
    g_idBlock[6] = 0;
    g_idBlock[7] = 0;
    g_idBlock[8] = 0;
    g_idBlock[10] = 0;
    ResetMenuSelection(reinterpret_cast<CFrontEndRequest *>(&g_carSlots));
    textBank = 0;
    headBank = 0;
    reinterpret_cast<CLoadQueue *>(p + 0x7C3C)->Init();
    g_graphicsManager.Construct();
    g_app.Init();
    g_netSession.Func_FC420();
    g_world.Construct();
    g_feFade.Func_63050();
    InitSpriteView(1, 0xF0, &g_eaTraxDisplay, 1, 0, g_eaTraxMem);
    g_eaTraxDisplay.m_title = 0;
    g_eaTraxDisplay.m_artist = 0;
    g_eaTraxDisplay.m_album = 0;
    *reinterpret_cast<int *>(reinterpret_cast<char *>(&g_menuFlow) + 0x968) = 0;
    g_menuFlow.CStateMachine::Init((int)this, g_menuStateTable, &g_stateClock);
    g_profileResets = 0;
    g_profile = reinterpret_cast<SProfileRecord *>(g_profileBuf44CB20);
    g_saveJob.Setup();
    {
        CValueDB *db = reinterpret_cast<CValueDB *>(p + 0x83E0);
        db->m_registry.m_capacity = 1736;
        db->m_registry.m_cursor = 0;
        db->m_registry.m_entries = db->m_registry.m_entryArray;
        memset(db->m_registry.m_entryArray, 0, sizeof(db->m_registry.m_entryArray));
        reinterpret_cast<char *>(db)[0xC2C] = 0;
        *reinterpret_cast<int *>(reinterpret_cast<char *>(db) + 0xC24) = 0;
        *reinterpret_cast<int *>(reinterpret_cast<char *>(db) + 0xC28) = 0;
        g_valueDB = db;
    }
    g_499E48 = 0;
    quit = false;
    current = 0;
    thing = 0;
    globalTxdBuf = 0;
    RESET_AT(0x2CE68);
    RESET_AT(0x2D0F0);
    RESET_AT(0x2D430);
    RESET_AT(0x2D5F8);
    RESET_AT(0x2D7C8);
    RESET_AT(0x2D9A0);
    RESET_AT(0x2D9EC);
    RESET_AT(0x2DA38);
    RESET_AT(0x2DA88);
    RESET_AT(0x2DAFC);
    RESET_AT(0x2DB54);
    RESET_AT(0x2DC04);
    RESET_AT(0x2DBAC);
    RESET_AT(0x2DC5C);
    RESET_AT(0x2DCB4);
    RESET_AT(0x2DD00);
    RESET_AT(0x2DD74);
    RESET_AT(0x2DDD8);
    RESET_AT(0x2DE5C);
    RESET_AT(0x2DED0);
    RESET_AT(0x2DF44);
    RESET_AT(0x2E068);
    RESET_AT(0x2E070);
    RESET_AT(0x2E0D0);
    RaceField<bool>(this, 0x28950) = false;
    RaceField<int>(this, 0x28948) = 0;
    slot1Active = false;
    slot1Pad = 1;
    reinterpret_cast<CPlayerFlow *>(p + 0x28980)->Setup(0);
    reinterpret_cast<CPlayerFlow *>(p + 0x295D0)->Setup(1);
    loadStep = 1;
    bootState = 1;
    loading = false;
    b2CE62 = false;
    textBankBuf = 0;
    headBankBuf = 0;
    mode = 0;
    state = 0;
    fe2E1E0 = -1;
    fe2E1E4 = -1;
    feLocalPlayer = -1;
}

// ---- p308_game: the load state machine (0x15F10) and the per-frame step (0x165F0) -----------------
// Callees and globals whose owners have no header yet (placeholder names; addresses in the comments).
#define g_fe_5A3749 IN_OBJECT(g_netSession, 0x30dc9, bool *)  // 0x005A3749 (frontend/online/screens_xblserver.h)
extern float        g_3EAD58;           // 0x003EAD58 (a countdown, -1 = off)
#define g_feFlag555D5A IN_OBJECT(g_widgetMgr, 0x5e2a, bool *)  // 0x00555D5A (g_widgetMgr+0x5E2A)
extern char        *g_slotData;         // 0x003C838C (profile/profiles.cpp)
// esc694: g_raceClock (gamemodes/modec.h) IS the clock at the start of g_world, 0x60EA00 for both. Update 0x165F0
// uses both, and two extern names are two objects in the whole-program link ("orig 0x60ea00 -> two of ours"),
// so in this TU the clock is a view of g_world.
#define g_raceClock (*(CRaceClock *)&g_world)
#define g_activePadTable IN_OBJECT(g_game, 0x7ba5, char (*)[])  // 0x004AED45
#define g_onlinePlayersTable IN_OBJECT(g_game, 0x7584, char (*)[])  // 0x004AE724 (stride 0x188)

bool  WaitDiscReady(CB3Game *race);                // 0x00021790 (race=EBX)
void  EntityMgr_Release(CB3World *mgr);           // 0x001AA990 (mgr=EAX)
bool  __stdcall EntityMgr_LoadStep(CB3World *mgr); // 0x001AA100 (ret 4; CB3World::Prepare)
void  RwObjectRelease(int obj);                     // 0x001D9280 (cdecl)
void  RwCameraSetup(int gm, int a, int b);          // 0x001D9420 (cdecl)
void  RegisterScoreTuning();                        // 0x00190430 (src/score/score.cpp)

// Copies a wide name of at most 8 characters (+ terminator) into a player record.
static __forceinline void CopyName(short *dst, const short *src)
{
    short *end = dst + 8;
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

// esc482: copies of CRaceClock::Init (0x1B5A80) and CInput::StopRumble (0x18250) that the game inlines into
// LoadStep (0x163D5, 0x164BC) while calling the out-of-line copies elsewhere: header inlines in the original.
static __forceinline void InitClockInline(CRaceClock *c)
{
    c->m_startFrame = g_frameCount;
    c->m_tickTime = g_frameStep;
    c->m_lastFrame = 0;
    c->m_lastElapsed = 0;
    c->m_stoppedFrames = 0;
    c->m_ticks = 0;
    c->m_subTicks = 0;
    c->m_rate = 1;
    c->m_newRate = 1;
    c->m_running = false;
    c->m_time = 0.0f;
}
// The start-if-stopped tail after it. The game still tests the just-cleared m_running (`mov al,bl; cmp al,bl`
// at 0x16304): it stays when each inline gets its own address expression (h5h).
static __forceinline void StartClockInline(CRaceClock *c)
{
    if (!c->m_running) {
        c->Update();
        c->m_running = true;
    }
}
static __forceinline void StopRumbleInline(CInput *in)
{
    if (in->rumbleOff) {
        in->SetRumbleEnabled(false);
        in->rumbleOff = false;
    }
    for (char p = 0; p < kNumPlayers; p++)
        in->stop[p] = true;
    in->OutputRumble();
}


// t2x: a member that stores its own `this`: VC keeps that address apart from a plain `&record` (the store at 0x161D5 is an immediate).
struct SCurrentProfile : public SProfileRecord
{
    void MakeCurrent() { g_profile = this; }
};

// FUNCTION: 0x00015f10
// t2x 34 -> 0: g_profile is stored by an inline member (MakeCurrent). Older notes (m8h, 29 forms: the zero from memset 68-113 (not folded, but tested), types, arrays 34-153; m6c unchanged, 52 forms: empty loops, dead ifs, switches, BLOCK_BORDER all 34 (a border with one
// predecessor does not make the compiler forget the zero in EBX: it needs a join where EBX is unknown on one edge). h7d 53 -> 34: Func_63590's stand-in needs an aligned stack like the real body (the frame of 8);
// CONV_ALIGN_NEED here is not needed. Left: g_profile's store takes its value from EBX (the game: an immediate) and the four
// bytes that shift every jump. m2c: the merge item (record 0x44CB20 and g_profile as one object) is WRONG: its score 0 came only
// from the driver's record of 0x400 bytes, which the store at +0x49C overran; with a record of 0x49C bytes or more, or a real struct
// { record; current; }, 34 in every form. What the game has there is a basic-block border between the call and the store: a dead
// `case` label in that place gives the immediate (1, only the switch's range then differs), an `if` on the call's result 14.
// Loops, blocks, gotos, equal arms, helpers and `__asm {}` in that place are removed too early (34). h5h 114 -> 53: the tuning file's header reached twice (7 in EDI, queue in ESI), the clock's address
// written at each inline (its m_running test stays), +0x2E1FC read before the +0x2E200 store. Left: frame 8 against our 4 (the first
// slot is unused in the game), g_profile stored as an immediate (ours from EBX), three loop pads. No gain: order of the two bank
// pointers, clearing them, a second alignment need. Older: w22a 125 -> 114: g_statusTable.mode added to the driver's escape array (the game reloads [0x3FA644] into EDX before every TryAcquire call 0x18BB0: its lock write may alias the global, ours CSE'd it across the second call; same lesson as esc653 / vehiclemodel.p289.cpp); left: queue pointer in ESI + `mov edi,esi` for the Update call and the constant 7 in EDI from the dispatch (state := 7 and `cmp [..+4],edi`), frame `sub esp,8`, the [0x2E200] store after the `test ecx,ecx`, the clock-start test `mov al,bl; cmp al,bl`; esc567 139 -> 133: the driver no longer escapes &g_frameCount (esc339's re-escape went stale; tools/escprune.py); esc482 420 -> 139: callee stand-ins with the game's conventions (harness/game/gameobj.callees.cpp), CRaceClock::Init and CInput::StopRumble inlined as the game does, LoadTextBank's real leaf body, g_textBank/g_audioTime escaped, members in the tail but RaceField in the switch (members there: 195), device read above the flag stores. Left: the constant 7 the game keeps in EDI from the dispatch (state 7 store + `cmp [ecx+4],edi` / `dec [eax+4]` at 0x1618C; ours `cmp ecx,7` and queue in EDI instead of ESI), frame `sub esp,8` vs our 4 (the game leaves the first local slot unused), the folded m_running test after the clock init (0x163F4), g_profile stored as an immediate (0x161D5), eatrax xorps register, tail store order)
// One step of the start-up load sequence (state at +0x2E1E8, 1..0x18): each state starts the next
// file read through the load queue and waits for it; the last one resets the clocks, the app flags,
// the sprite views and the options/tuning singletons. Returns true once everything is loaded.
bool CB3Game::LoadStep()
{
    CONV_STACK_THIS();
    char *p = reinterpret_cast<char *>(this);
    CLoadQueue *queue = reinterpret_cast<CLoadQueue *>(p + 0x7C3C);
    queue->Update();
    // esc482: the members (loadStep, textBankBuf, ...) in this switch cost 175 -> 195: the RaceField (char *)
    // stores keep the game's schedule here; the tail below uses the members (201 -> 195).
    switch (RaceField<int>(this, 0x2E1E8)) {
    case 1:
    case 0x18:
        if (!WaitDiscReady(this))
            return false;
        reinterpret_cast<CSaveDevice *>(p + 0x2A220)->Reset();
        RaceField<bool>(this, 0x2CE62) = true;
        RaceField<int>(this, 0x2E1E8) = 2;
    case 2:
        RaceField<int>(this, 0x2AE40) = g_statusTable.m_rec004.TryAcquire(g_statusTable.mode);
        if (RaceField<int>(this, 0x2AE40) == 0)
            return false;
        g_loadQueue.Load("Data/Global.txd", &RaceField<bool>(this, 0x2AE44), (void *)RaceField<int>(this, 0x2AE40), g_statusTable.m_rec004.size);
        RaceField<int>(this, 0x2E1E8) = 3;
    case 3:
        if (!RaceField<bool>(this, 0x2AE44))
            return false;
        FixupTextureTable((CPackedTable *)RaceField<int>(this, 0x2AE40));
        RaceField<int>(this, 0x2E1FC) = g_statusTable.m_rec014.TryAcquire(g_statusTable.mode);
        {
            int head = g_statusTable.m_rec024.TryAcquire(g_statusTable.mode);
            int text = RaceField<int>(this, 0x2E1FC);   // read before the store below (0x15FFB)
            RaceField<int>(this, 0x2E200) = head;
            if (text == 0 || head == 0)
                return false;
        }
        {
            const char *globalBank, *headBank;
            SetUsLanguage(&globalBank, &headBank);
            queue->Load(globalBank, &RaceField<bool>(this, 0x2AE4C), (void *)RaceField<int>(this, 0x2E1FC), g_statusTable.m_rec014.size);
            queue->Load(headBank, &RaceField<bool>(this, 0x2AE4D), (void *)RaceField<int>(this, 0x2E200), g_statusTable.m_rec024.size);
        }
        RaceField<int>(this, 0x2E1E8) = 4;
    case 4:
        if (!RaceField<bool>(this, 0x2AE4C) || !RaceField<bool>(this, 0x2AE4D))
            return false;
        LoadTextBank((CTextBank *)RaceField<int>(this, 0x2E1FC), (CTextBank **)(p + 0x2E18C));
        LoadTextBank((CTextBank *)RaceField<int>(this, 0x2E200), (CTextBank **)(p + 0x2E190));
        queue->Load("pveh/vlist.bin", &RaceField<bool>(this, 0x2CE60), p + 0x2AE60, 0x1000);
        RaceField<int>(this, 0x2E1E8) = 5;
    case 5:
        if (!RaceField<bool>(this, 0x2CE60))
            return false;
        queue->Load("Tracks/tlist.bin", &RaceField<bool>(this, 0x2CE61), p + 0x2BE60, 0x1000);
        RaceField<int>(this, 0x2E1E8) = 6;
    case 6:
        if (!RaceField<bool>(this, 0x2CE61))
            return false;
        RaceField<int>(this, 0x2E204) = g_statusTable.m_rec034.TryAcquire(g_statusTable.mode);
        if (RaceField<int>(this, 0x2E204) == 0)
            return false;
        queue->Load("Data/PrgData.bin", &RaceField<bool>(this, 0x2AE4E), (void *)RaceField<int>(this, 0x2E204), g_statusTable.m_rec034.size);
        RaceField<int>(this, 0x2E1E8) = 7;
    case 7:
        if (!RaceField<bool>(this, 0x2AE4E))
            return false;
        RaceField<int>(this, 0x2AE48) = RaceField<int>(this, 0x2E204);
        ((CRelocSet *)RaceField<int>(this, 0x2AE48))->Relocate((char *)RaceField<int>(this, 0x2AE48));   // base = the loaded file itself (0x16170: eax = +0x2E204)
        {
            // h5h: the header is reached through the file twice, which keeps the constant 7 in a register
            char *file = (char *)RaceField<int>(this, 0x2AE48);
            if (*(int *)(*(char **)(file + 4) + 4) >= 7)
                (*(int *)(*(char **)(file + 4) + 4))--;
        }
        CountCourseEvents();
        CheckVehicleDb();
        RaceField<int>(this, 0x2E1E8) = 8;
    case 8:
        LoadWaterTextures((CTexture **)&g_graphicsManager.m_trailPS + 0x28 / 4);
        if (!InitGlassOverlay(&g_graphicsManager))
            return false;
        ResetProfile((SProfileRecord *)g_profileBuf44CB20);
        reinterpret_cast<SCurrentProfile *>(g_profileBuf44CB20)->MakeCurrent();     // t2x
        if (!ResetRecords(reinterpret_cast<SRecords *>(&g_progress)))
            return false;
        RaceField<int>(this, 0x2E1E8) = 9;
    case 9:
        if (*reinterpret_cast<int *>(reinterpret_cast<char *>(&g_soundMgr) + 0x2E00) < 1)
            g_soundMgr.Init();
        if (!g_soundMgr.Start())
            return false;
        RaceField<int>(this, 0x2E1E8) = 10;
    case 10:
        if (!g_netSession.Func_FC5D0(1))
            return false;
        RaceField<int>(this, 0x2E1E8) = 11;
    case 11:
        RaceField<bool>(this, 0x2AE4F) = false;
        memset(this, 0, 0x3000);
        queue->Load("Data/EALogin.ico", &RaceField<bool>(this, 0x2AE4F), this, 0x3000);
        RaceField<int>(this, 0x2E1E8) = 12;
    case 12:
        if (!RaceField<bool>(this, 0x2AE4F))
            return false;
        RaceField<int>(this, 0x2E1E8) = 13;
    case 13:
        if (!g_carSlots.Func_62BD0())
            return false;
        RaceField<int>(this, 0x2E1E8) = 14;
    default:
        break;
    }

    // esc482: both arms store g_frameCountNext first (0x163B0 / 0x163C4).
    if (g_pal50Hz) {
        g_frameCountNext = g_graphicsManager.m_netClock;
        g_flag3F7B14 = false;
    } else {
        g_frameCountNext = g_graphicsManager.m_netClock;
        g_flag3F7B14 = true;
    }
    // esc482: CRaceClock::Init (0x1B5A80) inlined here, then the start-if-stopped tail (0x163E3..0x16430).
    // h5h: the clock's address written at both uses; through one pointer the m_running test folds away.
    InitClockInline(reinterpret_cast<CRaceClock *>(p + 0x7040));
    StartClockInline(reinterpret_cast<CRaceClock *>(p + 0x7040));
    g_420C60 = 0;
    g_app.m_2609 = 0;
    g_app.m_260c = 0;
    g_app.pauseLatched = false;
    g_app.showLatched = false;
    g_reqPauseOn = false;
    g_reqPause = false;
    g_reqPauseHold = false;
    g_reqPauseState = false;
    g_reqPauseOff = false;
    g_reqShow = false;
    g_app.paused = true;
    g_app.showA = true;
    g_feFade.Func_63590();
    CSpriteView *view = reinterpret_cast<CSpriteView *>(&g_eaTraxDisplay);
    view->Reset();
    // The sprite comes from g_eaTraxDisplay's own pool (this = 0x45BAD0 at 0x163A5). It was allocated from g_feFade.m_texDict
    // (0x557A20), so the "EA Trax" panel lived in the front end's view (drawn among the menu sprites, and
    // never drawn in a race, where that view is skipped): mvploop93, bug 9.
    CEATraxSprite *sprite = reinterpret_cast<CEATraxSprite *>(((CFeTexDict *)&g_eaTraxDisplay)->Alloc(*(int *)((char *)&g_eaTraxDisplay + 0x14), 0));
    *(CEATraxSprite **)((char *)&g_eaTraxDisplay + 0x34) = sprite;
    InitEATraxSprite(sprite);
    *(float *)((char *)&g_eaTraxDisplay + 0x38) = g_audioTime;
    *(float *)((char *)&g_eaTraxDisplay + 0x3C) = 0.0f;
    *(int *)((char *)&g_eaTraxDisplay + 0x40) = 0;
    *(int *)((char *)&g_eaTraxDisplay + 0x44) = 0;
    *(int *)((char *)&g_eaTraxDisplay + 0x48) = 0;
    RaceField<char *>(this, 0x28930) = g_onlinePlayersTable + (int)g_activePadTable[(int)RaceField<char>(this, 0x28948)] * 0x188;
    RaceField<float>(this, 0x2894C) = g_audioTime;
    CopyName(&RaceField<short>(this, 0x28934), *(const short **)(*(int *)((char *)g_textBank + 0xC) + 0x690));
    RaceField<char *>(this, 0x28954) = g_onlinePlayersTable + (int)g_activePadTable[(int)RaceField<char>(this, 0x2896C)] * 0x188;
    RaceField<float>(this, 0x28970) = g_audioTime;
    CopyName(&RaceField<short>(this, 0x28958), *(const short **)(*(int *)((char *)g_textBank + 0xC) + 0x694));
    fe2E1E0 = -1;
    fe2E1E4 = -1;
    feLocalPlayer = -1;
    StopRumbleInline(&input);   // esc482: 0x18250 inlined here (lea edi,[ebp+0x706c] at 0x164BC; word store 0x101 = stop[0..1])
    CFileDevice *device = RaceField<CFileDevice *>(this, 0x7BFC);   // read above the flag stores (0x164F7)
    loading = false;
    saverRequest = false;
    saverOn = false;
    stepSaver = 1;
    stepNormal = 3;
    reinterpret_cast<CValueDB *>(p + 0x83E0)->Load(device, "Data/vdb.xml");
    g_aiTuning.Init();
    RegisterScoreTuning();
    RegisterBoostBarTuning();
    RegisterRumbleTuning();
    CGameOptions *options = reinterpret_cast<CGameOptions *>(p + 0x7000);
    frameSteps = 1;
    options->Apply();
    g_soundMgr.ApplyOptions(options);
    thing = reinterpret_cast<CB3FrontEnd *>(p + 0x2CE68);
    loadStep = 0x17;
    mode = 1;
    state = 1;
    return true;
}

// FUNCTION: 0x000165f0
// esc482 (481 -> MATCH): callee stand-ins with the game's conventions; arms in the game's layout order with
// `case 5:` inside the mode-4 else arm (0x16A72); members for the flags; the step loop a `for` with the
// fe2E1E0 exit inside; thiscall vcalls for mode slots 27/28; the timer reset through CFrameTimer's members;
// harness: g_raceClock aliased to g_world (both 0x60EA00).
// One frame of the race object: advances the id generator, applies the pause requests and then runs
// the state of the front end / race (modes 1..0xC): load, start, update, render; finally flushes
// the views and releases the per-frame camera.
void CB3Game::Update()
{
    CONV_STACK_THIS();
    char *p = reinterpret_cast<char *>(this);
    idLo = (idLo << 16) + ((idLo >> 16) + idHi);
    idHi += idLo;
    ApplyPauseRequests(&g_app);
    if (b2E21D)
        flag = false;
    else if (b2E21E)
        flag = true;
    b2E21D = false;
    b2E21E = false;
    if (g_game.flag && g_app.paused && mode != state)
        mode = state;
    reinterpret_cast<CLoadQueue *>(p + 0x7C3C)->Update();
    g_statusTable.C_vt_003AAE48::Update();  // 0x23800 (this=ECX), direct
    g_frameCountNext = g_graphicsManager.m_netClock;
    *reinterpret_cast<float *>(g_slotData + 0x18) += RaceField<float>(this, 0x705C);
    switch (mode) {
    case 1:
        g_frameCount++;
        g_netClock++;
        reinterpret_cast<CRaceClock *>(p + 0x7040)->Update();
        g_raceClock.Update();
        g_feFade.m_19fd = true;
        current = reinterpret_cast<CLink *>(thing);
        thing = 0;
        reinterpret_cast<CStateMachine *>(&g_menuFlow)->CStateMachine::Update();
        g_feFade.Func_636D0();
        state = 7;
        break;
    // esc482: arms in the game's layout order (1, 6, 10, 11, 8, 7/9, 12, 4; case 5 enters the frame step
    // inside the mode-4 arm at 0x16A72).
    case 6:
        g_frameCount++;
        g_netClock++;
        reinterpret_cast<CRaceClock *>(p + 0x7040)->Update();
        g_raceClock.Update();
        g_feFade.m_19fd = true;
        feLocalPlayer = -1;
        fe2E1E0 = -1;
        fe2E1E4 = -1;
        if (!g_fe_5A3749) {
            input.StopRumble();
            input.Poll();
        }
        EntityMgr_Release(&g_world);
        loading = false;
        current->V04();
        current = reinterpret_cast<CLink *>(thing);
        thing = 0;
        saverOn = false;
        saverRequest = false;
        reinterpret_cast<CStateMachine *>(&g_menuFlow)->CStateMachine::Update();
        g_feFade.Func_636D0();
        state = 7;
        break;
    case 10:
        feLocalPlayer = -1;
        fe2E1E0 = -1;
        fe2E1E4 = -1;
        input.StopRumble();
        g_soundMgr.StopAll();
        EntityMgr_Release(&g_world);
        loading = false;
        *(reinterpret_cast<char *>(current) + 0x1C0) = 1;
        state = 11;
        mode = 11;
    case 11:
        if (BeginTask()) {
            state = 12;
            mode = 12;
        }
        break;
    case 8:
        g_frameCount++;
        g_netClock++;
        reinterpret_cast<CRaceClock *>(p + 0x7040)->Update();
        g_raceClock.Update();
        g_feFade.m_19fd = true;
        feLocalPlayer = -1;
        fe2E1E0 = -1;
        fe2E1E4 = -1;
        input.StopRumble();
        g_soundMgr.StopAll();
        EntityMgr_Release(&g_world);
        loading = false;
        *(reinterpret_cast<char *>(current) + 0x1C0) = 1;
        state = 9;
        mode = 9;
        break;
    case 7:
    case 9:
        if (BeginTask()) {
            state = 4;
            mode = 4;
        }
        break;
    case 12:
        current->V05();
        state = 4;
        mode = 4;
    case 4:
        loading = EntityMgr_LoadStep(&g_world);
        if (!loading) {
            g_frameCount++;
            g_netClock++;
            reinterpret_cast<CRaceClock *>(p + 0x7040)->Update();
            g_raceClock.Update();
            g_feFade.m_19fd = true;
            reinterpret_cast<CStateMachine *>(&g_menuFlow)->CStateMachine::Update();
            g_feFade.Func_636D0();
            if (!g_fe_5A3749) {
                input.StopRumble();
                input.Poll();
            }
            g_soundMgr.Service();
            g_netSession.Func_FC710();
            if (CB3GameMode *m = current->mode)
                m->V28();
            g_netSession.Func_FC990();
        } else {
            if (current) {
                CB3GameMode *m = current->mode;
                if (m)
                    m->ResetForRace();
            }
            {
                CFrameTimer *timer = reinterpret_cast<CFrameTimer *>(p + 0x2E198);
                timer->m_mode = 0;
                timer->m_accum = 0;
                timer->m_lastCount.QuadPart = 0;
                timer->m_pending = 0;
                timer->m_lastFrames = 0;
                timer->m_bonusFrames = 0;
            }
            state = 5;
            mode = 5;
            g_menuFlow.EnterFromGame();
    case 5:
            UpdatePreSimulation();
            int step = stepNormal;
            if (step == 3)
                step = stepSaver;
            // matching: Check2d0 writes all of EAX (0x172E3) but the caller tests AL (0x16AA3); `(char)` gives that
            // (a bool Check2d0 costs its own MATCH: xor al,al / mov al,1)
            if (feLocalPlayer == -1 && !(char)g_game.Check2d0())
                RaceField<bool>(this, 0x2E1CC) = false;
            else
                RaceField<bool>(this, 0x2E1CC) = true;
            RaceField<int>(this, 0x2E198) = step;
            for (int i = 0; i < frameSteps; i++) {
                if (fe2E1E0 != -1) {
                    RaceField<int>(this, 0x2E1C0) = i;
                    break;
                }
                {
                    g_frameCount++;
                    g_netClock++;
                    reinterpret_cast<CRaceClock *>(p + 0x7040)->Update();
                    g_raceClock.Update();
                    if (!g_fe_5A3749)
                        input.Poll();
                    // esc482 behaviour fix: +0x28930 / +0x28954 hold the players' CPad pointers (0x16B21:
                    // mov eax,[ebp+0x28930]; the draft passed the field's address).
                    if (RaceField<CPad *>(this, 0x28930)->AnyButton())
                        RaceField<float>(this, 0x2894C) = g_audioTime;
                    if (RaceField<CPad *>(this, 0x28954)->AnyButton())
                        RaceField<float>(this, 0x28970) = g_audioTime;
                    UpdateDebugMaxima();
                    if (!g_app.m_25f4)
                        g_taskFlag649B9B = 0;
                    if (g_3EAD58 >= 0.0f)
                        g_3EAD58 = g_3EAD58 - g_timeStep * 24.0f;
                    // esc482 behaviour fix: only with no local player AND the flag set (0x16BA1: jne past the
                    // call at 0x16BB3); the draft called it whenever feLocalPlayer != -1.
                    if (feLocalPlayer == -1 && g_app.paused)
                        UpdateCurrent();
                    if (g_app.paused && g_menuFlow.m_current)
                        g_menuFlow.m_current->OnMessage(4, g_menuFlow.m_context, 0, 0);
                    g_feFade.Func_636D0();
                    if (state != 5)
                        break;
                }
            }
            FrameService();
            if (saverOn)
                frameSteps = reinterpret_cast<CFrameTimer *>(p + 0x2E198)->Update(2, 8);
            else
                frameSteps = reinterpret_cast<CFrameTimer *>(p + 0x2E198)->Update(1, 4);
            RenderCurrent();
        }
    }
    g_graphicsManager.RenderWater(0);
    if (g_feFade.m_screen || g_feFlag555D5A)
        reinterpret_cast<CSpriteView *>(&g_feFade.m_texDict)->Render(0, (int)g_feFade.m_viewCamera);
    g_eaTraxDisplay.Render();
    RwObjectRelease(*reinterpret_cast<int *>(reinterpret_cast<char *>(g_graphicsManager.m_currentView) + 0x58));
    g_graphicsManager.m_currentView = 0;
    g_graphicsManager.m_currentView2 = 0;
    g_graphicsManager.m_feClearedFlag = false;
    RwCameraSetup(g_graphicsManager.m_rwCamera, 0, 1);
    reinterpret_cast<CPlayerFlow *>(p + 0x28980)->m_c46 = false;    // +0x295C6
    reinterpret_cast<CPlayerFlow *>(p + 0x295D0)->m_c46 = false;    // +0x2A216
}

// FUNCTION: 0x00016d00
// esc87: `quit` is a real bool member: a store through RaceField's char*-derived pointer aliases the
// flow's vptr load (mov eax,[edi+0x28980]), which the game schedules above the byte store.
// Leaves the race for the front end: aborts loads, stops the music and the audio engine, resets
// the entity effects, the menu flow, the net session and the per-player flows, frees the audio
// buffers and returns the object to state 3.
void CB3Game::ShutdownRace()
{
    reinterpret_cast<CLoadQueue *>(reinterpret_cast<char *>(this) + 0x7C3C)->Abort();
    g_graphicsManager.Func_2EE70();
    if (MusicStream()->m_decoder)
        MusicStream()->Stop();
    reinterpret_cast<IDirectSoundStream *>(g_soundMgr.m_musicStream)->Release();
    g_statusTable.m_lock1F.busy = 2;
    g_soundMgr.Func_1CA620();
    CSoundMgr *mgr = &g_soundMgr;
    mgr->DisableEffects();
    g_statusTable.m_lock20.busy = 2;
    EntityMgr_ResetEffects(&g_world);
    g_menuFlow.Shutdown();
    g_netSession.Func_FCB30();
    quit = false;
    current = 0;
    thing = 0;
    reinterpret_cast<CPlayerFlow *>(reinterpret_cast<char *>(this) + 0x28980)->Shutdown();
    reinterpret_cast<CPlayerFlow *>(reinterpret_cast<char *>(this) + 0x295D0)->Shutdown();
    RaceField<int>(this, 0x2E18C) = 0;
    RaceField<int>(this, 0x2E190) = 0;
    MmFreeContiguousMemory(g_statusTable.m_buffers[0]);
    MmFreeContiguousMemory(g_statusTable.m_buffers[1]);
    MmFreeContiguousMemory(g_statusTable.m_buffers[2]);
    mode = 3;
    state = 3;
}

// FUNCTION: 0x00016e00
// Starts the current task: services the sound manager, then sets the frame timer's step (a 60 Hz
// or 50 Hz frame; the race-like modes use a 30/25 Hz step) and mirrors the task's reset flag.
// The game-mode slots 36/37 and the task's slot 1 are not typed in the shared headers.
bool CB3Game::StartTask()
{
    g_soundMgr.Service();
    if (!TaskOf(this)->Start())
        return false;

    char *self = reinterpret_cast<char *>(this);
    CFrameTimer *timer = reinterpret_cast<CFrameTimer *>(reinterpret_cast<char *>(&g_game) + 0x2e198);
    if (current == reinterpret_cast<CLink *>(self + 0x2ce68)
        || (TaskOf(this)->mode && (TaskOf(this)->mode == reinterpret_cast<CTaskMode *>(self + 0x2de5c)
                                   || TaskOf(this)->mode == reinterpret_cast<CTaskMode *>(self + 0x2ded0)))) {
        if (g_pal50Hz)
            timer->Init(40.0f, 0.0f);
        else
            timer->Init(33.333332f, 0.0f);
    } else {
        if (g_pal50Hz)
            timer->Init(20.0f, 0.0f);
        else
            timer->Init(16.666666f, 0.0f);
    }
    g_taskFlag649B9B = *(reinterpret_cast<char *>(TaskOf(this)) + 0x1b4);
    return true;
}

// FUNCTION: 0x00016ef0
// Pause/resume bookkeeping: keeps the race clock's running latch in step with the race flag, mirrors
// the screen-saver byte into the render state, and handles the front end's pending local-player
// requests (+0x2E1E0 pause, +0x2E1E4 resume: pauses voices, music and rumble).
void CB3Game::UpdatePreSimulation()
{
    // matching: g_paused is read at each test, not cached in a local first (a `bool app = g_paused`
    // local: 28, -1 lands in EBX instead of EBP)
    if (feLocalPlayer < 0 && !g_752D31 && !g_752D30) {
        if (g_game.flag && g_paused) {
            if (!g_raceClock.m_running) {
                g_raceClock.Update();
                g_raceClock.m_running = true;
            }
        } else if (g_raceClock.m_running) {
            g_raceClock.Update();
            g_raceClock.m_running = false;
        }
    }
    if (g_paused) {
        bool saver = saverRequest;
        if (saverOn != saver) {
            saverOn = saver;
            if (saver)
                RwXbSetRenderStateOOL(0x7F, 0x80000002);
            else
                RwXbSetRenderStateOOL(0x7F, 0x80000001);
        }
        int request = fe2E1E0;
        if (request != -1) {
            feLocalPlayer = request;
            if (g_raceClock.m_running) {
                g_raceClock.Update();
                g_raceClock.m_running = false;
            }
            g_soundMgr.PauseVoices();
            if (!(g_sfxMixFlagsA & 0x10))
                IDirectSoundStream_Pause(reinterpret_cast<LPDIRECTSOUNDSTREAM>(g_soundMgr.m_musicStream), DSSTREAMPAUSE_PAUSE);
            CInput *pads = &input;
            pads->SetRumbleEnabled(true);
            pads->rumbleOff = true;
            fe2E1E0 = -1;
            fe2E1E4 = -1;
        }
        if (feLocalPlayer != -1) {
            if (fe2E1E4 != -1) {
                if (feLocalPlayer == fe2E1E4) {
                    feLocalPlayer = -1;
                    g_soundMgr.Slot1();
                    CInput *pads = &input;
                    pads->SetRumbleEnabled(false);
                    pads->rumbleOff = false;
                    if (!g_raceClock.m_running) {
                        g_raceClock.Update();
                        g_raceClock.m_running = true;
                    }
                }
                fe2E1E0 = -1;
                fe2E1E4 = -1;
            }
        }
    }
}

// CVec2 comparison as a helper: the loads come out in the game's order (an open-coded || does not).
static inline bool Differs(const CVec2 &a, const CVec2 &b) { return a.x != b.x || a.y != b.y; }

// FUNCTION: 0x00017060
// Per-frame update of the current task: the online session around it, the ghost/entity manager
// while paused-online, then the task's slot 2 (Update).
void CB3Game::UpdateCurrent()
{
    g_netSession.Func_FC710();
    if (g_game.flag && g_paused)
        g_world.Update();
    TaskOf(this)->Update();
    g_netSession.Func_FC990();
}

// FUNCTION: 0x000170b0
// esc91: frameSteps/frameDt are real members (a RaceField store aliased feLocalPlayer and kept its
// cmp below the mulss); each flow is addressed from `this` (the game's lea esi,[edi+0x295d0], not
// flows+1); harness stand-ins: Func_13EF40 uses this only before its call (this=EAX), Tick has the
// real early-out on +0xC44.
// Per-frame service of the race object: reports the frame to the net listener, services the audio
// engine and, while no local player has paused, advances both player flows by the frame time.
void CB3Game::FrameService()
{
    if (g_paused && g_menuFlow.m_current)
        g_menuFlow.m_current->OnMessage(4, g_menuFlow.m_context, 0, 0);
    if (*reinterpret_cast<int *>(reinterpret_cast<char *>(&g_soundMgr) + 0x2E14) == 0x17)
        g_vehicleAudioMgr.Func_13EF40();
    g_soundMgr.Service();
    float dt = (float)frameSteps * g_frameTime;
    frameDt = dt;
    if (feLocalPlayer == -1 && g_app.showA) {
        reinterpret_cast<CPlayerFlow *>(reinterpret_cast<char *>(this) + 0x28980)->Tick(dt);
        reinterpret_cast<CPlayerFlow *>(reinterpret_cast<char *>(this) + 0x295D0)->Tick(frameDt);
    }
}

// FUNCTION: 0x000171a0
// Accumulates the change of the screen position adjustment, then calls the task's slot 3 (Render).
void CB3Game::RenderCurrent()
{
    if (Differs(g_graphicsManager.m_screenOffset, g_graphicsManager.m_screenLast)) {
        CVec2 d = g_graphicsManager.m_screenOffset - g_graphicsManager.m_screenLast;
        g_graphicsManager.m_screenAccumX += d.x;
        g_graphicsManager.m_screenAccumY += d.y;
        g_graphicsManager.m_screenLast = g_graphicsManager.m_screenOffset;
    }
    TaskOf(this)->Render();
}

// FUNCTION: 0x00017250
bool CB3Game::BeginTask()
{
    bool ok = false;
    g_frameCount++;
    g_netClock++;
    reinterpret_cast<CRaceClock *>(reinterpret_cast<char *>(this) + 0x7040)->Update();
    g_raceClock.Update();
    if (StartTask())
        ok = true;
    else
        g_feFade.m_19fd = true;
    if (g_menuFlow.m_current)
        g_menuFlow.m_current->OnMessage(4, g_menuFlow.m_context, 0, 0);
    g_feFade.Func_636D0();
    return ok;
}

// FUNCTION: 0x000172d0
int CB3Game::Check2d0()
{
    if (flag && g_paused)
        return 0;
    return 1;
}

// FUNCTION: 0x000172f0
void CB3Game::Set2f0(CB3FrontEnd *t)
{
    if (mode == 5) {
        thing = t;
        state = 6;
    }
}

// The game-mode rules object's slot 36 (+0x90) returns an int; the shared headers declare it void.
// MERGE ITEM (gamemodes/gamemode.h, app/racetask.h): type slot 36.
struct CModeSlot36
{
#define S4(n) virtual void V##n##a(); virtual void V##n##b(); virtual void V##n##c(); virtual void V##n##d();
    S4(0) S4(1) S4(2) S4(3) S4(4) S4(5) S4(6) S4(7) S4(8)
#undef S4
    virtual int Slot36();
};

// FUNCTION: 0x00017310
// True while the current task shows a replay (game-mode slot 36 = 6, or slot 37 in 3..5).
bool CB3Game::IsShowingReplay()
{
    if (!current)
        return false;
    CTaskMode *rules = TaskOf(this)->mode;
    if (!rules)
        return false;
    CModeSlot36 *slots = reinterpret_cast<CModeSlot36 *>(rules);
    if (slots->Slot36() == 6
        || rules->ReplayType() == 3 || rules->ReplayType() == 4 || rules->ReplayType() == 5)
        return true;
    return false;
}

// FUNCTION: 0x00017370
bool CB3Game::Is370()
{
    if (current && current->owner == reinterpret_cast<CTask *>(&series))
        return true;
    return false;
}

// FUNCTION: 0x00017390
bool CB3Game::Is390()
{
    if (current && current == &g_special)
        return true;
    return false;
}

// FUNCTION: 0x000173b0
// Selects the US-English text banks (this is unused).
void CB3Game::SetUsLanguage(const char **globalBank, const char **headBank)
{
    CONV_STACK_THIS();                  // `this` stays on the stack (ret 4) although it is unused
    *globalBank = "Data/GlobalUs.bin";
    g_language = 1;
    *headBank = "Data/HeadUs.bin";
    UpdateNumberSeparators();
}

// FUNCTION: 0x000173d0
void UpdateNumberSeparators()
{
    UTF16 thousand, decimal;
    switch (g_language) {
    case 4:
        thousand = ' ';
        decimal = '.';
        break;
    case 5:
    case 6:
    case 10:
        thousand = '.';
        decimal = ',';
        break;
    default:
        thousand = ',';
        decimal = '.';
        break;
    }
    g_thousandSep = thousand;
    g_decimalPoint = decimal;
}

// The car slots a race set-up fills, seen through the three object arrays that hold them: the two
// racers (CRacer, 0x27E0 each, g_raceState.racerPool), team B's AI drivers (0x2470 each, 0x73F190)
// and the opponents (0x1AB0 each, 0x74A7C0 = g_world+0x13BDC0). Each keeps the car id at
// +0x1970, its category at +0x1980 and the colour's low byte at +0x69.
struct SCarSlotView
{
    char  pad000[0x69];
    char  flag;                         // +0x69
    char  pad06A[0x1970 - 0x6A];
    CgsID car;                          // +0x1970
    char  pad1978[0x1980 - 0x1978];
    int   category;                     // +0x1980
};
template <int SIZE> struct SCarSlot : SCarSlotView { char tail[SIZE - sizeof(SCarSlotView)]; };

#define g_gameData IN_OBJECT(g_world, 0x1265c0, CB3GameData *)  // 0x00734FC0 (the same address as g_vehicleModelSet)
// 0x1AACB0 (mgr=EAX, numOpponents=ECX, numB=EDX, numA on the stack, ret 4): clears the entity
// manager's slot lists and counts the race's cars (not decompiled yet).
void __stdcall EntityMgr_StartRace(CB3World *mgr, int numB, int numOpponents, int numA);

// FindCarIndex (0x158A60) as the loops below expand it.
static inline int FindCarIndexInline(CgsID id)
{
    for (int i = 0; i < NUM_CARS; i++) {
        if (g_carIds[i] == id)
            return i;
    }
    return -1;
}

// One car slot: the id, its vehicle category and the colour's low byte.
static __forceinline void FillCarSlot(SCarSlotView *slot, const SCarId &car, const int &colour)
{
    slot->car = *(const CgsID *)&car;
    int index = FindCarIndexInline(slot->car);
    if (index == -1)
        slot->category = 0;
    else
        slot->category = g_vehicleCategory[index];
    slot->flag = (char)colour;
}

// FUNCTION: 0x00017450 ?Start@CTaskLink@@UAE_NXZ
// (f2c 6 -> MATCH: the first loop's `add edx,8` / `add eax,0x27E0` order follows the base the car array is
// read from: `this` + member offset, not the Data() sub-object pointer; esc187/esc323/esc660 tried ~40 loop
// and helper forms on the data-pointer base, all 6 or worse.)
// Start the race a task was set up for: copy the set-up's cars into the car slots, hand the track
// and event to the world environment and entity manager, then start the mode and its owner.
// (this is a CRaceSetup: the task classes derive from the set-up's layout.)
// The base class's own slot 1 (esc681): the stage classes' Start overrides call it qualified.
bool CTaskLink::Start()
{
    if (reset) {
        CRaceSetup *setup = (CRaceSetup *)this;
        SRaceSetupData *data = setup->Data();
        EntityMgr_StartRace(&g_world, data->numB, data->numOpponents, data->numA);
        // f2c: the cars and colours are read as the set-up's own members (this + 0x10 + i*8). Through the
        // data pointer (`data->cars[i]` = (this + 8) + 8 + i*8) the first loop advanced its slot pointer
        // before its car pointer (6 -> MATCH).
        SCarSlot<0x27E0> *racers = (SCarSlot<0x27E0> *)g_raceState.racerPool;
        for (int i = 0; i < data->numA; i++)
            FillCarSlot(&racers[i], setup->m_cars[i], setup->m_colours[i]);
        SCarSlot<0x2470> *drivers = (SCarSlot<0x2470> *)g_raceState.aiDrivers;
        for (int i = 0; i < data->numB; i++)
            FillCarSlot(&drivers[i], setup->m_cars[2 + i], setup->m_colours[2 + i]);
        SCarSlot<0x1AB0> *opponents = (SCarSlot<0x1AB0> *)((char *)&g_world + 0x13BDC0);
        for (int i = 0; i < data->numOpponents; i++)
            FillCarSlot(&opponents[i], setup->m_cars[7 + i], setup->m_colours[7 + i]);
        if (data->track != 0) {
            strncpy((char *)&g_gameData + 0x458, data->trackPath, 0x100);
            g_gameData.m_589 = true;
        }
        CgsID event = data->event;
        if (event != 0) {
            *(CgsID *)((char *)&g_gameData + 0x558) = event;
            g_gameData.m_58A = true;
        }
        EntityMgr_SetTrack(&g_world, data->track);
        float *view = (float *)((char *)&g_graphicsManager + 0x68);
        view[0] = 15.0f;
        view[1] = 30.0f;
        view[2] = 60.0f;
        view[3] = 20.0f;
        view[4] = 80.0f;
        reset = false;
    }
    if (mode)
        mode->V01();
    if (owner)
        owner->Slot1();
    return true;
}

// FUNCTION: 0x00017740 ?V15@CB3GameMode@@UAEHXZ
int CB3GameMode::V15() { return 3; }

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
extern const CStateEntry g_menuStateTable[59] = {        // 0x0038A8F0
    { 0x94413FA737AAA797ui64, 24 }, { 0x94413EDB6B01A028ui64, 48 }, { 0x94413EE6EE66CE78ui64, 144 },
    { 0x94413F33F6D41B00ui64, 168 }, { 0x94413FC035B0F871ui64, 192 }, { 0x94413CAD86353F29ui64, 224 },
    { 0x94413CD3ABD53F29ui64, 256 }, { 0x9441407ECBC88C0Fui64, 288 }, { 0x94413FD6EF6E02D9ui64, 312 },
    { 0x94414032DE75847Dui64, 344 }, { 0x943D84EEB02101E9ui64, 376 }, { 0x94413E52C3BF9CAAui64, 424 },
    { 0x94413E497BA7576Bui64, 456 }, { 0x94413E532FEFE99Eui64, 480 }, { 0x94413EA2F74259FFui64, 504 },
    { 0x94413EA3518C496Cui64, 528 }, { 0x94414082ECC11C0Aui64, 552 }, { 0x944140403E74F2B0ui64, 576 },
    { 0x94413E0BA2B41647ui64, 608 }, { 0x94413FC112F8BDA7ui64, 656 }, { 0x94413FEB5B627369ui64, 688 },
    { 0x94413FC15F5A6380ui64, 712 }, { 0x94413FC1552CB98Fui64, 744 }, { 0x94413FC15558865Fui64, 768 },
    { 0x94413FC15F6D9400ui64, 792 }, { 0x94413FC1552CB1E0ui64, 824 }, { 0x94413FC155240E48ui64, 848 },
    { 0x94413FC1552437EAui64, 872 }, { 0x94413FC155243242ui64, 896 }, { 0x94413FC15523D68Aui64, 920 },
    { 0x94413FC109F9B21Bui64, 944 }, { 0x94413FC165859B62ui64, 968 }, { 0x94413FC165853C68ui64, 992 },
    { 0x94413FC165857D40ui64, 1024 }, { 0x94413E09C8DC7ACAui64, 1120 }, { 0x94413FC16D891965ui64, 1144 },
    { 0x94413FC178615E97ui64, 1168 }, { 0x94414036C5AD5E97ui64, 1208 }, { 0x94413E09C8514CA1ui64, 1240 },
    { 0x94413E2ECD875C80ui64, 1264 }, { 0x94413FA75E03E9D1ui64, 1288 }, { 0x60D6B07214065F27ui64, 1320 },
    { 0x94413E2EC6D1AFF5ui64, 1352 }, { 0x944140D320FEDE85ui64, 1384 }, { 0x94414018F8506AFEui64, 1424 },
    { 0x94414018F8512871ui64, 1456 }, { 0x94414018F847A2EAui64, 1552 }, { 0x94414018F84B7CB7ui64, 1488 },
    { 0x94414018F84E7822ui64, 1520 }, { 0x94414018F847A2EAui64, 1552 }, { 0x94414018F8506BD2ui64, 1584 },
    { 0x94413FEA821D8028ui64, 1728 }, { 0x9441407F0FDC9797ui64, 1752 }, { 0x94413E2F8A91F137ui64, 1784 },
    { 0x9441401B116D104Fui64, 2056 }, { 0x94413E52D9756028ui64, 2096 }, { 0x94414018F8535FC2ui64, 2344 },
    { 0x94413E70BF8E74AFui64, 2376 }, { 0x0000000000000000ui64, 0 },
};
UTF16 g_thousandSep = ',';                               // 0x003F7B00
UTF16 g_decimalPoint = '.';                              // 0x003F7B04
bool g_flag3F7B14 = true;                                // 0x003F7B14
int g_idBlock[31];                                       // 0x00420BE0 (b6x: 31, g_420C5C follows)
char g_profileBuf44CB20[1180];                           // 0x0044CB20
SProfileRecord *g_profile;                               // 0x0044CFBC
int g_profileResets;                                     // 0x0044CFC0
int g_language;                                          // 0x0045B9BC
bool g_pal50Hz;                                          // 0x0045B9C0
char g_eaTraxMem[240];                                   // 0x0045B9E0
CB3EATraxDisplay g_eaTraxDisplay;                        // 0x0045BAD0
CCarSlots g_carSlots;                                    // 0x00464018
int g_499E48;                                            // 0x00499E48
int g_frameInterval;                                     // 0x0049C11C
float g_frameStep;                                       // 0x0049C120
SThreadHandle g_threads[4];                              // 0x0049FA54
int g_netClock;                                          // 0x004A1D84
CValueDB *g_valueDB;                                     // 0x004A1E94
int g_frameCount;                                        // 0x004A1EB4
int g_frameCountNext;                                    // 0x004A1EB8
CAppState g_app;                                         // 0x004A4B90
#define g_textBank2 IN_OBJECT(g_game, 0x2e190, CTextBank **)  // 0x004D5330
#define g_fe_4D537C IN_OBJECT(g_game, 0x2e1dc, int *)  // 0x004D537C
#define g_textBankBuffer IN_OBJECT(g_game, 0x2e1fc, void **)  // 0x004D539C
#define g_headBankBuffer IN_OBJECT(g_game, 0x2e200, void **)  // 0x004D53A0
#define g_raceFrameTime IN_OBJECT(g_game, 0x2e210, float *)  // 0x004D53B0
#define g_4D53BC IN_OBJECT(g_game, 0x2e21c, char *)  // 0x004D53BC
#define g_camFlag1 IN_OBJECT(g_game, 0x2e21d, bool *)  // 0x004D53BD
#define g_camFlag2 IN_OBJECT(g_game, 0x2e21e, bool *)  // 0x004D53BE
// ==== end of data ====
