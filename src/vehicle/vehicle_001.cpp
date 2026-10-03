// Vehicle TU 368 (config/tu_split.csv, 0x104770-0x1064B0). The first two functions are not vehicle
// code (see the split-correction notes in the n1_veh report): a net voice setter and a text-block
// helper.
#include <string.h>
#include "net/netvoice.h"
#include "vehicle/vehiclesim.h"

// FUNCTION: 0x00104770
void CNetComms::SetVoicePort(int port)
{
    if (m_voip != 0)
        VoipControl(m_voip, VOIP_CTRL_PORT, port);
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
