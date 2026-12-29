// Packs a car's controls (steering, throttle, brake, buttons) into a few bytes for the recording of a race, and unpacks them
// (0x18FE20-0x190110).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include <string.h>
#include "vehicle/carcontrols.h"
#include "vehicle/snapshotbuffer.h"
#include "cg1/memstream.h"

// FUNCTION: 0x0018fe20
void CCarControls::Pack(CControlPacket *out, char extra)
{
    out->steer = (signed char)(steer * 127.0f);
    out->analog = (unsigned char)(brake * 7.0f) << 5;
    out->analog -= (unsigned char)(pedal * -31.0f);
    out->buttons = extra << 5;
    out->buttons += buttons & 0x1F;
}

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

// FUNCTION: 0x0018fef0 ?UnpackControls@@YAEPBUCControlPacket@@PAUCCarControls@@@Z
unsigned char UnpackControls(const CControlPacket *in, CCarControls *c)
{
    // The game unpacks the basic controls twice, to the same values; only the second result is returned.
    unsigned tmp0 = c->UnpackBasic(in);
    c->packedCamera = in->packedCamera;
    tmp0;
    c->stickY = in->stickY * (1.0f / 127.0f);
    unsigned tmp1 = c->UnpackBasic(in);
    return tmp1;
}

// The position in a stream, and moving to one.
static __forceinline int StreamTell(const CMemStream *s)
{
    return s->m_cur - s->m_base;
}
static __forceinline void StreamSeek(CMemStream *s, int pos)
{
    s->m_cur = s->m_base + pos;
    if (s->m_cur > s->m_high)
        s->m_high = s->m_cur;
}

// FUNCTION: 0x0018ffb0 ?Receive@CCarControls@@QAE_NPAUCSnapshotBuffer@@_N@Z
// Reads one packet of controls (8 bytes if `full`, else 3) from the recording. Unless a replay is running, it first
// replaces the packet in the buffer with this object's own controls. False if the buffer is too short or the packet's
// top three button bits are not 0. The first read moves the stream on; when recording, what it reads is not used.
// The two returns at the end must stay, and the stream calls must get pkt.Data().
bool CCarControls::Receive(CSnapshotBuffer *snap, bool full)
{
    CMemStream *s = (CMemStream *)&snap->m_error;
    CControlPacket pkt;
    unsigned char basic[4];             // 3 bytes used, but must be 4
    if (full) {
        if ((unsigned)(s->m_size - StreamTell(s)) < 8)
            return false;
        s->Read(pkt.Data(), 8);
    } else {
        if ((unsigned)(s->m_size - StreamTell(s)) < 3)
            return false;
        s->Read(basic, 3);
    }
    if (!snap->replaying) {
        if (full) {
            // Seek must go through the snapshot's member and Tell through s.
            StreamSeek((CMemStream *)&snap->m_error, StreamTell(s) - 8);
            PackFull(&pkt, 0);
            s->Write(pkt.Data(), 8);
        } else {
            StreamSeek((CMemStream *)&snap->m_error, StreamTell(s) - 3);
            Pack((CControlPacket *)basic, 0);
            s->Write(basic, 3);
        }
        snap->packetsWritten++;
    }
    unsigned char extra;
    memset(this, 0, sizeof(*this));
    if (full)
        extra = Unpack(&pkt);
    else
        extra = UnpackBasic((CControlPacket *)basic);
    snap->packetsRead++;
    if (extra)
        return false;
    return true;
}
