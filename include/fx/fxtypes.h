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
};

extern CBreakerState g_breakerState;     // 0x00739C60

int BreakerScale(int a, int mode, int b);           // 0x0017DCA0 (a=EAX, mode=ECX, b=EDX)
int BreakerKind(unsigned char a, unsigned char b, const CBreakerState *state);   // 0x0017DC40 (a=AL, b=CL, state=EDX)
void BreakerHit(char *player, char *car, CBreakerState *state);                  // 0x0017DAB0 (player=EBX, car=EDI, state=ESI)
void BreakerRefresh(CBreakerState *state);          // 0x0017E0C0 (state=EDI)
int BreakerId(CBreakerState *state, int car);       // 0x0017DF50 (state=EAX, car=ECX); stand-in only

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

#endif
