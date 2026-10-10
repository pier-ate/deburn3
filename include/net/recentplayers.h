// View of the "recently met players" list at session +0x9970 (defined in src/net/net_017.cpp, whose
// own copy of this struct is identical). Added by p425_net for the lobby callback 0xFD490.
#ifndef NET_RECENTPLAYERS_H
#define NET_RECENTPLAYERS_H

struct CRecentPlayers
{
    char          names[10][16];        // +0x00
    unsigned char count;                // +0xA0

    void Add(const char *name);         // 0x0FEF30 (this=ESI, name=EDI)
};

#endif
