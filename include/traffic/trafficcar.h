// Traffic vehicle driving state (placeholder names; traffic_004/005, 0x1A8C90-0x1A98C0).
#ifndef TRAFFIC_TRAFFICCAR_H
#define TRAFFIC_TRAFFICCAR_H

// The lane/route record a traffic driver follows (+0x114 of the driver).
struct CTrafficRoute
{
    char          m_pad00[0x30];
    float         m_30;                 // +0x30
    char          m_pad34[0x45 - 0x34];
    unsigned char m_45;                 // +0x45
    unsigned char m_state;              // +0x46
    char          m_pad47;
    unsigned char m_48;                 // +0x48 countdown
    unsigned char m_49;                 // +0x49
    char          m_pad4A;
    unsigned char m_flags;              // +0x4B (bit 2: pending link)
    unsigned char m_4c;                 // +0x4C

    // 0x1A0750 (not decompiled): this in EAX, five stack arguments, ret 0x14.
    bool FindLink(void **link, float *dist, float *pos, unsigned char lane, bool keep);
};

enum { ROUTEFLAG_PENDING = 4 };

struct CTrafficDriver
{
    char           m_pad000[0x114];
    CTrafficRoute *m_route;             // +0x114
    void          *m_link;              // +0x118
    float          m_linkDist;          // +0x11C
    char           m_pad120[0x160 - 0x120];
    float          m_pos;               // +0x160

    void TryLink();                     // 0x1A8E80 (traffic_004; this=EAX)
};

#endif
