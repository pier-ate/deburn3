// Harness driver for src/app/discerror.cpp.
#include "core/inobject.h"
#include "game/b3game.h"
#include "cg1/filedevice.h"
#include "core/rdataconst.h"
extern const float g_k3A7964 = 30.0f;

CB3Game g_game;                        // 0x004A71A0 (input at +0x706C = 0x004AE20C)
CB3Game *volatile g_racePtr = &g_game;
bool InitPadsFilesAndSound(CB3Game *race);     // 0x00021790 (race=EBX)
static void (*volatile g_drvClob)();
volatile bool g_drvOk;
#define g_dspEffects IN_OBJECT(g_soundMgr, 0x6ab0, char **)  // 0x00411DC0
#define g_voipRef IN_OBJECT(g_netSession, 0x91b8, int *)  // 0x0057BB38
extern CFileDevice *g_defaultDevice;
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_defaultDevice
// esc329: re-escaped g_voipRef (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile harness_escape_m5[] = { &g_dspEffects, &g_voipRef };

extern "C" __declspec(dllexport) void HarnessEntry(int i)
{
    // 0x15F4D (CB3Game::LoadStep): mov ebx,ebp; call 0x21790; test al,al
    CB3Game *race = g_racePtr;
    g_drvClob();
    g_drvOk = InitPadsFilesAndSound(race);
    g_drvClob();
    *(int *)((char *)race + 0x2E1E8) = 2;

    // 0x217A6: lea esi,[ebx+0x706C]; call 0x218A0; mov edx,esi; call 0x18110
    CInput *in = &g_game.input;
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
