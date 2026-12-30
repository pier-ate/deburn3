// The effects of driving and crashing: sparks, smoke, steam, fire, glass and impact sounds (src/fx/effectsmanager.cpp,
// 0x17E490-0x188750). CB3EffectsManager, one instance (g_effectsManager), holds all particles by type, the skid and scrape
// marks and the glows of the lamps.
//
// Words in the parameter names: SFxLighting (`pts`, `lighting`, `uv`) is how bright the particles at a car are; `intensity` is
// their opacity; `carry` points to the byte that carries the fraction of a particle over to the next frame; `h` is the height
// above the ground. The kinds of entity (CEntitySlot::type) are listed in vehicle/entitytable.h.
#ifndef FX_EFFECTSMANAGER_H
#define FX_EFFECTSMANAGER_H

#include "core/inobject.h"
#include "core/vec4.h"
#include "core/random.h"
#include "fx/screenflash.h"
#include "render/shapeparticles.h"
#include "render/skids.h"
#include "render/scrapes.h"
#include "render/sparkpool.h"
#include "render/trails.h"
#include "physics/cardamage.h"          // the car's SCarDefinition and SCarDamage
struct CRacer;                          // game/racers.h
struct CVehicle;                        // vehicle/vehiclesim.h
struct CLooseBodyPart;                  // vehicle/looseobjects.h

// One glow sprite (CGlowSprite, render/glowpool.h), or a CParticle (render/trails.h), as the set-up code clears it: m_time
// is the range of the first and the start time of the second.
struct SFxParticle
{
    char  pad00[0x0C];
    float m_time;                         // +0x0C
    char  pad10[0x30 - 0x10];
};

// A list of glow sprites (CGlowPool, render/glowpool.h).
struct SFxList
{
    SFxParticle   *items;               // +0x00
    unsigned short end;                 // +0x04 how many it can hold
    unsigned short start;               // +0x06 how many it holds (the first free one)
    int            pad08;               // +0x08
};

void StartScreenFlash(CScreenFlash *t);       // 0x188720 (t in EAX) starts the bluish white flash

struct CB3EffectsManager;
// 0x187C70: fx=EDI, def=ESI, sidedIndicators=EBX, caller-pop.
void DrawCarLightGlow(CB3EffectsManager *fx, SCarDefinition *def, unsigned char sidedIndicators);

// All driving and crash effects of the race: its particle pools, skid marks, scrapes and trails.
struct CB3EffectsManager
{
    CScreenFlash        m_flash;        // +0x00 the flash over the whole screen
    SFxList             lists[3];       // +0x0C the glows of lamps and boost flames
    CShapeParticlePool  pools[4];       // +0x30 (stride 0x18) solid pieces of debris
    CParticleType             particleTypes[24];    // +0x90 the types of smoke, fire, dust, glass, ..
    CSparkPool          sparks[4];      // +0x1890 small sparks, debris and bits of glass, drawn only for a crashing player
    CTrailSparkType              sparkTypes[6];      // +0x39DD0 flying sparks: 0 the usual ones, 1 to 5 coloured
    CSkidMgr            skidMgr;        // +0x3A370
    // +0x5B9B0 the scrape marks, a CScrapeMgr. Kept as bytes: Construct runs its constructor, the start-up code must not.
    char                m_scrapeMem[sizeof(CScrapeMgr)];
    CVec4               m_axes[6];      // +0x644D0 -x, x, y, -y, z, -z
    CVec4               m_ambient;      // +0x64530 the tint of the particles, from the environment's light
    CVec4               m_anchor;       // +0x64540 2 units behind the view's camera, for the glow of the lamps
    int                 m_frameSeed;    // +0x64550 a new random number each frame (0x17F360); seeds the exhaust glow's generator
    char                pad64554[4];
    CRandom             m_rng;          // +0x64558
    void               *m_listTextures[3];  // +0x64560 (CGtTexture) of the three lists
    char                pad6456C[0x64570 - 0x6456C];
    float               m_windX;        // +0x64570 the wind that moves the smoke, along x and
    float               m_windZ;        // +0x64574 along z, -1 to 1
    float               m_time;         // +0x64578 the world time of the last Update
    float               m_frameTime;    // +0x6457C
    float               m_invFrameTime; // +0x64580 1 / m_frameTime
    unsigned            m_frameCount;   // +0x64584 (bit 0 flips the wheel order)
    // +0x64588 the part of a puff of FxWreckedCarSmoke that is carried over to the next frame: one byte per steam point
    // of the car, but the three places at a local player's car all use the first byte
    char                m_smokeCarry[8];

    CScrapeMgr *ScrapeMgr() { return (CScrapeMgr *)m_scrapeMem; }

    void Construct();                   // 0x17E8A0 (this in EBX; CB3EffectsManager::Construct)
    void ClearLists();                  // 0x17F6E0 (this in EAX) after a view's glows are collected
    void ResetAnchor();                 // 0x17F670 (this in EDI) before
    void Render(int view);              // 0x17F770 (this in ESI, ret 4)
    void UpdateRaceCarEffects(CRacer *racer);   // this=EAX, ret 4
    void DrawBoostFlameGlow(CRacer *racer);     // this=ECX, ret 4
    void EndUpdate();                   // 0x17F290 (this in ESI)
    void Update();                 // 0x17F360 (this in ESI)
};

// (CVehicle::UpdateEffects and the like are in vehicle/vehiclesim.h, CCollidingBody::HitSound and SpawnBodyScrapeSparks in
// vehicle/looseobjects.h.)
// Speed ramp of a spark/scrape effect: no effect below minSpeed (m/s), the rate goes from minRate to
// maxRate over minSpeed..maxSpeed (0x187E40, 0x188600). The three tables are filled at start-up.
struct SFxSpeedRamp
{
    float minSpeed, maxSpeed, minRate, maxRate;     // must have no constructor
};
// (the names of the three and of g_fxGlassCone must stay: they decide the order in memory, docs/research/bss-order.md)
extern SFxSpeedRamp g_fxLowSparkSpeeds; // 0x0060DFD0 {2 mph, 20 mph, 30, 150}  (XCU 0x2C75B0); HitSound, 0x188600
extern SFxSpeedRamp g_fxBodySpeeds;     // 0x0060E010{15 mph, 100 mph, 90, 420} (XCU 0x2C7510); 0x185C6E -> 0x187E40

#include "render/glowpool.h"
class CPlayerCar;
// The manager of the effects (CB3EffectsManager) as far as its first list of glows, that of the cars' lamps.
struct SFxGlowOwner { char pad00[0x0C]; CGlowPool pool; };   // +0x0C a glow pool
// 0x187BE0 (a=EAX, b=ECX, owner/pos/colour/size on the stack, ret 0x10): queues a glow sprite of the colour colour * dot(a, b), if
// positive.
void __stdcall FxGlowStreak(const CVec4 *a, const CVec4 *b, SFxGlowOwner *owner, const RwV3d *pos, const CVec4 *colour, float size);
// 0x1805B0 (p=ESI, target=XMM1, step on the stack): moves *p towards target * 255 by at most step * 510, rounded.
void FxFadeByte(unsigned char *p, float target, float step);
// The matrix of an entity, of which only the direction it faces is read (row 2).
struct SFxDirPair { char pad00[0x20]; CVec4 v20; };
// A slot of the entity table (CEntitySlot): whatever can be hit, by its kind.
struct SFxHitEnt { unsigned char kind; char pad01[3]; SFxDirPair *dir; char pad08[4]; CPlayerCar *car; };   // +4, +0xC
// 0x17E550 (e=ECX, return slot=ESI, p on the stack, ret 4): the velocity of the entity at p, by kind.
CVec4 __stdcall FxHitVelocity(SFxHitEnt *e, const CVec4 *p);

// ---- the crash-effects update for one car (0x180520) ----
// How bright particles near a car are, from the light at the car (0x180650): a on their dark side, b how much brighter the
// other side is.
struct SFxLighting { float darkLight, lightRange; };
// 0x180650 (src=EAX, out=ECX). src: SCarDefinition::light.
void ReadFxPoints(const float *src, SFxLighting *out);
// 0x1807C0 (all on the stack, ret 0x1C).
void __stdcall FxWheelEffect(CB3EffectsManager *fx, CVehicle *car, int wheel, const CMatrix *mat, SFxLighting *pts, bool crashed, signed char player);
// 0x181900 (car=EAX, pts=EDI, fx on the stack, ret 4; CB3EffectsManager::UpdateCrashingVehicleEffectsPoints).
// Must take car before pts.
void __stdcall FxUpdatePoints(CB3EffectsManager *fx, CVehicle *car, SFxLighting *pts);
// 0x1462B0 (snd=EBX, car=EDI; audio/trafficaudio).
void KeepWreckNoise(char *snd, CVehicle *car);
// 0x180520 (fx=EAX, car=ESI): the effects of a crashed traffic car.
void FxCrashUpdate(CB3EffectsManager *fx, CVehicle *car);

// 0x17E7F0 (car=EDI, pos=ESI, return slot on the stack, caller-pop): pos, moved one unit back
// along the car when its player looks from the front of the car (flag 0x20) and pos lies in the front half (z > 0).
CVec4 FxPlacePos(CVehicle *car, const CVec4 *pos);

#include "core/random.h"
// A box for a random point: base + scale * (three random numbers in [0,1)).
struct SFxRandRange { CVec4 base; CVec4 scale; };

// A pickup of a crash event (CB3CrashPickup, world/eventmarkers.h: 20 at 0x734FC0) as the burst of sparks reads it: `rec`
// is the pickup (its place, then its kind), `pending` that it was just taken, `slot` the racer who took it.
struct SFxBurstRec { CVec4 pos; unsigned char type; };
struct SFxBurstReq
{
    SFxBurstRec *rec;                   // +0x00
    char         pad04[5];
    bool         pending;               // +0x09
    signed char  slot;                  // +0x0A
    char         pad0B[5];
};
// 0x00186E70 (req=ECX, fx on the stack, ret 4). fx must be the first parameter: probably a member of the effects manager.
void __stdcall FxBurstRequest(struct CB3EffectsManager *fx, SFxBurstReq *req);
// 0x17E600 is RandPointInRange (core/random.h; CRandom::PointInRange is its inline wrapper): rng=ECX, range on the
// stack, return slot=EAX, ret 4.

// 0x1879E0 (index=EDX with ECX unused, five stack dwords, ret 0x14): FxGlowStreak for every point of one of the model's
// lists (index: ECarPoints).
void __fastcall FxGlowStreaks(int unused, int index, SFxGlowOwner *owner, SCarDefinition *car, const CVec4 *colour, const CVec4 *a, float size);


// ---- 0x184AD0 (car impact effect) ----
// 0x188600 (tbl=EAX, vel2=ECX, arg=ESI, five stack dwords, ret 0x14).
// vel2 and tbl must come after place and vel1.
void __stdcall SpawnImpactSparks(void *arg, const CVec4 *place, const CVec4 *vel1, CVec4 *vel2, const char *tbl, float height, float factor, bool crashed);
enum { IMPACT_CAR_PART = 8 };           // FxImpact's kind, beside the EPropSound of a prop (audio/trackaudio.h): a part of a car
// 0x184AD0 (car=EAX, kind=EDI, arg/car2/pos on the stack, ret 0xC). kind must be the last
// parameter (FxHitContact 0x183CEA).
void __stdcall FxImpact(CVehicle *car, void *arg, const CPlayerCar *car2, const CVec4 *pos, int kind);


// ---- 0x186D50 (the trail of fire and smoke) ----
#include "core/vec2.h"
// The kinds of g_fxParticleKinds that are asked for by number; 9 has no known user.
enum EParticle
{
    PARTICLE_TYRE_SMOKE       = 0,
    PARTICLE_TYRE_SMOKE_NEAR  = 1,      // more of it, close to a local player's car
    PARTICLE_HIT_SMOKE        = 2,      // of a hit, and of a wreck that scrapes along
    PARTICLE_DUST             = 3,
    PARTICLE_DIRT             = 4,
    PARTICLE_CAR_TOUCH        = 5,      // two racers' cars touch
    PARTICLE_SNOW             = 6,
    PARTICLE_GRAVEL           = 7,
    PARTICLE_PART_TRAIL       = 8,      // the smoke behind a loose part
    PARTICLE_EXHAUST          = 10,
    PARTICLE_STEAM            = 11,
    PARTICLE_GLASS            = 12,
    PARTICLE_INDICATOR_GLASS  = 13,     // orange
    PARTICLE_DEBRIS_1         = 14,     // FxBodyPartBurst makes all four at once
    PARTICLE_DEBRIS_2         = 15,
    PARTICLE_DEBRIS_3         = 16,
    PARTICLE_DEBRIS_4         = 17,
    PARTICLE_ALMOST_WRECKED_LOCAL = 18, // the trail of a car that is almost wrecked: a local player's
    PARTICLE_ALMOST_WRECKED   = 19,     // ... another's
    PARTICLE_BURNT_CAR_1      = 20,     // the trail of a burning wreck, all three at once
    PARTICLE_BURNT_CAR_2      = 21,
    PARTICLE_BURNT_CAR_3      = 22,
    PARTICLE_SPARK_1          = 23,     // the trail of an explosion's spark (world/vehiclefire.cpp), all three at once
    PARTICLE_SPARK_2          = 24,
    PARTICLE_SPARK_3          = 25,
    PARTICLE_NONE             = 26      // of a ground that throws up nothing (SFxSurfaceKind::sel)
};
// 0x181A80 (kind=EAX, eleven stack dwords, ret 0x2C): lays smoke, dust or fire (g_fxParticleKinds[kind]) along a line; no sparks.
// from: the place at the start of the frame, to: at its end; more: a factor on their number; force: even when the ring is full;
// secondRing: a share for the second ring (render/trails.h).
// (sic) Two callers, FxWreckedCarSmoke and UpdateSparks (world/vehiclefire.cpp), pass the two places the other way round.
void __stdcall SpawnSmokeAlongLine(int kind, CB3EffectsManager *fx, const CVec4 *from, const CVec4 *to,
                                    const CVec4 *vel, float length, float more, const CVec2 *uv,
                                    float opacity, char *carry, bool force, bool secondRing);   // bools (callers push the raw dwords: 0x180CBB, 0x185775)
// 0x186D50 (car=EAX, fx and uv on the stack, ret 8): fire and smoke along the car's way for 5 s.
void __stdcall FxBurntCarSmoke(CVehicle *car, CB3EffectsManager *fx, const CVec2 *uv);


// 0x187AC0 (index=EDX with ECX unused, six stack dwords, ret 0x18): FxGlowStreak for every point of one of
// the lists, colourBack for points with z < 0.
void __fastcall FxGlowStreaksSided(int unused, int index, SFxGlowOwner *owner, SCarDefinition *car, const CVec4 *colourFront, const CVec4 *colourBack, const CVec4 *a, float size);



// ---- 0x186C20 (the smoke behind a part that came off a car) ----
// 0x186C20 (part=EAX, fx=EDI, caller-pop). fx must be the first parameter.
void FxLoosePartSmoke(CB3EffectsManager *fx, CLooseBodyPart *part);

// 0x180EE0 (racer=EAX, fx and pts on the stack, ret 8).
void __stdcall SpawnExhaustSmoke(CRacer *racer, CB3EffectsManager *fx, SFxLighting *pts);
// 0x17FB10 and 0x17FFF0 (fx and car on the stack, ret 8): the smoke, and the sparks, of a car that is almost wrecked but still
// drives.
void __stdcall FxWreckedCarSmoke(CB3EffectsManager *fx, CVehicle *car);
void __stdcall SpawnWreckedSparkTrail(CB3EffectsManager *fx, CVehicle *car);

// ---- 0x181610 (vehicle steam, per-point effect) ----
#include "core/vec4init.h"
extern CVec4F g_carVecZero;          // 0x004A3830 (zero vector)
// 0x1820D0 (kind=EAX, ten stack dwords, ret 0x28): about `number` particles of g_fxParticleKinds[kind] at pos.
void __stdcall FxSpawnSteam(int kind, CB3EffectsManager *fx, const CVec4 *pos, const CVec4 *minVelocity, const CVec4 *maxVelocity, float number,
                            const SFxLighting *lighting, float intensity, unsigned char *carry, bool force, bool secondRing);


// ---- 0x181780 (vehicle fire, per-point effect) ----
// 0x189D50 (this=EAX = g_fxFireSys, three stack dwords, ret 0xC): spawns one flame at pos.
struct SSparkParticle                   // 0x30 bytes, stepped by UpdateSparks 0x18AF90
{
    CVec4 pos;                                  // +0x00
    CVec4 vel;                                  // +0x10
    float life;                                 // +0x20 seconds left; <= 0: free
    bool  dead;                                 // +0x24 only cleared; no reader is known
    char  pad25[0x30 - 0x25];
};
// The fires of burning cars: their flames and sparks.
struct __declspec(align(16)) SFxFireSys
{
    SSparkParticle m_sparks[5];         // +0x00 the car fires' sparks (src/world/vehiclefire.cpp). Their vectors' constructors must stay:
                                        // they place g_fxFireSys among the start-up objects
    CRandom m_rng;                      // +0xF0 (0x0060E2F0)

    void Spawn(CVec4 *pos, float intensity, float dt);
    void SpawnFireBurst(const CVec4 *p, const CVec4 *up, const CVec4 *vel);     // 0x18AB50 (this=EAX, three stack dwords, ret 0xC)
};
extern SFxFireSys g_fxFireSys;          // 0x0060E200
#define g_fxRng (g_fxFireSys.m_rng)

// ---- 0x181900 (per-car crash effect points) ----
struct CCarEntity;
// The two corners of a car's box (CVehicle::m_boxMax and m_boxMin).
// 0x18A170 (this=ECX, three stack dwords, ret 0xC; world/vehiclefire).
struct SFxCarRows { CVec4 a, b; void StartExplosionFire(SFxFireSys *sys, const CMatrix *place, CVec4 *v); };
// 0x181130 (fx, car, pts on the stack, ret 0xC; DoVehicleGlass). `car` must have the type
// the body reads; do not cast it there.
void __stdcall FxDoVehicleGlass(CB3EffectsManager *fx, CVehicle *car, const SFxLighting *pts);

// ---- 0x1820D0 / 0x1824C0 (steam and glass particle spawners) ----
// One kind of smoke, steam, dust, fire or flying bits: the type of particle and the ranges its random values come from.
struct SFxParticleKind
{
    int   particleType;                       // +0x00 type of particle (CB3EffectsManager::particleTypes, render/trails.h)
    float density;                      // +0x04 how many per metre of a line
    // +0x08 how far off the line; the share of the velocity they keep; their own velocity sideways (+-sideSpeed) and up (0 to upSpeed);
    // spin (+-spin, turns per second)
    float spread, velocityShare, sideSpeed, upSpeed, spin;
    float upPush;                          // +0x1C an upward push that grows with the speed (SpawnSmokeAlongLine)
    // +0x20 size from sizeMin to sizeMax; opacity from opacityMin to opacityMax; the shares of the first and second ring
    float sizeMin, sizeMax, opacityMin, opacityMax, firstRingShare, secondRingShare;
};
typedef char CheckSize_SFxSteamKind[sizeof(SFxParticleKind) == 0x38 ? 1 : -1];
extern SFxParticleKind g_fxParticleKinds[];   // 0x003A3648
// 0x1824C0 (carry=EAX, kind=ECX, nine more stack dwords, ret 0x24): spawns glass shards around pos.
void __stdcall FxSpawnGlass(int kind, unsigned char *carry, CB3EffectsManager *fx, const CVec4 *pos, const CVec4 *axis, const CVec4 *vel,
                            float number, const SFxLighting *lighting, float intensity, bool force, bool secondRing);

// SpawnBits: the index of g_fxGlassCone.
enum EBits { BITS_SPARKS = 0, BITS_DEBRIS = 1, BITS_GLASS = 2, BITS_GRIT = 3 };     // dark grit
// 0x183140 (kind=ECX, vel1=EAX, six more stack dwords, ret 0x1C): `number` small bits (kind: EBits) around pos with a
// velocity between vel1 and vel2, away from the surface with this normal. gritVel: for BITS_GRIT only.
void __stdcall SpawnBits(const CVec4 *vel1, int kind, CB3EffectsManager *fx, const CVec4 *pos, const CVec4 &vel2, const CVec4 *gritVel, const CVec4 &normal,
                             float number, float h);

// 0x1834E0 (end=EAX, fx/pos/start/normal/count/h/pts/crashed on the stack, ret 0x20; callers 0x1840F6 0x184710 0x185CB4).
void __stdcall FxBodyPartBurst(CB3EffectsManager *fx, const CVec4 *pos, const CVec4 *start, const CVec4 *normal, float count,
                             float h, const SFxLighting *pts, bool crashed, const CVec4 *end);

// 0x17EE00 (fx on the stack, ret 4; CB3EffectsManager::Init): resets every pool, list and texture.
bool __stdcall PrepareEffectsManager(CB3EffectsManager *fx);
// 0x182CB0 (vel=EAX, fx/pos/line/number/h/crashed on the stack, ret 0x18; caller 0x1885CB): sparks with part of the velocity vel
// from the line pos to pos + line.
void __stdcall SpawnSparkBurst(const CVec4 *vel, CB3EffectsManager *fx, const CVec4 *pos, const CVec4 *line, float number, float h, bool crashed);

// ---- the tables the effects manager is built from (0x17E8A0 Construct) ----
extern SFxSparkDef g_fxSparkDefs[4];    // 0x003EADE8 (render/sparkpool.h)
extern const int g_fxPoolSizes[4];      // 0x00387470
extern const int g_fxPoolStarts[4];     // 0x00387480
extern CShapeParticle g_fxShapeParticles[200];    // 0x00549FE0
struct CGlowSprite;                     // render/glowpool.h
extern CGlowSprite g_fxListParticles[]; // 0x0045D4C0 (render/glowsprites.cpp)
extern int g_fxListNext;                // 0x004A1D14
extern CRandom g_trailRng;              // 0x0045D1A0


// ---- 0x184590 (a racer's car hits traffic) ----
struct CCollidingPair;                  // audio/trackaudio.h
// 0x184590 (contact=EAX, car=ECX, fx and e on the stack, ret 8; caller 0x183CC1). Must take car first.
void __stdcall FxHitEffects(CVehicle *car, const CCollidingPair *contact, CB3EffectsManager *fx, SFxHitEnt *e);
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

extern int g_rumbleCarVCarCarVCarJoltType0Samll1Large;  // 0x004A1CB0
#define g_fxJoltMode0 IN_OBJECT(g_rumbleCarVCarCarVCarJoltType0Samll1Large, 0, int *)  // 0x004A1CB0 (0 small motor, 1 large)
extern float g_rumbleCarVCarCarVCarFadeTimeS;  // 0x004A1CB4
#define g_fxJoltFade0 IN_OBJECT(g_rumbleCarVCarCarVCarFadeTimeS, 0, float *)  // 0x004A1CB4
extern float g_rumbleCarVCarCarVCarJoltAmount00To10;  // 0x003C846C
#define g_fxJoltScale0 IN_OBJECT(g_rumbleCarVCarCarVCarJoltAmount00To10, 0, float *)  // 0x003C846C
extern float g_rumbleCarVCarCarVCarJoltTimeS;  // 0x003C8470
#define g_fxJoltTime0 IN_OBJECT(g_rumbleCarVCarCarVCarJoltTimeS, 0, float *)  // 0x003C8470
extern CVec4F g_fxHitShift;             // 0x00416190

// 0x183EF0 (contact=EAX, carA=EBX, fx and carB on the stack, ret 8; caller 0x183CAE): hit effects between two cars.
void __stdcall FxHitCars(const CCollidingPair *contact, CVehicle *carA, CB3EffectsManager *fx, CVehicle *carB);

// What one kind of ground gives (stride 0x10): how much tyre smoke, light dust and dirt a wheel makes, and a fourth kind of
// particle (sel, an EParticle). The bytes behind it: SFxSurface in effectsmanager.cpp.
struct SFxSurfaceKind { float t0, t1, t2; signed char sel; unsigned char bodySparks; char pad0e[2]; };
extern SFxSurfaceKind g_fxSurfaceKinds[];       // 0x003A3BF8

struct SFxGlassKind { int pool; float spread; float rise; };    // 12 bytes: spark pool index and the cone of the spray
extern SFxGlassKind g_fxGlassCone[];    // 0x0060DFE0 by EBits

// The tuning block of SFxFireSys::SpawnFireBurst (0x18AB50), a static of that function at 0x41A570.
struct SFxFlameTune
{
    int   streak;                       // +0x00 0x16: the type of particle (CB3EffectsManager::particleTypes)
    int   count;                        // +0x04 0x10 particles per call
    float dirLoXZ, dirHiXZ, dirY;       // +0x08 0.5, 2.5, 0.1: size range of the outward direction
    float sideHalf;                     // +0x14 0.2: +-x/z jitter of the start velocity
    float sideYLo, sideYHi;             // +0x18, +0x1C (0, 0)
    float lifeYLo, lifeYHi;             // +0x20, +0x24 (0, 0.4): range of the vel weight w.y
    float outScale;                     // +0x28 -1.5: weight of the outward direction in the velocity
    float lifeXLo, lifeXHi;             // +0x2C, +0x30 (0, 0): range of the up weight w.x
    float lifeZ;                        // +0x34 0.4: +-range of w.z, the spin
    float lifeSpan;                     // +0x38 0.06: random part of the start time
    float segInner;                     // +0x3C 0 brightness of the dark side
    float segWidth;                     // +0x40 1.0 how much brighter the light side is
    bool  second;                       // +0x44 true: into the second ring
};
// 0x0060DF78, the base of the fire segments' times, is the effects manager's own clock (m_time, set by Update and read by EndUpdate).
extern CB3EffectsManager g_effectsManager;
#define g_fxEpoch (g_effectsManager.m_time)
// 0x1868A0 (fx=EBX, part on the stack, ret 4; caller 0x183B4C in 0x1839E0): a loose car part touches the world.
void __stdcall FxScrapeSparks(CB3EffectsManager *fx, CLooseBodyPart *part);
struct CCollidingBody;
// 0x186030 (fx=EBX, car on the stack, ret 4): the body of a crashed traffic car touches the world.
void __stdcall FxSlidingCar(CB3EffectsManager *fx, CCollidingBody *car);
// 0x183BD0 (fx and pair on the stack, ret 8; caller 0x183A16 in 0x1839E0): the contact dispatcher.
void __stdcall FxHitContact(CB3EffectsManager *fx, CCollidingPair *pair);
#endif
