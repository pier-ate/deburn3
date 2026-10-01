// CRaceObj: the global game/race object at 0x004A71A0 (size > 0x2E220).
// Constructed by 0x00015790 from the first .CRT$XCU initializer; owns the 16 game-mode
// objects (see docs/research/classes.md). Field names are placeholders until understood.
#ifndef GAME_RACEOBJ_H
#define GAME_RACEOBJ_H

struct CThing { int a; };
struct CSub { int x; };
struct CLink { char pad[0x1bc]; CSub *owner; };

struct CRaceObj
{
    char     pad0[0x2e070];
    CSub     sub;                       // 0x2e070
    char     pad1[0x2e1d0 - 0x2e070 - sizeof(CSub)];
    CLink   *current;                   // 0x2e1d0
    CThing  *thing;                     // 0x2e1d4
    char     pad2[0x2e214 - 0x2e1d8];
    int      state;                     // 0x2e214
    int      mode;                      // 0x2e218
    bool     flag;                      // 0x2e21c

    int  Check2d0();
    void Set2f0(CThing *t);
    bool Is370();
    bool Is390();
};

extern bool     g_paused;               // 0x004A4B90 (first byte of another global)
extern CLink    g_special;              // 0x004D4798
extern CRaceObj g_race;                 // 0x004A71A0
extern CThing   g_thing;                // 0x004D4008

#endif
