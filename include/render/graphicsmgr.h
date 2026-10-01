// CGraphicsManager: the global graphics manager g_graphicsManager (0x004D6170).
// Constructed by 0x3C8A0 (this in EAX); RenderWare opened by 0x3D690 (this in ESI).
// Only the fields used by decompiled code are named; offsets are from the disassembly.
#ifndef RENDER_GRAPHICSMGR_H
#define RENDER_GRAPHICSMGR_H

#include <xtl.h>

class CGraphicsManager
{
public:
    void PushRenderTarget(int target);          // 0x3C810 (this in EDI, ret 4)

    char        _pad0[0x860];
    D3DSurface *m_savedRenderTarget;            // +0x860
    D3DSurface *m_savedDepthStencil;            // +0x864
    char        _pad868[0x87C - 0x868];
    D3DSurface *m_renderTargets[4];             // +0x87C (count unknown)
};

extern CGraphicsManager g_graphicsManager;      // 0x004D6170

#endif
