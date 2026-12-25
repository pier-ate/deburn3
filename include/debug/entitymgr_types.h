// Private record types of the CEntTypeE block of the entity manager (0x1A99F0, this=EBX; 0xEE950 bytes at
// mgr+0x3C910). Included only by src/debug/entitymgr.cpp: putting these classes (with virtual functions) in the
// widely included debug/entitymgr.h changed LTCG codegen of unrelated functions (0x5F4A0 SetupMultiRace).
// The block constructs 2 + 5 + 5 + 0x40 wheel-bearing vehicle records (base vtable 0x3B1188 while its arrays are
// built; 0x1A9C40, return this, is the element constructor) and 0x20 + 0x40 vtable-only records.
#ifndef DEBUG_ENTITYMGR_TYPES_H
#define DEBUG_ENTITYMGR_TYPES_H

struct SEntRec { SEntRec *Init() { return this; } SEntRec() {} };
struct SEntRecC0 : SEntRec { char d[0xC0]; };
struct SEntRec20 : SEntRec { char d[0x20]; };
struct SEntRec40 : SEntRec { char d[0x40]; };
// i8t: every V0 below is a placeholder for another real function; the bodies differ so that /OPT:ICF does not fold them
// and then the vtables. The stores are invented: matching compiler only (ENT_PLACEHOLDER, debug/entitymgr.h).
struct SEntCarBase                      // vtable 0x3B1188
{
    virtual void V0() { ENT_PLACEHOLDER(pad004[0] = 8;) }       // b4x: 8, not CEntTypeB's 1: the two tables were folded into one
    char      pad004[0x820 - 4];
    SEntRecC0 wheels[6];                // +0x820
    char      padA[0x40];
    SEntRecC0 wheelsB[6];               // +0xCE0
    char      padB[0x10];
    SEntRec20 pairs[2];                 // +0x1170
    char      padC[0x20];
    SEntRec40 parts[6];                 // +0x11D0
};
struct SEntCarA : SEntCarBase { virtual void V0() { ENT_PLACEHOLDER(x[0] = 2;) } char x[0x4AD0 - 0x1350]; };   // 0x3B1160, stride 0x4AD0
struct SEntCarB : SEntCarBase { virtual void V0() { ENT_PLACEHOLDER(x[0] = 3;) } char x[0x1580 - 0x1350]; };   // 0x3B1240
struct SEntCarC : SEntCarBase { virtual void V0() { ENT_PLACEHOLDER(x[0] = 4;) } char x[0x1560 - 0x1350]; };   // 0x3B1138
struct SEntCarD : SEntCarBase { virtual void V0() { ENT_PLACEHOLDER(x[0] = 5;) } char x[0x2430 - 0x1350]; };   // 0x3B11EC
struct SEntSimple20 { virtual void V0() { ENT_PLACEHOLDER(d[0] = 6;) } char d[0x780 - 4]; };                   // 0x3B1120
struct SEntSimple40 { virtual void V0() { ENT_PLACEHOLDER(d[0] = 7;) } char d[0x4E0 - 4]; };                   // 0x3B1108
struct SEntTypeEBody
{
    char          pad0000[0x1CB80];
    SEntCarA      a[2];                 // +0x1CB80
    SEntCarB      b[5];                 // +0x26120
    SEntCarC      c[5];                 // +0x2CCA0
    SEntCarD      d[0x40];              // +0x33780
    SEntSimple20  e[0x20];              // +0xC4380
    SEntSimple40  f[0x40];              // +0xD3380
    char          tail[0x12B260 - 0x3C910 - 0xE6B80];
    SEntTypeEBody();                    // 0x1A99F0
    static void *operator new(size_t, void *p) throw() { return p; }
};

#endif
