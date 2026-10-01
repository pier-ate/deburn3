// Phase 1.4 harness case 1: small methods of the global object at 0x4A71A0.
// Field names are placeholders; only offsets matter here.
//
// TARGET 0x000172d0 ?Check2d0@CRaceObj@@QAEHXZ
// TARGET 0x000172f0 ?Set2f0@CRaceObj@@QAEXPAUCThing@@@Z
// TARGET 0x00017370 ?Is370@CRaceObj@@QAE_NXZ
// TARGET 0x00017390 ?Is390@CRaceObj@@QAE_NXZ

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

extern bool    g_paused;                // 0x4A4B90 (first byte of another global)
extern CLink   g_special;               // 0x4D4798
extern CRaceObj g_race;                 // 0x4A71A0
extern CThing  g_thing;                 // 0x4D4008

bool    g_paused;
CLink   g_special;
CRaceObj g_race;
CThing  g_thing;

int CRaceObj::Check2d0()
{
    if (flag && g_paused)
        return 0;
    return 1;
}

void CRaceObj::Set2f0(CThing *t)
{
    if (mode == 5) {
        thing = t;
        state = 6;
    }
}

bool CRaceObj::Is370()
{
    if (current && current->owner == &sub)
        return true;
    return false;
}

bool CRaceObj::Is390()
{
    if (current && current == &g_special)
        return true;
    return false;
}

extern "C" __declspec(dllexport) int HarnessEntry()
{
    int r = g_race.Check2d0();
    g_race.Set2f0(&g_thing);
    if (g_race.Is370())
        r++;
    if (g_race.Is390())
        r++;
    return r;
}
