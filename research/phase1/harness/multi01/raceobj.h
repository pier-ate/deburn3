// Phase 1 multi-file harness test: shared header (types from case01)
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

extern bool     g_paused;               // 0x4A4B90
extern CLink    g_special;              // 0x4D4798
extern CRaceObj g_race;                 // 0x4A71A0
extern CThing   g_thing;                // 0x4D4008
