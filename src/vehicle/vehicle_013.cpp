// Car control packing for the network (provisional; config/tu_split.csv tu 493,
// 0x18FE20-0x190110, .CRT$XCU segment 474; header blocks H1 H2 H3).
#include <string.h>
#include "core/hconst/h1.h"
#include "core/hconst/h2.h"
#include "core/hconst/h3.h"
#include "vehicle/carcontrols.h"
#include "vehicle/netsnapshot.h"
#include "cg1/memstream.h"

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

// FUNCTION: 0x0018fef0 ?UnpackControls@@YAEPBUCControlPacket@@PAUCCarControls@@@Z
unsigned char UnpackControls(const CControlPacket *in, CCarControls *c)
{
    unsigned tmp0 = c->UnpackBasic(in);
    c->value = in->value;
    tmp0;
    c->aux = in->aux * (1.0f / 127.0f);
    unsigned tmp1 = c->UnpackBasic(in);
    return tmp1;
}

// FUNCTION: 0x0018ffb0 ?Receive@CCarControls@@QAE_NPAUCSnapshotBuffer@@_N@Z (NONMATCHING frame/branch shape match; stream remaining-bytes check hoists m_cur (esi) in the original vs m_base here, and the original rewinds as m_cur = (m_base - m_base) + m_cur - N; tried: size-cur+base, size+(base-cur), cur local, split full/basic paths)
bool CCarControls::Receive(CSnapshotBuffer *snap, bool full)
{
    CMemStream *s = (CMemStream *)&snap->f60;
    CControlPacket pkt;
    unsigned char basic[3];
    if (full) {
        if ((unsigned)(s->m_size + (s->m_base - s->m_cur)) < 8)
            return false;
        s->Read(&pkt, 8);
    } else {
        if ((unsigned)(s->m_size + (s->m_base - s->m_cur)) < 3)
            return false;
        s->Read(basic, 3);
    }
    if (!snap->f84) {
        if (full) {
            s->m_cur -= 8;
            if (s->m_cur > s->m_high)
                s->m_high = s->m_cur;
            PackFull(&pkt, 0);
            s->Write(&pkt, 8);
        } else {
            s->m_cur -= 3;
            if (s->m_cur > s->m_high)
                s->m_high = s->m_cur;
            Pack((CControlPacket *)basic, 0);
            s->Write(basic, 3);
        }
        snap->f80++;
    }
    unsigned char extra;
    memset(this, 0, sizeof(*this));
    if (full)
        extra = Unpack(&pkt);
    else
        extra = UnpackBasic((CControlPacket *)basic);
    snap->f7c++;
    return extra == 0;
}
