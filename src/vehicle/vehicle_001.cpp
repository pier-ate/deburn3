// Vehicle TU 368 (config/tu_split.csv, 0x104770-0x1064B0). The first two functions are not vehicle
// code (see the split-correction notes in the n1_veh report): a net voice setter and a text-block
// helper.
#include <string.h>
#include "net/netvoice.h"
#include "vehicle/vehiclesim.h"
#include "vehicle/playercar.h"
#include "vehicle/vtcar.h"
#include "debug/entitymgr.h"

// What 0x104CA0 reads of the car beyond CCarFields: a timestamp at +0x1570 (-1 = unset).
struct CCarTimer
{
    char  pad00[0x1570];
    float m_1570;
};

// FUNCTION: 0x00104770
void CNetComms::SetVoicePort(int port)
{
    if (m_voip != 0)
        VoipControl(m_voip, VOIP_CTRL_PORT, port);
}

// FUNCTION: 0x00104790
void CNetComms::ForEachTalker(TalkerCb cb, void *user)
{
    if (m_voip == 0)
        return;
    for (int i = 0; i < m_numVoicePeers; i++) {
        if (m_voicePeers[i].playerId >= 0) {
            unsigned char r = (unsigned char)VoipRemote(m_voip, m_voicePeers[i].connId);
            char talking = (r >> 1) & 1;
            if (!cb(m_voicePeers[i].playerId, talking, user))
                return;
        }
    }
}

// FUNCTION: 0x00104840 (NONMATCHING instruction order only: original stores the flag byte after `lea esi` and m_212 after the xorps; tried: 9 orderings of flag/m_212/memset/zero stores, int loop, named zero CVec4)
void __fastcall Func_104840(int, CPlayerCar *car)
{
    CVtCar *v = (CVtCar *)car;
    car->m_flags1353 |= 4;
    CVec4 z(_mm_setzero_ps());
    car->m_212 = 0;
    memset(&v->m_160, 0, 0x60);
    v->m_160 = z;
    v->m_170 = z;
    v->m_190 = 0;
    v->m_194 = 0.0f;
    v->m_198 = 0;
}

// FUNCTION: 0x00104ca0
void CPlayerCar::Func_104CA0(float v)
{
    CCarTimer *t = (CCarTimer *)this;
    if (t->m_1570 != -1.0f && t->m_1570 <= g_worldTime)
        t->m_1570 = -1.0f;
    if (m_gear == -1) {
        m_1404 = 0.0f;
        m_1400 = v;
        m_1414 = 0.0f;
    } else if (m_gear != 0) {
        m_1404 = v;
        m_1400 = 0.0f;
        m_1414 = 0.0f;
    }
}

// Skips the "%}" header marker of a text block and cuts the block at the next "%{".
// FUNCTION: 0x00104800
char *SkipBlockHeader(char *text)
{
    char *start = strstr(text, "%}") + 2;
    if (*start == '\n')
        start++;
    char *end = strstr(start, "%{");
    if (end)
        *end = '\0';
    return start;
}

// FUNCTION: 0x00104c70
void CVehicle::ReleaseTuning()
{
    g_tuningBank.Release(m_tuning);
    m_tuning = 0;
}
