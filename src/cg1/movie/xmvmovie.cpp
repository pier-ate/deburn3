// XMV movie shutdown.
#include <xtl.h>
#include <xmv.h>
#include "cg1/xmvmovie.h"

// FUNCTION: 0x001c9480
// D3DResource_Release is d3d8ltcg.lib code that LTCG inlines here.
void CXmvMovie::Close()
{
    XMVDecoder_CloseDecoder(m_decoder);
    m_decoder = NULL;
    for (int i = 0; i < 2; i++) {
        m_frames[i].m_surface->Release();
        m_frames[i].m_surface = NULL;
    }
    m_state = MOVIESTATE_CLOSED;
}
