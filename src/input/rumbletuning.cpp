// Rumble (force feedback) tuning: the 47 ValueDB variables of Input/rumble.cfg
// (config/tu_split.csv tu 21, 0x1F7C0-0x20760). Register is called once at start-up (0x16547),
// Unregister at shutdown (0x1564BC). Variable names follow their ValueDB names.
#include "cg1/valuedb.h"

const char *g_rumbleGroups[11] = {                  // 0x003C83E4
    "Rumble/Car/Boost", "Rumble/Car/BoostStart", "Rumble/Car/Chain", "Rumble/Car/Kerb",
    "Rumble/Car/Surface", "Rumble/Car/Air", "Rumble/Collision/Crash",
    "Rumble/Collision/CarVCar", "Rumble/Collision/CarVTraffic", "Rumble/Collision/CarVWorld",
    "Rumble/Menu",
};
const char *g_rumbleCfg = "../Export/ValueDB/Input/rumble.cfg";    // 0x003C8410

int   g_rumbleBoostBoostJoltType0Samll1Large = 1;  // 0x003C8414
float g_rumbleBoostBoostJoltAmount00To10 = 0.8f;   // 0x003C8418
float g_rumbleBoostBoostJoltTimeS = 0.6f;          // 0x003C841C
float g_rumbleBoostBoostFadeTimeS = 0.2f;          // 0x003C8420
float g_rumbleBoostStartBoostStartAcceleratorRumble00To10 = 0.3f; // 0x003C8424
float g_rumbleBoostStartBoostStartBrakesReleasedRumble00To10 = 0.38f; // 0x003C8428
int   g_rumbleChainChainBoostJoltType0Samll1Large = 1; // 0x003C842C
float g_rumbleChainChainJoltAmount00To10 = 0.6f;   // 0x003C8430
float g_rumbleChainChainJoltTimeS = 0.35f;         // 0x003C8434
float g_rumbleChainChainFadeTimeS = 0.1f;          // 0x003C8438
float g_rumbleKerbKerbJoltAmount00To10 = 1.0f;     // 0x003C843C
float g_rumbleKerbKerbJoltTimeS = 0.15f;           // 0x003C8440
float g_rumbleSurfaceWheelSkidRumble00To10 = 0.7f; // 0x003C8444
float g_rumbleSurfaceWheelDriftRumble00To10 = 0.6f; // 0x003C8448
float g_rumbleSurfaceRacingLineDirtRumble00To10 = 0.4f; // 0x003C844C
float g_rumbleSurfaceOffLineDirtRumble00To10 = 0.55f; // 0x003C8450
float g_rumbleAirBigAirBaseJoltAmount00To10 = 1.0f; // 0x003C8454
float g_rumbleAirBigAirJoltTimeS = 0.05f;          // 0x003C8458
int   g_rumbleCrashCrashJoltType0Samll1Large = 1;  // 0x003C845C
float g_rumbleCrashCrashJoltAmount00To10 = 0.8f;   // 0x003C8460
float g_rumbleCrashCrashJoltTimeS = 0.6f;          // 0x003C8464
float g_rumbleCrashCrashFadeTimeS = 0.2f;          // 0x003C8468
float g_rumbleCarVCarCarVCarJoltAmount00To10 = 1.0f; // 0x003C846C
float g_rumbleCarVCarCarVCarJoltTimeS = 0.1f;      // 0x003C8470
float g_rumbleCarVTrafficCarVTrafficJoltAmount00To10 = 1.0f; // 0x003C8474
float g_rumbleCarVTrafficCarVTrafficJoltTimeS = 0.05f; // 0x003C8478
float g_rumbleCarVTrafficCrashingCarVCarJoltAmount00To10 = 1.0f; // 0x003C847C
float g_rumbleCarVTrafficCrashingCarVCarJoltTimeS = 0.1f; // 0x003C8480
float g_rumbleCarVWorldCarVWorldJoltAmount00To10 = 1.0f; // 0x003C8484
float g_rumbleCarVWorldCarVWorldJoltTimeS = 0.05f; // 0x003C8488
int   g_rumbleCarVWorldCrashingCarVWorldJoltType0Samll1Large = 1; // 0x003C848C
float g_rumbleCarVWorldCrashingCarVWorldJoltAmount00To10 = 0.8f; // 0x003C8490
float g_rumbleCarVWorldCrashingCarVWorldJoltTimeS = 0.1f; // 0x003C8494
float g_rumbleMenuMenuTestJoltTimeS = 0.3f;        // 0x003C8498
int   g_rumbleKerbKerbJoltType0Samll1Large;        // 0x004A1CA0
float g_rumbleKerbKerbFadeTimeS;                   // 0x004A1CA4
int   g_rumbleAirBigAirJoltType0Samll1Large;       // 0x004A1CA8
float g_rumbleAirBigAirFadeTimeS;                  // 0x004A1CAC
int   g_rumbleCarVCarCarVCarJoltType0Samll1Large;  // 0x004A1CB0
float g_rumbleCarVCarCarVCarFadeTimeS;             // 0x004A1CB4
int   g_rumbleCarVTrafficCarVTrafficJoltType0Samll1Large; // 0x004A1CB8
float g_rumbleCarVTrafficCarVTrafficFadeTimeS;     // 0x004A1CBC
int   g_rumbleCarVTrafficCrashingCarVCarJoltType0Samll1Large; // 0x004A1CC0
float g_rumbleCarVTrafficCrashingCarVCarFadeTimeS; // 0x004A1CC4
int   g_rumbleCarVWorldCarVWorldJoltType0Samll1Large; // 0x004A1CC8
float g_rumbleCarVWorldCarVWorldFadeTimeS;         // 0x004A1CCC
float g_rumbleCarVWorldCrashingCarVWorldFadeTimeS; // 0x004A1CD0

// An int variable: registered by hand (0x1AEDB0 plus the entry set-up), inlined at each use.
static inline void RegisterInt(int *var, const char *name, const char *group, const char *cfg)
{
    CValueRegistry *r = &g_valueDB->m_registry;
    CValueEntry *e = r->Register(name, group, cfg, 0);
    e->type = VALUE_INT;
    e->var = var;
    e->count = 0;
    *(int *)&e->min = 0;                // written as integers (the fields are a union in the game?)
    *(int *)&e->max = 0;
    r->Apply(e);
    if (r->IsFileEnabled(cfg) == true) {
        r->Notify(e);
    } else {
        e->type = VALUE_FREE;
        r->m_count--;
    }
}

static inline void UnregisterValue(void *var)
{
    CValueRegistry *r = &g_valueDB->m_registry;
    CValueEntry *e = r->Find(var);
    if (e)
        r->Remove(e);
}

// FUNCTION: 0x0001f7c0  (NONMATCHING: before each RegisterFloat call the original sets flags (xor eax,eax) before name (mov edx); this build the other way round. Everything else matches: 37 such pairs)
void RegisterRumbleTuning()
{
    RegisterInt(&g_rumbleBoostBoostJoltType0Samll1Large, "Boost jolt type (0=samll,1=large)", g_rumbleGroups[0], g_rumbleCfg);
    g_valueDB->m_registry.RegisterFloat(0, g_rumbleGroups[0], "Boost Jolt Amount (0.0 to 1.0)", &g_rumbleBoostBoostJoltAmount00To10, g_rumbleCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_rumbleGroups[0], "Boost Jolt time (s)", &g_rumbleBoostBoostJoltTimeS, g_rumbleCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_rumbleGroups[0], "Boost Fade time (s)", &g_rumbleBoostBoostFadeTimeS, g_rumbleCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_rumbleGroups[1], "Boost start Accelerator Rumble (0.0 to 1.0)", &g_rumbleBoostStartBoostStartAcceleratorRumble00To10, g_rumbleCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_rumbleGroups[1], "Boost start Brakes Released Rumble (0.0 to 1.0)", &g_rumbleBoostStartBoostStartBrakesReleasedRumble00To10, g_rumbleCfg, 0.0f, 0.0f, 0);
    RegisterInt(&g_rumbleChainChainBoostJoltType0Samll1Large, "Chain Boost jolt type (0=samll,1=large)", g_rumbleGroups[2], g_rumbleCfg);
    g_valueDB->m_registry.RegisterFloat(0, g_rumbleGroups[2], "Chain Jolt Amount (0.0 to 1.0)", &g_rumbleChainChainJoltAmount00To10, g_rumbleCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_rumbleGroups[2], "Chain Jolt time (s)", &g_rumbleChainChainJoltTimeS, g_rumbleCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_rumbleGroups[2], "Chain Fade time (s)", &g_rumbleChainChainFadeTimeS, g_rumbleCfg, 0.0f, 0.0f, 0);
    RegisterInt(&g_rumbleKerbKerbJoltType0Samll1Large, "Kerb jolt type (0=samll,1=large)", g_rumbleGroups[3], g_rumbleCfg);
    g_valueDB->m_registry.RegisterFloat(0, g_rumbleGroups[3], "Kerb Jolt Amount (0.0 to 1.0)", &g_rumbleKerbKerbJoltAmount00To10, g_rumbleCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_rumbleGroups[3], "Kerb Jolt time (s)", &g_rumbleKerbKerbJoltTimeS, g_rumbleCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_rumbleGroups[3], "Kerb Fade time (s)", &g_rumbleKerbKerbFadeTimeS, g_rumbleCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_rumbleGroups[4], "Wheel Skid rumble (0.0 to 1.0)", &g_rumbleSurfaceWheelSkidRumble00To10, g_rumbleCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_rumbleGroups[4], "Wheel Drift rumble (0.0 to 1.0)", &g_rumbleSurfaceWheelDriftRumble00To10, g_rumbleCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_rumbleGroups[4], "Racing Line Dirt rumble (0.0 to 1.0)", &g_rumbleSurfaceRacingLineDirtRumble00To10, g_rumbleCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_rumbleGroups[4], "Off-line Dirt rumble (0.0 to 1.0)", &g_rumbleSurfaceOffLineDirtRumble00To10, g_rumbleCfg, 0.0f, 0.0f, 0);
    RegisterInt(&g_rumbleAirBigAirJoltType0Samll1Large, "Big Air jolt type (0=samll,1=large)", g_rumbleGroups[5], g_rumbleCfg);
    g_valueDB->m_registry.RegisterFloat(0, g_rumbleGroups[5], "Big Air Base Jolt Amount (0.0 to 1.0)", &g_rumbleAirBigAirBaseJoltAmount00To10, g_rumbleCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_rumbleGroups[5], "Big Air Jolt time (s)", &g_rumbleAirBigAirJoltTimeS, g_rumbleCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_rumbleGroups[5], "Big Air Fade time (s)", &g_rumbleAirBigAirFadeTimeS, g_rumbleCfg, 0.0f, 0.0f, 0);
    RegisterInt(&g_rumbleCrashCrashJoltType0Samll1Large, "Crash jolt type (0=samll,1=large)", g_rumbleGroups[6], g_rumbleCfg);
    g_valueDB->m_registry.RegisterFloat(0, g_rumbleGroups[6], "Crash Jolt Amount (0.0 to 1.0)", &g_rumbleCrashCrashJoltAmount00To10, g_rumbleCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_rumbleGroups[6], "Crash Jolt time (s)", &g_rumbleCrashCrashJoltTimeS, g_rumbleCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_rumbleGroups[6], "Crash Fade time (s)", &g_rumbleCrashCrashFadeTimeS, g_rumbleCfg, 0.0f, 0.0f, 0);
    RegisterInt(&g_rumbleCarVCarCarVCarJoltType0Samll1Large, "Car v. Car jolt type (0=samll,1=large)", g_rumbleGroups[7], g_rumbleCfg);
    g_valueDB->m_registry.RegisterFloat(0, g_rumbleGroups[7], "Car v. Car Jolt Amount (0.0 to 1.0)", &g_rumbleCarVCarCarVCarJoltAmount00To10, g_rumbleCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_rumbleGroups[7], "Car v. Car Jolt time (s)", &g_rumbleCarVCarCarVCarJoltTimeS, g_rumbleCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_rumbleGroups[7], "Car v. Car Fade time (s)", &g_rumbleCarVCarCarVCarFadeTimeS, g_rumbleCfg, 0.0f, 0.0f, 0);
    RegisterInt(&g_rumbleCarVTrafficCarVTrafficJoltType0Samll1Large, "Car v. Traffic jolt type (0=samll,1=large)", g_rumbleGroups[8], g_rumbleCfg);
    g_valueDB->m_registry.RegisterFloat(0, g_rumbleGroups[8], "Car v. Traffic Jolt Amount (0.0 to 1.0)", &g_rumbleCarVTrafficCarVTrafficJoltAmount00To10, g_rumbleCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_rumbleGroups[8], "Car v. Traffic Jolt time (s)", &g_rumbleCarVTrafficCarVTrafficJoltTimeS, g_rumbleCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_rumbleGroups[8], "Car v. Traffic Fade time (s)", &g_rumbleCarVTrafficCarVTrafficFadeTimeS, g_rumbleCfg, 0.0f, 0.0f, 0);
    RegisterInt(&g_rumbleCarVTrafficCrashingCarVCarJoltType0Samll1Large, "Crashing Car v. Car jolt type (0=samll,1=large)", g_rumbleGroups[8], g_rumbleCfg);
    g_valueDB->m_registry.RegisterFloat(0, g_rumbleGroups[8], "Crashing Car v. Car Jolt Amount (0.0 to 1.0)", &g_rumbleCarVTrafficCrashingCarVCarJoltAmount00To10, g_rumbleCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_rumbleGroups[8], "Crashing Car v. Car Jolt time (s)", &g_rumbleCarVTrafficCrashingCarVCarJoltTimeS, g_rumbleCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_rumbleGroups[8], "Crashing Car v. Car Fade time (s)", &g_rumbleCarVTrafficCrashingCarVCarFadeTimeS, g_rumbleCfg, 0.0f, 0.0f, 0);
    RegisterInt(&g_rumbleCarVWorldCarVWorldJoltType0Samll1Large, "Car v. World jolt type (0=samll,1=large)", g_rumbleGroups[9], g_rumbleCfg);
    g_valueDB->m_registry.RegisterFloat(0, g_rumbleGroups[9], "Car v. World Jolt Amount (0.0 to 1.0)", &g_rumbleCarVWorldCarVWorldJoltAmount00To10, g_rumbleCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_rumbleGroups[9], "Car v. World Jolt time (s)", &g_rumbleCarVWorldCarVWorldJoltTimeS, g_rumbleCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_rumbleGroups[9], "Car v. World Fade time (s)", &g_rumbleCarVWorldCarVWorldFadeTimeS, g_rumbleCfg, 0.0f, 0.0f, 0);
    RegisterInt(&g_rumbleCarVWorldCrashingCarVWorldJoltType0Samll1Large, "Crashing Car v. World jolt type (0=samll,1=large)", g_rumbleGroups[9], g_rumbleCfg);
    g_valueDB->m_registry.RegisterFloat(0, g_rumbleGroups[9], "Crashing Car v. World Jolt Amount (0.0 to 1.0)", &g_rumbleCarVWorldCrashingCarVWorldJoltAmount00To10, g_rumbleCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_rumbleGroups[9], "Crashing Car v. World Jolt time (s)", &g_rumbleCarVWorldCrashingCarVWorldJoltTimeS, g_rumbleCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_rumbleGroups[9], "Crashing Car v. World Fade time (s)", &g_rumbleCarVWorldCrashingCarVWorldFadeTimeS, g_rumbleCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_rumbleGroups[10], "Menu test Jolt time (s)", &g_rumbleMenuMenuTestJoltTimeS, g_rumbleCfg, 0.0f, 0.0f, 0);
}

// FUNCTION: 0x000201a0
void UnregisterRumbleTuning()
{
    UnregisterValue(&g_rumbleBoostBoostJoltType0Samll1Large);
    UnregisterValue(&g_rumbleBoostBoostJoltAmount00To10);
    UnregisterValue(&g_rumbleBoostBoostJoltTimeS);
    UnregisterValue(&g_rumbleBoostBoostFadeTimeS);
    UnregisterValue(&g_rumbleBoostStartBoostStartAcceleratorRumble00To10);
    UnregisterValue(&g_rumbleBoostStartBoostStartBrakesReleasedRumble00To10);
    UnregisterValue(&g_rumbleChainChainBoostJoltType0Samll1Large);
    UnregisterValue(&g_rumbleChainChainJoltAmount00To10);
    UnregisterValue(&g_rumbleChainChainJoltTimeS);
    UnregisterValue(&g_rumbleChainChainFadeTimeS);
    UnregisterValue(&g_rumbleKerbKerbJoltType0Samll1Large);
    UnregisterValue(&g_rumbleKerbKerbJoltAmount00To10);
    UnregisterValue(&g_rumbleKerbKerbJoltTimeS);
    UnregisterValue(&g_rumbleKerbKerbFadeTimeS);
    UnregisterValue(&g_rumbleSurfaceWheelSkidRumble00To10);
    UnregisterValue(&g_rumbleSurfaceWheelDriftRumble00To10);
    UnregisterValue(&g_rumbleSurfaceRacingLineDirtRumble00To10);
    UnregisterValue(&g_rumbleSurfaceOffLineDirtRumble00To10);
    UnregisterValue(&g_rumbleAirBigAirJoltType0Samll1Large);
    UnregisterValue(&g_rumbleAirBigAirBaseJoltAmount00To10);
    UnregisterValue(&g_rumbleAirBigAirJoltTimeS);
    UnregisterValue(&g_rumbleAirBigAirFadeTimeS);
    UnregisterValue(&g_rumbleCrashCrashJoltType0Samll1Large);
    UnregisterValue(&g_rumbleCrashCrashJoltAmount00To10);
    UnregisterValue(&g_rumbleCrashCrashJoltTimeS);
    UnregisterValue(&g_rumbleCrashCrashFadeTimeS);
    UnregisterValue(&g_rumbleCarVCarCarVCarJoltType0Samll1Large);
    UnregisterValue(&g_rumbleCarVCarCarVCarJoltAmount00To10);
    UnregisterValue(&g_rumbleCarVCarCarVCarJoltTimeS);
    UnregisterValue(&g_rumbleCarVCarCarVCarFadeTimeS);
    UnregisterValue(&g_rumbleCarVTrafficCarVTrafficJoltType0Samll1Large);
    UnregisterValue(&g_rumbleCarVTrafficCarVTrafficJoltAmount00To10);
    UnregisterValue(&g_rumbleCarVTrafficCarVTrafficJoltTimeS);
    UnregisterValue(&g_rumbleCarVTrafficCarVTrafficFadeTimeS);
    UnregisterValue(&g_rumbleCarVTrafficCrashingCarVCarJoltType0Samll1Large);
    UnregisterValue(&g_rumbleCarVTrafficCrashingCarVCarJoltAmount00To10);
    UnregisterValue(&g_rumbleCarVTrafficCrashingCarVCarJoltTimeS);
    UnregisterValue(&g_rumbleCarVTrafficCrashingCarVCarFadeTimeS);
    UnregisterValue(&g_rumbleCarVWorldCarVWorldJoltType0Samll1Large);
    UnregisterValue(&g_rumbleCarVWorldCarVWorldJoltAmount00To10);
    UnregisterValue(&g_rumbleCarVWorldCarVWorldJoltTimeS);
    UnregisterValue(&g_rumbleCarVWorldCarVWorldFadeTimeS);
    UnregisterValue(&g_rumbleCarVWorldCrashingCarVWorldJoltType0Samll1Large);
    UnregisterValue(&g_rumbleCarVWorldCrashingCarVWorldJoltAmount00To10);
    UnregisterValue(&g_rumbleCarVWorldCrashingCarVWorldJoltTimeS);
    UnregisterValue(&g_rumbleCarVWorldCrashingCarVWorldFadeTimeS);
    UnregisterValue(&g_rumbleMenuMenuTestJoltTimeS);
}
