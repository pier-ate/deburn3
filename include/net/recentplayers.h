// The list of recently met players at session +0x9970 (src/net/recentplayers.cpp, which has a copy of this struct), as the lobby
// callback 0xFD490 uses it.
#ifndef NET_RECENTPLAYERS_H
#define NET_RECENTPLAYERS_H

struct CRecentPlayers
{
    char          names[10][16];        // +0x00
    unsigned char count;                // +0xA0

    void Add(const char *name);         // 0x0FEF30 (this=ESI, name=EDI)
};

#endif
