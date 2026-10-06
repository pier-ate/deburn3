// CStatusTable: a table of 16-byte status records selected by (type, index) and by the table's
// mode (+0x984: 0, 1 or 2). Owner and meaning unknown (placeholder names). Both methods are
// virtual and are reached only by tail jumps from derived overrides (0x23A64 and 0x23B6C, in the
// game-mode class range). Types 1, 3 and 5 have one record per mode; types 2, 6, 7, 9 and 13 one for mode 2
// and one for the others; types 1, 2, 6, 7 and 21 are arrays indexed by the second argument.
#ifndef GAME_STATUSTABLE_H
#define GAME_STATUSTABLE_H

enum
{
    kStatusDone = 2,
};

struct CStatusRec
{
    int id;                             // +0x0
    int state;                          // +0x4
    int f8;                             // +0x8
    int value;                          // +0xC
};

struct CStatusTable
{
    // +0x000 vptr; the first "record" (type 14) is the three ints after it.
    int        state004;                // +0x004
    int        f008;                    // +0x008
    int        value00C;                // +0x00C
    CStatusRec r010;      // +0x010
    CStatusRec r020;      // +0x020
    CStatusRec r030;      // +0x030
    CStatusRec r040;      // +0x040
    CStatusRec r050;      // +0x050
    CStatusRec r060;      // +0x060
    CStatusRec r070[8];   // +0x070
    CStatusRec r0f0;      // +0x0F0
    CStatusRec r100[6];   // +0x100
    CStatusRec r160;      // +0x160
    CStatusRec r170;      // +0x170
    CStatusRec r180[10];  // +0x180
    CStatusRec r220[18];  // +0x220
    CStatusRec r340;      // +0x340
    CStatusRec r350;      // +0x350
    CStatusRec r360[12];  // +0x360
    CStatusRec r420[6];   // +0x420
    CStatusRec r480;      // +0x480
    CStatusRec r490;      // +0x490
    CStatusRec r4a0[19];  // +0x4A0
    CStatusRec r5d0[35];  // +0x5D0
    CStatusRec r800;      // +0x800
    CStatusRec r810;      // +0x810
    CStatusRec r820[12];  // +0x820
    CStatusRec r8e0[2];   // +0x8E0
    CStatusRec r900;      // +0x900
    CStatusRec r910;      // +0x910
    CStatusRec r920;      // +0x920
    CStatusRec r930;      // +0x930
    CStatusRec r940;      // +0x940
    CStatusRec r950;      // +0x950
    CStatusRec r960;      // +0x960
    CStatusRec r970;      // +0x970
    int        m_980;                   // +0x980
    int        mode;                    // +0x984
    int        m_988;                   // +0x988 frames left before mode resets to -1 (game/locks.cpp)

    // The base vtable (never emitted in the game) as the derived one 0x3AAE48 shows it: slot 2
    // 0x23800 calls Update, and slots 3, 4 and 6 tail-jump to TryLock (0x23994), SetDone (0x23A64)
    // and GetValue (0x23B6C). Slots 0, 1 and 5 are unknown.
    virtual void V00();                         // 0x00022F60 (the derived C_vt_003AAE48::V00; CRaceObj::Init calls it directly, this=ECX)
    virtual void V01();
    virtual void Update();                      // slot 2, 0x00018BD0 (this=ECX; game/locks.cpp)
    virtual int  TryLock(int type, int index);  // slot 3, 0x00019110 (this=ECX, ret 8; game/locks.cpp)
    virtual void SetDone(int type, int index);  // slot 4, 0x00019460 (this=ECX, ret 8)
    virtual void V05();
    virtual int  GetValue(int type);            // slot 6, 0x000196F0 (this=ECX, ret 4)

    bool SetMode(int newMode);                  // 0x000190F0 (this=EAX, mode=ECX; game/locks.cpp)
};

#endif
