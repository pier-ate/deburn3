// Front-end screens (config/tu_split.csv tu 244, 0x8D740-0x8DC60: headers H1 H2 H3 H5 H4 H6).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "cg1/xnetlink.h"

// FUNCTION: 0x0008d760
// Reads and clears the link's pending flag at +0xC6; true when both +0xC5 and the pending flag
// were set. this=EAX, one caller (0x8DB83, g_xnetLink).
int XNetLinkTakePending(CXNetLink *link)
{
    bool pending = link->m_liveC6;
    link->m_liveC6 = false;
    if (link->m_liveC5 && pending)
        return 1;
    return 0;
}
