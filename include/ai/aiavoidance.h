// The AI avoidance map and its owner (config/tu_split.csv tu 469, 0x16C370-0x1706A0; PS2 map names
// CB3AIAvoidanceMap / CB3AIAvoidance). The avoidance object is embedded at CAIPlanner+0x2B0
// (include/ai/aiplanner.h calls it CAILanePicker); the map is its base class. Names of fields are
// placeholders.
#ifndef AI_AIAVOIDANCE_H
#define AI_AIAVOIDANCE_H

#include "core/inobject.h"
#include "core/vec4.h"
#include "core/matrix.h"
#include "ai/aigaps.h"                  // CAIRacerBack, CAISegHolder
#include "traffic/trafficcar.h"         // CTrafficBody
#include "vehicle/carentity.h"

// A racer as the avoidance map reads it (the racer is also a car object: its world matrix is at
// +0x10, its collision body at +0x50). TODO(merge): game/racers.h's CRacer.
struct CAIAvoidProgress                 // CRaceProgress at racer+0x10D0 (game/racers.h)
{
    char           m_pad0[0xC8];
    CAIRacerBack  *m_racer;             // +0xC8
};

struct __declspec(align(16)) CAIAvoidRacer
{
    char           m_pad00[0x10];
    CMatrix        m_matrix;            // +0x10 (position row = +0x40)
    CTrafficBody  *m_body;              // +0x50
    char           m_pad54[0x10DC - 0x54];
    float          m_time;              // +0x10DC race time
    char           m_pad10E0[0x1198 - 0x10E0];
    CAIRacerBack  *m_1198;              // +0x1198 (progress.racer)
    char           m_pad119C[0x134C - 0x119C];
    int            m_state;             // +0x134C 0 = not racing
    char           m_pad1350[0x15DC - 0x1350];
    CAIAvoidRacer *m_15dc;              // +0x15DC
    char           m_pad15E0[0x1654 - 0x15E0];
    float          m_1654;              // +0x1654
    char           m_pad1658[0x18C4 - 0x1658];
    CAISegHolder  *m_lane;              // +0x18C4
    unsigned short m_seg;               // +0x18C8
    char           m_pad18CA[0x18FA - 0x18CA];
    bool           m_18fa;              // +0x18FA
    char           m_pad18FB[0x1920 - 0x18FB];
    int            m_kind;              // +0x1920 0 = human player
    char           m_pad1924[0x19BC - 0x1924];
    signed char    m_slot;              // +0x19BC
    char           m_pad19BD[0x1AF0 - 0x19BD];
    CVec4          m_1af0;              // +0x1AF0
    CVec4          m_1b00;              // +0x1B00
    char           m_pad1B10[0x1BB8 - 0x1B10];
    CAIAvoidRacer *m_1bb8;              // +0x1BB8
    char           m_pad1BBC[0x2440 - 0x1BBC];
    CCarEntity    *m_car;               // +0x2440
    float          m_2444;              // +0x2444
    float          m_2448;              // +0x2448
    char           m_pad244C[0x27D8 - 0x244C];
    bool           m_out;               // +0x27D8
    char           m_pad27D9[0x27E0 - 0x27D9];
};

// Road-lane queries (ai_016; names are placeholders). 0x1742F0: from in EAX, lane and to on the
// stack (ret 8), result in XMM0. 0x175390: seg in EAX, lane in ECX, two stack args (ret 8); declared
// (lane, seg, ...) because all four game call sites set EAX before ECX (0x16DD46, 0x16DE52, 0x16FBF2,
// 0x17551E; R9). 0x174880: lane in ECX, two stack args (ret 8).
float __stdcall AILaneLength(unsigned short from, CAISegHolder *lane, unsigned short to);
void  __stdcall AILanePoint(CAISegHolder *lane, unsigned short seg, int side, CVec4 *out);
void  __stdcall AILaneRight(CAISegHolder *lane, unsigned short seg, CVec4 *out);

// 0x1754B0 (ai_016): lane=EDI, seg=ESI, pos on the stack (ret 4); offset of pos from the lane start along its right vector / lane length.
float __stdcall AILaneOffset(CAISegHolder *lane, unsigned short seg, const CVec4 *pos);

// The tuned risk scale (0x5A96EC, .data; set elsewhere).
extern float g_aiRiskScale;

// Near traffic per racer slot (traffic_003): up to 25 car indices per slot, and the counts.
#define g_aiNearCarIds IN_OBJECT(g_world, 0x3aff8, unsigned char (*)[][25])  // 0x006499F8
#define g_aiNearCarCount IN_OBJECT(g_world, 0x3b136, unsigned char (*)[])  // 0x00649B36

struct CRoadSeg;

// A flow (traffic) car as CB3AIAvoidanceMap::CheckCrashingTraffic reads it (p321_ai): velocity at +0xB0
// (w = speed), world matrix pointer at +0x204, traffic driver slot at +0x242B. Also read through the racer's car (+0x2440).
struct __declspec(align(16)) CAIFlowCar
{
    char     pad00[0xB0];
    CVec4    m_vel;                     // +0xB0 (w = speed at +0xBC)
    char     padC0[0x204 - 0xC0];
    CMatrix *m_matrix;                  // +0x204
    char     pad208[0x242B - 0x208];
    signed char m_slot;                 // +0x242B
};

struct CB3AIAvoidanceMap;
// 0x16D420 (ai_014, not decompiled; ten stack arguments, ret 0x28): adds the swept box of a crashing car:
// two world rows (p0/p1 are the translation rows of the matrix at the start and end of the sweep).
void __stdcall AIAddSweptBox(CB3AIAvoidanceMap *map, int kind, float side, float dist, float cover,
                   CVec4 *p0, CVec4 *p1, CVec4 *at0, CVec4 *at1, const CVec4 *box);

struct __declspec(align(16)) CB3AIAvoidanceMap
{
    CVec4          m_00;                // +0x00
    CVec4          m_10;                // +0x10
    CVec4          m_20;                // +0x20
    CVec4          m_30;                // +0x30
    signed char    m_a[256];            // +0x40 risk by channel
    unsigned char  m_b[256];            // +0x140 (0xFF = unused)
    short          m_c[256];            // +0x240
    unsigned char  m_440;               // +0x440
    unsigned char  m_441;               // +0x441
    unsigned char  m_442;               // +0x442
    char           m_pad443;
    float          m_444;               // +0x444
    float          m_448;               // +0x448
    float          m_44c;               // +0x44C
    float          m_450;               // +0x450
    CAIAvoidRacer *m_racer;             // +0x454

    bool Prepare(CAIAvoidRacer *racer);                 // 0x16D200 (this=ECX, racer=EAX)
    void Update(bool crashing);                         // 0x16D2F0 (this=EAX, ret 4)
    void CheckTraffic();                                // 0x16EA40 (this=EAX)
    void AddTrafficCars();                              // 0x16EB60 (this=EAX)
    void CalculateCarCoverage();                        // 0x170100 (this=ESI)
    int  CalcRiskOfPosition(CAISegHolder *lane, unsigned short seg, const CVec4 *pos,
                            float *a, float *b, float *c);  // 0x16FB50 (this=ESI, lane=EBX, seg=EDI, ret 0x10)

    // Out-of-line copies at 0x16C370 / 0x16C390 (this=EAX, index=ECX; p331_ai): free space (0..8) and cover value of a channel.
    float FreeSpaceAt(int i);       // 0x16C370 the plain (out-of-line) twin of GetFreeSpace (this=EAX, i=ECX); the game's callers call it
    float CoverValueAt(int i);      // 0x16C390 the plain twin of GetCoverValue (this=EAX, i=ECX)
    // m65x (found by m60x): the table entry in a local gives GenerateTarget 0x16C4B0 one symbol more per inlined call, which decides the order of its reloads
    // (20 without, 0 with). GenerateTarget is the only user.
    float GetFreeSpace(int i) const { int n = m_b[i]; return (float)n * (8.0f / 255.0f); }
    float GetCoverValue(int i) const { int n = m_c[i]; return (float)n * (500.0f / 32767.0f); }

    // Not decompiled.
    void CalculateCarPositionInMap();                   // 0x170260 (this=EBX)
    void CheckNoGoZones();                              // 0x16F6C0 (this on the stack, ret 4)
    void CheckCrashingTraffic();                        // 0x16EC70 (this=EDI)
    void AddBox(const CMatrix *m, const CVec4 &v, bool a, bool b, int kind, const CVec4 *box);  // 0x16E5E0 (this=ESI, ret 0x18; b read as a byte, esc467)
    void AddSpan(CRoadSeg *seg, unsigned short node, signed char risk, float cover, float c);   // 0x16F400 (this=EBX, seg=EAX, node=EDX, ret 0xC; p296)
    void __fastcall GetChannelRisk(int channel, float *a, float *b, float *c);    // 0x16FCD0 (this=ECX, channel=EDX, ret 0xC)
};

// 0x16F000 (ai_014): map on the stack, ret 4; the channel to aim at.
int __stdcall AIFindBestChannel(CB3AIAvoidanceMap *map);

struct __declspec(align(16)) CB3AIAvoidance : CB3AIAvoidanceMap
{
    CVec4          m_460;               // +0x460
    CVec4          m_470;               // +0x470
    float          m_480;               // +0x480
    float          m_484;               // +0x484
    float          m_488;               // +0x488
    float          m_48c;               // +0x48C
    float          m_490;               // +0x490
    float          m_494;               // +0x494
    float          m_498;               // +0x498
    float          m_49c;               // +0x49C
    char           m_pad4a0[0x4A4 - 0x4A0];
    CAIAvoidRacer *m_owner;             // +0x4A4
    char           m_pad4a8[0x4AC - 0x4A8];
    unsigned char  m_4ac;               // +0x4AC
    bool           m_4ad;               // +0x4AD
    bool           m_4ae;               // +0x4AE
    unsigned char  m_tick;              // +0x4AF

    bool Prepare();                                     // 0x16C3B0 (this=ECX)
    void Update();                                      // 0x16C450 (this=EAX)
    void GenerateTarget();                              // 0x16C4B0 (this=ESI; not decompiled)
};

// 0x1705F0 (this=ESI): resets one AI driver (callers 0x1A9EC0 and 0x1A9F00). `index` is unused: LTCG drops the argument,
// but the callers' loops still count it up in a stack slot nothing reads (h13v: 0x1A9C50 17 -> 0).
class CB3AICar;
void ResetAIDriver(CB3AICar *self, int index);

#endif
