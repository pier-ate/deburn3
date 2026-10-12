// Harness driver for src/app/discerror.cpp.
#include "game/raceobj.h"
#include "cg1/filedevice.h"
#include "core/rdataconst.h"
extern const float g_k3A7964 = 30.0f;

CRaceObj g_race;                        // 0x004A71A0 (input at +0x706C = 0x004AE20C)
CRaceObj *volatile g_racePtr = &g_race;
bool WaitDiscReady(CRaceObj *race);     // 0x00021790 (race=EBX)
static void (*volatile g_drvClob)();
volatile bool g_drvOk;
extern char *g_411DC0;
extern int   g_57BB38;
extern CFileDevice *g_defaultDevice;
void *volatile harness_escape_m5[] = { &g_411DC0, &g_57BB38, &g_defaultDevice };

extern "C" __declspec(dllexport) void HarnessEntry(int i)
{
    // 0x15F4D (CRaceObj::LoadStep): mov ebx,ebp; call 0x21790; test al,al
    CRaceObj *race = g_racePtr;
    g_drvClob();
    g_drvOk = WaitDiscReady(race);
    g_drvClob();
    *(int *)((char *)race + 0x2E1E8) = 2;

    // 0x217A6: lea esi,[ebx+0x706C]; call 0x218A0; mov edx,esi; call 0x18110
    CInput *in = &g_race.input;
    in->InitDevices();
    in->ResetMenus();
}

// 0x214B0 ShowDiscError: the DVD device's error callback (address taken), reached by the loader's file device.
__declspec(noreturn) void ShowDiscError(int drive, int arg);
void *volatile g_pinDiscError = (void *)&ShowDiscError;
extern "C" __declspec(dllexport) void HarnessEntryDiscError(int i)
{
    ShowDiscError(i, 0);
}
