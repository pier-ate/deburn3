// movie_r575: the game's source file of row 575 of config/xcu/header_profiles.csv. Part of moviectl.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
#include "core/consts/barrier.h"
#include "core/consts/moremaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/randomconsts.h"
#include "core/consts/unitscale.h"
#include "core/consts/fifty.h"
#include "core/consts/oldnames.h"
#include "cg1/xmvmovie.h"
#include <xgraphics.h>
#include "core/maths.h"

// FUNCTION: 0x001c9200
// Sets up a linear texture header in place over the next 128-byte aligned block of the heap and
// takes its level-0 surface.
bool CMovieFrame::Create(SMovieHeap *heap, UINT width, UINT height)
{
    DWORD size = XGSetTextureHeader(width, height, 1, 0, (D3DFORMAT)0x12, 0, &m_texture, 0, 0);
    DWORD offset = (heap->m_used + 0x7f) & ~0x7f;
    heap->m_align = 0x80;
    heap->m_used = size + offset;
    if (heap->m_used > heap->m_size) {
        heap->m_last = 0;
        offset = 0;
    } else {
        heap->m_last = offset;
    }
    DWORD data = m_texture.Data + offset;
    if ((m_texture.Common & D3DCOMMON_TYPE_MASK) != D3DCOMMON_TYPE_PUSHBUFFER)
        data &= 0x0FFFFFFF;
    m_texture.Data = data;
    m_texture.GetSurfaceLevel(0, &m_surface);
    m_width = width;
    m_height = height;
    return true;
}
