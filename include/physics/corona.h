// Crash-effects object (placeholder name; config/tu_split.csv tu 482, src/physics/corona.cpp,
// 0x17E490-0x188750). One instance at 0x5A9A00 (callers pass it in EAX/EDI/ESI). It holds three
// per-type particle lists, the four mesh-particle pools, the skid and scrape managers, and the
// camera-relative position the effects are anchored to. Only the fields used so far are named.
#ifndef PHYSICS_CORONA_H
#define PHYSICS_CORONA_H

#include "core/vec4.h"
#include "render/shapeparticles.h"
#include "render/skids.h"
#include "render/sparks.h"

// One particle (0x30 bytes); m_0c is the live-time/size field cleared when the list is reset.
struct SFxParticle
{
    char  pad00[0x0C];
    float m_0c;                         // +0x0C
    char  pad10[0x30 - 0x10];
};

// A window [start, end) into a particle array.
struct SFxList
{
    SFxParticle   *items;               // +0x00
    unsigned short end;                 // +0x04
    unsigned short start;               // +0x06
    int            m_08;                // +0x08
};

// Scratch state at the head of a 3-dword record (0x188720).
struct SFxTimer
{
    float value;                        // +0x00
    float limit;                        // +0x04
    int   state;                        // +0x08
};

void ArmTimer(SFxTimer *t);           // 0x188720 (t in EAX)

// The car record as the crash effects see it (offsets only).
struct SFxCar
{
    char          pad00[0x10];
    char          m_10[0x68 - 0x10];    // +0x10 (passed on by pointer)
    bool          m_68;                 // +0x68
    char          pad69[0x18FA - 0x69];
    bool          m_18fa;               // +0x18FA
    char          pad18FB[0x1900 - 0x18FB];
    unsigned char m_1900;               // +0x1900
};

struct CCoronaFx;
// 0x187C70 (not yet decompiled): fx=EDI, p=ESI, b=EBX, caller-pop.
void FxSub187C70(CCoronaFx *fx, void *p, unsigned char b);

struct CCoronaFx
{
    char                pad00[0x0C];
    SFxList             lists[3];       // +0x0C
    CShapeParticlePool  pools[4];       // +0x30 (stride 0x18)
    char                pad90[0x3A370 - 0x90];
    char                skidMgr[1];     // +0x3A370 (CSkidMgr)
    char                pad3A371[0x5B9B0 - 0x3A371];
    char                scrapeMgr[1];   // +0x5B9B0 (CScrapeMgr)
    char                pad5B9B1[0x64540 - 0x5B9B1];
    CVec4               m_anchor;       // +0x64540
    char                pad64550[0x64578 - 0x64550];
    int                 m_poolArg;      // +0x64578 (passed on to each pool's Draw)

    void ClearLists();                  // 0x17F6E0 (this in EAX)
    void ResetAnchor();                 // 0x17F670 (this in EDI)
    void Render(int view);              // 0x17F770 (this in ESI, ret 4)
    void Func_17F730(SFxCar *car);      // this=EAX, ret 4
    void Func_1871E0(SFxCar *car);      // this=ECX, ret 4 (not yet decompiled)
};

// ---- added by batch p35_phys: the car record as the hit-sound path sees it ----
struct SFxCarVec30 { char pad00[0x30]; CVec4 v30; };       // +0x30 a position/direction
struct SFxHitCar
{
    char         pad000[0x194];
    float        m_194;                 // +0x194 intensity
    char         pad198[0x204 - 0x198];
    SFxCarVec30 *m_vecs;                // +0x204
    void HitSound(int type, int arg);   // 0x186BB0 (this=EDI, type=ESI, arg on the stack, ret 4)
    void Func_187E40(int arg, const void *tbl);   // 0x187E40 (this=EAX, ret 8; not yet decompiled)
};
extern char g_fxTable60DFD0;            // 0x0060DFD0

#endif
