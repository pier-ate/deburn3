// p361_vehi stand-ins for 0x118410 (GetCrashingDrivingControls): callees living in other TUs.
#define OWN_g_nearRampKinds            // (b6x) config/inobject_keep.txt
#define OWN_g_fe_5A3759
#define OWN_g_hudShowIcon
#define OWN_g_onlineCoOpCrash
#define OWN_g_onlineCompCrash
#include "common/pin.h"
#include "core/conv.h"
#include "common/align.h"
#include "vehicle/carcontrols.h"
#include "vehicle/snapshotbuffer.h"
#include "fx/fxtypes.h"
#include "game/racers.h"
#include "game/input.h"

#include "../../src/app/padaxis.cpp"        // CPad::SteerY (matching)
#include "../../src/net/acosdeg.cpp"        // ACosDeg (matching)
// c1x: CQuatPos::ToMatrix 0x13E50 is the real body now (h5f made it memory-opaque by itself); quatpos_opaque.h clobbered more than
// it does: 0x118410 114 with it, 238 with the real body, 228 in the whole-program link (only where one `add esp` stands differs).
#include "../../src/app/mathcopies.cpp"
#include "carcontrols.memstream.cpp"        // CMemStream::Read/Write

// Copies of the matching bodies of CCarControls::PackFull / Unpack (carcontrols.cpp; Receive is stood in elsewhere).
// FUNCTION: 0x0018fe80
void CCarControls::PackFull(CControlPacket *out, char extra)
{
    out->steer = (signed char)(steer * 127.0f);
    out->analog = (unsigned char)(brake * 7.0f) << 5;
    out->analog -= (unsigned char)(pedal * -31.0f);
    out->buttons = extra << 5;
    out->buttons += buttons & 0x1F;
    out->packedCamera = packedCamera;
    out->stickY = (signed char)(stickY * 127.0f);
}

// FUNCTION: 0x0018fef0
unsigned char UnpackControls(const CControlPacket *in, CCarControls *c)
{
    unsigned tmp0 = c->UnpackBasic(in);
    c->packedCamera = in->packedCamera;
    tmp0;
    c->stickY = in->stickY * (1.0f / 127.0f);
    unsigned tmp1 = c->UnpackBasic(in);
    return tmp1;
}


static void (*volatile g_fp361)();
static volatile int g_s361, g_s361b;

bool g_autoImpactTime;                         // 0x004AE1DC
bool g_onlineStage;                           // 0x005A3759
// esc329: re-escaped g_autoImpactTime (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile harness_escape_p361[] = { &g_onlineStage, &g_raceState, &g_autoImpactTime };

// 0x17DCF0: this=ECX, slot=EAX, kind on the stack, ret 4.
void CB3CrashScore::AddAward(int slot, int kind)
{
    CONV_STACK(kind);
    g_s361 = slot;
    g_s361b = (int)this;
    g_fp361();
    g_s361 = kind;
}
