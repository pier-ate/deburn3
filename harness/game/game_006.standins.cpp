// Stand-ins for game_006's callees in other TUs, shaped to the game's conventions.
#include "game/input.h"
#include "common/conv.h"
#include "common/pin.h"

static void (*volatile g_fp)();
static void (*volatile g_fp2)();
static void (*volatile g_fp3)();
static void (*volatile g_fp4)();
static void (*volatile g_fp5)();
volatile int g_sinkA, g_sinkB, g_sinkC, g_sinkD, g_sinkE;
static volatile float g_sinkF;

// 0x17C50 (game_003): this=EDX, player=CL, ret AL. A pinned fastcall sink gives exactly that.
static int __fastcall RumbleSink(int player, CInput *in)
{
    g_fp();
    g_sinkA = player;
    return in->m_b38;
}
PIN_FUNC(RumbleSink);
bool CInput::UpdateRumble(char player)
{
    return RumbleSink(player, this) != 0;
}

// 0x1B50C0 / 0x1B5120 (low-level input): this=ESI, speed on the stack, ret 4.
void CXInputPad::SetLargeMotor(float speed)
{
    CONV_STACK(speed);
    if (!m_connected)
        return;
    g_fp2();
    g_sinkF = speed;
    g_sinkB = m_port;
    ((char *)this)[1] = 1;
}
void CXInputPad::SetSmallMotor(float speed)
{
    CONV_STACK(speed);
    if (!m_connected)
        return;
    g_fp3();
    g_sinkF = speed;
    g_sinkC = m_port;
    ((char *)this)[2] = 1;
}

// 0x1B57A0 (low-level input): this=EDI, on=AL; loops over four feedback objects at +0x80
// calling their slot 2 with the flag at +0x94.
struct CFeedback { virtual void V0(); virtual void V1(); virtual void Enable(bool on); };
void CInput::SetRumbleEnabled(bool on)
{
    CFeedback **fb = (CFeedback **)active;
    if (on == rumbleEnabled)
        return;
    rumbleEnabled = on;
    for (int i = 0; i < 4; i++) {
        if (fb[i])
            fb[i]->Enable(rumbleEnabled);
    }
}

// 0x19A10 (game_009, not matched yet): this=EDX, pad=EDI, dt on the stack, ret 4.
static void __fastcall MenuSink(int a, CMenuInput *m)
{
    g_fp4();
    g_sinkD = a;
    g_sinkF = m->x;
}
PIN_FUNC(MenuSink);
void CMenuInput::Update(CPad *pad, float dt)
{
    CONV_STACK(dt);
    MenuSink(0, this);
    for (int i = 0; i < 3; i++) {
        g_fp5();
        g_sinkE = pad->index + i;
        g_sinkF = pad->lastActive + dt;
    }
}
