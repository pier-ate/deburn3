// Stand-ins for UnregisterScoreTuning (0x192320, src/score/score.cpp): the ValueDB lookup it inlines
// (CValueRegistry::Find 0x1AEF80, this in EDI arriving directly, var on the stack, ret 4) and the tuning variables
// it takes the addresses of (all .data, never read or written here).
#include "core/conv.h"
#include "core/valuedb.h"

// g_valueDB 0x004A1E94: score.vdbptr.nogl.cpp (native: the compiled code only loads it)

// CValueRegistry::Find is the real body now (score.valuedb.cpp includes src/cg1/valuedb/valuedb.cpp).

extern float g_nearTrafficMargin;  extern float g_burnoutLapBoost;  extern float g_perfectLapBoost;  extern float g_nearMissChainTime;  extern float g_takedownBoost;
extern float g_crashEscapeClearTime;  extern float g_crashEscapeInterval;  extern float g_crashEscapeRadius;  extern float g_nearMissBoost;  extern float g_nearMissChainMinSpeed;  extern float g_nearMissMinSpeed;
extern float g_maxCrashWaitTimeNoSlam;  extern float g_rubbingBoost;  extern float g_rubbingMinTime;  extern float g_crashBoostLossRatio;  extern float g_crashEscapeBoost;  extern float g_crashEscapeMinSpeed;
extern float g_slamBoost;  extern float g_distanceMedals;  extern float g_grindMinTime;  extern float g_psycheOutMinDistance;  extern float g_propHitChainTime;  extern float g_doubleRevengeWindow;
extern int g_superSlamPoints[];  extern int g_slamPoints[];  extern int g_nearMissAwards[];  extern int g_rubbingAwards[];  extern int g_roadRageTakedownPoints[];
extern int g_nearMissPoints;  extern int g_crashEscapePoints;  extern int g_rubbingPoints;  extern int g_lapLeadPoints;  extern int g_burnoutLapPoints;  extern int g_perfectLapPoints;
extern int g_noMercyPoints;
