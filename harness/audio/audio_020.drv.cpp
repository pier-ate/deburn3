// Harness driver for src/audio/audio_020.cpp.
extern const float g_k3A7F34 = 10.0f;       // 0x003A7F34 (rdataconst.h)
extern const float g_k3A7ED8 = 0.01f;       // 0x003A7ED8 (rdataconst.h)
#include "audio/musicplayerdata.h"
#include "audio/soundmgr.h"
#include "game/racers.h"
#include "game/raceobj.h"
#include "frontend/widgetmgr.h"
#include "vehicle/netsnapshot.h"

CMusicPlayer g_musicPlayer;
bool g_musicFlag_40FBAE;char g_path[64];
CMusicEntry g_musicEntries[44];
SGameOptions g_options;
extern "C" char g_soundMgrStorage[0x6B68];
char g_soundMgrStorage[0x6B68];
#pragma comment(linker, "/alternatename:?g_soundMgr@@3VCSoundMgr@@A=_g_soundMgrStorage")
extern "C" char g_widgetMgrStorage[sizeof(CWidgetMgr)];
char g_widgetMgrStorage[sizeof(CWidgetMgr)];
#pragma comment(linker, "/alternatename:?g_widgetMgr@@3VCWidgetMgr@@A=_g_widgetMgrStorage")
CRaceState g_raceState;
CB3Game g_game;
// Func_153BE0 (0x153BE0): the race mode compared against two mode objects, the random scale and two volume scales.
void *g_raceMode4D5370;
CB3FrontEnd g_frontEnd;     // 0x004D4008
extern "C" char g_specialStorage[sizeof(CLink)];    // 0x004D4798 g_special (CLink's virtuals stay undefined here)
char g_specialStorage[sizeof(CLink)];
#pragma comment(linker, "/alternatename:?g_special@@3VCLink@@A=_g_specialStorage")
float g_breakerRandScale;   // the two volume scales are g_sfxScaleA/B (0x3EC928/C), audio_020.standins.cpp
void *volatile harness_escape_153be0[] = {&g_raceMode4D5370, &g_breakerRandScale};

// g_session as read by Func_1551E0 (0x1551E0): +0x1B8 an object with virtual slots 36/37, +0x1BC a record.
static int g_kindSel, g_subSel;
static int __fastcall SessionKind(void *) { return g_kindSel; }
static int __fastcall SessionSubKind(void *) { return g_subSel; }
static void __fastcall SessionNop(void *) {}
static void *g_sessionVtbl[38];
static struct { void **vtbl; } g_sessionInfo = { g_sessionVtbl };
static struct { char pad[8]; struct { char pad[0x38]; int v; } *sub; } g_sessionRecBody = { {0, 0, 0, 0, 0, 0, 0, 0}, 0 };
struct SessionStorage { char pad[0x1B8]; void *info; void *rec; };
static SessionStorage g_sessionStorage;
CSnapSession *g_session = (CSnapSession *)&g_sessionStorage;
void *volatile harness_escape_session[] = {&g_session, &g_sessionStorage, &g_sessionInfo, &g_sessionRecBody};
static void InitSession()
{
    for (int i = 0; i < 36; i++)
        g_sessionVtbl[i] = (void *)&SessionNop;
    g_sessionVtbl[36] = (void *)&SessionKind;
    g_sessionVtbl[37] = (void *)&SessionSubKind;
    g_sessionStorage.info = &g_sessionInfo;
    g_sessionStorage.rec = &g_sessionRecBody;
}

extern "C" __declspec(dllexport) int HarnessEntry(CMusicPlayerImpl *p, CgsID track)
{
    int r = 0;
    InitSession();
    Func_1551E0(g_path);                // 0x15555c (path pushed)
    if (p->Func_1538D0())               // 0x154EFF (this=EAX)
        r++;
    r += p->Func_153580();              // 0x154C3B
    if (p->Func_153890())               // 0x154BD0 (this=ECX)
        r++;
    r += ((CMusicPlayer *)p)->NextSong();   // 0x153076 (this=EAX)
    if (p->HandleActive())              // 0x154DF9 (this=EAX)
        r++;
    p->Func_153390();                   // 0x154b5e (this=ESI)
    p->Func_153500();                   // 0x154768 (this=EAX)
    p->Func_1532D0();                   // 0x15477A
    p->ReleaseHandle();                 // 0x154998 (this=EDI)
    ((CMusicPlayer *)p)->Func_1552E0(); // 0x14AD9 (this pushed)
    ((CMusicPlayer *)p)->Func_1553D0(); // 0x153E05 (this=ECX)
    BuildTrackBankPath(track, g_path);  // 0x15567D
    if (p->Func_154460())               // 0x154E0F (this=ESI)
        r++;
    if (p->Func_152ED0())               // 0x153C50 (this=EAX)
        r++;
    p->Func_1539B0(g_path[0]);          // 0x84DBA (this=EAX, song=ESI)
    if (((CMusicPlayer *)p)->IsReady()) // 0x14A8D (this=ESI)
        r++;
    CSoundtrackInfo *st = (CSoundtrackInfo *)p;
    st->GetSong(g_path[1], (CMusicEntry *)g_path, (WCHAR *)g_path, g_path[2]);  // 0x8460B (this=EAX, index=ECX, out=ESI)
    ((CMusicPlayer *)p)->Restart();     // 0x14A9B (this pushed)
    ((CMusicPlayer *)p)->Func_155330(); // 0x14A6C (this=EAX)
    g_musicPlayer.Func_153230();        // 0x14ABC (this=EAX = &g_musicPlayer)
    if (((CMusicPlayer *)p)->IsIdle())   // 0x1541CD (this=EAX)
        r++;
    if (((CMusicPlayer *)p)->Func_153F80())  // 0x13F298 (this=EDI)
        r++;
    g_musicPlayer.SetModeOol(g_path[3]);  // 0x2536F: mode=EAX, this=ECX
    p->PickTrackBank(g_path, (int *)&g_path[8], (int *)&g_path[4]);  // 0x154574 (a=EAX, b=EDI, two pushes)
    p->Func_155590(g_path, (int *)&g_path[8], (int *)&g_path[4]);  // 0x15488c (a=EAX, b=ECX, this and path pushed)
    if (p->Func_1535C0(&g_musicPreset, g_path[1], g_path[2]))   // 0x155488 (this=EAX, preset=EDX, two pushes)
        r++;
    ((CMusicPlayer *)p)->Update();      // 0x13F00A (this=EAX)
    ((CMusicPlayer *)p)->Init();         // 0x13E9BC (this=ESI)
    p->Func_1537C0(g_path[5]);          // 0x153615 (this=EDI, song=EAX)
    if (p->Func_1543B0())               // 0x153C25 (this=ESI)
        r++;
    p->Func_154270();                   // 0x15485B (this=ESI)
    p->Func_154800();                   // 0x153F37 (this=EAX)
    p->Func_1544C0();                   // 0x153EFE (this pushed)
    p->Func_154A70();                   // 0x153F3F (this pushed)
    p->Func_1554A0(g_path, (int *)&g_path[4], (int *)&g_path[8]);   // 0x154CE9 (a=EAX, path=ECX, b=EDX, this pushed)
    if (g_musicPlayer.Func_153BE0(1))   // 0x14B27 (this=EAX = &g_musicPlayer, push 1)
        r++;
    if (((CMusicPlayer *)p)->Func_153BE0(5))  // 0x13EC1D (this=EAX, push 5)
        r++;
    ShuffleBytes(r, (unsigned char *)g_path);
    return r;
}
