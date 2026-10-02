// Car control packing for the network (provisional; config/tu_split.csv tu 493,
// 0x18FE20-0x190110, .CRT$XCU segment 474; header blocks H1 H2 H3).
#include "core/hconst/h1.h"
#include "core/hconst/h2.h"
#include "core/hconst/h3.h"
#include "vehicle/carcontrols.h"

// FUNCTION: 0x0018fe20
void CCarControls::Pack(CControlPacket *out, char extra)
{
    out->steer = (signed char)(steer * 127.0f);
    out->analog = (unsigned char)(shift * 7.0f) << 5;
    out->analog -= (unsigned char)(pedal * -31.0f);
    out->buttons = extra << 5;
    out->buttons += buttons & 0x1F;
}

// FUNCTION: 0x0018fe80
void CCarControls::PackFull(CControlPacket *out, char extra)
{
    out->steer = (signed char)(steer * 127.0f);
    out->analog = (unsigned char)(shift * 7.0f) << 5;
    out->analog -= (unsigned char)(pedal * -31.0f);
    out->buttons = extra << 5;
    out->buttons += buttons & 0x1F;
    out->value = value;
    out->aux = (signed char)(aux * 127.0f);
}

// FUNCTION: 0x0018fef0  (NONMATCHING: the game computes the returned button bits as a byte (`mov al,[eax+2]; shr al,5`), here `movzx eax; shr eax,5`)
unsigned char CCarControls::Unpack(const CControlPacket *in)
{
    UnpackBasic(in);
    value = in->value;
    aux = in->aux * (1.0f / 127.0f);
    return UnpackBasic(in);
}
