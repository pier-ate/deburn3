// Crash-effects object (placeholder name; config/tu_split.csv tu 482, src/physics/corona.cpp,
// 0x17E490-0x188750). One instance at 0x5A9A00 (callers pass it in EAX/EDI/ESI). It holds three
// per-type particle lists, the four mesh-particle pools, the skid and scrape managers, and the
// camera-relative position the effects are anchored to. Only the fields used so far are named.
#ifndef PHYSICS_CORONA_H
#define PHYSICS_CORONA_H

#include "core/inobject.h"
#include "core/vec4.h"
#include "render/shapeparticles.h"
#include "render/skids.h"
#include "render/sparks.h"
// esc42: the SFx*Car / SFx*Def / SFx*Dmg views below are SCarBody (car), SCarDefinition (car+0xCC0),
// SCarPartModel (def+0x40) and SCarDamage (car+0xCC4); SFxWheelRec is SCarWheel (car+0x820).
#include "physics/cardamage.h"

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

struct CB3EffectsManager;
// 0x187C70 (not yet decompiled): fx=EDI, p=ESI, b=EBX, caller-pop.
void FxSub187C70(CB3EffectsManager *fx, void *p, unsigned char b);

struct CB3EffectsManager
{
    char                pad00[0x0C];
    SFxList             lists[3];       // +0x0C
    CShapeParticlePool  pools[4];       // +0x30 (stride 0x18)
    char                pad90[0x1890 - 0x90];
    struct SSparks { char pad0000[0xE114]; void *texture; char padE118[0xE150 - 0xE118]; };  // CSparkPool (render/sparkpool.h)
    SSparks             sparks[4];      // +0x1890
    struct STrail { char pad00[0xEC]; int m_ec; };                                          // CTrail (render/trails.h)
    STrail              trails[6];      // +0x39DD0
    char                skidMgr[1];     // +0x3A370 (CSkidMgr)
    char                pad3A371[0x5B9B0 - 0x3A371];
    char                scrapeMgr[1];   // +0x5B9B0 (CScrapeMgr)
    char                pad5B9B1[0x64540 - 0x5B9B1];
    CVec4               m_anchor;       // +0x64540
    char                pad64550[0x64578 - 0x64550];
    float               m_poolArg;      // +0x64578 (time passed on to DrawShapePool 0x3C390; 0x17E490 stores 0.0f)
    char                pad6457C[8];    // p72_phys
    unsigned            m_64584;        // +0x64584 (bit 0 flips the wheel order)

    void Construct();                   // 0x17E8A0 (this in EBX; CB3EffectsManager::Construct)
    void ClearLists();                  // 0x17F6E0 (this in EAX)
    void ResetAnchor();                 // 0x17F670 (this in EDI)
    void Render(int view);              // 0x17F770 (this in ESI, ret 4)
    void Func_17F730(SFxCar *car);      // this=EAX, ret 4
    void Func_1871E0(SFxCar *car);      // this=ECX, ret 4 (not yet decompiled)
    void EndUpdate();                   // 0x17F290 (this in ESI; p103_phys)
    void Func_17F360();                 // 0x17F360 (this in ESI; p330_phys)
};

// ---- added by batch p35_phys: the car record as the hit-sound path sees it ----
struct SFxCarVec30 { char pad00[0x30]; CVec4 v30; };       // +0x30 a position/direction
struct SFxHitCar
{
    char         pad000[0x194];
    float        m_194;                 // +0x194 intensity
    char         pad198[0x204 - 0x198];
    SFxCarVec30 *m_vecs;                // +0x204
    void HitSound(CB3EffectsManager *fx, int type);   // 0x186BB0 (this=EDI, type=ESI, fx on the stack, ret 4; h2b: fx first)
    void Func_187E40(int arg, const void *tbl);   // 0x187E40 (this=EAX, ret 8; not yet decompiled)
};
// Speed ramp of a spark/scrape effect (mvploop60): no effect below minSpeed (m/s), the rate goes from minRate to
// maxRate over minSpeed..maxSpeed (0x187E40, 0x188600 read [0] [4] [8] [0xC] with movss). The original sets the
// three tables from .CRT$XCU initialisers (movss stores of constants: a constructor), so they live in .bss.
struct SFxSpeedRamp
{
    float minSpeed, maxSpeed, minRate, maxRate;     // (q18x) no constructor: only a list with named constants is filled at start-up
};
// (q13x: the names of the three and of g_fxGlassCone decide their .bss order, docs/research/bss-order.md)
extern SFxSpeedRamp g_fxLowSparkSpeeds; // 0x0060DFD0 {2 mph, 20 mph, 30, 150}  (XCU 0x2C75B0); HitSound, 0x188600
extern SFxSpeedRamp g_fxBodySpeeds;     // 0x0060E010{15 mph, 100 mph, 90, 420} (XCU 0x2C7510); 0x185C6E -> 0x187E40

// ---- added by p72_phys ----
#include "render/glowpool.h"
class CPlayerCar;
struct SFxGlowOwner { char pad00[0x0C]; CGlowPool pool; };   // +0x0C a glow pool
// 0x187BE0 (a=EAX, b=ECX, owner/pos/vel/size on the stack, ret 0x10): queues a glow sprite along vel scaled by dot(a, b) when positive.
void __stdcall FxGlowStreak(const CVec4 *a, const CVec4 *b, SFxGlowOwner *owner, const RwV3d *pos, const CVec4 *vel, float size);
// 0x1805B0 (p=ESI, target=XMM1, step on the stack): moves *p towards target * 255 by at most step * 510, rounded.
void FxFadeByte(unsigned char *p, float target, float step);
struct SFxDirPair { char pad00[0x20]; CVec4 v20; };
struct SFxHitEnt { unsigned char kind; char pad01[3]; SFxDirPair *dir; char pad08[4]; CPlayerCar *car; };   // +4, +0xC
// 0x17E550 (e=ECX, return slot=ESI, p on the stack, ret 4): the velocity of the entity at p, by kind.
CVec4 __stdcall FxHitVelocity(SFxHitEnt *e, const CVec4 *p);

// ---- added by p72_phys: the crash-effects update for one car (0x180520) ----
struct SFxPoints { float a, b; };                                      // 8 bytes filled by 0x180650
struct SFxDamage { char pad00[0x4AC]; unsigned char wheelState[8]; };  // +0x4AC per-wheel state (3 = nothing to do)
struct SFxCrashCar                                                     // the car record at +0xCC0 / +0xCC4 / +0x1169
{
    char       pad00[0xCC0];
    char      *def;                                                    // +0xCC0 (+0x5C is the part of interest)
    SFxDamage *damage;                                                 // +0xCC4
    char       pad0CC8[0x1169 - 0xCC8];
    char       numWheels;                                              // +0x1169
};
// 0x180650 (src=EAX, out=ECX; not yet decompiled).
void FxPoints180650(const float *src, SFxPoints *out);
// 0x1807C0 (all on the stack, ret 0x1C; not yet decompiled).
void __stdcall FxWheelEffect(CB3EffectsManager *fx, SFxCrashCar *car, int wheel, const CMatrix *mat, SFxPoints *pts, bool flag, signed char sel);
// 0x181900 (car=EAX, pts=EDI, fx on the stack, ret 4; CB3EffectsManager::UpdateCrashingVehicleEffectsPoints; not yet decompiled).
// esc219: car before pts (both callers set up pts=EDI before car=EAX: R9 reverse declaration order).
void __stdcall FxUpdatePoints(CB3EffectsManager *fx, SFxCrashCar *car, SFxPoints *pts);
// 0x1462B0 (snd=EBX, car=EDI; audio_014, not yet decompiled).
void FxSoundSub(char *snd, SFxCrashCar *car);
// 0x180520 (fx=EAX, car=ESI): per-car crash effects update.
void FxCrashUpdate(CB3EffectsManager *fx, SFxCrashCar *car);

// ---- added by p74_phys ----
struct CRacer;
// The car record as 0x17E7F0 sees it: the placement matrix at +0x70, the matrix pointer at +0x204, the racer at +0x1580.
struct SFxPlaceCar
{
    char     pad000[0x70];
    CMatrix  m_70;                      // +0x70
    char     pad0B0[0x204 - 0xB0];
    CMatrix *m_matrix;                  // +0x204
    char     pad208[0x1580 - 0x208];
    CRacer  *m_racer;                   // +0x1580
};
// 0x17E7F0 (car=EDI, pos=ESI, return slot on the stack, caller-pop): pos, moved one unit back along the
// car's matrix row 2 when the player's flow has flag 0x20 and pos lies in front of the car (z > 0).
CVec4 FxPlacePos(SFxPlaceCar *car, const CVec4 *pos);

// ---- added by p103_phys ----
#include "core/random.h"
// A box for a random point: base + scale * (three random numbers in [0,1)).
struct SFxRandRange { CVec4 base; CVec4 scale; };

// 0x186E70: the burst request of a pending contact (20 at 0x734FC0, 0x10 each): `rec` is the contact record
// (position, then its kind byte at +0x10), `slot` the racer whose car velocity the particles inherit.
struct SFxBurstRec { CVec4 pos; unsigned char type; };
struct SFxBurstReq
{
    SFxBurstRec *rec;                   // +0x00
    char         pad04[5];
    bool         pending;               // +0x09
    signed char  slot;                  // +0x0A
    char         pad0B[5];
};
// 0x00186E70 (req=ECX, fx on the stack, ret 4; h2b: the game's caller loads req, then pushes fx, so fx is the
// first parameter: probably a member of the effects manager).
void __stdcall FxBurst186E70(struct CB3EffectsManager *fx, SFxBurstReq *req);
// 0x17E600 is RandPointInRange (core/random.h; CRandom::PointInRange is its inline wrapper): rng=ECX, range on the
// stack, return slot=EAX, ret 4.

// The car as 0x1879E0 sees it: the matrix at +0, and at +0x40 the definition holding, per slot, a list
// of glow points (position and direction, 0x30 bytes each) at +0x1664 and the list lengths at +0x16AC.
struct SFxGlowPoint { CVec4 pos; CVec4 dir; char pad20[0x10]; };
struct SFxGlowDef { char pad00[0x1664]; SFxGlowPoint *lists[8]; char pad1684[0x16AC - 0x1684]; unsigned char counts[8]; };
struct SFxMatCar { CMatrix m; SFxGlowDef *def; };
// 0x1879E0 (index=EDX with ECX unused, five stack dwords, ret 0x14): FxGlowStreak for every point of one slot.
void __fastcall FxGlowStreaks(int unused, int index, SFxGlowOwner *owner, SFxMatCar *car, const CVec4 *vel, const CVec4 *a, float size);


// ---- added by p165_phys: 0x184AD0 (car impact effect) ----
struct SFxImpRacer { char pad00[0x1920]; int m_1920; };
struct SFxImpDef { char pad00[0x34]; float m_34; };
struct SFxImpDmg { char pad00[0x49C]; float m_49c; };
struct SFxImpCar                         // CPlayerCar seen by 0x184AD0
{
    char         pad000[0x210];
    bool         m_210;                 // +0x210
    char         pad211[0xCC0 - 0x211];
    SFxImpDef   *def;                   // +0xCC0
    SFxImpDmg   *dmg;                   // +0xCC4
    char         padCC8[0x13F4 - 0xCC8];
    SFxImpRacer *racer;                 // +0x13F4
};
// 0x188600 (tbl=EAX, vel2=ECX, arg=ESI, five stack dwords, ret 0x14; not yet decompiled).
// esc219: vel2/tbl declared after the stack params p/vel1 (esc210 rule): vel2 then takes ECX and the
// stack vel1 EDX, as in the game; (arg, vel2, tbl, p, vel1, ...) gave vel2=EDX (0x188600 10 -> MATCH).
void __stdcall FxSub188600(void *arg, const CVec4 *p, const CVec4 *vel1, CVec4 *vel2, const char *tbl, float h, float f, bool flag);
// 0x184AD0 (car=EAX, kind=EDI, arg/car2/pos on the stack, ret 0xC). kind declared last (esc248, from
// decompdecomp): arguments are evaluated right to left, so its cue-table lookup comes before the pushes as at
// the game's call site (FxHitContact 0x183CEA: car2 in EAX, kind in EDI).
void __stdcall FxImpact(SFxImpCar *car, void *arg, const CPlayerCar *car2, const CVec4 *pos, int kind);


// ---- added by p165_phys: 0x186D50 (crash flash sparks) ----
#include "core/vec2.h"
struct SFxFlashDef { char pad00[0x30]; CVec4 pos; };        // +0x30
struct SFxFlashDmg { char pad00[0x100C]; float m_100c; };   // +0x100C
struct SFxFlashCar                                          // CPlayerCar seen by 0x186D50
{
    char         pad00[0xB0];
    CVec4        vel;                                       // +0xB0 (w = +0xBC speed)
    char         padC0[0xCC0 - 0xC0];
    SFxFlashDef *def;                                       // +0xCC0
    SFxFlashDmg *dmg;                                       // +0xCC4
};
// 0x181A80 SpawnSparksAlongLine is declared in src/world/world_002.cpp (kind=EAX, eleven stack dwords, ret 0x2C).
void __stdcall SpawnSparksAlongLine(int kind, CB3EffectsManager *fx, const CVec4 *newPos, const CVec4 *oldPos,
                                    const CVec4 *vel, float length, float fade, const CVec2 *uv,
                                    float width, char *flag, bool a, bool b);   // a/b: bools (callers push the raw dwords: 0x180CBB, 0x185775)
// 0x186D50 (car=EAX, fx and uv on the stack, ret 8): sparks along the car's last-frame path while the crash is under 5 s old.
void __stdcall FxCrashSparks(SFxFlashCar *car, CB3EffectsManager *fx, const CVec2 *uv);


// 0x187AC0 (index=EDX with ECX unused, six stack dwords, ret 0x18): FxGlowStreak for every point of one slot, velBack for points with z < 0.
void __fastcall FxGlowStreaksSided(int unused, int index, SFxGlowOwner *owner, SFxMatCar *car, const CVec4 *velFront, const CVec4 *velBack, const CVec4 *a, float size);



// ---- added by p189_phys: 0x186C20 (spark trail while a car's crash timer runs) ----
struct SFxTrailOwner { char pad00[0xCC0]; char *def; };    // +0xCC0 (+0x5C is the UV source)
struct SFxTrailCar                                         // the car record as 0x186C20 sees it
{
    char           pad00[0xB0];
    CVec4          vel;                                    // +0xB0 (w = speed)
    char           padC0[0x204 - 0xC0];
    SFxCarVec30   *m_vecs;                                 // +0x204 (+0x30 = last-frame position)
    char           pad208[0x2B0 - 0x208];
    SFxTrailOwner *owner;                                  // +0x2B0
    float          m_2b4;                                  // +0x2B4 trail time left (0..1.5 s)
    char           pad2B8[3];
    char           flag;                                   // +0x2BB passed on to the spawner
};
// 0x186C20 (car=EAX, fx=EDI, caller-pop; h2b: fx declared first, the game's call loads car, then fx).
void FxTrailSparks(CB3EffectsManager *fx, SFxTrailCar *car);

// ---- added by p263_phys: 0x1803C0 (crash effects update, matrix-carrying variant of 0x180520) ----
struct SFxCrashRacer                                       // the racer at car+0x13F4
{
    char    pad00[0x16C4];
    float   m_16c4;                                        // +0x16C4
    char    pad16C8[0x1930 - 0x16C8];
    CMatrix m_1930;                                        // +0x1930
    char    pad1970[0x19AB - 0x1970];
    bool    m_19ab;                                        // +0x19AB
};
struct SFxCrashSlot { char pad00[0x27D0]; unsigned char m_27d0; };   // +0x27D0
struct SFxCrashCarEx                                       // the car record as 0x1803C0 sees it
{
    char           pad000[0x70];
    CMatrix        m_70;                                   // +0x70
    char           pad0B0[0x210 - 0xB0];
    bool           m_210;                                  // +0x210
    char           pad211[0x215 - 0x211];
    unsigned char  m_215;                                  // +0x215
    char           pad216[0xCC0 - 0x216];
    char          *def;                                    // +0xCC0 (+0x5C is the point source)
    SFxDamage     *damage;                                 // +0xCC4
    char           padCC8[0x1169 - 0xCC8];
    char           numWheels;                              // +0x1169
    char           pad116A[0x13F4 - 0x116A];
    SFxCrashRacer *racer;                                  // +0x13F4
    char           pad13F8[0x1580 - 0x13F8];
    SFxCrashSlot  *slot;                                   // +0x1580

    void UpdateEffects(CB3EffectsManager *fx);                     // 0x1803C0 (this=ESI, ret 4)
    void DoVehicleSteam(CB3EffectsManager *fx, float intensity, const SFxPoints *lighting);   // 0x181610 (this=ECX, ret 0xC)
    void DoVehicleFire(CB3EffectsManager *fx, float intensity);    // 0x181780 (this=ECX, ret 8)
    void DoVehicleSub184BE0(CB3EffectsManager *fx, SFxPoints pts); // 0x184BE0 (this=ECX, ret 0xC)
};
typedef char CheckSize_SFxCrashRacerOff[((char *)&((SFxCrashRacer *)0)->m_19ab - (char *)0) == 0x19AB ? 1 : -1];
typedef char CheckSize_SFxCrashCarEx[((char *)&((SFxCrashCarEx *)0)->slot - (char *)0) == 0x1580 ? 1 : -1];
// 0x180EE0 (racer=EAX, fx and pts on the stack, ret 8; not yet decompiled).
void __stdcall FxSub180EE0(SFxCrashRacer *racer, CB3EffectsManager *fx, SFxPoints *pts);
// 0x17FB10 and 0x17FFF0 (fx and car on the stack, ret 8; not yet decompiled).
void __stdcall FxSub17FB10(CB3EffectsManager *fx, SFxCrashCarEx *car);
void __stdcall FxSub17FFF0(CB3EffectsManager *fx, SFxCrashCarEx *car);

// ---- added by p263_phys: 0x181610 (vehicle steam, per-point effect) ----
struct SFxSteamPts { char pad00[0x168C]; SFxGlowPoint *pts; char pad1690[0x16B6 - 0x1690]; unsigned char count; };   // +0x168C / +0x16B6
struct SFxSteamDef { CMatrix m; SFxSteamPts *steam; };   // the car def: matrix at +0, points block at +0x40
struct SFxSteamDmg { char pad00[0x1016]; unsigned char mask; };   // +0x1016: one bit per point
#include "core/vec4init.h"
extern CVec4F g_vecZero4A3830;          // 0x004A3830 (zero vector)
// 0x1820D0 (kind=EAX, ten stack dwords, ret 0x28; not yet decompiled): spawns one steam puff.
void __stdcall FxSpawnSteam(int kind, CB3EffectsManager *fx, const CVec4 *pos, const CVec4 *zeroA, const CVec4 *zeroB, float k,
                            const SFxPoints *lighting, float intensity, unsigned char *tbl, bool zero, bool one);


// ---- added by p275_phys: 0x181780 (vehicle fire, per-point effect) ----
struct SFxFirePts { char pad00[0x1690]; SFxGlowPoint *pts; char pad1694[0x16B7 - 0x1694]; unsigned char count; };   // +0x1690 / +0x16B7
struct SFxFireDef { CMatrix m; SFxFirePts *fire; char pad44[0x54 - 0x44]; float m_54; };   // the car def: matrix at +0, point block at +0x40, +0x54 age
struct SFxFireDmg { char pad00[0x49C]; float heat; char pad4A0[0x1015 - 0x4A0]; unsigned char flags; unsigned char mask; };   // +0x49C burn amount, +0x1015 pending effects, +0x1016 point bits
// 0x189D50 (this=EAX = g_fxFireSys, three stack dwords, ret 0xC; not yet decompiled): spawns one flame at pos.
// (q34x) Until now without members: one byte in the link, so UpdateSparks' five sparks and the generator lay over the neighbours.
struct SSparkParticle                   // 0x30 bytes, stepped by UpdateSparks 0x18AF90
{
    CVec4 pos;                                  // +0x00
    CVec4 vel;                                  // +0x10
    float life;                                 // +0x20
    char  pad24[0x30 - 0x24];
};
struct __declspec(align(16)) SFxFireSys
{
    SSparkParticle m_sparks[5];         // +0x00 the car fires' sparks (SFxFireSlot, src/world/world_001.cpp). dp1: their vectors' constructors put g_fxFireSys
                                        // into LTCG's block of start-up objects, where the game has it
    CRandom m_rng;                      // +0xF0 (0x0060E2F0)

    void Spawn(CVec4 *pos, float intensity, float dt);
    void Func18AB50(const CVec4 *p, const CVec4 *up, const CVec4 *vel);     // 0x18AB50 (this=EAX, three stack dwords, ret 0xC)
};
extern SFxFireSys g_fxFireSys;          // 0x0060E200
#define g_fxRng (g_fxFireSys.m_rng)

// ---- added by p275_phys: 0x181900 (per-car crash effect points) ----
struct CCarEntity;
struct SFxUpdCar                                           // the car record as 0x181900 sees it
{
    char           pad00[0xB0];
    CVec4          m_b0;                                    // +0xB0
    char           padC0[0x1D0 - 0xC0];
    CVec4          m_1d0;                                   // +0x1D0
    CVec4          m_1e0;                                   // +0x1E0
    char           pad1F0[0x204 - 0x1F0];
    SFxCarVec30   *m_204;                                   // +0x204
    char           pad208[0xCC0 - 0x208];
    SFxFireDef    *def;                                     // +0xCC0
    SFxFireDmg    *damage;                                  // +0xCC4
};
typedef char CheckSize_SFxUpdCarDmg[((char *)&((SFxUpdCar *)0)->damage - (char *)0) == 0xCC4 ? 1 : -1];
// 0x18A170 (this=ECX = the two vectors at car+0x1D0, three stack dwords, ret 0xC; world_001, not yet decompiled).
struct SFxCarRows { CVec4 a, b; void Func18A170(SFxFireSys *sys, const SFxCarVec30 *vecs, CVec4 *v); };
// 0x184BE0 (this=ECX, fx and the two points floats by value on the stack, ret 0xC; not yet decompiled).
// 0x181130 (fx, car, pts on the stack, ret 0xC; DoVehicleGlass). `car` has the type the body reads (corona.cpp): a cast copy
// of the parameter in the body rotates EAX / ECX / EDX (h6b).
struct SFxGlassCar;
void __stdcall FxDoVehicleGlass(CB3EffectsManager *fx, SFxGlassCar *car, const SFxPoints *pts);

// ---- added by p342_phys: 0x1820D0 / 0x1824C0 (steam and glass particle spawners) ----
// One entry of the 0x3A3648 table (stride 0x38): which streak of the effects object the particles go
// into (+0, shifted by 8 into fx+0x90) and the ranges they are drawn from.
struct SFxSteamKind
{
    int   stream;                       // +0x00
    float m04, m08, m0c, m10, m14, m18; // +0x04
    float m1c;                          // +0x1C (no known reader)
    float m20, m24, m28, m2c, m30, m34; // +0x20
};
typedef char CheckSize_SFxSteamKind[sizeof(SFxSteamKind) == 0x38 ? 1 : -1];
extern SFxSteamKind g_fxSteamKinds[];   // 0x003A3648
// 0x1824C0 (tbl=EAX, kind=ECX, nine more stack dwords, ret 0x24): spawns glass shards around pos.
void __stdcall FxSpawnGlass(int kind, unsigned char *tbl, CB3EffectsManager *fx, const CVec4 *pos, const CVec4 *axis, const CVec4 *vel,
                            float k, const SFxPoints *lighting, float intensity, bool zero, bool one);

// ---- added by p353_phys ----
// 0x183140 (kind=ECX, tbl=EAX, six more stack dwords, ret 0x1C; not yet decompiled): second glass spray.
void __stdcall FxGlassSpray183140(const CVec4 *tbl, int kind, CB3EffectsManager *fx, const CVec4 *pos, const CVec4 &axis, const CVec4 *spd, const CVec4 &vel,
                             float size, float h);

// 0x1834E0 (end=EAX, fx/pos/start/dir/count/h/pts/flag on the stack, ret 0x20; callers 0x1840F6 0x184710 0x185CB4).
void __stdcall FxBurst1834E0(CB3EffectsManager *fx, const CVec4 *pos, const CVec4 *start, const CVec4 *dir, float count,
                             float h, const SFxPoints *pts, bool flag, const CVec4 *end);

// ---- added by p345_phys ----
// 0x17EE00 (fx on the stack, ret 4; CB3EffectsManager::Init): resets every pool, list and texture.
bool __stdcall FxInit17EE00(CB3EffectsManager *fx);
// 0x182CB0 (dir=EAX, fx/pos/vel/rate/h/big on the stack, ret 0x18; caller 0x1885CB): trail points and sparks along a segment.
void __stdcall FxBurst182CB0(const CVec4 *dir, CB3EffectsManager *fx, const CVec4 *pos, const CVec4 *vel, float rate, float h, bool big);

// ---- added by p357_phys (0x17E8A0 Construct) ----
// One spark tuning record (.data, stride 0x50, 0x3EADE8..).
struct SFxSparkDef
{
    const char *name;                   // +0x00
    int         m_04;                   // +0x04
    int         m_08;                   // +0x08
    float       m_0c;                   // +0x0C (q16x: the values of the table are floats up to its end)
    float       size;                   // +0x10
    float       colA[4];                // +0x14
    float       colB[4];                // +0x24
    float       m_34[4];                // +0x34
    float       m_44;                   // +0x44
    float       m_48[2];                // +0x48
};
extern SFxSparkDef g_fxSparkDefs[4];    // 0x003EADE8
extern const int g_fxPoolSizes[4];      // 0x00387470
extern const int g_fxPoolStarts[4];     // 0x00387480
extern CShapeParticle g_fxShapeParticles[200];    // 0x00549FE0
extern SFxParticle g_fxListParticles[]; // 0x0045D4C0 (0x30 bytes each)
extern int g_fxListNext;                // 0x004A1D14
extern CRandom g_trailRng;              // 0x0045D1A0


// ---- added by p357_phys: 0x184590 (hit effects: sparks, steam and rumble for one contact) ----
struct SFxRumbleRacer { char pad00[0x18FA]; char m_18fa; char pad18FB[0x1920 - 0x18FB]; int m_1920; char pad1924[0x27D0 - 0x1924]; int m_27d0; };
struct SFxRumbleCar                      // the car record as 0x184590 sees it
{
    char            pad000[0x204];
    const CVec4    *m_vec;              // +0x204
    char            pad208[8];
    bool            m_210;              // +0x210
    char            pad211[0xCC0 - 0x211];
    char           *def;                // +0xCC0 (+0x34 float, +0x5C the point source)
    SFxImpDmg      *dmg;                // +0xCC4 (+0x49C float)
    char            padCC8[0x13F4 - 0xCC8];
    SFxRumbleRacer *racer;              // +0x13F4
};
struct SFxHitSrc { CVec4 pos; char pad10[0x10]; float dist; };    // +0x00 contact position, +0x20 a distance
// 0x184590 (src=EAX, car=ECX, fx and e on the stack, ret 8; caller 0x183CC1). Declared car first (esc248,
// from decompdecomp): with its one call site (no driver call), (src, car) gave src=ECX/car=EAX.
void __stdcall FxHitEffects(SFxRumbleCar *car, const SFxHitSrc *src, CB3EffectsManager *fx, SFxHitEnt *e);
extern SFxSpeedRamp g_fxHitSparkRange;  // 0x0060DFC0 {15 mph, 100 mph, 90, 360} (XCU 0x2C7560); 0x184188, 0x184790
extern int g_rumbleCarVTrafficCarVTrafficJoltType0Samll1Large;  // 0x004A1CB8
#define g_fxJoltModeA IN_OBJECT(g_rumbleCarVTrafficCarVTrafficJoltType0Samll1Large, 0, int *)  // 0x004A1CB8 (0 small motor, 1 large)
extern float g_rumbleCarVTrafficCarVTrafficFadeTimeS;  // 0x004A1CBC
#define g_fxJoltFadeA IN_OBJECT(g_rumbleCarVTrafficCarVTrafficFadeTimeS, 0, float *)  // 0x004A1CBC
extern int g_rumbleCarVTrafficCrashingCarVCarJoltType0Samll1Large;  // 0x004A1CC0
#define g_fxJoltModeB IN_OBJECT(g_rumbleCarVTrafficCrashingCarVCarJoltType0Samll1Large, 0, int *)  // 0x004A1CC0
extern float g_rumbleCarVTrafficCrashingCarVCarFadeTimeS;  // 0x004A1CC4
#define g_fxJoltFadeB IN_OBJECT(g_rumbleCarVTrafficCrashingCarVCarFadeTimeS, 0, float *)  // 0x004A1CC4
extern float g_rumbleCarVTrafficCarVTrafficJoltAmount00To10;  // 0x003C8474
#define g_fxJoltScaleA IN_OBJECT(g_rumbleCarVTrafficCarVTrafficJoltAmount00To10, 0, float *)  // 0x003C8474
extern float g_rumbleCarVTrafficCarVTrafficJoltTimeS;  // 0x003C8478
#define g_fxJoltTimeA IN_OBJECT(g_rumbleCarVTrafficCarVTrafficJoltTimeS, 0, float *)  // 0x003C8478
extern float g_rumbleCarVTrafficCrashingCarVCarJoltAmount00To10;  // 0x003C847C
#define g_fxJoltScaleB IN_OBJECT(g_rumbleCarVTrafficCrashingCarVCarJoltAmount00To10, 0, float *)  // 0x003C847C
extern float g_rumbleCarVTrafficCrashingCarVCarJoltTimeS;  // 0x003C8480
#define g_fxJoltTimeB IN_OBJECT(g_rumbleCarVTrafficCrashingCarVCarJoltTimeS, 0, float *)  // 0x003C8480


// ---- added by p363_phys ----
// The contact record as 0x183EF0 sees it: position, distance, the two entity kind bytes and a type.
struct SFxHitSrcB
{
    CVec4       pos;                    // +0x00
    char        pad10[0x10];
    float       dist;                   // +0x20
    const char *kindA;                  // +0x24 (== 2: a track object)
    const char *kindB;                  // +0x28
    char        pad2c;
    unsigned char type;                 // +0x2D (1: steam only, 2: shifted burst)
};
extern int g_rumbleCarVCarCarVCarJoltType0Samll1Large;  // 0x004A1CB0
#define g_fxJoltMode0 IN_OBJECT(g_rumbleCarVCarCarVCarJoltType0Samll1Large, 0, int *)  // 0x004A1CB0 (0 small motor, 1 large)
extern float g_rumbleCarVCarCarVCarFadeTimeS;  // 0x004A1CB4
#define g_fxJoltFade0 IN_OBJECT(g_rumbleCarVCarCarVCarFadeTimeS, 0, float *)  // 0x004A1CB4
extern float g_rumbleCarVCarCarVCarJoltAmount00To10;  // 0x003C846C
#define g_fxJoltScale0 IN_OBJECT(g_rumbleCarVCarCarVCarJoltAmount00To10, 0, float *)  // 0x003C846C
extern float g_rumbleCarVCarCarVCarJoltTimeS;  // 0x003C8470
#define g_fxJoltTime0 IN_OBJECT(g_rumbleCarVCarCarVCarJoltTimeS, 0, float *)  // 0x003C8470
extern CVec4F g_fxHitShift;             // 0x00416190

// 0x183EF0 (src=EAX, carA=EBX, fx and carB on the stack, ret 8; caller 0x183CAE): hit effects between two cars.
void __stdcall FxHit183EF0(const SFxHitSrcB *src, SFxRumbleCar *carA, CB3EffectsManager *fx, SFxRumbleCar *carB);

// ---- added by p379_phys ----
// One 0x3A3BF8 entry (stride 0x10): the three colour targets of a surface kind.
struct SFxSurfaceKind { float t0, t1, t2; signed char sel; unsigned char m_0d; char pad0e[2]; };
extern SFxSurfaceKind g_fxSurfaceKinds[];       // 0x003A3BF8

struct SFxGlassKind { int pool; float spread; float rise; };    // 12 bytes: spark pool index and the cone of the spray
extern SFxGlassKind g_fxGlassCone[];    // 0x0060DFE0 one per kind of glass spray


// ---- added by p407_phys ----
struct CTrackCue;

// The tuning block of SFxFireSys::Func18AB50 (0x18AB50), a static of that function at 0x41A570.
struct SFxFlameTune
{
    int   streak;                       // +0x00 0x16: which streak of the effects object (fx + 0x90 + (n << 8))
    int   count;                        // +0x04 0x10 segments per call
    float dirLoXZ, dirHiXZ, dirY;       // +0x08 0.5, 2.5, 0.1: size range of the outward direction
    float sideHalf;                     // +0x14 0.2: +-x/z jitter of the start velocity
    float sideYLo, sideYHi;             // +0x18, +0x1C (0, 0)
    float lifeYLo, lifeYHi;             // +0x20, +0x24 (0, 0.4): range of the vel weight w.y
    float outScale;                     // +0x28 -1.5: weight of the outward direction in the velocity
    float lifeXLo, lifeXHi;             // +0x2C, +0x30 (0, 0): range of the up weight w.x
    float lifeZ;                        // +0x34 0.4: +-range of w.z
    float lifeSpan;                     // +0x38 0.06: random part of the segment time
    float segInner;                     // +0x3C 0
    float segWidth;                     // +0x40 1.0
    bool  second;                       // +0x44 true: insert in the streak's second list
};
// (q34x) 0x0060DF78, the base of the fire segments' times: the effects manager's own clock (EndUpdate's m_time). As a float of its
// own, which it was until now, it stayed 0 and every flame was as old as the race.
extern CB3EffectsManager g_effectsManager;
#define g_fxEpoch (g_effectsManager.m_poolArg)
// 0x1868A0 (fx=EBX, car on the stack, ret 4; caller 0x183B4C in 0x1839E0): scrape sparks under an upright car, hit spray.
void __stdcall FxHitSparks1868A0(CB3EffectsManager *fx, SCarBody *car);
struct CCueCar;
void __stdcall FxCar186030(CB3EffectsManager *fx, CCueCar *car);        // 0x186030 (fx=EBX, car on the stack, ret 4; mvploop92)
// 0x183BD0 (fx and cue on the stack, ret 8; caller 0x183A16 in 0x1839E0): the contact dispatcher.
void __stdcall FxHitContact(CB3EffectsManager *fx, CTrackCue *cue);
#endif
