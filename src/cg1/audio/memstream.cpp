// Reading and writing a block of memory like a file (CMemStream). It has nothing to do with sound, whatever the folder says.
#include "core/consts/barrier.h"
#include "core/consts/moremaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/randomconsts.h"
#include "core/consts/unitscale.h"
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

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory.
const float krFullPercent = 100.0f;                                     // no reader found

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants577(float r) { return r * krFullPercent; }

// The block size padded up to a multiple of the stream alignment.
static __forceinline int AlignedSize(int size, int align)
{
    if (!align)
        return size;
    int rem = size % align;
    if (!rem)
        return size;
    return (align - rem) + size;
}

// FUNCTION: 0x001c9500
// 1, or 0 if there is no room for `size` bytes.
int CMemStream::Write(const void *data, int size)
{
    if (m_size + (m_base - m_cur) < size) {
        m_error = 1;
        return 0;
    }
    memcpy(m_cur, data, size);
    m_cur += AlignedSize(size, m_align);
    if (m_cur > m_high)
        m_high = m_cur;
    return 1;
}

// FUNCTION: 0x001c9580
// The same the other way. Only the end of the memory stops it, not the end of what was written.
int CMemStream::Read(void *data, int size)
{
    if (m_size + (m_base - m_cur) < size) {
        m_error = 1;
        return 0;
    }
    memcpy(data, m_cur, size);
    m_cur += AlignedSize(size, m_align);
    if (m_cur > m_high)
        m_high = m_cur;
    return 1;
}
#include "cg1/spheretree.h"     // CPool

// The two halves of a cubic Bezier curve as matrices (de Casteljau at 1/2): row i is the weight of the curve's point i in each point
// of the half. UiItemSplit in cg1/render2d/uilist.cpp reads them, but their address is among this file's data.
#include "core/vec4init.h"
// In front of them and behind them the game has the unit axes twice more and a unit matrix; nothing reads them.
CVec4F g_uiUnitAxes[3] = { CVec4F(1.0f, 0.0f, 0.0f, 0.0f), CVec4F(0.0f, 1.0f, 0.0f, 0.0f), CVec4F(0.0f, 0.0f, 1.0f, 0.0f) }; // 0x00417F70
CVec4F g_uiUnitRows[4] = {                               // 0x00417FA0
    CVec4F(1.0f, 0.0f, 0.0f, 0.0f), CVec4F(0.0f, 1.0f, 0.0f, 0.0f), CVec4F(0.0f, 0.0f, 1.0f, 0.0f), CVec4F(0.0f, 0.0f, 0.0f, 1.0f),
};
extern CVec4F g_uiSplitLeftRows[4], g_uiSplitRightRows[4];
CVec4F g_uiSplitLeftRows[4] = {                          // 0x00417FE0
    CVec4F(1.0f, 0.5f, 0.25f, 0.125f), CVec4F(0.0f, 0.5f, 0.5f, 0.375f), CVec4F(0.0f, 0.0f, 0.25f, 0.375f), CVec4F(0.0f, 0.0f, 0.0f, 0.125f),
};
CVec4F g_uiSplitRightRows[4] = {                         // 0x00418020
    CVec4F(0.125f, 0.0f, 0.0f, 0.0f), CVec4F(0.375f, 0.25f, 0.0f, 0.0f), CVec4F(0.375f, 0.5f, 0.5f, 0.0f), CVec4F(0.125f, 0.25f, 0.5f, 1.0f),
};
CVec4F g_uiUnitAxes2[3] = { CVec4F(1.0f, 0.0f, 0.0f, 0.0f), CVec4F(0.0f, 1.0f, 0.0f, 0.0f), CVec4F(0.0f, 0.0f, 1.0f, 0.0f) }; // 0x00418060
