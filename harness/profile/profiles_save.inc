// Stand-ins for the save-device / save-game callees of CB3MCSlaveSavingState::OnMessage (0x22040) and
// CB3MCSlaveLoadingState::OnMessage (0x222C0), shared by profiles.drv.cpp and profiles_deps.inc (game_006,
// input/padassignment compile profiles.cpp in). Conventions from the game's call sites (match_m11).
#include "game/savegame.h"
#include "gamemodes/savestate.h"
#include "common/conv.h"
#include "common/pin.h"
static void (*volatile g_psaveFp)();
static volatile int g_psaveSink;
CSaveGame g_saveGame;
void *volatile g_psaveEsc[] = { &g_saveGame };
// 0x1B47F0 CreateSave: this, name and mode on the stack, ret 0xC.
BOOL CSaveDevice::CreateSave(const char *name, unsigned char mode)
{
    CONV_STACK_THIS();
    CONV_STACK(name);
    CONV_STACK(mode);
    g_psaveSink = (int)name + mode;
    g_psaveFp();
    return m_state != 0;
}
// 0x1B49C0 Close: this=EAX.
__declspec(noinline) BOOL CSaveDevice::Close()
{
    g_psaveSink = (int)this;                // this stored as a value: EAX (ai/aiarbitrator 0x16C450 recipe)
    g_psaveFp();
    return g_psaveSink;
}
// 0x1B4A30 Read: this=EAX, offset=ECX, buffer and size on the stack, ret 8.
BOOL CSaveDevice::Read(void *buffer, DWORD size, DWORD offset)
{
    CONV_STACK(buffer);
    CONV_STACK(size);
    g_psaveSink = (int)this;                // this stored as a value: EAX
    g_psaveSink = g_psaveSink << offset;    // offset as a shift count: ECX
    g_psaveFp();
    return g_psaveSink;
}
// 0x1B4B60 Write: this=ECX, size=EAX, offset=EBX, buffer on the stack, ret 4.
BOOL CSaveDevice::Write(void *buffer, DWORD size, DWORD offset)
{
    CONV_STACK(buffer);
    int keep1 = (int)buffer + g_psaveSink;  // two values live across the calls take ESI/EDI, so offset=EBX
    int keep2 = g_psaveSink;
    g_psaveSink = size << (int)this;
    g_psaveSink = offset;
    g_psaveFp();
    g_psaveSink = keep1;
    g_psaveFp();
    g_psaveSink = keep2;
    g_psaveFp();
    g_psaveSink = keep1 + keep2;
    return offset;
}
// 0x18510 Validate: this=ECX, slot=EAX.
int CSaveGame::Validate(int slot)
{
    g_psaveSink = slot << (int)this;
    g_psaveFp();
    return g_psaveSink;
}
// 0x18440 Load: this on the stack, slot=EAX.
void CSaveGame::Load(int slot)
{
    CONV_STACK_THIS();
    g_psaveSink = slot;
    g_psaveFp();
}
