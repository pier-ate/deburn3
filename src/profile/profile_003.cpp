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

// FUNCTION: 0x000219c0 (NONMATCHING: esc304: stop[p] stored before SendRumble gives the game's store order, 23 -> 19; player is in BL now; left: the game keeps BL (player) and the index in EBP (push ebp), ours reuses EBX for the index; reading `player` again at the end (padOfPlayer[p] = player, or every index by player) homes it on the stack (69/75); the driver with the game's two constant `bl=1` sites changes nothing; earlier: the original keeps player in BL (ret, caller-pop) and the index in EBP, and stores stop[] before the UpdateRumble call; tried: index local before/after SendRumble, stop/m_b3b/padOfPlayer by player vs index, inline SendRumble, unsigned index; suspect: the byte param's single read at entry homes it on the stack (R2); best score 23)
void CInput::ReleasePlayer(char player)
{
    int p = player;
    stop[p] = true;
    SendRumble(p);
    m_b3b[p] = 0;
    padOfPlayer[p] = p;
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
