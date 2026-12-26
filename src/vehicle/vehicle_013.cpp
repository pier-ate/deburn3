// Car control packing for the network (provisional; config/tu_split.csv tu 493,
// 0x18FE20-0x190110, .CRT$XCU segment 474; header blocks H1 H2 H3).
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

// The stream position helpers (the game's `size - cur + base` remaining test and its
// `(base - base) + cur - n` rewind are Tell/Seek expanded in place).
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

// h5v (64 holds, 18 forms): the tail laid out with goto or a switch, the Write pointer forms: 64 or worse; the left byte
// count as a local 142, the copy in an inline helper 127.
// FUNCTION: 0x0018ffb0 ?Receive@CCarControls@@QAE_NPAUCSnapshotBuffer@@_N@Z
// (h12v 64 -> MATCH: two returns at the end, `if (extra) return false; return true;`, not a stored bool (55 -> 0), and
// the stream calls take pkt.Data(), an inline that returns `this` (64 -> 55: VC does not merge it with the &pkt PackFull
// gets, so the full arm takes the address again). History: esc518 200 -> 64: StreamSeek
// through (CMemStream *)&snap->f60 with StreamTell through s (two access paths: cl does not fold base - base, the game's
// rewind), `bool ok = extra == 0` before f7c++ (the game's load/inc/store), basic[4] (the game's dword load of the
// 3-byte packet); left: the shared `return false` block sits after the full check in the game (ours after the basic
// one) and the full arm's Write(&pkt) re-leas &pkt (ours mov eax,esi); tried for the block: basic arm first (69),
// else-arm reads (130/147), split checks/reads (74), ?: and || conditions (145/74), buf/n locals (123), goto (64).
// f11c (all 64, same code): Write(&pkt) through a helper taking the packet by reference, PackFull's argument through
// a by-reference address helper, a `full8` pointer local for the Write, the full check as `!(left >= 8)` and as
// `if (left >= 8) Read; else return false;`.
// f42j: a bool-returning check + Read helper (`if (!TryRead(s, &pkt, 8)) return false;`, either body order, or
// through a `got` flag) 127; a bool CanRead(s, n) helper 64 (same code); the basic arm as `if (>= 3) Read; else
// return false;` 147; one `fail:` label in the full arm with a goto from the basic arm 64 (same code).
// Older note: frame/branch shape match; stream remaining-bytes check hoists m_cur (esi) in the original vs m_base here, and the original rewinds as m_cur = (m_base - m_base) + m_cur - N; tried: size-cur+base, size+(base-cur), cur local, split full/basic paths; esc421: Tell/Seek inline helpers (kept as the readable form, same 200), unsigned Tell/Seek (200), a StreamLeft helper (200), ReadN/Back helpers (229), explicit `(int)base - (int)base + (int)cur - n` int arithmetic (200: cl folds base - base in every form, so the game's unfolded `mov ecx,edx; sub ecx,edx` is not source arithmetic; suspect two separately loaded m_base reads merged after reassociation))
bool CCarControls::Receive(CSnapshotBuffer *snap, bool full)
{
    CMemStream *s = (CMemStream *)&snap->f60;
    CControlPacket pkt;
    unsigned char basic[4];             // 3 bytes used; 4 makes the game's dword load of the packet
    if (full) {
        if ((unsigned)(s->m_size - StreamTell(s)) < 8)
            return false;
        s->Read(pkt.Data(), 8);
    } else {
        if ((unsigned)(s->m_size - StreamTell(s)) < 3)
            return false;
        s->Read(basic, 3);
    }
    if (!snap->f84) {
        if (full) {
            // esc518: Seek through the snapshot member and Tell through s: two access paths keep
            // the game's unfolded (base - base) + cur - 8
            StreamSeek((CMemStream *)&snap->f60, StreamTell(s) - 8);
            PackFull(&pkt, 0);
            s->Write(pkt.Data(), 8);
        } else {
            StreamSeek((CMemStream *)&snap->f60, StreamTell(s) - 3);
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
    if (extra)
        return false;
    return true;
}
