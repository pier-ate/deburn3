// Placeholder types for the small helpers in src/fx/fx_001.cpp and src/fx/C_vt_003B122C.cpp
// (0x17A8B0-0x17E100). Names are guesses; the offsets are from the code.
#ifndef FX_FXTYPES_H
#define FX_FXTYPES_H

struct CNetSession;

// The Crash Breaker state object at 0x739C60 (also declared opaque in hud/crashbreakerwidget.h).
// Indexed by a "slot" (a racer index 0..4 or a tracked car 0..0x41).
struct CBreakerState
{
    int            m_00, m_04, m_08;
    int            m_override;              // +0x0C (-1: none)
    int            m_10, m_14;
    int            m_cars[0x42];            // +0x018 tracked cars
    int            m_ids[0x42];             // +0x120 (filled by 0x17DF50)
    float          m_times[2][0x42];        // +0x228
    int            m_awards[5][5];          // +0x438 per slot, up to 5 award kinds
    char           pad49c[0x4a8 - 0x49c];
    bool           m_4a8;                   // +0x4A8
    char           pad4a9[6];
    unsigned char  m_numCars;               // +0x4AF
    bool           m_hit[0x42];             // +0x4B0
    unsigned char  m_numAwards[8];          // +0x4F2 per slot
    bool           m_4fa;                   // +0x4FA

    void AddAward(int slot, int kind);              // 0x0017DCF0 (this=ECX, slot=EAX, ret 4)
    int  AwardTotal(int slot);                      // 0x0017DBE0 (this=ECX, slot=EAX)
    // 0x0017DD20 (this=EAX, car=ECX, the two floats and the other car on the stack, ret 0xC; caller 0x11214B).
    void Func_17DD20(char *car, float a, float b, char *other);
};

#include "core/inobject.h"
#define g_breakerState IN_OBJECT(g_world, 0x12b260, CBreakerState *)  // 0x00739C60

int BreakerScale(int b, int a, int mode);           // 0x0017DCA0 (a=EAX, mode=ECX, b=EDX)
int BreakerKind(const CBreakerState *state, unsigned char a, unsigned char b);   // 0x0017DC40 (a=AL, b=CL, state=EDX)
void BreakerHit(char *player, char *car, CBreakerState *state);                  // 0x0017DAB0 (player=EBX, car=EDI, state=ESI)
void BreakerRefresh(CBreakerState *state);          // 0x0017E0C0 (state=EDI)
int BreakerId(CBreakerState *state, int car);       // 0x0017DF50 (state=EAX, car=ECX); body in src/fx/C_vt_003B122C.cpp (esc571: was BreakerIdBody)

void NetPlayersFlag4D9A(CNetSession *s);            // 0x0017C0F0 (s=ESI)
void NetPlayersFlag4D9B(CNetSession *s);            // 0x0017C130 (s=ESI)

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
    int     m_100;                  // +0x100
    int     m_104;                  // +0x104
    int     m_108;                  // +0x108
    char    pad10c[0x114 - 0x10c];
    int     m_114;                  // +0x114
    char    pad118[0x198 - 0x118];
    int     m_198;                  // +0x198 (index into g_fxMsgTable)
    char    pad19c[0x1d8 - 0x19c];
    float   m_1d8;                  // +0x1D8
    char    pad1dc[0x22c - 0x1dc];
    short   m_22c;                  // +0x22C
    bool    m_22e;                  // +0x22E

    void       Expire();            // 0x0017BB60 (this=ECX)
    CFxRecord *NewRecord();         // 0x0017ADD0 (this=ECX; stand-in only)
    void      *NextEntry();         // 0x0017AE50 (this=ECX)
};
extern const int g_fxMsgTable[];    // 0x003B03C0


// ---- added by batch p3_fx: the whole effects object (CFxSlot + CFxList views) at 0x17A8B0.. ----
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
    CFxRecord  *m_110;              // +0x110
    CFxRecord  *m_114;              // +0x114
    bool        m_118;              // +0x118
    bool        m_119;              // +0x119
    char        pad11a[0x128 - 0x11a];
    float       m_128;              // +0x128
    char        pad12c[0x198 - 0x12c];
    int         m_198;              // +0x198
    char        pad19c[0x1bd - 0x19c];
    bool        m_1bd;              // +0x1BD
    bool        m_1be;              // +0x1BE
    char        pad1bf;
    float       m_1c0;              // +0x1C0
    char        pad1c4[0x1e0 - 0x1c4];
    CVec4       m_1e0;              // +0x1E0
    char        pad1f0;
    bool        m_1f1;              // +0x1F1
    bool        m_1f2;              // +0x1F2
    char        pad1f3[0x220 - 0x1f3];
    int         m_220;              // +0x220
    char        pad224[0x228 - 0x224];
    SFxCar     *m_car;              // +0x228
    char        pad22c[0x230 - 0x22c];
    SFxCar     *m_items[0x40];      // +0x230
    int         m_itemCount;        // +0x330
    int         m_itemsLeft;        // +0x334

    CFxRecord *NewRecord() { return ((CFxSlot *)this)->NewRecord(); }
    void FlushItems();              // 0x0017B030 (this=ECX)
    int  ClassifyAxes();            // 0x0017AEC0 (this=ESI)
    void UpdateTilt();              // 0x0017BAA0 (this=ESI)
    void UpdateBoost();             // 0x0017B8B0 (this=ECX)
};

// The contact table at 0x731FC0: one object of 0x30-byte records (esc562/esc564). CFlowRecord::ApplyContacts
// 0x1643B0 walks it from its start with the two entity pointers as NAMED members (the e[2] array anchors its loop
// pointer elsewhere: esc562); FxContactsAddAll 0x17AAC0 walks the same records from +4 (0x731FC4) as SFxContact.
struct SFxEnt { unsigned char type; char pad[0xb]; char *owner; };   // owner at +0xC
struct SFxContactRec { int m_stamp; SFxEnt *e0, *e1; bool active; char pad[0x30 - 0x0D]; };
#define g_fxContactTable IN_OBJECT(g_world, 0x1235c0, SFxContactRec (*)[])  // 0x00731FC0
// One record seen from +4 (each view record ends with the next record's stamp).
struct SFxContact { SFxEnt *e[2]; bool active; char pad[0x30 - 9]; };
// 0x00731FC4: not a separate object, the table's +4 view (one definition for the final link; esc564).
#define g_fxContacts ((SFxContact *)((char *)g_fxContactTable + 4))
#ifndef OWN_g_fxContactCount
#define g_fxContactCount IN_OBJECT(g_world, 0x1265a0, int *)  // 0x00734FA0
#else
extern int g_fxContactCount;  // 0x00734FA0 (config/inobject_keep.txt)
#endif
void FxContactsAddAll();
#include "core/anglebetween.h"   // AngleBetween 0x000FF160 (a=EAX, b=ECX, result XMM0): a header inline (COMDAT)


// ---- added by batch p3_fx (src/fx/C_vt_003B122C.cpp) ----
struct SLaneKey { int lo, hi; };
#define g_laneKeys IN_OBJECT(g_game, 0x2b268, SLaneKey (*)[128])  // 0x004D2408 (inside g_game)
#define g_laneValues IN_OBJECT(g_game, 0x2b868, int (*)[128])  // 0x004D2A08 (inside g_game)
#define g_breakerIdBase IN_OBJECT(g_world, 0x39200, int (*)[])  // 0x00647C00 (indexed by byte at car+0x176)
extern float    g_breakerRandScale;     // 0x0054F46C
void BreakerAddCar(CBreakerState *state, char *car);                              // 0x0017D980 (state=EAX, car=EBX)
void __stdcall BreakerAddTracked(CBreakerState *state, char *car, char *obj, bool hit);     // 0x0017DA40 (state=EAX, car=EDI, ret 8)
int  __stdcall BreakerSlotShare(CBreakerState *state, int slot);                            // 0x0017DB20 (state=ESI, slot on the stack, ret 4)
unsigned char BreakerPlayedCount(CBreakerState *state, int slot);                 // 0x0017DEB0 (slot=EAX, state=EBX)

int __stdcall CrashBreakersLeft(int slot, CBreakerState *state);   // 0x0017E030 (same as hud/crashbreakerwidget.h; slot=ESI)

// ---- added by batch p419_mix: the polymorphic view of the Crash Breaker object (vtable 0x003B122C,
// slots 0, 2, 3, 4 = NullFunction; slot 1 = Init 0x17D790). Same object as CBreakerState (g_breakerState,
// 0x739C60); +0 is the vptr, which CBreakerState calls m_00. CBreakerState's m_awards[5][5] / m_4a8 / m_numAwards
// are wrong views of what is really awards[2][5], the recent-hit ring and per-slot flag bytes. ----
class C_vt_003B122C
{
public:
    virtual void V00() {}
    virtual bool Init();                         // 0x0017D790 (this=ECX, slot 1)
    virtual void V02() {}
    virtual void V03() {}
    virtual void V04() {}

    int            m_04, m_08;
    int            m_override;                   // +0x0C (-1: none)
    int            m_10, m_14;                   // +0x10 / +0x14 (constants set by Init)
    int            m_cars[0x42];                 // +0x018
    int            m_ids[0x42];                  // +0x120
    float          m_times[2][0x42];             // +0x228
    int            m_awards[2][5];               // +0x438
    int            m_460[2];                     // +0x460
    int            m_recentCars[8];              // +0x468 ring of the last eight hits
    float          m_recentTimes[8];             // +0x488
    unsigned char  m_recentHead;                 // +0x4A8
    bool           m_flags3[2][3];               // +0x4A9
    unsigned char  m_numCars;                    // +0x4AF
    bool           m_hit[0x42];                  // +0x4B0
    unsigned char  m_4f2[2], m_4f4[2], m_4f6[2]; // +0x4F2
    bool           m_4f8, m_4f9, m_4fa, m_4fb;   // +0x4F8
};
typedef char CheckSize_C_vt_003B122C[sizeof(C_vt_003B122C) == 0x4fc ? 1 : -1];

#define g_breakerTotals IN_OBJECT(g_screenMgr, 0xef8, int (*)[2])  // 0x0055A288, 0x0055A28C (crash 2P running totals, player 0/1)
void BreakerAddHit(C_vt_003B122C *state, char *car);   // 0x0017E150 (state=EAX, car=ECX)

#endif
