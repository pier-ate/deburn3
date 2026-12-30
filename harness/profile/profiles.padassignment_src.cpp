// The real CInput::OutputRumble (0x21B40), which this harness has always had beside the save flow.
#include "../../src/input/padassignment.cpp"
// What CInput::Poll in the same file calls; nothing here calls Poll.
#include "common/pin.h"
static void (*volatile g_padFp)();
void CInput::PollDevices() { g_padFp(); }
void CInput::Update() { g_padFp(); }
