// Per-vehicle physics tuning: 0x1D0-byte records (six at 0x00478A50, initialised by the loop at
// 0x1103F4), filled with defaults by 0x132950 and registered with the ValueDB from
// ../Export/ValueDB/VehiclePhysics/<name>.cfg by 0x132D10. Names from the ValueDB keys (groups
// abbreviated: roll = Race Car/Body Roll, lsdm = Race Car/LSDM, hit = Aggressive Driving Reaction).
#ifndef PHYSICS_VEHICLETUNING_H
#define PHYSICS_VEHICLETUNING_H

#include "physics/vehiclestats.h"

// How one racer's car drives: engine, gears, steering, grip, drifting, how hard it can push. One for each of the six racers; two
// racers with the same car share one. The quoted texts are the group and the name of the value in the car's cfg file. A member
// named by its offset is not in that file, and no reader of it is known.
struct CVehicleTuning                   // 0x1D0 bytes
{
    CVehicleStats m_stats;              // +0x000 (cfg path, id, 9 suspension values)
    CgsID m_id;                         // +0x0B0
    CVehicleSprings m_springs;          // +0x0B8 (registered from the cfg)
    float m_x0dc;                         // +0x0DC
    float m_gearReverse;                 // +0x0E0 "Physics/Transmission/Gear Ratios" "Reverse"
    float m_gearNeutral;                 // +0x0E4 "Physics/Transmission/Gear Ratios" "Neutral"
    float m_gear1;                       // +0x0E8 "Physics/Transmission/Gear Ratios" "1st Gear"
    float m_gear2;                       // +0x0EC "Physics/Transmission/Gear Ratios" "2nd Gear"
    float m_gear3;                       // +0x0F0 "Physics/Transmission/Gear Ratios" "3rd Gear"
    float m_gear4;                       // +0x0F4 "Physics/Transmission/Gear Ratios" "4th Gear"
    float m_gear5;                       // +0x0F8 "Physics/Transmission/Gear Ratios" "5th Gear"
    float m_gear6;                       // +0x0FC "Physics/Transmission/Gear Ratios" "6th Gear"
    float m_gearFinal;                   // +0x100 "Physics/Transmission/Gear Ratios" "Final Gear"
    float m_engineIdleRPM;               // +0x104 "Physics/Transmission/Engine" "Idle RPM"
    float m_engineChangeUpRPM;           // +0x108 "Physics/Transmission/Engine" "Change Up RPM"
    float m_engineChangeDownRPM;         // +0x10C "Physics/Transmission/Engine" "Change Down RPM"
    float m_x110;                         // +0x110
    float m_x114;                         // +0x114
    float m_engineMaxRPM;                // +0x118 "Physics/Transmission/Engine" "Max RPM"
    float m_engineTorque;                // +0x11C "Physics/Transmission/Engine" "Torque"
    float m_enginePeakTorqueRevs;        // +0x120 "Physics/Transmission/Engine" "Peak Torque Revs"
    float m_engineFallOffTorqueRevs;     // +0x124 "Physics/Transmission/Engine" "Fall Off Torque Revs"
    float m_boostKickTorque;             // +0x128 "Physics/Transmission/Boost Kick" "Boost Kick Torque"
    float m_boostKickTime;               // +0x12C "Physics/Transmission/Boost Kick" "Boost Kick Time"
    float m_dragCoef;                    // +0x130 "Physics/Race Car/Misc" "Drag Coef"
    float m_downforceCoef;               // +0x134 "Physics/Race Car/Misc" "Downforce Coef"
    float m_rollBrakeForceHeight;        // +0x138 "Physics/Race Car/Body Roll" "Brake Force Height"
    float m_rollAccelForceHeight;        // +0x13C "Physics/Race Car/Body Roll" "Accel Force Height"
    float m_rollSteerForceHeight;        // +0x140 "Physics/Race Car/Body Roll" "Steer Force Height"
    float m_rollDriftForceHeight;        // +0x144 "Physics/Race Car/Body Roll" "Drift Force Height"
    float m_steerMinAngle;               // +0x148 "Physics/Steering" "Min Angle (degrees)"
    float m_steerMaxAngle;               // +0x14C "Physics/Steering" "Max Angle (degrees)"
    float m_steerMinVelocity;            // +0x150 "Physics/Steering" "Min Velocity"
    float m_steerMaxVelocity;            // +0x154 "Physics/Steering" "Max Velocity"
    float m_steerResponse;               // +0x158 "Physics/Steering" "Response"
    float m_brakingFactor;               // +0x15C "Physics/Race Car/Misc" "Braking Factor"
    float m_driftSlideMax;               // +0x160 "Physics/Drift" "Slide Max"
    float m_driftSlideMin;               // +0x164 "Physics/Drift" "Slide Min"
    float m_driftTurnMomentumSlow;       // +0x168 "Physics/Drift" "Turn Momentum Slow"
    float m_driftTurnMomentumFast;       // +0x16C "Physics/Drift" "Turn Momentum Fast"
    float m_driftAutoDriftDelay;         // +0x170 "Physics/Drift" "Auto Drift Delay"
    float m_driftTurnRate;               // +0x174 "Physics/Drift" "Turn Rate"
    float m_wallCollisionPenalty;        // +0x178 "Physics/Race Car/Misc" "Wall Collsion Penalty"
    float m_lsdmSpeedLimit;              // +0x17C "Physics/Race Car/LSDM" "Speed Limit", mph
    float m_lsdmSteeringAngle;           // +0x180 "Physics/Race Car/LSDM" "Steering Angle"
    float m_lsdmTorque1;                 // +0x184 "Physics/Race Car/LSDM" "Torque 1"
    float m_lsdmTorque2;                 // +0x188 "Physics/Race Car/LSDM" "Torque 2"
    float m_accelMultiplier;             // +0x18C "Physics/Race Car/Misc" "Accel Multiplier"
    float m_steerDragCoef;               // +0x190 "Physics/Steering" "Drag Coef"
    float m_driftMinDriftSpeed;          // +0x194 "Physics/Drift" "Min Drift Speed", mph
    float m_driftMaxSpeedPressure;       // +0x198 "Physics/Drift" "Max Speed Pressure"
    float m_engineBrakingFactor;         // +0x19C "Physics/Race Car/Misc" "Engine Braking Factor"
    float m_driftMaxDriftAngle;          // +0x1A0 "Physics/Drift" "Max Drift Angle"
    float m_maxSpeedInBoost;             // +0x1A4 "Physics/Race Car/Misc" "Max Speed In Boost", mph
    float m_x1a8;                         // +0x1A8
    float m_x1ac;                         // +0x1AC
    float m_inAirCorkscrewDamping;       // +0x1B0 "Physics/Race Car/Misc" "In Air Corkscrew Damping"
    float m_minDriftAngleInAir;          // +0x1B4 "Physics/Race Car/Misc" "Min Drift Angle In Air"
    float m_x1b8;                         // +0x1B8
    float m_hitSteerAwayTime;            // +0x1BC "Physics/Aggressive Driving Reaction" "Steer Away Time (s)"
    float m_hitTotalOutOfControlTime;    // +0x1C0 "Physics/Aggressive Driving Reaction" "Total Out-Of-Control Time (s)"
    float m_hitSteeringMaxAngle;         // +0x1C4 "Physics/Aggressive Driving Reaction" "Steering Max Angle (degrees)"
    float m_hitSteeringMaxVelocity;      // +0x1C8 "Physics/Aggressive Driving Reaction" "Steering Max Velocity"
    float m_hitSteeringDragCoef;         // +0x1CC "Physics/Aggressive Driving Reaction" "Steering Drag Coef"

    void SetDefaults();                 // 0x132950 (physics/vehicletuning; this=EAX, touches XMM only)
    void Unregister();                  // 0x133EC0 (vehiclephysics; this=EAX)
};
typedef char CheckSize_CVehicleTuning[sizeof(CVehicleTuning) == 0x1D0 ? 1 : -1];

// The bank of the racers' tunings, one object of 0xB10 bytes: AcquireTuning 0x11A810 finds the record of the car's model, or takes
// the first free one for it; Release 0x11A8B0 gives it back. The vehicle bank's reset 0x110280 and DestructWorld 0x1AABD0
// clear the slots.
struct CTuningBank
{
    CVehicleTuning  m_records[6];           // +0x000
    CVehicleTuning *m_slots[6];             // +0xAE0 the records in use
    CVehicleTuning *m_unusedSlots[6];               // +0xAF8 only cleared (the type is a guess)
    void Release(CVehicleTuning *tuning);   // 0x11A8B0 (this=EDI, tuning=ECX)
};
typedef char CheckSize_CTuningBank[sizeof(CTuningBank) == 0xB10 ? 1 : -1];      // g_vehicleStats 0x479560 follows

extern CTuningBank g_tuningBank;            // 0x00478A50

#endif
