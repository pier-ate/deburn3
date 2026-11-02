// esc163: callees of CB3World::Update (0x1AA720) that were undefined externals (default conventions).
#include <xtl.h>
#include <string.h>
#include "debug/entitymgr.h"
#include "game/input.h"
#include "world/environment.h"
#include "world/texanim.h"
#include "core/conv.h"

static void (*volatile g_uFp)();
static volatile float g_uDt;
static void *volatile g_uOwner;

// 0x17BB0 (this=EDX, out=EDI, player=AL): copy of the matched body in src/game/game_002.cpp.
void CInput::GetPads(CPad *out[kNumPads], char player)
{
    if (player < 0) {
        for (char i = 0; i < kNumPads; i++)
            out[i] = &pads[i];
        return;
    }
    if (m_b3b[player]) {
        memset(out, 0, sizeof(CPad *) * kNumPads);
        out[padOfPlayer[player]] = &pads[padOfPlayer[player]];
        return;
    }
    for (char i = 0; i < kNumPads; i++)
        out[i] = &pads[i];
    for (char p = 0; p < kNumPlayers; p++) {
        if (m_b3b[p])
            out[padOfPlayer[p]] = 0;
    }
}

// 0x188D70 (this=EBX, dt on the stack, ret 4).
// this=EBX: two volatile-loaded values stay live across the calls so ESI/EDI are taken (RULES match_m7).
// Our build gives this=ESI. esc358 (reverted): a copy of the src/world/environment.cpp body with UpdateRacerTint
// as a noinline helper gives the game's this=EBX (SAME), but 0x1AA720 181 -> 205 (the caller then keeps the world
// pointer in ESI where the game has EBP; fix the caller's src structure first: unrolled pad loop, block order).
static volatile int g_uA, g_uB;
void CEnvironment::Update(float dt)
{
    CONV_STACK(dt);
    int a = g_uA;
    int b = g_uB;
    g_uFp();
    m_130 = (int)dt + a;
    g_uFp();
    m_13C = m_130 != b;
    g_uA = a;
    g_uB = b;
}

// 0x19B1E0 (owner on the stack, ret 4; `this` unused).
void CTexAnimator::Update(CTexAnimOwner *owner)
{
    CONV_STACK(owner);
    g_uOwner = owner;
    g_uFp();
}
