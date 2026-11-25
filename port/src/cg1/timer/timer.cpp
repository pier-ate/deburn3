// PC port partial override of src/cg1/timer/timer.cpp (docs/research/pc-port.md "Port build"; "High refresh rate").
//
// CFrameTimer::Update 0x1B58E0 is the hook the race's frame passes through between its simulation steps and its
// render (CB3Game::Update: steps, FrameService, timer->Update(1, 4) or (2, 8), RenderCurrent). The original is
// renamed here (an object-like macro: frametimer.h's declaration and the definition both become Update_Xbox), and
// the real CFrameTimer::Update is port/render/interp.cpp's, which calls the original through
// PortFrameTimerUpdateXbox. Init is unchanged.
#define Update Update_Xbox
#include PORT_ORIGINAL_TU
#undef Update

int PortFrameTimerUpdateXbox(CFrameTimer *timer, int minFrames, int maxFrames)
{
    return timer->Update_Xbox(minFrames, maxFrames);
}
