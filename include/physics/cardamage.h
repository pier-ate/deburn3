// The full layouts of a car's physics and damage records. The other headers in physics/ and vehicle/,
// gamemodes/carparts.h and traffic/carview.h describe parts of these same objects through partial "view" structs.
// New code should use the layouts here (docs/research/physics-structs.md). Many field names are guesses or offsets.
//
// How the objects hang together:
//
//   car (SCarBody, CPlayerCar/CVehicle/CCarEntity)
//     +0x0CC0 -> SCarDefinition      (matrix at +0, part model at +0x40)
//                  +0x40 -> SCarPartModel (the undamaged car: bones, parts, wheels, glow/steam/fire point lists)
//     +0x0CC4 -> SCarDamage          (the same car as it is now: bones, parts, wheels, their wear and states)
//                  +0x300  SCarPartFx (embedded; the `this` of every physics/partdamage method:
//                                      CPartFx/CPartDyn/CPartFxEnd/CPartBoxProbe/CPartProbe/CPartEffects)
//                                      Its head comment (physics/partfx.h) numbers the bones, points and parts.
//                          +0x10 -> the definition, +0x14 -> the damage block itself, +0x18 -> the part model
//     +0x0820  SCarWheel[]           (0xC0 each, up to six; most loops start at +0x870 = &wheel[0].radius)
//
// Sizes: only lower bounds are known for SCarDamage (>= 0x1034) and SCarPartModel (>= 0x16B8).
#ifndef PHYSICS_CARDAMAGE_H
#define PHYSICS_CARDAMAGE_H

#include "core/defs.h"
#include "core/matrix.h"

enum { CAR_MAX_PARTS = 6, CAR_MAX_WHEELS = 4 };     // a lorry has up to six wheels: see SCarBody::numWheels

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

// The points of the body that a hit pushes: SCarPartFx::pairA / pairB. g_partSlotTable gives the bone of each.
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

// The undamaged car, from its model file: definition+0x40 (also CPartFx+0x18). Readers: 0x128680, 0x128830, 0x128C30, 0x12A8B0,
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
    CMatrix        partRest[20];        // +0x570 [0..7]: takes a point into the bone's own space (PosePart 0x128FE0)
    float          partScale[8];        // +0xA70 per bone, a length along its row 2: [3] and [0] = where the ends begin (0x128C30, 0x130C80)
    float          pairLength[12];      // +0xA90 lengths of a part's two pieces, copied to damage +0xF30 (0x12FEE0)
    int            canDeform;           // +0xAC0 0 = the body never dents, the car only wears (0x12B390, 0x12E4D0)
    int            partType[CAR_MAX_PARTS]; // +0xAC4 one type id per part (0x12B280; gamemodes CPartLayout)
    unsigned char  partKind[CAR_MAX_PARTS]; // +0xADC the axis of the part's hinge: 0 = x, 1 = y, 2 = z (0x126520, 0x12B590)
    unsigned char  bone[CAR_MAX_PARTS][2];  // +0xAE2 two bones per part (BlendPartSkin 0x12B390)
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

// Where and how a car is drawn (0x80 bytes): car+0xCC0 points to it (also CPartFx+0x10). A racer's car has it at +0x10, a traffic
// car at +0x70, a crashed traffic car at +0x1360; it is also `m` of a CVehicleModel. Readers: DrawModelAtLod 0x303D0, 0x181610,
// 0x181780, 0x183EF0, 0x185360, 0x186D50, 0x11C720, 0x12FEE0 and every +0x40 load above.
struct SCarDefinition
{
    CMatrix        m;                   // +0x00 (row 3 at +0x30: 0x186D50 SFxFlashDef::pos)
    SCarPartModel *model;               // +0x40 the drawing code sees it as a SLoadedModel (render/radialblur.h)
    float          rollSin, rollCos;    // +0x44 tilt of the body about its z axis; 0, 1 in a crashed traffic car (0x120BA0)
    float          pitchSin, pitchCos;  // +0x4C ... and about its x axis
    float          speed;               // +0x54 m/s, copied from the car (0x11C720)
    unsigned char  lights;              // +0x58 CARLIGHT_*; a racer's car adds CRaceProgress::lightFlags (0x11BE50). The bits 0xFC
                                        //       choose the passes that change parts' pixel shader (DrawPart)
    signed char    colour;              // +0x59 index of the car's colour: which palette of its texture
    signed char    streamSection;       // +0x5A the track section under the car, -1 = none is loaded there (0x1A4710)
    signed char    visible;             // +0x5B 0 = its sphere is outside the view, 1 = wholly in it (0x314F0)
    float          light[9];            // +0x5C coefficients of the light at the car (BuildBlurMatrix 0x313E0)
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
    unsigned char kind;                 // +0x20 set to 3 and counted down with every step; not read in partdamage.cpp
    char          pad21[0x0F];
};

struct SCarDamage;

// The damage solver embedded at damage+0x300 (0x190 bytes: the next field of the damage block starts at +0x490): the present
// hit and what it does to the car. `this` of every method in src/physics/partdamage.cpp. Reset by 0x12FEE0
// (this=EAX, def and damage on the stack), which writes every dword from +0x00 to +0x18C.
struct SCarPartFx
{
    int             rngSeed;            // +0x000 x87 CRandom state (0x12FEE0: seed = seed*0x10000 + (seed>>16) + step)
    int             rngStep;            // +0x004
    CgsID           m_owner;            // +0x008 the car model's id (0x12FA40), zeroed by 0x12FEE0, 0x12AD60, 0x1314D0
    SCarDefinition *def;                // +0x010 (CPartFx::m_def, CPartDyn::m_owner)
    SCarDamage     *damage;             // +0x014 the containing block (CPartFx::m_pose, CPartDyn::m_pose)
    SCarPartModel  *model;              // +0x018
    struct SCarBody *car;               // +0x01C (gamemodes CPartEffects::m_car)
    char            pad020[4];
    float           damageScale;              // +0x024 factor on the strength of a hit, = 1.0 on reset, 3 after the first hit (0x12FA40)
    float           meshExtents[4];           // +0x028 the height of the body at its four corners (CPartBoxProbe::m_s, 0x130C80)
    int             weightClass;              // +0x038 EHitWeight (physics/partfx.h)
    int             hitterType;              // +0x03C ESlotType of this car, the one that is hit, in spite of the name; 8 on reset;
                                             //        no reader found
    int             hitKind;              // +0x040 0 another car, 1 the track or a blast, 3 the car viewer; 4 on reset
    unsigned char   wreckOnWall, hullRefitted, fragile, roofCrushed; // +0x044 flags (0x12AD60 writes +0x47)
    char            pad048[0x50 - 0x48];
    CVec4           part2Pos;              // +0x050 the two sides of the undamaged car, points 2 and 3 (CPartFx::m_part2Pos)
    CVec4           part3Pos;              // +0x060
    float           totalWear;              // +0x070 how crushed the body is, 0..1 (UpdateWearLevel 0x12EBA0)
    char            pad074[0x80 - 0x74];
    SCarPartHit     hits[4];            // +0x080 (CPartDyn::m_hits; AddHit 0x12F9B0)
    CVec4           hitPos;              // +0x140 the present hit, in the car's space (z read by 0x12E450)
    float           hitDir[3];           // +0x150 (.y +0x154: 0x12AD60, 0x12D640, 0x12E450)
    char            pad15c[4];
    float           wearBefore[6];           // +0x160 partWear before the hit
    float           nearestDist;              // +0x178 no distance: the share of pairA in the hit, 0..1
    float           hitStrength;              // +0x17C what is worked in this frame
    float           fullHitStrength;              // +0x180 the whole hit, 0 in its later frames
    signed char     pairA;              // +0x184 the point nearest to the hit, 0..6 (0x12BEB0, 0x12D640)
    signed char     pairB;              // +0x185 the second nearest
    char            pad186[0x18C - 0x186];
    int             m_18c;              // +0x18C no reader found
    // 0x1318F0 (physics/partdamage; this=EAX, def and damage on the stack, ret 8): bind to the definition's model,
    // measure meshExtents, part2Pos and part3Pos, then Reset (0x12FEE0). Returns true.
    bool Prepare(SCarDefinition *def, SCarDamage *damage);
};
CARDAMAGE_OFFSET_CHECK(SCarPartFx, def, 0x10);
CARDAMAGE_OFFSET_CHECK(SCarPartFx, hits, 0x80);
CARDAMAGE_OFFSET_CHECK(SCarPartFx, hitPos, 0x140);
CARDAMAGE_OFFSET_CHECK(SCarPartFx, pairA, 0x184);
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
    float          pairAngle[12];       // +0xF00 how far each piece of a hinged part is bent, degrees (0x12A8B0)
    float          pairLength[12];      // +0xF30 from model->pairLength (0x12FEE0)
    float          hingeAngle[6];       // +0xF60 per part: how far it is open, degrees (the car viewer 0x12930)
    float          wheelWear[6];        // +0xF78 above 0.3 the wheel tilts (state 2), above 0.5 it comes off (0x123000)
    float          partWear[6];         // +0xF90 per part (0x12A8B0, 0x12C5F0, 0x12CDC0, 0x1253C0, 0x126D40)
    float          wearToBend[6];       // +0xFA8 per part: above it state 1 (0x12C860); random 0.05..0.1 (0x12FEE0)
    float          wearToHang[6];       // +0xFC0 above it state 2, the part hangs on its hinge (0x123000); random 0.085..0.17
    float          wearToTear[6];       // +0xFD8 this much from one hit tears the part off (0x12C860); random 0.14..0.2
    float          ramKick[4];            // +0xFF0 (0x122830, 0x125100)
    float          partTarget[3];           // +0x1000 no part's target: where the car was when it exploded (0x10E610)
    float          partTargetTime;              // +0x100C and when, g_worldTime (0x10E610, 0x122830, 0x186D50 SFxFlashDmg)
    float          wear;                // +0x1010 of the whole car (0x12C530); sets `level`
    unsigned char  level;               // +0x1014 0 healthy, 1 worn, 2 worst (gamemodes CCarDamage::m_level)
    unsigned char  pending;             // +0x1015 DAMAGEFX_* (0x10E610, 0x10ED30, 0x125100, 0x12C530)
    unsigned char  pointMask;           // +0x1016 one bit per steam/fire point (0x181610, 0x181780, 0x12C5F0)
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
CARDAMAGE_OFFSET_CHECK(SCarDamage, partTargetTime, 0x100C);
CARDAMAGE_OFFSET_CHECK(SCarDamage, level, 0x1014);
CARDAMAGE_OFFSET_CHECK(SCarDamage, partFlags, 0x101C);
CARDAMAGE_OFFSET_CHECK(SCarDamage, inAir, 0x1030);
CARDAMAGE_OFFSET_CHECK(SCarDamage, wheelSpinRate, 0x4E8);

// ---------------------------------------------------------------------------------------------------------
// One wheel (0xC0 bytes, up to six from car+0x820). The fx code (0x1807C0 FxWheelEffect, SFxWheelRec in
// src/physics/corona.cpp) indexes it from +0x820; the physics/audio loops start their pointer at +0x870
// (= &radius), which is why playercar.h CPlayerWheel, vehiclesim.h CWheelState and traffic/carview.h
// CWheelFlags describe "a 0xC0 record at +0x870": their +N is this struct's +0x50+N.
struct SCarWheel
{
    CVec4          wheelPos;             // +0x00 position this frame (SFxWheelRec::framePos)
    CVec4          contactPoint;                 // +0x10
    CVec4          contactNormal;          // +0x20
    CVec4          lastPos;         // +0x30 position last frame
    char           pad40[0x10];
    float          radius;              // +0x50 (CWheelState::m_00; 0x1069C0 etc.)
    char           pad54[8];
    float          spinRate;          // +0x5C vehicle speed / radius (CPlayerWheel::m_0C)
    float          lastRideHeight;                // +0x60 (CPlayerWheel::m_10)
    float          rideHeight;                // +0x64 (CPlayerWheel::m_14)
    char           pad68[0x74 - 0x68];
    float          restHeight;          // +0x74 the height at which the wheel is attached (SetTrafficMassAndSuspension),
                                        //       which a dent changes (0x12B390)
    int            mode;                // +0x78 (CPlayerWheel::m_28)
    char           pad7c[4];
    char           skidTrail[0x18];     // +0x80 CSkidTrail (fx)
    char           pad98[8];
    unsigned char  fxLevel[3];          // +0xA0 smoke / dust / dirt intensities
    char           padA3;
    char           fxFrac[4];           // +0xA4
    char           padA8[8];
    unsigned short surface;             // +0xB0 surface kind (low byte read by the fx; CPlayerWheel::m_60)
    char           padB2;
    char           onGround;            // +0xB3 (SFxWheelRec::active; CPlayerWheel::m_63)
    char           padB4[0xC0 - 0xB4];
};
typedef char CheckSize_SCarWheel[sizeof(SCarWheel) == 0xC0 ? 1 : -1];
CARDAMAGE_OFFSET_CHECK(SCarWheel, radius, 0x50);
CARDAMAGE_OFFSET_CHECK(SCarWheel, mode, 0x78);
CARDAMAGE_OFFSET_CHECK(SCarWheel, surface, 0xB0);

// ---------------------------------------------------------------------------------------------------------
struct CRacer;                          // game/racers.h
// The car record (CPlayerCar / CVehicle / CCarEntity / CCollisionBody / every SFx*Car view). Only the
// physics-relevant fields; the input/replay block from +0x1550 is playercar.h's CPlayerInput.
struct SCarBody
{
    void         **vtbl;               // +0x000
    char           pad004[0x10 - 0x04];
    CMatrix        world;               // +0x010 (CCarFields::m_world)
    char           pad050[0x70 - 0x50];
    CMatrix        invMatrix;          // +0x070 the inverse of `world` (CCollisionBody, SFxCrashCarEx::invMatrix)
    CVec4          vel;                 // +0x0B0 linear velocity, w (+0xBC) = speed
    CVec4          direction;               // +0x0C0
    CVec4          angVel;              // +0x0D0 (VelocityAt 0x1066A0: vel + angVel x (p - pos))
    CVec4          angMomentum;               // +0x0E0
    CVec4          impulse;             // +0x0F0
    CVec4          angImpulse;          // +0x100
    CVec4          force;               // +0x110
    CVec4          torque;              // +0x120
    CVec4          pushOut;               // +0x130
    CVec4          contactAxis;         // +0x140 (CCollisionBody::axis when fixedAxis)
    char           pad150[0x160 - 0x150];
    CVec4          contactPoint;               // +0x160
    CVec4          contactNormal;               // +0x170
    char           pad180[0x190 - 0x180];
    unsigned char  contactSurface;               // +0x190
    char           pad191[3];
    float          hitStrength;               // +0x194 hit intensity (SFxHitCar)
    int            contactKind;               // +0x198
    char           pad19c[0x1C0 - 0x19C];
    float          boundCentre[4];            // +0x1C0
    CVec4          boxMax;              // +0x1D0 (also the start of CCollisionBody::shapeData)
    CVec4          boxMin;              // +0x1E0
    float          mass;                // +0x1F0
    float          comHeight;           // +0x1F4
    float          restitution;         // +0x1F8
    char           pad1fc[4];
    void          *shape;               // +0x200
    CMatrix       *matrix;              // +0x204 world matrix (row 3 = position)
    void          *hull;                // +0x208 CHull (vehicle/collisionhull.h)
    unsigned char  hullReady;               // +0x20C
    char           pad20d;
    bool           atRest;               // +0x20E
    char           pad20f;
    bool           crashed;             // +0x210 (gamemodes CarPartsLocked; CCarFields::m_crashed)
    char           touchingCar, touching, pushedBack;
    bool           fixedAxis;           // +0x214 (CCollisionBody)
    unsigned char  driverKind;               // +0x215
    char           streamSection;               // +0x216
    char           streamer;            // +0x217 world streamer index (CVehicle::m_streamIndex)
    signed char    slotNumber;          // +0x218 (CSlotRacer::m_racerIndex)
    char           pad219[0x220 - 0x219];
    // From here to +0x2BC the members of a loose prop or part (vehicle/looseobjects.h); a car has its own hull here.
    int            prop;               // +0x220 (CCrashObj::m_prop)
    float          endTime;               // +0x224 (-1 = none)
    char           pad228[0x290 - 0x228];
    char           trailScrape[0x20];   // +0x290 a prop's scrape emitter (CScrapeEmitter, 0x1868A0)
    SCarBody      *trailOwner;          // +0x2B0 a loose part: the car it came from
    float          trailTime;           // +0x2B4 seconds since it came off (CLooseBodyPart::m_age); it smokes for 1.5
    char           pad2b8[2];
    unsigned char  partKind;            // +0x2BA ELoosePartKind
    char           trailCarry;          // +0x2BB the fraction of a spark carried to the next frame
    char           pad2bc[0x820 - 0x2BC];
    SCarWheel      wheels[CAR_MAX_WHEELS]; // +0x820
    char           padb20[0xCA0 - 0xB20];
    float          wheelFront[4];       // +0xCA0 (CTrafficBodyView::m_front)
    float          wheelRear[4];        // +0xCB0
    SCarDefinition *def;                // +0xCC0
    SCarDamage    *damage;              // +0xCC4
    char           padcc8[0x1160 - 0xCC8];
    unsigned short surface;              // +0x1160
    char           pad1162[0x1169 - 0x1162];
    signed char    numWheels;           // +0x1169
    char           pad116a[0x11B0 - 0x116A];
    char           scrapeEmitter[0x20]; // +0x11B0 CScrapeEmitter (render/sparks.h)
    char           pad11d0[0x13F4 - 0x11D0];
    CRacer        *racer;               // +0x13F4 (game/racers.h)
    void          *tuning;              // +0x13F8 (CVehicleTuning)
    char           pad13fc[0x1550 - 0x13FC];
    void          *input;               // +0x1550 (CPlayerInput)
    char           pad1554[0x1580 - 0x1554];
    CRacer        *playerRacer;         // +0x1580 a local player's car: the same racer (CVehicle::m_playerRacer)
};
CARDAMAGE_OFFSET_CHECK(SCarBody, world, 0x10);
CARDAMAGE_OFFSET_CHECK(SCarBody, invMatrix, 0x70);
CARDAMAGE_OFFSET_CHECK(SCarBody, vel, 0xB0);
CARDAMAGE_OFFSET_CHECK(SCarBody, contactAxis, 0x140);
CARDAMAGE_OFFSET_CHECK(SCarBody, boxMax, 0x1D0);
CARDAMAGE_OFFSET_CHECK(SCarBody, matrix, 0x204);
CARDAMAGE_OFFSET_CHECK(SCarBody, crashed, 0x210);
CARDAMAGE_OFFSET_CHECK(SCarBody, fixedAxis, 0x214);
CARDAMAGE_OFFSET_CHECK(SCarBody, slotNumber, 0x218);
CARDAMAGE_OFFSET_CHECK(SCarBody, trailOwner, 0x2B0);
CARDAMAGE_OFFSET_CHECK(SCarBody, wheels, 0x820);
CARDAMAGE_OFFSET_CHECK(SCarBody, wheelFront, 0xCA0);
CARDAMAGE_OFFSET_CHECK(SCarBody, def, 0xCC0);
CARDAMAGE_OFFSET_CHECK(SCarBody, numWheels, 0x1169);
CARDAMAGE_OFFSET_CHECK(SCarBody, racer, 0x13F4);
CARDAMAGE_OFFSET_CHECK(SCarBody, input, 0x1550);
CARDAMAGE_OFFSET_CHECK(SCarBody, playerRacer, 0x1580);

inline SCarDamage *CarDamageOf(SCarBody *car) { return car->damage; }
inline SCarPartFx *CarPartFxOf(SCarBody *car) { return &car->damage->fx; }

#endif
