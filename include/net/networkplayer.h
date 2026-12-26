// The player record seen through its virtual interface (vtable 0x003AC6E8, bodies in net/C_vt_003AC6E8.cpp; the session's constructor
// 0x0FC3D0 builds the eight records). CNetPlayer in net/netsession_min.h has the same layout but no virtuals, so it can be embedded in
// aggregates. (q28x: moved here from C_vt_003AC6E8.cpp for net/netsession.cpp.)
#ifndef NET_NETWORKPLAYER_H
#define NET_NETWORKPLAYER_H

class CB3NetworkPlayer
{
public:
    virtual bool Vfn00(const char *addr, int a28, int a4, int playerId, struct CNetRaceState *race);   // slot 0 (0x1006C0)
    virtual void Reset();                   // slot 1 (0x102470): releases the player
    virtual char *Vfn02();                  // slot 2 (0x102600): the name
    int  m_04;                              // +0x04
    int  m_id;                              // +0x08
    char pad0c[8];
    char m_addr[16];                        // +0x14 dotted address, "0.0.0.0" = none
    int  m_24;                              // +0x24
    int  m_28;                              // +0x28
};

#endif
