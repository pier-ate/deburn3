// A row of slots of one size in audio memory (CSlotTable).
#include "core/consts/barrier.h"
#include "core/consts/mathconsts.h"
#include "core/consts/worldaxes.h"
#include "core/consts/randomfloat.h"
#include "cg1/audioengine.h"
#include "core/rdataconst.h"
#include "core/conv.h"
#include "audio/musicplayerdata.h"
#include "audio/sfxplayer.h"
#include "audio/trackaudio.h"
#include "audio/soundmgr.h"
#include <stdio.h>
#include <string.h>
#include <float.h>
#include <new>
#include <xtl.h>
#include "app/feloadtask.h"
#include "cg1/audiostream.h"
#include "cg1/cgsid.h"
#include "cg1/memstream.h"
#include "core/vec4.h"
#include "core/maths.h"
#include "rw/rwcore.h"
#include "cg1/spheretree.h"
#include "audio/engineemitter.h"
#include "camera/enginedsp.h"
#include "core/random.h"
#include "cg1/spheretree.h"     // CPool

// FUNCTION: 0x001cbf00
// Cuts the memory from `base` on into the slots, `stride` bytes each, all free. CSoundMgr::OpenEngine calls it for the memory of the
// streamed files; CFeVoicePool::Acquire hands the slots out. Always true.
bool CSlotTable::Layout(int base, int stride)
{
    m_base = base;
    m_stride = stride;
    for (int i = 0; i < m_count; i++) {
        m_entries[i].m_offset = base;
        base += stride;
        m_entries[i].m_used = false;
    }
    return true;
}
