// The texture that holds one frame of a movie (CMovieFrame).
#include "core/consts/barrier.h"
#include "core/consts/moremaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/randomconsts.h"
#include "core/consts/unitscale.h"
#include "core/consts/fifty.h"
#include <xtl.h>
#include "cg1/xmvmovie.h"
#include <xgraphics.h>
#include "core/maths.h"

// FUNCTION: 0x001c9200
// Sets up a linear texture header in place over the next 128-byte aligned block of the heap and
// takes its level-0 surface. Always true: without room in the heap the picture gets address 0.
bool CMovieFrame::Create(CFeStreamBuffer *heap, UINT width, UINT height)
{
    DWORD size = XGSetTextureHeader(width, height, 1, 0, D3DFMT_LIN_A8R8G8B8, 0, Texture(), 0, 0);
    DWORD offset = (heap->m_cur + 0x7f) & ~0x7f;
    heap->m_align = 0x80;
    heap->m_cur = size + offset;
    if (heap->m_cur > heap->m_end) {
        heap->m_result = 0;
        offset = 0;
    } else {
        heap->m_result = offset;
    }
    DWORD data = Texture()->Data + offset;
    if ((Texture()->Common & D3DCOMMON_TYPE_MASK) != D3DCOMMON_TYPE_PUSHBUFFER)
        data &= 0x0FFFFFFF;
    Texture()->Data = data;
    Texture()->GetSurfaceLevel(0, &m_surface);
    m_width = width;
    m_height = height;
    return true;
}
