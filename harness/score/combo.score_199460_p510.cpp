// Stand-ins for UnregisterScoreTuning (0x192320, src/score/score.cpp): the ValueDB lookup it inlines
// (CValueRegistry::Find 0x1AEF80, this in EDI arriving directly, var on the stack, ret 4) and the tuning variables
// it takes the addresses of (all .data, never read or written here).
#include "core/conv.h"
#include "core/valuedb.h"

// g_valueDB 0x004A1E94: score.vdbptr.nogl.cpp (native: the compiled code only loads it)

// CValueRegistry::Find is the real body now (score.valuedb.cpp includes src/cg1/valuedb/valuedb.cpp).

extern float g_nearTrafficMargin;  extern float g_lapAwardBoostB;  extern float g_lapAwardBoostA;  extern float g_boostMsgRange;  extern float g_boostEarnBase;
extern float g_score3F73DC;  extern float g_score3F73D8;  extern float g_score3F73D4;  extern float g_score3F73CC;  extern float g_score3F73C8;  extern float g_score3F73C4;
extern float g_score3F7408;  extern float g_score3F73F4;  extern float g_score3F73F0;  extern float g_score3F73E8;  extern float g_score3F73E4;  extern float g_score3F73E0;
extern float g_slamBoostSeconds;  extern float g_score3F75D0;  extern float g_score3F75C8;  extern float g_score3F75B8;  extern float g_score3F741C;  extern float g_score3F7418;
extern int g_slamPointsWeak[];  extern int g_slamPoints[];  extern int g_score3F74E4[];  extern int g_score3F74CC[];  extern int g_3F7530[];
extern int g_score3F7480;  extern int g_score3F7440;  extern int g_score3F7434;  extern int g_lapLeadPoints;  extern int g_lapAwardPointsB;  extern int g_lapAwardPointsA;
extern int g_score4A1E2C;
