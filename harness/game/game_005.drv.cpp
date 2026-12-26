// Harness driver for src/game/game_005.cpp: call sites shaped like the originals.
#include "game/raceobj.h"
#include "frontend/fefade.h"
CFeFade g_feFade;                       // 0x00557880 (tools/partmember.py)
void *volatile harness_escape_g_feFade[] = { &g_feFade };

// Stand-ins for globals owned by other TUs.
CB3Game   g_game;                      // 0x004A71A0 (input at +0x706C = 0x004AE20C)

struct CCar { char pad[0x18f8]; bool b18f8; char pad2[0x19a8 - 0x18f9]; bool b19a8; char pad3[0x27d0 - 0x19a9]; char player; };

// 0x1B5000 stand-in: clears one device (this in EDX in the original).
void ResetDevice(CPadDevice *d)
{
    d->connected = false;
    for (int i = 0; i < kPadNumButtons; i++) {
        d->wasDown[i] = false;
        d->isDown[i] = false;
        d->value[i] = 0.0f;
    }
    d->port = -1;
}

struct CInputOwner { char pad[0x98]; CPadDevice dev[4]; };

// 0x218A0..0x21916: resets the four devices (this+0x98, stride 0x120), then push esi; call Init; ret
bool ResetInput(CInput *in)
{
    CInputOwner *o = (CInputOwner *)in;
    ResetDevice(&o->dev[0]);
    ResetDevice(&o->dev[1]);
    ResetDevice(&o->dev[2]);
    ResetDevice(&o->dev[3]);
    return in->Init();
}

extern "C" __declspec(dllexport) bool HarnessEntry(CCar *car)
{
    // 0x18d9a0: mov dl,[ebx+0x27d0]; xorps xmm0,xmm0; push 0xffff; mov ecx,0x4ae20c; call
    g_game.input.SetLargeHold(car->player, 0.0f, 0xffff);
    if (!car->b19a8)
        car->b18f8 = false;
    return ResetInput(&g_game.input);
}
