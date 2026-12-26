// Controller assignment and device polling on CInput (config/tu_split.csv tu 29,
// 0x21920-0x21B40). Despite the CSV's "profile" label this is input code (this = the input
// object, 0x4AE20C, in EDI).
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/oldnames.h"
#include "game/input.h"

// The file's own constants, in the game's order (row 30 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krLargeMotorScale = 0.8f;
const float krSmallMotorScale = 0.9f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants30(float r) { return r * krSmallMotorScale; }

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

// CInput::SendRumble for a byte index: the index stays the caller's own variable (no int copy of it).
static __forceinline void SendPlayerRumble(CInput *input, const char &player)
{
    if (input->m_b3b[player] && input->UpdateRumble(player)) {
        int pad = input->padOfPlayer[player];
        if (input->devices[pad].connected) {
            input->devices[pad].SetLargeMotor(input->largeMotor[player] * krLargeMotorScale);
            input->devices[pad].SetSmallMotor(input->smallMotor[player] * 0.8f);
        }
    }
}

// FUNCTION: 0x000219c0 (h5p 19 -> MATCH: every use indexes by the byte parameter itself, also in the inlined SendRumble;
// SendRumble(int) makes a second copy of it. History: w21a: twins 0x21B40/0x21920 (the same inlined SendRumble) show no new shape; pad-pointer walk `pad = &padOfPlayer[p]; pad[2] = 0; pad[0] = player;` (ReleasePlayers' form) reads player late: convention loses BL (22, stack param); esc582: 19; any read of `player` after the calls (final store, SendRumble(player))
// moves player to the stack (`mov al,[esp+4]`, ret 4: 69-75) although the game keeps it in BL to the end; esc304: stop[p] stored before SendRumble gives the game's store order, 23 -> 19; player is in BL now; left: the game keeps BL (player) and the index in EBP (push ebp), ours reuses EBX for the index; reading `player` again at the end (padOfPlayer[p] = player, or every index by player) homes it on the stack (69/75); the driver with the game's two constant `bl=1` sites changes nothing; earlier: the original keeps player in BL (ret, caller-pop) and the index in EBP, and stores stop[] before the UpdateRumble call; tried: index local before/after SendRumble, stop/m_b3b/padOfPlayer by player vs index, inline SendRumble, unsigned index; suspect: the byte param's single read at entry homes it on the stack (R2); best score 23)
void CInput::ReleasePlayer(char player)
{
    stop[player] = true;
    SendPlayerRumble(this, player);
    m_b3b[player] = 0;
    padOfPlayer[player] = player;
}

// FUNCTION: 0x00021a50
// esc386: harness PollDevices is the real body (this on the stack), dp read once, own down-counter n,
// re-read state tests (111 -> 6). esc388: explicit pointer walks p/a/d incremented in the source in the
// game's order (a, d, p) and initialised in its order (p, a, d): MATCH. An index form leaves the
// strength-reduced pointers' increment order to the compiler (reverse of first use), 8 orders stayed at 6.
// Opens newly inserted controllers and closes removed ones, then runs the per-frame update.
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
        int dp = d->port;                   // read once (EBX), before Close() and for the active[] index
        int state = p->state;
        if (dp == -1) {
            if (state == 2 && p->state != 0 && dev->m_type == p->state) {
                *a = d;
                numActive++;
                dev->Open(this, port);
            }
        } else if (state != 2) {
            dev->Close();
            active[dp] = 0;
            numActive--;
        }
    }
    Update();
}
