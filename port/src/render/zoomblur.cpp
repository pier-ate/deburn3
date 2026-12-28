// PC port partial override of src/render/zoomblur.cpp (docs/research/pc-port.md "Port build"; "Graphics settings":
// the Motion blur slider).
//
// The boost zoom blur: BlurSetup 0x459C0 fills the view's blur block (g_graphicsManager.m_currentBlurView + 0x60) for the first 0.3 s of a
// boost or at high speed; DrawScreenBlur 0x461C0 zooms the back buffer into gm+0x8A8 in four taps, DrawScreenBlur2
// 0x474D0 lays it back over the picture with SRCALPHA / INVSRCALPHA and the alpha p[8] * 255 (block +0x20). The
// Motion blur setting scales that alpha in the second pass only (a copy of the block), so the blend follows the slider
// linearly; 0 skips the pass, 100 % calls the original with the game's own block.
#define DrawScreenBlur2(p) DrawScreenBlur2_Xbox(p)
#include PORT_ORIGINAL_TU
#undef DrawScreenBlur2

float PortMotionBlurScale();   // port/render/postfx.cpp: the Motion blur setting, 0..1

void (DrawScreenBlur2)(const float *p)
{
    float k = PortMotionBlurScale();
    if (k >= 1.0f) {
        DrawScreenBlur2_Xbox(p);
        return;
    }
    if (k <= 0.0f)
        return;
    float q[10];                   // the block as BlurSetup writes it (SBlurParams, 0x28 bytes)
    memcpy(q, p, sizeof q);
    q[8] *= k;                     // +0x20 the blur's strength
    DrawScreenBlur2_Xbox(q);
}
