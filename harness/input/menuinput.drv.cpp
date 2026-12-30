// HARNESS-LINK: /FORCE:UNRESOLVED

// Stand-ins for globals owned by other TUs.
#define g_crashSceneActive IN_OBJECT(g_world, 0x144380, bool *)  // 0x00752D80
// Harness driver for src/input/menuinput.cpp (menu queries + GetPads). Call sites load the input
// object (0x4AE20C) into EDX or ESI and the player into AL, then test AL.
#include "game/b3game.h"
#include "frontend/fefade.h"
#include "core/inobject.h"
#include "game/input.h"
#include "game/racers.h"

CB3Game g_game;                        // 0x004A71A0 (input at +0x706C = 0x004AE20C)
char g_player;
volatile int g_sink;

extern "C" __declspec(dllexport) void HarnessEntry(int edge)
{
    CInput &in = g_game.input;
    if (in.MenuRight(0))                // 0x71e24: xor al,al; mov edx,0x4ae20c
        g_sink = 1;
    if (in.MenuPressedX(g_player))     // 0x71e5d: mov al,[edi+0x18]; mov edx,0x4ae20c
        g_sink = 2;
    if (in.MenuPressedY(0))
        g_sink = 3;
    if (in.StartButtonPressed(true, -1))    // 0x8db53: or al,0xff; mov ebx,1; mov esi,0x4ae20c
        g_sink = 4;
    if (in.StartButtonPressed(edge != 0, g_player))
        g_sink = 4;
    if (in.MenuPressedLeftTrigger(0))
        g_sink = 5;
    if (in.MenuPressedRightTrigger(0))
        g_sink = 6;
    if (in.MenuLeftTrigger(g_player))
        g_sink = 7;
    if (in.MenuRightTrigger(g_player))
        g_sink = 8;
    if (in.AnyComboHeld())              // 0x7babf
        g_sink = 9;
}

// ---- the driver of game_004.cpp until q2x (tools/filemerge.py) ----
CFrontEndShared g_frontEndShared;                       // 0x00557880 (tools/partmember.py)
void *volatile harness_escape_g_feFade[] = { &g_frontEndShared };

int   g_joltType;                       // 0x004A1CA8 "Big Air jolt type"
float g_joltAmount = 1.0f;              // 0x003C8454
float g_joltTime = 0.05f;               // 0x003C8458
float g_joltFade;                       // 0x004A1CAC

struct CCar { char pad[0x27d0]; char player; };

extern "C" __declspec(dllexport) void HarnessEntry_game_004(CCar *car, char air)
{
    // 0x196b47: push fade; push 0; push (float)air*time; push player; push type;
    //           movss xmm0,amount; mov edx,0xffff; mov eax,0x4ae20c; call
    g_game.input.Jolt(g_joltType, car->player, g_joltAmount, (float)air * g_joltTime, 0.0f,
                 g_joltFade, 0xffff);
}

// ---- the driver of game_001.cpp until q2x (tools/filemerge.py) ----
extern "C" __declspec(dllexport) void HarnessEntry_game_001()
{
    CInput &in = g_game.input;
    if (!in.ActivePadsConnected())      // 0x6399b
        g_sink = 1;
    if (in.MenuAccept(0))               // 0x7156c: xor al,al; mov esi,0x4ae20c
        g_sink = 2;
    if (in.MenuAccept(g_player))
        g_sink = 2;
    if (in.MenuSelect(0))               // 0xa41f3
        g_sink = 3;
    if (in.MenuBack(g_player))          // 0x71b3a: mov al,bl; mov edx,0x4ae20c
        g_sink = 4;
    if (in.MenuUp(0))
        g_sink = 5;
    if (in.MenuDown(0))
        g_sink = 6;
    if (in.MenuLeft(g_player))
        g_sink = 7;
}

// ---- the driver of game_003.cpp until q2x (tools/filemerge.py) ----
void *volatile harness_escape[] = {&g_game};

void SendRumble(CInput *in, char player) { g_sink = player; }

// 0x21930..0x219db: per player, mov cl,bl; mov edx,edi; call; test al,al
extern "C" __declspec(dllexport) void HarnessEntry_game_003(CInput *in)
{
    for (char p = 0; p < kNumPlayers; p++) {
        if (in->padAssigned[p] && in->UpdateRumble(p))
            SendRumble(in, p);
    }
}

// ---- the driver of game_006.cpp until q2x (tools/filemerge.py) ----
static volatile float g_sinkF2;

// 0x21790: mov edx,esi; call 0x18110 (esi = the input object, from a caller's pointer)
bool ResetInputMenus(CInput *in)
{
    g_sink = 1;
    return in->ResetMenus();
}

// 0x21A50 ends with `mov eax,edi; ...; jmp 0x18170`
void UpdateInput(CInput *in, int x)
{
    g_sink = x;
    in->Update();
}

extern "C" __declspec(dllexport) void HarnessEntry_game_006(CInput *in, int x)
{
    if (ResetInputMenus(in))
        g_sink = 2;
    UpdateInput(in, x);
    // 0x677fb: or al,0xff; mov edx,0x4ae20c; call; comiss
    if (g_game.input.IdleTime(-1) > g_sinkF2)
        g_sink = 3;
    g_game.input.MarkActive(-1);        // 0x6782a
    g_game.input.StopRumble();          // 0x1679a: lea edi,[ebp+0x706c]; mov eax,edi
    if (g_game.input.BlackButtonPressed())    // 0x153ed4: mov edx,0x4ae20c
        g_sink = 4;
}
