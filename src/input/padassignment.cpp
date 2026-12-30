// The controllers of CInput: which pad belongs to which player, and the opening and closing of pads that are plugged in and
// pulled out. Also sending the rumble of all players to their pads.
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "game/input.h"

// The file's own constants, in the game's order.
const float krLargeMotorScale = 0.8f;
const float krSmallMotorScale = 0.9f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants30(float r) { return r * krSmallMotorScale; }

// CPadDevice with the virtual functions called here (CPadDevice itself is declared without them). It is CXInputPad (cg1/xinputpad.h),
// where Open is Attach and Close is Detach; `input` stands for the ports at its beginning.
class CPadDeviceVt
{
public:
    virtual void ClearFeedback();
    virtual void Update();                          // +0x04
    virtual void StopMotors(bool on);             // +0x08
    virtual void Open(CInput *input, int port);     // +0x0C
    virtual void Close();                           // +0x10
    int m_type;                                     // +0x04 always 2: fits a port whose state is PADPORT_INSERTED
};

// FUNCTION: 0x00021920
// Stops the rumble and frees both players' pads: from then on GetPads lets a player use any of them, until the next one to choose
// something in the main menu gets his pad for good (MainMenuNextPage, frontend/flow/mainmenu.cpp).
void CInput::ReleasePlayers()
{
    for (char p = 0; p < kNumPlayers; p++)
        stop[p] = true;
    for (unsigned i = 0; i < kNumPlayers; i++)
        SendRumble(i);
    char q;
    char *pad;
    for (q = 0, pad = padOfPlayer; q < kNumPlayers; q++, pad++) {
        pad[0] = q;                     // padOfPlayer[q]
        pad[2] = 0;                     // padAssigned[q]: must be a walk over both arrays, not indexing
    }
}

// CInput::SendRumble for a byte index: the index stays the caller's own variable (no int copy of it).
static __forceinline void SendPlayerRumble(CInput *input, const char &player)
{
    if (input->padAssigned[player] && input->UpdateRumble(player)) {
        int pad = input->padOfPlayer[player];
        if (input->devices[pad].connected) {
            input->devices[pad].SetLargeMotor(input->largeMotor[player] * krLargeMotorScale);
            input->devices[pad].SetSmallMotor(input->smallMotor[player] * 0.8f);
        }
    }
}

// FUNCTION: 0x000219c0
// Stops the rumble and frees one player's pad. Every index must be the byte parameter itself, also in the helper above.
void CInput::ReleasePlayer(char player)
{
    stop[player] = true;
    SendPlayerRumble(this, player);
    padAssigned[player] = 0;
    padOfPlayer[player] = player;
}

// FUNCTION: 0x00021a50
// Once per step of the game: reads the ports (PollDevices) and the open pads, gives a newly inserted controller its device and takes it
// from a removed one, then the rumble and the menu input (Update). The pointers must be set in the order p, a, d and stepped in
// the order a, d, p, and p->state must be read anew for each test.
void CInput::Poll()
{
    PollDevices();
    for (int i = 0; i < kNumPads; i++) {
        if (active[i])
            ((CPadDeviceVt *)active[i])->Update();
    }
    int port = 0;
    CPadPort *p = ports;
    CPadDevice **a = active;
    CPadDevice *d = devices;
    for (int n = kNumPads; n != 0; n--, port++, a++, d++, p++) {
        CPadDeviceVt *dev = (CPadDeviceVt *)d;
        int dp = d->port;                   // -1 while it is not open. Must be read once, before Close()
        int state = p->state;
        if (dp == -1) {
            if (state == PADPORT_INSERTED && p->state != PADPORT_EMPTY && dev->m_type == p->state) {
                *a = d;
                numActive++;
                dev->Open(this, port);
            }
        } else if (state != PADPORT_INSERTED) {
            dev->Close();
            active[dp] = 0;
            numActive--;
        }
    }
    Update();
}

// FUNCTION: 0x00021b40
// Called once per step of the game by CInput::Update: runs the motors of each player who has a pad for a step, and sends their speeds to
// the pad when one has changed (SendRumble and UpdateRumble, game/input.h). Not in a pause (rumbleOff).
void CInput::OutputRumble()
{
    if (rumbleOff)
        return;
    for (unsigned p = 0; p < kNumPlayers; p++)
        SendRumble(p);
}
