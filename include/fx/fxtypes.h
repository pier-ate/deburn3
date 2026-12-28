// Types of the effects at a car (src/fx/crashrecorder.cpp) and of the Crash Breaker (src/fx/crashcount.cpp). The names are ours.
#ifndef FX_FXTYPES_H
#define FX_FXTYPES_H

struct CNetSession;

// The multiplier pickups a player took in a crash (CBreakerState::m_multiplierPickups).
enum EMultiplierPickup { MULTIPLIER_HEARTBREAKER = 0, MULTIPLIER_1 = 1, MULTIPLIER_2 = 2 };

// The Crash Breaker state object at 0x739C60 (also declared opaque in hud/crashbreakerwidget.h).
// The arrays go by local player (0, 1) or by tracked car (0..0x41).
struct CBreakerState
{
    int            m_pad00, m_04, m_08;     // never used
    int            m_override;              // +0x0C (-1: none)
    int            m_randA, m_randB;
    int            m_cars[0x42];            // +0x018 tracked cars
    int            m_carValues[0x42];             // +0x120 (filled by 0x17DF50)
    float          m_shares[2][0x42];        // +0x228
    int            m_cashBonuses[2][5];     // +0x438 per player, up to 5 (9: none)
    int            m_pad460[2];                // +0x460
    int            m_recentCars[8];         // +0x468 ring of the last eight hits
    float          m_recentTimes[8];        // +0x488
    unsigned char  m_recentHead;            // +0x4A8
    bool           m_multiplierPickups[2][3];   // +0x4A9 per player, by EMultiplierPickup
    unsigned char  m_numCars;               // +0x4AF
    bool           m_hit[0x42];             // +0x4B0
    unsigned char  m_numCashBonuses[2];     // +0x4F2 per player
    unsigned char  m_breakerGiven[2];       // +0x4F4 per player: CrashBreakerVehiclesRemaining has nothing left to count
    unsigned char  m_breakerUsed[2];        // +0x4F6 per player
    bool           m_battleScoring;         // +0x4F8 the rules of the game mode (CB3CrashScore::Prepare)
    bool           m_crashBattle;           // +0x4F9
    bool           m_cooperative;           // +0x4FA
    bool           m_scoreStealer;          // +0x4FB

    void AddAward(int slot, int kind);              // 0x0017DCF0 (this=ECX, slot=EAX, ret 4)
    int  AwardTotal(int slot);                      // 0x0017DBE0 (this=ECX, slot=EAX)
    // 0x0017DD20 (this=EAX, car=ECX, the two floats and the other car on the stack, ret 0xC; caller 0x11214B).
    void ShareContact(char *car, float added, float addedOther, char *other);
};

#include "core/inobject.h"
#define g_breakerState IN_OBJECT(g_world, 0x12b260, CBreakerState *)  // 0x00739C60

int BreakerScale(int b, int a, int mode);           // 0x0017DCA0 (a=EAX, mode=ECX, b=EDX)
int MultiplierKind(const CBreakerState *state, unsigned char pickups, unsigned char partnerPickups);   // 0x0017DC40 (AL, CL, state=EDX)
void BreakerHit(char *player, char *car, CBreakerState *state);                  // 0x0017DAB0 (player=EBX, car=EDI, state=ESI)
void BreakerRefresh(CBreakerState *state);          // 0x0017E0C0 (state=EDI)
int CrashedCarValue(CBreakerState *state, int car);       // 0x0017DF50 (state=EAX, car=ECX); body in src/fx/crashcount.cpp

void NetSendCrashbreaker(CNetSession *s);            // 0x0017C0F0 (s=ESI)
void NetSendScoreStealer(CNetSession *s);            // 0x0017C130 (s=ESI)

// 0x17AB50 owner: a list of up to 0x40 distinct values at +0x230.
struct CFxList
{
    char  pad000[0x11a];
    bool  m_enabled;                // +0x11A
    char  pad11b[0x230 - 0x11b];
    int   m_items[0x40];            // +0x230
    int   m_count;                  // +0x330
    int   m_itemsLeft;                  // +0x334
};
void FxListAdd(CFxList *l, int v);                  // 0x0017AB50 (l=EAX, v=EDI)

// CFxRecord::type and CScoreMessage::type: one thing that happened in a crash; rows of g_scoreMessageTypes, named after its texts.
enum ECrashRecord
{
    CRASHREC_INTO_WALL       = 0,
    CRASHREC_INTO_VEHICLE    = 1,       // the car hit
    CRASHREC_HIT_RAMP        = 2,
    CRASHREC_ROLLOVER        = 3,       // half a roll, ends on the roof
    CRASHREC_RIGHTSIDED      = 4,       // half a roll, ends on the wheels
    CRASHREC_BARREL_ROLL     = 5,       // with the number of rolls
    CRASHREC_FRONT_FLIP      = 6,
    CRASHREC_BACK_FLIP       = 7,
    CRASHREC_HELICOPTER      = 8,       // spins in the air
    CRASHREC_CARTWHEEL       = 9,       // spins while it is more than 130 degrees from upright (see UpdateComboSpins)
    CRASHREC_HEAD_SPIN       = 0xD,     // spins on its roof; never made, the one before takes them all
    CRASHREC_SUNROOF_SKID    = 0xE,     // skids, with the length
    CRASHREC_SKID            = 0xF,
    CRASHREC_SIDE_PANEL_SKID = 0x10,
    CRASHREC_NOSE_GRIND      = 0x11,
    CRASHREC_TAIL_GRIND      = 0x12,
    CRASHREC_ROOF_WRECK      = 0x13,    // hard landings
    CRASHREC_NOSE_DIVE       = 0x14,
    CRASHREC_EXHAUST_STAND   = 0x15,
    CRASHREC_WING_MIRROR     = 0x16,
    CRASHREC_SOFT_LANDING    = 0x17,
    CRASHREC_PAYLOAD_SPILL   = 0x18,
    CRASHREC_AIR             = 0x19,    // with the seconds in the air
    CRASHREC_EXPLODED        = 0x1B,
    CRASHREC_PICKUP          = 0x1D,
    CRASHREC_EMPTY           = 0x1F
};

// SFxObj::m_orientation and the like: how a crashed car lies (ClassifyOrientation).
enum ECarLies
{
    LIES_BETWEEN   = 0,                 // none of these
    LIES_ON_WHEELS = 1,
    LIES_ON_ROOF   = 2,
    LIES_NOSE_UP   = 3,
    LIES_NOSE_DOWN = 4,
    LIES_ON_LEFT_SIDE  = 5,
    LIES_ON_RIGHT_SIDE = 6
};

// The car's own axes, as SFxObj counts the turns about them.
enum ETurnAxis { TURN_FLIP = 0, TURN_SPIN = 1, TURN_ROLL = 2 };     // end over end, about the up axis, sideways

// CScoreCombo::ScoreEvent's argument, the name of a whole crash: rows of g_scoreEvents (score/combo.cpp), named after its texts.
enum ECrashName
{
    CRASHNAME_METAL_HEAD_RUSH  = 0,     // into a rival
    CRASHNAME_CONCRETE_KISS    = 1,     // into the wall
    CRASHNAME_FENDER_BENDER    = 2,     // into a car
    CRASHNAME_DAMN_VAN         = 3,     // into a van or a truck
    CRASHNAME_TOTALLY_TRUCKED  = 4,     // into a big rig
    CRASHNAME_BUSTED           = 5,     // into a bus
    CRASHNAME_TRAILER_TRASH    = 6,
    CRASHNAME_ROLLIN           = 7,
    CRASHNAME_ROLLIN_STUNT     = 8,
    CRASHNAME_FLIPMODE         = 9,
    CRASHNAME_GLORY_VAULT      = 0xA,
    CRASHNAME_FOUR_WHEEL_FLIP  = 0xB,
    CRASHNAME_SPIN_CITY        = 0xC,
    CRASHNAME_FLY_BOY          = 0xD,   // long in the air
    CRASHNAME_CANNONBALL_1     = 0xE,   // turns about two axes; three with the same text
    CRASHNAME_CANNONBALL_2     = 0xF,
    CRASHNAME_CANNONBALL_3     = 0x10,
    CRASHNAME_DIZZY            = 0x11,  // spins on the roof
    CRASHNAME_BACK_SCRATCHER   = 0x12,  // a long skid on the roof,
    CRASHNAME_RIGHTSIDE_SLIDE  = 0x13,  // on the wheels
    CRASHNAME_WING_WALK        = 0x14,  // and on the side
    CRASHNAME_ROOF_WRECK       = 0x15,  // a hard landing on the roof,
    CRASHNAME_DOOR_SLAMMER     = 0x16,  // on the side,
    CRASHNAME_HOOD_SMASH       = 0x17,  // on the nose,
    CRASHNAME_TRUNK_SMASH      = 0x18,  // on the tail
    CRASHNAME_SUSPENSION_SMASH = 0x19,  // and on the wheels
    CRASHNAME_TRUCK_FEST       = 0x1A,  // three big rigs in one crash
    CRASHNAME_MULTI_CAR_MAYHEM = 0x1B,  // five cars
    CRASHNAME_THREES_A_CROWD   = 0x1C,  // three buses
    CRASHNAME_TAKEN_OUT        = 0x1D   // by a rival
};

// One thing that happened to a car in its crash: it slid, flew, landed on its roof, hit another car. It is a CScoreMessage
// (score/scoremessage.h). 0x10 bytes handed out by 0x17ADD0.
struct CFxRecord
{
    int   car;                          // +0x00 the car hit (a pointer), or 0
    int   type;                         // +0x04 ECrashRecord
    int   count;                        // +0x08
    float amount;                       // +0x0C metres or seconds
};

// The record of a car's crash (SFxObj below, one per racer) as the code that writes and reads its ring sees it: the last 15 things
// that happened, from which the HUD makes the lines about the crash.
struct CFxSlot
{
    char    pad000[0x100];
    int     m_count;                  // +0x100
    int     m_head;                  // +0x104
    int     m_tail;                  // +0x108
    char    pad10c[0x114 - 0x10c];
    int     m_airRecord;                  // +0x114
    char    pad118[0x198 - 0x118];
    int     m_orientation;                  // +0x198 (index into g_fxMsgTable)
    char    pad19c[0x1d8 - 0x19c];
    float   m_landingSpeed;                  // +0x1D8
    char    pad1dc[0x22c - 0x1dc];
    short   m_readIndex;                  // +0x22C
    bool    m_readBackwards;                  // +0x22E

    void       AddLandingRecord();            // 0x0017BB60 (this=ECX)
    CFxRecord *NewRecord();         // 0x0017ADD0 (this=ECX)
    void      *NextEntry();         // 0x0017AE50 (this=ECX)
};
extern const int g_fxMsgTable[];    // 0x003B03C0


// ---- the whole effects object of a car, of which CFxSlot and CFxList are views (0x17A8B0 on) ----
#include <stddef.h>
#include "core/vec4.h"
#include "core/matrix.h"
#include "vehicle/driverkind.h"

struct SFxEnt;
struct SFxCar                                   // the car an effects object follows
{
    char    pad000[0x70];
    CMatrix m_invMatrix;            // +0x70
    CVec4   m_velocity;             // +0xB0
    char    padc0[0xd0 - 0xc0];
    CVec4   m_angVelocity;          // +0xD0
    char    pade0[0x1d0 - 0xe0];
    CVec4   m_boxMax;               // +0x1D0
    CVec4   m_boxMin;               // +0x1E0
    char    pad1f0[0x204 - 0x1f0];
    CMatrix *m_matrix;              // +0x204 (row 3: the position)
    char    pad208[0x20e - 0x208];
    bool    m_atRest;               // +0x20E
    char    pad20f[0x215 - 0x20f];
    signed char m_driverKind;       // +0x215 DRIVERKIND_
    char    pad216[0x218 - 0x216];
    signed char m_slot;             // +0x218
    char    pad219[0xcc4 - 0x219];
    struct SCarDamage *m_damage;    // +0xCC4 (physics/cardamage.h)
    char    padcc8[0x13f4 - 0xcc8];
    struct CRacer *m_racer;         // +0x13F4 (game/racers.h)
    char    pad13f8[0x1540 - 0x13f8];
    char    m_usedRamp;                 // +0x1540
    char    pad1541[0x2420 - 0x1541];
    int     m_trafficKind;          // +0x2420 traffic cars only
    char    pad2424[0x3a74 - 0x2424];
    float   m_lastExplosionTime;            // +0x3A74 racers' cars only
    char    pad3a78[0x4ac4 - 0x3a78];
    bool    m_autoBoost;            // +0x4AC4 racers' cars only: boosts without the button
};

// The recorder of one crash (racer+0x2480): the events of the crash for the messages on the screen, and the tallies from which
// CalculateCrashDescription (0x17BBC0) picks the name of the whole crash.
struct SFxObj
{
    CVec4   m_axes[3];              // +0x00 really the ring of records, CFxRecord[16]; ClassifyOrientation is called on a car's
                                    // matrix instead, and these are its rows
    char    pad030[0x100 - 0x30];
    int         m_count;            // +0x100
    int         m_head;             // +0x104
    int         m_tail;             // +0x108
    CFxRecord  *m_last;             // +0x10C
    CFxRecord  *m_slideRecord;              // +0x110
    CFxRecord  *m_airRecord;              // +0x114
    bool        m_hasNewRecord;              // +0x118
    bool        m_endRequested;              // +0x119
    bool        m_active;           // +0x11A a crash is being recorded
    char        m_takenDown;        // +0x11B the crash is a rival's takedown (racer+0x15D6)
    bool        m_hitWall;   // +0x11C began with a hit into a wall, not a takedown (record 0, "Into The Wall")
    float       m_startTime;        // +0x120 world time, -1 = not started
    float       m_endTime;          // +0x124
    float       m_slideTestTime;    // +0x128 no slide before this world time
    int         m_otherModel;       // +0x12C CB3TrafficVehicle::m_type of the traffic car hit
    CVec4       m_startPos;         // +0x130
    CVec4       m_lastPos;          // +0x140 position in the last frame
    CVec4       m_turn;             // +0x150 the last frame's turn about each of the car's axes (radians)
    char        m_160[3];           // +0x160 no reader found
    int         m_halfTurns[3];     // +0x164 per axis (0 end over end, 1 spin, 2 roll), since its last record
    int         m_allHalfTurns[3];  // +0x170 per axis, in the whole crash
    int         m_numHalfTurns;     // +0x17C all axes
    float       m_turnTime[3];      // +0x180 per axis: seconds with a positive turn
    float       m_turnAngle[3];     // +0x18C per axis: the angle since the last half turn
    int         m_orientation;      // +0x198 how the car lies (ClassifyOrientation)
    int         m_spinsLying[7];    // +0x19C half spins on the ground per orientation
    int         m_backFlips;        // +0x1B8 half turns end over end with a negative turn
    bool        m_onGround;         // +0x1BC
    bool        m_landed;           // +0x1BD in this frame
    bool        m_airborne;         // +0x1BE
    char        pad1bf;
    float       m_airTime;          // +0x1C0 of the present jump
    float       m_groundTime;       // +0x1C4 since the last landing
    float       m_allAirTime;       // +0x1C8 of the whole crash
    char        pad1cc[4];
    int         m_bestDropOrientation;  // +0x1D0
    float       m_bestDrop;         // +0x1D4 highest fall speed at a landing,
    float       m_landingSpeed;     // +0x1D8 and the one not yet recorded (AddLandingRecord)
    char        pad1dc[4];
    CVec4       m_slideStart;       // +0x1E0
    char        m_1F0;              // +0x1F0 no reader found
    bool        m_slideEnded;       // +0x1F1
    bool        m_sliding;          // +0x1F2
    char        m_wreckRecorded;    // +0x1F3
    char        m_1F4;              // +0x1F4 no reader found
    float       m_slideLength;      // +0x1F8 of the present slide
    float       m_slideTime;        // +0x1FC
    float       m_allSlides;        // +0x200 length of all slides
    float       m_slideLying[7];    // +0x204 length per orientation
    int         m_slideOrientation; // +0x220
    struct CRacer *m_racer;         // +0x224
    SFxCar     *m_car;              // +0x228
    short       m_readIndex;        // +0x22C
    char        m_readBackwards;    // +0x22E
    SFxCar     *m_items[0x40];      // +0x230 the cars hit
    int         m_itemCount;        // +0x330
    int         m_itemsLeft;        // +0x334 of them without a record
    // Cars with the same slot number (UpdateComboCollidingPairs)
    int         m_slotAll;          // +0x338
    int         m_slotBuses;        // +0x33C traffic of kind 5
    int         m_slotCars;        // +0x340 traffic of kind 1 and racers' cars
    int         m_slotBigRigs;        // +0x344 traffic of kind 4
    int         m_slotRacers;       // +0x348

    CFxRecord *NewRecord() { return ((CFxSlot *)this)->NewRecord(); }
    void FlushItems();              // 0x0017B030 (this=ECX)
    int  ClassifyOrientation();            // 0x0017AEC0 (this=ESI)
    void UpdateSlideState();              // 0x0017BAA0 (this=ESI)
    void UpdateAirTime();             // 0x0017B8B0 (this=ECX)
};
typedef char CheckOffset_SFxObj1[offsetof(SFxObj, m_orientation) == 0x198 ? 1 : -1];
typedef char CheckOffset_SFxObj2[offsetof(SFxObj, m_slideOrientation) == 0x220 ? 1 : -1];
typedef char CheckOffset_SFxObj3[offsetof(SFxObj, m_slotRacers) == 0x348 ? 1 : -1];
typedef char CheckOffset_SFxCar[offsetof(SFxCar, m_trafficKind) == 0x2420 ? 1 : -1];

// The table of the contacts between objects at 0x731FC0, records of 0x30 bytes. CB3CrashAnalyser::ApplyContacts 0x1643B0 walks it from its
// start, and needs the two entity pointers as single members; FxContactsAddAll 0x17AAC0 walks the same records from +4 (0x731FC4) as
// SFxContact.
struct SFxEnt { unsigned char type; char pad[0xb]; char *owner; };   // owner at +0xC
struct SFxContactRec { int m_stamp; SFxEnt *e0, *e1; bool active; char pad[0x30 - 0x0D]; };
#define g_fxContactTable IN_OBJECT(g_world, 0x1235c0, SFxContactRec (*)[])  // 0x00731FC0
// One record seen from +4 (each view record ends with the next record's stamp).
struct SFxContact { SFxEnt *e[2]; bool active; char pad[0x30 - 9]; };
// 0x00731FC4: not a separate object, the table's +4 view.
#define g_fxContacts ((SFxContact *)&g_fxContactTable[0].e0)
#ifndef OWN_g_fxContactCount
#define g_fxContactCount IN_OBJECT(g_world, 0x1265a0, int *)  // 0x00734FA0
#else
extern int g_fxContactCount;  // 0x00734FA0
#endif
void FxContactsAddAll();
#include "core/anglebetween.h"   // AngleBetween 0x000FF160 (a=EAX, b=ECX, result XMM0)


// ---- the Crash Breaker (src/fx/crashcount.cpp) ----
struct SVehicleKey { int lo, hi; };
#define g_trafficVehicleIds IN_OBJECT(g_game, 0x2b268, SVehicleKey (*)[128])  // 0x004D2408 (inside g_game)
#define g_vehicleCrashValues IN_OBJECT(g_game, 0x2b868, int (*)[128])  // 0x004D2A08 (inside g_game)
#define g_trafficCrashValues IN_OBJECT(g_world, 0x39200, int (*)[])  // 0x00647C00 (indexed by byte at car+0x176)
extern float    g_breakerRandScale;     // 0x0054F46C
void BreakerAddCar(CBreakerState *state, char *car);                              // 0x0017D980 (state=EAX, car=EBX)
void __stdcall BreakerAddTracked(CBreakerState *state, char *car, char *obj, bool hit);     // 0x0017DA40 (state=EAX, car=EDI, ret 8)
int  __stdcall CrashDamageOf(CBreakerState *state, int slot);                            // 0x0017DB20 (state=ESI, slot on the stack, ret 4)
unsigned char CarsCrashedBy(CBreakerState *state, int slot);                 // 0x0017DEB0 (slot=EAX, state=EBX)

int __stdcall CrashBreakerVehiclesRemaining(int slot, CBreakerState *state);   // 0x0017E030 (same as hud/crashbreakerwidget.h; slot=ESI)

#include "fx/breakerstate.h"            // CB3CrashScore: the polymorphic view of the Crash Breaker object (table 0x003B122C)

#define g_breakerTotals IN_OBJECT(g_screenMgr, 0xef8, int (*)[2])  // 0x0055A288, 0x0055A28C (crash 2P running totals, player 0/1)
void BreakerAddHit(CB3CrashScore *state, char *car);   // 0x0017E150 (state=EAX, car=ECX)

#endif
