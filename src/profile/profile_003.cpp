// Controller assignment and device polling on CInput (config/tu_split.csv tu 29,
// 0x21920-0x21B40). Despite the CSV's "profile" label this is input code (this = the input
// object, 0x4AE20C, in EDI).
#include "game/input.h"

// The pad device objects are polymorphic (vtable at +0, which CPadDevice's layout keeps as
// opaque bytes because a harness defines plain CPadDevice globals): the slots called here.
// MERGE ITEM: give CPadDevice these virtuals once every user can provide the vtable.
class CPadDeviceVt
{
public:
    virtual void V00();
    virtual void Update();                          // +0x04
    virtual void EnableRumble(bool on);             // +0x08
    virtual void Open(CInput *input, int port);     // +0x0C
    virtual void Close();                           // +0x10
    int m_type;                                     // +0x04
};

// FUNCTION: 0x00021920
// Stops the rumble and frees both players' pads.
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
        pad[2] = 0;                     // m_b3b[q]: the walk over both arrays matches, indexing doesn't
    }
}

// FUNCTION: 0x000219c0  (NONMATCHING: player arrives on the stack (ret 4) and the tail is duplicated per exit; the original keeps player in BL and the index in EBP. Index-local and store-order variants change nothing)
void CInput::ReleasePlayer(char player)
{
    stop[player] = true;
    SendRumble(player);
    m_b3b[player] = 0;
    padOfPlayer[player] = player;
}

// FUNCTION: 0x00021a50  (NONMATCHING: first draft)
// Opens newly inserted controllers and closes removed ones, then runs the per-frame update.
void CInput::Poll()
{
    PollDevices();
    for (int i = 0; i < kNumPads; i++) {
        if (active[i])
            ((CPadDeviceVt *)active[i])->Update();
    }
    for (int port = 0; port < kNumPads; port++) {
        CPadDeviceVt *dev = (CPadDeviceVt *)&devices[port];
        int state = ports[port].state;
        if (devices[port].port == -1) {
            if (state == 2 && state != 0 && dev->m_type == state) {
                active[port] = &devices[port];
                numActive++;
                dev->Open(this, port);
            }
        } else if (state != 2) {
            dev->Close();
            active[devices[port].port] = 0;
            numActive--;
        }
    }
    Update();
}
