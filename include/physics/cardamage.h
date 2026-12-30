// The model of a car and its damage: SCarDefinition, SCarPartModel, SCarDamage and the solver in it, SCarPartFx.
//
// How the objects hang together:
//
//   car (vehicle/carfields.h: CVehicle, CCarEntity, CPlayerCar)
//     +0x0CC0 -> SCarDefinition      (matrix at +0, part model at +0x40)
//                  +0x40 -> SCarPartModel (the undamaged car: bones, parts, wheels, glow/steam/fire point lists)
//     +0x0CC4 -> SCarDamage          (the same car as it is now: bones, parts, wheels, their wear and states)
//                  +0x300  SCarPartFx (embedded; the `this` of every physics/partdamage method).
//                                      The head comment of physics/partfx.h numbers the bones, points and parts.
//                          +0x10 -> the definition, +0x14 -> the damage block itself, +0x18 -> the part model
//     +0x0820  CWheelRec[6]          (0xC0 each)
//
// Sizes: only lower bounds are known for SCarDamage (>= 0x1034) and SCarPartModel (>= 0x16B8).
#ifndef PHYSICS_CARDAMAGE_H
#define PHYSICS_CARDAMAGE_H

#include "core/defs.h"
#include "core/matrix.h"

extern const float krHitStrengthScale;  // 0x0039B6EC 1 / 80 (physics/partdamage.cpp)

enum { CAR_MAX_PARTS = 6, CAR_MAX_WHEELS = 4 };     // a lorry has up to six wheels: see CVehicle::m_numWheels

// The bones of the body: SCarDamage::partInput / partResult, SCarPartModel::inputRest. The corners are named by the sign of
// their x. 8 stands for "no bone" (FindPointNearestTo: anywhere on the mesh; WorkInHit: a hit on a side).
enum ECarBone
{
    BONE_REAR = 0,                      // the middle at the rear
    BONE_REAR_PLUS_X = 1,
    BONE_REAR_MINUS_X = 2,
    BONE_FRONT = 3,                     // the middle in front; the two sides move with it
    BONE_FRONT_PLUS_X = 4,
    BONE_FRONT_MINUS_X = 5,
    BONE_ROOF_REAR = 6,
    BONE_ROOF_FRONT = 7,
    BONE_NONE = 8
};

// The points of the body that a hit pushes: SCarPartFx::nearestPointA / nearestPointB. g_pointBone gives the bone of each.
enum EBodyPoint
{
    POINT_FRONT_PLUS_X = 0,
    POINT_FRONT_MINUS_X = 1,
    POINT_SIDE_PLUS_X = 2,
    POINT_SIDE_MINUS_X = 3,
    POINT_REAR_PLUS_X = 4,
    POINT_REAR_MINUS_X = 5,
    POINT_ROOF = 6
};

// The types of a car's parts: SCarPartModel::partType.
enum ECarPartType
{
    PARTTYPE_DOOR_PLUS_X = 0,
    PARTTYPE_DOOR_MINUS_X = 1,
    PARTTYPE_FRONT_BUMPER = 2,
    PARTTYPE_REAR_3 = 3,                // lies across the rear, like 6: one of them must be the rear bumper
    PARTTYPE_BONNET = 4,
    PARTTYPE_BOOT = 5,                  // probably: a large part at the rear, with the sound of glass
    PARTTYPE_REAR_6 = 6
};

// The axis about which a part opens: SCarPartModel::partKind.
enum EHingeAxis
{
    HINGE_X = 0,
    HINGE_Y = 1,
    HINGE_Z = 2
};

// The wheels of a car or truck, as in SCarPartModel::wheelRest and CCarFields::m_wheels: the front ones; then the rear ones in pairs, again
// the right one (even number) first.
enum ECarWheel
{
    CARWHEEL_FRONT_RIGHT = 0,
    CARWHEEL_FRONT_LEFT  = 1
};

// SCarDamage::level.
enum EDamageLevel
{
    DAMAGELEVEL_HEALTHY = 0,
    DAMAGELEVEL_WORN = 1,
    DAMAGELEVEL_WORST = 2
};

#define CARDAMAGE_OFFSET_CHECK(T, f, off) \
    typedef char CheckSize_##T##_##f[((char *)&((T *)0)->f - (char *)0) == (off) ? 1 : -1]

// ---------------------------------------------------------------------------------------------------------
// One glow / steam / fire emitter point of the part model (0x30 bytes). Its place can follow two bones of the body.
struct SCarFxPoint
{
    CVec4         pos;                  // +0x00
    CVec4         dir;                  // +0x10
    char          pad20[4];
    float         w1, w2;               // +0x24 weights of the two bones, the rest stays with the undamaged car (the exhausts, 0x1871E0)
    unsigned char b1, b2;               // +0x2C the bones: indices in SCarDamage::partResult
    char          pad2E[2];
};
typedef char CheckSize_SCarFxPoint[sizeof(SCarFxPoint) == 0x30 ? 1 : -1];

// One piece of a lorry's load.
struct SCarPayloadPart
{
    char          pad00[0x0C];
    signed char   box;                  // +0x0C index in SCarPartModel::payloadBox
    char          pad0d[3];
    CMatrix       matrix;               // +0x10 place on the lorry
};
// What a lorry carries: `count` loose bodies (0x125AC0 drops them, 0x1069C0 binds one to its record).
struct SCarPayload
{
    signed char      count;             // +0x00
    char             pad01[7];
    SCarPayloadPart *parts;             // +0x08
};

// SCarDamage::pending: the effects that FxUpdatePoints (0x181900) still has to show.
enum EDamageEffect
{
    DAMAGEFX_GLASS     = 0x01,          // the glass breaks
    DAMAGEFX_RAM_SMOKE = 0x02,          // smoke for a while after a ram or kick
    DAMAGEFX_RAM_FIRE  = 0x04,          // ... and one burst of fire
    DAMAGEFX_EXPLOSION = 0x08,          // the fire of an explosion
    DAMAGEFX_BURNT     = 0x10           // it has exploded: trails of fire and smoke, the paint is black; stays set
};

// SCarDefinition::lights and CB3TrafficVehicle::m_lights: which lamps burn.
enum ECarLight
{
    CARLIGHT_ON      = 0x01,            // set by a driving traffic car; it has no lamps of its own
    CARLIGHT_FLASH   = 0x02,            // the front lamps, brighter: a traffic car that honks flashes them
    CARLIGHT_FRONT   = 0x04,
    CARLIGHT_REAR    = 0x08,
    CARLIGHT_BRAKE   = 0x10,
    CARLIGHT_LEFT    = 0x20,            // the indicators
    CARLIGHT_RIGHT   = 0x40,
    CARLIGHT_REVERSE = 0x80
};

// SCarPartModel::pointLists / pointCounts. The lamps: which light bit of SCarDefinition::lights shows which list is in
// DrawCarLightGlow (0x187C70); the glass of 5 and 6 breaks with the glass (0x181130).
enum ECarPoints
{
    CAR_POINTS_LAMPS_FRONT = 0,         // CARLIGHT_FLASH and CARLIGHT_FRONT
    CAR_POINTS_LAMPS_REAR = 1,          // CARLIGHT_REAR
    CAR_POINTS_LAMPS_BRAKE = 2,         // CARLIGHT_BRAKE
    CAR_POINTS_LAMPS_REVERSE = 4,       // CARLIGHT_REVERSE
    CAR_POINTS_LAMPS_SIDE_A = 5,        // CARLIGHT_LEFT, the indicators
    CAR_POINTS_LAMPS_SIDE_B = 6,        // CARLIGHT_RIGHT
    CAR_POINTS_EXHAUST = 8,             // 0x180EE0, 0x1871E0
    CAR_POINTS_GLASS = 9,               // 0x181130
    CAR_POINTS_STEAM = 10,              // 0x181610, 0x12C5F0
    CAR_POINTS_FIRE = 11,               // 0x181780
    CAR_POINTS_FRONT_AXLE = 14,         // the axles: 0x1A7210
    CAR_POINTS_REAR_AXLE = 15,
    CAR_POINTS_FRONT_HITCH = 16,        // where a trailer is fastened to its truck (0x120F30)
    CAR_POINTS_REAR_HITCH = 17          // where a truck's trailer is fastened
};

// The undamaged car, from its model file: definition+0x40 (also SCarPartFx+0x18). Readers: 0x128680, 0x128830, 0x128C30, 0x12A8B0,
// 0x12AD60, 0x12B280, 0x12B590, 0x12C3F0, 0x12C5F0, 0x12C670, 0x12D460, 0x12D640, 0x12E450, 0x12F8E0,
// 0x12FEE0, 0x130C80, 0x11C490, 0x122830, 0x1253C0, 0x126D40, 0x181610, 0x181780, 0x18EF10.
struct SCarPartModel
{
    char           pad000[0x0C];
    signed char    numParts;            // +0x00C (<= 6; every per-part loop bound, 0x12FEE0)
    signed char    numWheels;               // +0x00D up to 6 (0x12C670)
    char           pad00e[0x14 - 0x0E];
    float          boundRadius;         // +0x014 copied to the car's m_boundRadius (0x122830)
    float          wheelScale;          // +0x018 factor on wheelRadius (0x120BA0); traffic uses it as the radius (0x1A7210)
    float          wheelRadius[6];      // +0x01C
    char           pad034[0x60 - 0x34];
    struct CPackedTexture *colourTexture;   // +0x060 0 = none; its m_numSurfaces is the number of colours (the car viewer 0x12AC0)
    char           pad064[0x70 - 0x64];
    CMatrix        inputRest[8];        // +0x070 the bones' rest places, copied to damage partInput (0x12FEE0); row 3 = position
    CMatrix        pairRest[12];        // +0x270 two per part, copied to damage partPairB (0x12FEE0)
    CMatrix        partRest[20];        // +0x570 [0..7]: takes a point into the bone's own space (PosePart 0x128FE0); [8..19] the same for the two pieces of each part
    float          partScale[8];        // +0xA70 per bone, a length along its row 2: [3] and [0] = where the ends begin (0x128C30, 0x130C80)
    float          pairLength[12];      // +0xA90 lengths of a part's two pieces, copied to damage +0xF30 (0x12FEE0)
    int            canDeform;           // +0xAC0 0 = the body never dents, the car only wears (0x12B390, 0x12E4D0)
    int            partType[CAR_MAX_PARTS]; // +0xAC4 the type of each part, ECarPartType (0x12B280)
    unsigned char  partKind[CAR_MAX_PARTS]; // +0xADC the axis of the part's hinge: 0 = x, 1 = y, 2 = z (0x126520, 0x12B590)
    unsigned char  bone[CAR_MAX_PARTS][2];  // +0xAE2 two bones per part (MovePartsWithBones 0x12B390)
    unsigned char  wheelBone[6][2];     // +0xAEE two bones per wheel
    float          hingeLimit[CAR_MAX_PARTS];   // +0xAFC per part: how far it opens, degrees (0x126D40)
    float          weight[CAR_MAX_PARTS][2];    // +0xB14 how much each bone moves the part
    float          wheelWeight[6][2];   // +0xB44
    char           padb74[0xB80 - 0xB74];
    CMatrix        wheelRest[6];         // +0xB80 copied to damage +0x000 (0x12FEE0)
    CMatrix        partBase[CAR_MAX_PARTS]; // +0xD00 copied to damage +0x180; row 3 read by 0x12B590
    CVec4          boxMax;             // +0xE80 the greatest corner of the car's box (0x130B40, 0x12C670, 0x18EF10)
    CVec4          boxMin;             // +0xE90 the smallest
    CVec4          partBox[CAR_MAX_PARTS][2]; // +0xEA0 per part: greatest and smallest corner of its box (0x122830, 0x126D40)
    CVec4          payloadBox[8][2];    // +0xF60 the same for the payload parts (0x1069C0)
    char           hull[0x1664 - 0x1060]; // +0x1060 the car's hull, copied to car +0x220 (0x122C20)
    SCarFxPoint   *pointLists[18];      // +0x1664 per ECarPoints: the points of that kind on the car
    unsigned char  pointCounts[18];     // +0x16AC and how many there are
    char           pad16BE[2];
    SCarPayload   *payloads;            // +0x16C0 the loads a lorry can carry (0x120BA0)
    char           pad16C4[4];
    signed char    numPayloads;         // +0x16C8
};
CARDAMAGE_OFFSET_CHECK(SCarPartModel, inputRest, 0x70);
CARDAMAGE_OFFSET_CHECK(SCarPartModel, pairRest, 0x270);
CARDAMAGE_OFFSET_CHECK(SCarPartModel, partRest, 0x570);
CARDAMAGE_OFFSET_CHECK(SCarPartModel, partScale, 0xA70);
CARDAMAGE_OFFSET_CHECK(SCarPartModel, partType, 0xAC4);
CARDAMAGE_OFFSET_CHECK(SCarPartModel, partKind, 0xADC);
CARDAMAGE_OFFSET_CHECK(SCarPartModel, hingeLimit, 0xAFC);
CARDAMAGE_OFFSET_CHECK(SCarPartModel, wheelRest, 0xB80);
CARDAMAGE_OFFSET_CHECK(SCarPartModel, partBase, 0xD00);
CARDAMAGE_OFFSET_CHECK(SCarPartModel, boxMax, 0xE80);
CARDAMAGE_OFFSET_CHECK(SCarPartModel, pointLists, 0x1664);
CARDAMAGE_OFFSET_CHECK(SCarPartModel, pointCounts, 0x16AC);

// Where and how a car is drawn (0x80 bytes): car+0xCC0 points to it (also SCarPartFx+0x10). A racer's car has it at +0x10, a traffic
// car at +0x70, a crashed traffic car at +0x1360; it is also `m` of a CVehicleModel. Readers: DrawModelAtLod 0x303D0, 0x181610,
// 0x181780, 0x183EF0, 0x185360, 0x186D50, 0x11C720, 0x12FEE0 and every +0x40 load above.
struct SCarDefinition
{
    CMatrix        m;                   // +0x00 (row 3 at +0x30: 0x186D50 SFxFlashDef::pos)
    SCarPartModel *model;               // +0x40 the drawing code sees it as a SLoadedModel (render/carmeshdraw.h)
    float          rollSin, rollCos;    // +0x44 tilt of the body about its z axis; 0, 1 in a crashed traffic car (0x120BA0)
    float          pitchSin, pitchCos;  // +0x4C ... and about its x axis
    float          speed;               // +0x54 m/s, copied from the car (0x11C720)
    unsigned char  lights;              // +0x58 CARLIGHT_*; a racer's car adds CRaceProgress::lightFlags (0x11BE50). The bits 0xFC
                                        //       choose the passes that change parts' pixel shader (DrawPart)
    signed char    colour;              // +0x59 index of the car's colour: which palette of its texture
    signed char    streamSection;       // +0x5A the track section under the car, -1 = none is loaded there (0x1A4710)
    signed char    visible;             // +0x5B how its sphere lies to the view, SPHERETEST_ (cg1/spheretree.h; 0x314F0)
    float          light[9];            // +0x5C coefficients of the light at the car (BuildIrradianceMatrix 0x313E0)
};
CARDAMAGE_OFFSET_CHECK(SCarDefinition, model, 0x40);
CARDAMAGE_OFFSET_CHECK(SCarDefinition, light, 0x5C);
typedef char CheckSize_SCarDefinition[sizeof(SCarDefinition) == 0x80 ? 1 : -1];
// NOTE 0x183EF0 / 0x185360 read def+0x34 as a float = m.row[3].y (the position height).

// ---------------------------------------------------------------------------------------------------------
// The rest of a strong hit, to be worked in during the next frames (0x30 bytes, four at SCarPartFx+0x80; filled by AddHit
// 0x12F9B0). Both in the car's space.
struct SCarPartHit
{
    CVec4         pos;                  // +0x00
    CVec4         dirTime;              // +0x10 xyz direction, w = the strength still to be worked in, no time (<= 0 = free)
    unsigned char framesLeft;                 // +0x20 set to 3 and counted down with every step; not read in partdamage.cpp
    char          pad21[0x0F];
};

// SCarPartFx::damageCause: what the car hit (ImpactVehicleDeform 0x12FA40).
enum EDamageCause
{
    DAMAGECAUSE_CAR     = 0,            // another car
    DAMAGECAUSE_WORLD   = 1,            // the track, or a blast
    DAMAGECAUSE_LANDING = 2,            // a hard landing on a wheel; it does nothing to a fragile car
    DAMAGECAUSE_VIEWER  = 3,            // a test hit in the car viewer (app/carviewer.cpp)
    DAMAGECAUSE_NONE    = 4             // no hit since the reset
};

struct SCarDamage;
struct CCarEntity;                      // vehicle/carentity.h
struct CDebugBox;                       // physics/physicsdebug.h
struct SPartMesh;                       // physics/partfx.h

// The damage solver embedded at damage+0x300 (0x190 bytes: the next field of the damage block starts at +0x490): the present
// hit and what it does to the car. `this` of every method in src/physics/partdamage.cpp. Prepare sets it up for a model;
// Reset clears the hit and the damage, but not the measures of the model, roofCrushed and the generator.
struct SCarPartFx
{
    int             rngSeed;            // +0x000 the solver's own random generator: a CRandom (core/random.h), used through a cast
    int             rngStep;            // +0x004
    CgsID           carId;            // +0x008 the car model's id (set by 0x12FA40 and 0x12AD60), zeroed by 0x12FEE0
    SCarDefinition *def;                // +0x010 its m is the car's matrix
    SCarDamage     *damage;             // +0x014 the containing block
    SCarPartModel  *model;              // +0x018 def->model
    CCarEntity     *car;                // +0x01C
    char            pad020[4];
    float           damageScale;              // +0x024 factor on the strength of a hit: 1 on reset, 3 after the first hit (0x12FA40);
                                             //        0.2 on a crash ramp and 1.2 after it (CVehicle::CastWheelRay 0x123790)
    float           meshExtents[4];           // +0x028 the height of the body at its corners, front and rear at +x, then at -x;
                                             //        (sic) all four hold that of the first one (0x131780)
    int             weightClass;              // +0x038 EHitWeight (physics/partfx.h)
    int             ownSlotType;            // +0x03C ESlotType of this car, the one that is hit; 8 on reset;
                                             //        no reader found
    int             damageCause;        // +0x040 EDamageCause
    unsigned char   wreckOnWorld;       // +0x044 a racer's wreck touches the world, wall or ground (0x110AF0); no reader found
    unsigned char   hullRefitted;       // +0x045 the hull has been fitted to the dented body (0x12E4D0); no reader found
    unsigned char   fragile;            // +0x046 hits count one and a half times, hard landings not at all; no place that sets it was found
    unsigned char   roofCrushed;        // +0x047 DentBody was here: from then on the wheels do not follow the bones (0x12B390)
    char            pad048[0x50 - 0x48];
    CVec4           sidePlusRest;              // +0x050 the two sides of the undamaged car, points 2 and 3
    CVec4           sideMinusRest;              // +0x060
    float           totalWear;              // +0x070 how crushed the body is, 0..1 (UpdateWearLevel 0x12EBA0)
    char            pad074[0x80 - 0x74];
    SCarPartHit     hits[4];            // +0x080 the hits still being worked in (AddHit 0x12F9B0)
    CVec4           hitPos;              // +0x140 the present hit, in the car's space (z read by 0x12E450)
    float           hitDir[3];           // +0x150 (.y +0x154: 0x12AD60, 0x12D640, 0x12E450)
    char            pad15c[4];
    float           wearBefore[6];           // +0x160 partWear before the hit
    float           nearestShare;              // +0x178 no distance: the share of nearestPointA in the hit, 0..1
    float           hitStrength;              // +0x17C what is worked in this frame
    float           fullHitStrength;              // +0x180 the whole hit, 0 in its later frames: the loudness of the sounds
    signed char     nearestPointA;              // +0x184 the point nearest to the hit, 0..6 (0x12BEB0, 0x12D640)
    signed char     nearestPointB;              // +0x185 the second nearest
    char            pad186[2];
    int             m_188;              // +0x188 no reader found
    int             m_18c;              // +0x18C no reader found

    // 0x1318F0 (physics/partdamage; this=EAX, def and damage on the stack, ret 8): bind to the definition's model,
    // measure meshExtents, sidePlusRest and sideMinusRest, then Reset (0x12FEE0). Returns true.
    bool Prepare(SCarDefinition *def, SCarDamage *damage);
    // 0x12FEE0 (this=EAX, ret 8): makes the car whole again.
    void Reset(SCarDefinition *def, SCarDamage *damage);

    // -- a hit --
    void  Update();                                             // 0x12F820 (this=EDI)
    void  WorkInHit();                                          // 0x12E4D0 (this=EAX)
    void  AddWear(float t);                                     // 0x12C530 (this=EAX, t on the stack, ret 4)
    void  WearByHit(float a);                                   // 0x12C670 (this=EAX, a on the stack, ret 4)
    bool  ClearOpposedHit(int type);                            // 0x12F8E0 (type=EAX, this=ECX)
    bool  IsRoofDown();                                         // this=ECX
    bool  IsRoofHit();                                          // 0x12E450 (this=ESI)
    void  LatchBrokenPoints();                                  // 0x12C5F0 (this=ESI)
    int   GetClosestBitToPoint(const CVec4 *v);                 // this=EAX, ret 4
    // 0x12BEB0 (this=EAX, both on the stack, ret 8): bends the parts at the two points nearest to the hit.
    void  BendPartsAtHit(float strength, float whole);
    // 0x12C860 (this=EAX): which parts come loose or off by their wear.
    void  UpdatePartStates();
    // For the game modes. 0x12B280 (this=ESI, car=EAX, ret 0xC): bends part number `part` of the car.
    void  BendPart(CCarEntity *car, int part, float intensity, float loudness);
    // 0x12AD60 (this=EBX, car=EAX, ret 0x10): dents the whole body of the car (the roof down, the rear corners forward). `id`
    // is the racer's car id; it must be one 64-bit value, not two ints. `duration` is not used.
    void  DentBody(CCarEntity *car, CgsID id, float intensity, float duration);

    // -- the points and bones, and the parts that bend with them --
    void  MarkPart(int id);                                     // 0x128830 (this=ESI, id=EDI)
    CMatrix *ModelPartMatrix(CMatrix *out, int part);           // 0x128680 (this=EAX, part=ECX, out=EBX, returns out)
    CMatrix PointMatrix(int part);                               // 0x128860 (this=EAX, part=ECX, slot on the stack, ret 4)
    void  SetPointMatrix(int part, const CMatrix *m);            // 0x129040 (part=EAX, m=ECX, this on the stack, ret 4)
    void  MovePointClamped(int part, const CVec4 *dir, float t, const CVec4 *bounds);   // 0x129340 (this=EDI, part=ESI, ret 0xC)
    CVec4 PointPos(int part);                                    // 0x1289B0 (out=EAX, part=EDX, this on the stack, ret 4)
    void  BendBoot(int part, float strength, float loudness);              // this=EAX, part=ECX, ret 8
    void  BendRear6(int part, float strength, float loudness);              // this=EAX, part=ECX, ret 8
    void  BendRear3(int part, float strength, float loudness);              // this=EAX, part=ECX, ret 8
    void  BendFrontBumper(int part, float strength, float loudness);              // this=EAX, part=ECX, ret 8
    // 0x12A8B0 (this=ESI, ret 0x14): bends the part of type id, which lies across an end of the car, for a hit at corner part.
    void  BendCrossPart(int id, int part, int cornerPlus, int cornerMinus, float strength);
    // 0x129D00 (this=EAX, ret 8, intensity in XMM1): `loudness` is that of the sound, here and below.
    void  DeformDoor(int type, float loudness, float intensity);
    // 0x12A210 (this=EAX, ret 0xC): folds the bonnet.
    void  FoldBonnet(float intensity, float loudness, int squash);
    // 0x12E3A0 (this=EBX, part=ESI, caller-pop): turns bone `part` towards the one on the other side.
    void  AimAtPartner(int part);
    // 0x128A20 (this=EDI, ret 0x10): the two points nearest pos and the share of the nearest.
    void  NearestParts(CVec4 *pos, signed char *nearA, signed char *nearB, float *t);
    // 0x129FF0 (this on the stack, ret 0x14): how the bonnet must fold: its new length, angle (angleOut) and shift (zOut).
    float GetBonnetFold(float scale, unsigned char squash, float *zOut, float *angleOut);
    // 0x1298B0 (this on the stack, t=XMM3, ret 4): presses the roof down by t.
    void  DeformRoof(float t);

    // -- the two ends of the car, front (`atFront`) and rear --
    // 0x128C30 (this=EDX, fromModel=EAX, atFront on the stack, return slot on the stack, ret 8).
    CVec4 PartAnchor(bool atFront, unsigned char fromModel);
    // 0x12D460 (edge=EAX, this=ESI, return slot on the stack, ret 4).
    CVec4 EdgeAnchor(int edge);
    // 0x12CEF0 (this=EAX, atFront on the stack, ret 4): turns the end's two corner bones to its new shape.
    void  AimLinkParts(bool atFront);

    // -- the mesh of the body and its hull --
    // 0x130B40 (this=EDX, five stack dwords, ret 0x14): the vertex of `verts` nearest to the place t, among those that
    // follow bone `type` (falls back to the triangle query). t is given as shares (0..1) of the car's box, from boxMin to boxMax.
    void  FindPointNearestTo(const CVec4 *t, const SPartMesh *mesh, const CVec4 *verts, int type, CVec4 *out);
    // 0x130C80 (this=EDX, eighteen stack pointers, ret 0x48): the sixteen points that the hull is made from.
    void  GetHullPoints(CVec4 *frontPlusLow, CVec4 *frontPlusHigh, CVec4 *frontMinusLow, CVec4 *frontMinusHigh,
                        CVec4 *sidePlusLow, CVec4 *sidePlusHigh, CVec4 *sideMinusLow, CVec4 *sideMinusHigh,
                        CVec4 *rearPlusLow, CVec4 *rearPlusHigh, CVec4 *rearMinusLow, CVec4 *rearMinusHigh,
                        CVec4 *roofFrontPlus, CVec4 *roofFrontMinus, CVec4 *roofRearPlus, CVec4 *roofRearMinus,
                        const SPartMesh *mesh, const CVec4 *verts);

    // -- the debug drawing (src/physics/partdebugdraw.cpp) --
    // 0x00128D40 (physics/partdamage; this=ECX, part=EAX, out on the stack, ret 4): how far a point can move.
    void  GetBox(int part, CDebugBox *out);
    // 0x00131A80 (this on the stack, ret 4): the boxes of the seven points as light green wire frames.
    void  DrawBoxes();
    // 0x00131E30 (this on the stack, ret 0x20): a vertical quad (triangle strip)
    // (x0, y1, z0), (x0, y0, z0), (x1, y1, z1), (x1, y0, z1).
    void  DrawRect(float x0, float y0, float z0, float x1, float y1, float z1, const CVec4 *colour);
};
CARDAMAGE_OFFSET_CHECK(SCarPartFx, def, 0x10);
CARDAMAGE_OFFSET_CHECK(SCarPartFx, hits, 0x80);
CARDAMAGE_OFFSET_CHECK(SCarPartFx, hitPos, 0x140);
CARDAMAGE_OFFSET_CHECK(SCarPartFx, nearestPointA, 0x184);
CARDAMAGE_OFFSET_CHECK(SCarPartFx, m_18c, 0x18C);
typedef char CheckSize_SCarPartFx[sizeof(SCarPartFx) == 0x190 ? 1 : -1];

// The damage state at car+0xCC4 (also SCarPartFx+0x14). Readers/writers: 0x12FEE0 (reset), 0x128830,
// 0x128C30, 0x128FE0, 0x12A8B0, 0x12AD60, 0x12B280, 0x12B590, 0x12C530, 0x12C5F0, 0x12C670, 0x12CDC0,
// 0x12D460, 0x12D640, 0x12F8E0, 0x130C80, 0x10E610, 0x10ED30, 0x11C490, 0x11C720, 0x122830, 0x123790,
// 0x125100, 0x1253C0, 0x125AC0, 0x125CF0, 0x125E20, 0x126D40, 0x1270D0, 0x181610, 0x181780, 0x183EF0,
// 0x185360, 0x186D50.
struct SCarDamage
{
    CMatrix        wheelMatrix[6];             // +0x000 from model->wheelRest (0x12FEE0)
    CMatrix        partBase[CAR_MAX_PARTS]; // +0x180 from model->partBase; rows read by 0x12B590, 0x12C670
    SCarPartFx     fx;                  // +0x300
    float          groundNormal[3];            // +0x490 (0x122830)
    float          groundDist;          // +0x49C height above the ground, 9999 if none within 30 m (0x1239C0)
    char           pad4a0[0x4AC - 0x4A0];
    unsigned char  wheelState[6];       // +0x4AC per wheel, 3 = gone (0x125CF0, 0x125E20; reset loop of 6)
    unsigned char  partState[CAR_MAX_PARTS]; // +0x4B2 per part (EPartState; 0x12A8B0, 0x12D640, 0x11C490)
    float          wheelTimer[6];       // +0x4B8 zeroed with wheelState (0x12FEE0)
    float          wheelRadius[6];      // +0x4D0 (0x120BA0)
    float          wheelSpinRate[6];    // +0x4E8 rad/s (0x123FD0)
    CMatrix        partResult[8];       // +0x500 per bone: moves the vertices of the undamaged car; identity on reset (PosePart 0x128FE0)
    CMatrix        partInput[8];        // +0x700 per bone: where it is in the car now, from the model's inputRest
    CMatrix        partPairA[12];       // +0x900 two per part, for its two pieces: moves their vertices; identity on reset
    CMatrix        partPairB[12];       // +0xC00 where the two pieces are in the part, from the model's pairRest (0x12FEE0)
    float          pairAngle[12];       // +0xF00 how far each piece of a part that lies across an end is bent, degrees (0x12A8B0)
    float          pairLength[12];      // +0xF30 from model->pairLength (0x12FEE0)
    float          hingeAngle[6];       // +0xF60 per part: how far it is open, degrees (the car viewer 0x12930)
    float          wheelWear[6];        // +0xF78 above 0.3 the wheel tilts (state 2), above 0.5 it comes off (0x123000)
    float          partWear[6];         // +0xF90 per part (0x12A8B0, 0x12C5F0, 0x12CDC0, 0x1253C0, 0x126D40)
    float          wearToBend[6];       // +0xFA8 per part: above it state 1 (0x12C860); random 0.05..0.1 (0x12FEE0)
    float          wearToHang[6];       // +0xFC0 above it state 2, the part hangs on its hinge (0x123000); random 0.085..0.17
    float          wearToTear[6];       // +0xFD8 this much from one hit tears the part off (0x12C860); random 0.14..0.2
    float          ramKick[4];          // +0xFF0 the last kick (0x125100): 0, 1, 0 with smoke and fire or 1, 0, 0 without; [3] g_worldTime then
    float          explosionPos[3];     // +0x1000 where the car was when it exploded (0x10E610)
    float          explosionTime;              // +0x100C and when, g_worldTime (0x10E610, 0x122830, 0x186D50 SFxFlashDmg)
    float          wear;                // +0x1010 of the whole car (0x12C530); sets `level`
    unsigned char  level;               // +0x1014 0 healthy, 1 worn, 2 worst (EDamageLevel)
    unsigned char  pending;             // +0x1015 DAMAGEFX_* (0x10E610, 0x10ED30, 0x125100, 0x12C530)
    unsigned char  pointMask;           // +0x1016 one bit per point that the crash has opened: the lower four steam, the upper four fire (0x181610, 0x181780, 0x12C5F0)
    char           sparkCarry[4];       // +0x1017 per spark kind: the fraction of a spark carried to the next frame (0x185360, 0x186030)
    unsigned char  deformed;              // +0x101B the body has been dented (0x12AD60)
    unsigned char  partFlags[6];        // +0x101C per part: 1 = bent, drawn with its partPairA (MarkPart 0x128830, 0x12B280)
    unsigned char  somethingGone;       // +0x1022 a part or a wheel is in state 3 (0x314F0)
    unsigned char  payloadDropped;      // +0x1023 the load has fallen off (0x125AC0)
    const SCarPayload *payload;         // +0x1024 what the car carries, 0 = nothing (0x120BA0)
    int            gear;              // +0x1028 (0x11C720)
    int            engineRpm;              // +0x102C (0x11C720)
    // The state of the drive, copied from the car by 0x11C720.
    char           inAir;               // +0x1030
    char           boosting;            // +0x1031
    char           powersliding;        // +0x1032
    char           boostStart;          // +0x1033

    // 0x00131F60 (this=ECX, dbg = &fx and the drawn object's definition on the stack, ret 8; src/physics/partdebugdraw.cpp):
    // draws arrows for the bones and the pieces of the parts, marks for the ends and sides, and the boxes.
    void DrawOverlay(SCarPartFx *dbg, SCarDefinition *def);
};
CARDAMAGE_OFFSET_CHECK(SCarDamage, fx, 0x300);
CARDAMAGE_OFFSET_CHECK(SCarDamage, groundDist, 0x49C);
CARDAMAGE_OFFSET_CHECK(SCarDamage, wheelState, 0x4AC);
CARDAMAGE_OFFSET_CHECK(SCarDamage, partState, 0x4B2);
CARDAMAGE_OFFSET_CHECK(SCarDamage, partResult, 0x500);
CARDAMAGE_OFFSET_CHECK(SCarDamage, partInput, 0x700);
CARDAMAGE_OFFSET_CHECK(SCarDamage, partPairB, 0xC00);
CARDAMAGE_OFFSET_CHECK(SCarDamage, wheelWear, 0xF78);
CARDAMAGE_OFFSET_CHECK(SCarDamage, partWear, 0xF90);
CARDAMAGE_OFFSET_CHECK(SCarDamage, explosionTime, 0x100C);
CARDAMAGE_OFFSET_CHECK(SCarDamage, level, 0x1014);
CARDAMAGE_OFFSET_CHECK(SCarDamage, partFlags, 0x101C);
CARDAMAGE_OFFSET_CHECK(SCarDamage, inAir, 0x1030);
CARDAMAGE_OFFSET_CHECK(SCarDamage, wheelSpinRate, 0x4E8);

struct CRacer;                          // game/racers.h
#endif
