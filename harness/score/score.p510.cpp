// Stand-ins for UnregisterScoreTuning (0x192320, src/score/score.cpp): the ValueDB lookup it inlines
// (CValueRegistry::Find 0x1AEF80, this in EDI arriving directly, var on the stack, ret 4) and the tuning variables
// it takes the addresses of (all .data, never read or written here).
#include "core/conv.h"
#include "core/valuedb.h"

CValueDB *g_valueDB;                    // 0x004A1E94

CValueEntry *CValueRegistry::Find(void *var)
{
    CONV_STACK(var);
    int seen = 0;
    for (int i = 0; seen < m_count && i < m_capacity; i++) {
        CValueEntry *e = &m_entries[i];
        if (e->type) {
            if (e->var == var)
                return &m_entries[i];
            seen++;
        }
    }
    return 0;
}

float g_boostEarnBase, g_boostMsgRange, g_lapAwardBoostA, g_lapAwardBoostB, g_nearTrafficMargin;
float g_score3F73C4, g_score3F73C8, g_score3F73CC, g_score3F73D4, g_score3F73D8, g_score3F73DC;
float g_score3F73E0, g_score3F73E4, g_score3F73E8, g_score3F73F0, g_score3F73F4, g_score3F7408;
float g_score3F7418, g_score3F741C, g_score3F75B8, g_score3F75C8, g_score3F75D0, g_slamBoostSeconds;
int g_3F7530[8], g_score3F74CC[3], g_score3F74E4[4], g_slamPoints[4], g_slamPointsWeak[4];
int g_lapAwardPointsA, g_lapAwardPointsB, g_lapLeadPoints, g_score3F7434, g_score3F7440, g_score3F7480;
int g_score4A1E2C;
