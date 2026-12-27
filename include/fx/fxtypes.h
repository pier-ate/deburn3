// Types of the effects at a car (src/fx/crashrecorder.cpp) and of the Crash Breaker (src/fx/crashcount.cpp). The names are ours.
#ifndef FX_FXTYPES_H
#define FX_FXTYPES_H

struct CNetSession;

// The Crash Breaker state object at 0x739C60 (also declared opaque in hud/crashbreakerwidget.h).
// Indexed by a "slot" (a racer index 0..4 or a tracked car 0..0x41).
struct CBreakerState
{
    int            m_00, m_04, m_08;
    int            m_override;              // +0x0C (-1: none)
    int            m_randA, m_randB;
    int            m_cars[0x42];            // +0x018 tracked cars
    int            m_carValues[0x42];             // +0x120 (filled by 0x17DF50)
    float          m_shares[2][0x42];        // +0x228
    int            m_cashBonuses[5][5];          // +0x438 per slot, up to 5 award kinds
    char           pad49c[0x4a8 - 0x49c];
    bool           m_4a8;                   // +0x4A8
    char           pad4a9[6];
    unsigned char  m_numCars;               // +0x4AF
    bool           m_hit[0x42];             // +0x4B0
    unsigned char  m_numCashBonuses[8];          // +0x4F2 per slot
    bool           m_cooperative;                   // +0x4FA

    void AddAward(int slot, int kind);              // 0x0017DCF0 (this=ECX, slot=EAX, ret 4)
    int  AwardTotal(int slot);                      // 0x0017DBE0 (this=ECX, slot=EAX)
    // 0x0017DD20 (this=EAX, car=ECX, the two floats and the other car on the stack, ret 0xC; caller 0x11214B).
    void ShareContact(char *car, float a, float b, char *other);
};

#include "core/inobject.h"
#define g_breakerState IN_OBJECT(g_world, 0x12b260, CBreakerState *)  // 0x00739C60

int BreakerScale(int b, int a, int mode);           // 0x0017DCA0 (a=EAX, mode=ECX, b=EDX)
int BreakerKind(const CBreakerState *state, unsigned char a, unsigned char b);   // 0x0017DC40 (a=AL, b=CL, state=EDX)
void BreakerHit(char *player, char *car, CBreakerState *state);                  // 0x0017DAB0 (player=EBX, car=EDI, state=ESI)
void BreakerRefresh(CBreakerState *state);          // 0x0017E0C0 (state=EDI)
int CrashedCarValue(CBreakerState *state, int car);       // 0x0017DF50 (state=EAX, car=ECX); body in src/fx/crashcount.cpp

void NetSendCrashBreakerPickup(CNetSession *s);            // 0x0017C0F0 (s=ESI)
void NetSendScoreStealer(CNetSession *s);            // 0x0017C130 (s=ESI)

// 0x17AB50 owner: a list of up to 0x40 distinct values at +0x230.
struct CFxList
{
    char  pad000[0x11a];
    bool  m_enabled;                // +0x11A
    char  pad11b[0x230 - 0x11b];
    int   m_items[0x40];            // +0x230
    int   m_count;                  // +0x330
    int   m_total;                  // +0x334
};
void FxListAdd(CFxList *l, int v);                  // 0x0017AB50 (l=EAX, v=EDI)

struct CFxRecord { int a, b, c; float d; };         // 0x10 bytes handed out by 0x17ADD0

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
    CFxRecord *NewRecord();         // 0x0017ADD0 (this=ECX; stand-in only)
    void      *NextEntry();         // 0x0017AE50 (this=ECX)
};
extern const int g_fxMsgTable[];    // 0x003B03C0


// ---- the whole effects object of a car, of which CFxSlot and CFxList are views (0x17A8B0 on) ----
#include "core/vec4.h"

struct SFxEnt;
struct SFxCarData { char pad[0x204]; struct SFxCarVecs *vecs; };
struct SFxCarVecs { char pad[0x30]; CVec4 v30; };
struct SFxCar                                    // the car an effects object follows
{
    char    pad000[0xb0];
    CVec4   m_b0;                   // +0xB0
    char    padc0[0x204 - 0xc0];
    SFxCarVecs *m_vecs;             // +0x204
    char    pad208[0x20e - 0x208];
    bool    m_20e;                  // +0x20E
};
struct SFxObj
{
    CVec4   m_axes[3];              // +0x00 (x at +0, +0x10, +0x20: angles against g_vecUp)
    char    pad030[0x100 - 0x30];
    int         m_count;            // +0x100
    int         m_head;             // +0x104
    int         m_tail;             // +0x108
    CFxRecord  *m_last;             // +0x10C
    CFxRecord  *m_slideRecord;              // +0x110
    CFxRecord  *m_airRecord;              // +0x114
    bool        m_hasNewRecord;              // +0x118
    bool        m_endRequested;              // +0x119
    char        pad11a[0x128 - 0x11a];
    float       m_slideTestTime;              // +0x128
    char        pad12c[0x198 - 0x12c];
    int         m_orientation;              // +0x198
    char        pad19c[0x1bd - 0x19c];
    bool        m_landed;              // +0x1BD
    bool        m_airborne;              // +0x1BE
    char        pad1bf;
    float       m_airTime;              // +0x1C0
    char        pad1c4[0x1e0 - 0x1c4];
    CVec4       m_slideStart;              // +0x1E0
    char        pad1f0;
    bool        m_slideEnded;              // +0x1F1
    bool        m_sliding;              // +0x1F2
    char        pad1f3[0x220 - 0x1f3];
    int         m_slideOrientation;              // +0x220
    char        pad224[0x228 - 0x224];
    SFxCar     *m_car;              // +0x228
    char        pad22c[0x230 - 0x22c];
    SFxCar     *m_items[0x40];      // +0x230
    int         m_itemCount;        // +0x330
    int         m_itemsLeft;        // +0x334

    CFxRecord *NewRecord() { return ((CFxSlot *)this)->NewRecord(); }
    void FlushItems();              // 0x0017B030 (this=ECX)
    int  ClassifyOrientation();            // 0x0017AEC0 (this=ESI)
    void UpdateSlideState();              // 0x0017BAA0 (this=ESI)
    void UpdateAirTime();             // 0x0017B8B0 (this=ECX)
};

// The table of the contacts between objects at 0x731FC0, records of 0x30 bytes. CB3CrashAnalyser::ApplyContacts 0x1643B0 walks it from its
// start, and needs the two entity pointers as single members; FxContactsAddAll 0x17AAC0 walks the same records from +4 (0x731FC4) as
// SFxContact.
struct SFxEnt { unsigned char type; char pad[0xb]; char *owner; };   // owner at +0xC
struct SFxContactRec { int m_stamp; SFxEnt *e0, *e1; bool active; char pad[0x30 - 0x0D]; };
#define g_fxContactTable IN_OBJECT(g_world, 0x1235c0, SFxContactRec (*)[])  // 0x00731FC0
// One record seen from +4 (each view record ends with the next record's stamp).
struct SFxContact { SFxEnt *e[2]; bool active; char pad[0x30 - 9]; };
// 0x00731FC4: not a separate object, the table's +4 view.
#define g_fxContacts ((SFxContact *)((char *)g_fxContactTable + 4))
#ifndef OWN_g_fxContactCount
#define g_fxContactCount IN_OBJECT(g_world, 0x1265a0, int *)  // 0x00734FA0
#else
extern int g_fxContactCount;  // 0x00734FA0
#endif
void FxContactsAddAll();
#include "core/anglebetween.h"   // AngleBetween 0x000FF160 (a=EAX, b=ECX, result XMM0)


// ---- the Crash Breaker (src/fx/crashcount.cpp) ----
struct SLaneKey { int lo, hi; };
#define g_trafficVehicleIds IN_OBJECT(g_game, 0x2b268, SLaneKey (*)[128])  // 0x004D2408 (inside g_game)
#define g_laneValues IN_OBJECT(g_game, 0x2b868, int (*)[128])  // 0x004D2A08 (inside g_game)
#define g_breakerIdBase IN_OBJECT(g_world, 0x39200, int (*)[])  // 0x00647C00 (indexed by byte at car+0x176)
extern float    g_breakerRandScale;     // 0x0054F46C
void BreakerAddCar(CBreakerState *state, char *car);                              // 0x0017D980 (state=EAX, car=EBX)
void __stdcall BreakerAddTracked(CBreakerState *state, char *car, char *obj, bool hit);     // 0x0017DA40 (state=EAX, car=EDI, ret 8)
int  __stdcall CrashDamageOf(CBreakerState *state, int slot);                            // 0x0017DB20 (state=ESI, slot on the stack, ret 4)
unsigned char CarsCrashedBy(CBreakerState *state, int slot);                 // 0x0017DEB0 (slot=EAX, state=EBX)

int __stdcall CrashBreakersLeft(int slot, CBreakerState *state);   // 0x0017E030 (same as hud/crashbreakerwidget.h; slot=ESI)

#include "fx/breakerstate.h"            // CB3CrashScore: the polymorphic view of the Crash Breaker object (table 0x003B122C)

#define g_breakerTotals IN_OBJECT(g_screenMgr, 0xef8, int (*)[2])  // 0x0055A288, 0x0055A28C (crash 2P running totals, player 0/1)
void BreakerAddHit(CB3CrashScore *state, char *car);   // 0x0017E150 (state=EAX, car=ECX)

#endif
