// The entity manager at 0x0060EA00 (constructed by 0x1A9930 from .CRT$XCU segment 498;
// src/debug/entitymgr.cpp, config/tu_split.csv tu 517): the entity hierarchy and its controllers
// (docs/research/classes.md sections 4.1 and F10). Only the clock members are declared; they are
// addressed absolutely by their users. Names are placeholders.
#ifndef DEBUG_ENTITYMGR_H
#define DEBUG_ENTITYMGR_H

#include "core/inobject.h"
#define g_frameTime IN_OBJECT(g_world, 0x1c, float *)  // 0x0060EA1C (+0x1C) frame time, seconds
#define g_worldTime IN_OBJECT(g_world, 0x20, float *)  // 0x0060EA20 (+0x20) world clock


// ---- src/debug/entitymgr.cpp (placeholder names; MERGE ITEM: added by batch p1_dbg) ----
#include "core/defs.h"
class CB3World;
struct CIdList;
// 0x1A98D0: slot 5 of the vehicle-class vtables (this=ECX).
struct SVehicleFlags
{
    char pad000[0x216];
    char m_216;
    char pad217[0x1352 - 0x217];
    char m_1352;
    int  Func_1A98D0();
    bool Func_1A98C0();                 // 0x1A98C0 (slot 5 of C_vt_003B1108 / C_vt_003B1120; m_216 == -1)
    SVehicleFlags *Func_1A9C40();       // 0x1A9C40 (returns this; a virtual, class unknown)
};
void  EntityMgr_SetName(CB3World *mgr, const short *src);        // 0x1A98F0 (mgr=EAX, src=ECX) 15-char wide name copy
void  EntityMgr_Clock(CB3World *mgr);                            // 0x1AA920 (mgr=ESI) race clock start/stop
void  EntityMgr_RetireLate(CB3World *mgr);                       // 0x1AB560 (mgr=EDI) retire racers past the time limit
void  EntityMgr_RenderStream(void *task);                          // 0x1AE200 (task=ESI)
void  __stdcall EntityMgr_SetTrack(CB3World *mgr, CgsID track);  // 0x1AAE30
int   __cdecl   VehicleDistanceQSortCallback(const void *a, const void *b);     // 0x1AAEE0 sort callback (descending field +4)
bool  EntityMgr_ClearBuffers(void *buf);                           // 0x1AB5F0 (buf=EDX)

void EntityMgr_InitBuffers(void *p);        // 0x1A99F0 (p=EBX)
// 0x1A9930: the constructor of the whole manager object (this=ESI). Only the members it sets up
// are laid out; the classes are placeholders for C_vt_003B122C / 003B11A0 / 003B1204 / 003B11C8.
// i8t: only 3B122C's slot 0 is empty in the game (NullFunction 0x20CD0); the others are 0x18C470, 0x1706A0 and 0x18C2C0.
// q17x: every placeholder slot is empty, so all of them fold into 0x20CD0 and the link gets no function the game does not
// have. The number of slots is invented and another one per class: tables of one length with equal slots would fold too.
#define ENT_SLOTS2 virtual void V0() {} virtual void V1() {}
#define ENT_SLOTS3 ENT_SLOTS2 virtual void V2() {}
#define ENT_SLOTS4 ENT_SLOTS3 virtual void V3() {}
#define ENT_SLOTS5 ENT_SLOTS4 virtual void V4() {}
struct CEntTypeE { char data[0x12B260 - 0x3C910]; CEntTypeE() { EntityMgr_InitBuffers(this); } };
struct CEntTypeA { virtual void V0() {} char pad[0x12B7D0 - 0x12B260 - 4]; };
// q27x: 12 slots, the first number nobody has (5 to 11: debug/entitymgr_types.h). With 2 the table folded with C_vt_003ABFFC, two empty screens, which then
// got 0x3B11A0; with 5 with SEntCarBase, and the cars got 0x3B1188.
#define ENT_SLOTS12 ENT_SLOTS5 virtual void V5() {} virtual void V6() {} virtual void V7() {} virtual void V8() {} virtual void V9() {} \
    virtual void V10() {} virtual void V11() {}
struct CEntTypeB { ENT_SLOTS12 char pad[0x27E0 - 4]; };
struct CEntTypeB1 { ENT_SLOTS12 char pad[0x27E0 - 4]; };
struct CEntBase { virtual void V0() {} };
struct CEntTypeC : CEntBase { ENT_SLOTS3 char pad[0x2470 - 4]; };
struct CEntTypeD : CEntBase { ENT_SLOTS4 char pad[0x1AB0 - 4]; };
struct SEntityLayout
{
    char      pad0000[0x3C910];
    CEntTypeE e;                // +0x3C910
    CEntTypeA a;                // +0x12B260
    CEntTypeB b0;               // +0x12B7D0
    CEntTypeB1 b1;            // +0x12DFB0
    CEntTypeC c[5];             // +0x130790
    CEntTypeD d[5];             // +0x13BDC0
    SEntityLayout();            // 0x1A9930
};

// ---- added by batch p2_dbg (placeholder names) ----
class CWorldStream;
void __stdcall DrawLightChainA(CWorldStream *ws, int a, int b, bool all);   // 0x1AD510
void __stdcall DrawLightChainB(CWorldStream *ws, int a, int b, bool all);   // 0x1AD5E0
void EntityMgr_DrawDebugBuffer(CB3World *mgr);                          // 0x1ACD20 (mgr=EAX)
void EntityMgr_ResetEffects(CB3World *mgr);                             // 0x1AABD0 (mgr=ESI)
void WorldStream_CullBlocks(void *self);                                  // 0x1AD6B0 (self=EAX)
void __stdcall EntityMgr_RenderRaceCars(CB3World *mgr, int player, int view);   // 0x1AAF00 (stack, ret 0xC; p435)
void __stdcall EntityMgr_RenderStreamLit(CWorldStream *stream);           // 0x1AD7A0 (stack, ret 4; p435)

// ---- added by batch p466_dbg ----
class CWorldStream;
void __stdcall RenderStreamCube(CWorldStream *stream);                    // 0x1ADA40 (stack, ret 4)
void __stdcall RenderStreamDecals(CWorldStream *stream);                // 0x1ADD60 (stack, ret 4)

// ---- added by batch p433_dbg ----
// The crash-prop table (0x737674): matrices plus, per stream section, the props still standing.
struct CMatrix;
struct SCrashProp { unsigned short matrix; unsigned char type; unsigned char state; };   // state 2 = knocked loose
struct SCrashPropTable
{
    int            pad00;
    CMatrix       *mats;                // +0x04 (0x40 bytes each)
    int            pad08;
    int            looseCount;          // +0x0C
    short          pad10;
    unsigned char  typeCount;           // +0x12
    char           pad13;
    unsigned char **counts;             // +0x14 [section][type] props standing
    SCrashProp  ***lists;               // +0x18 [section][type] -> props
    SCrashProp     loose[1];            // +0x1C
    // 0x1ACE00 (this=EDI, numLinks/base/offs on the stack, ret 0xC)
    void Draw(char numLinks, short base, const signed char *offs);
};

#endif
