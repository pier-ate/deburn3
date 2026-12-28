// The screen effects of one view: the speed blur, the bloom and the radial blur (src/render/viewsetup.cpp sets them up).
#ifndef RENDER_BLURVIEW_H
#define RENDER_BLURVIEW_H

#include "core/vec2.h"
#include "core/vec4.h"

struct CTexture;

// The zoom blur that BlurSetup (0x459C0) works out for a frame and DrawScreenBlur draws.
struct SBlurParams
{
    CVec4 pos;                          // +0x00 view position + 10 * forward
    CVec2 centre;                       // +0x10 blur centre (0.5 +- offset)
    float scaleX, scaleY;               // +0x18
    float strength;                     // +0x20
    float time;                         // +0x24 g_audioTime when it was worked out
};

// The screen effects of one player's view, with the defaults InitBlurView gives them (0xA0 bytes at graphics manager +0x1D0 and
// +0x270; g_graphicsManager.m_currentBlurView is the one of the current view). The part up to the mask is the speed blur: in the race
// SetupBoostFx (score/boostfx.cpp) works it out each frame, in the menus FeEndView sets it; FeViewDrawPasses (render/water.cpp) draws it.
struct SBlurView
{
    float          centreX, centreY;    // +0x00 centre of the mask, 0.5 = middle of the screen; steering shifts the first
    float          sizeW, sizeH;        // +0x08 size of the mask (about 0.45 at speed)
    float          tapX, tapY;          // +0x10 distance of the samples (about 0.985)
    float          f18;                 // +0x18 1.0; no reader found
    float          strength;            // +0x1C 0..1, by the car's speed
    CVec4          dir;                 // +0x20 the car's direction; how far it turns from the last one shifts the centre
    bool           oneQuad;             // +0x30 blur with one quad over the whole picture. In the race set when the ground under the
                                        // car has flag 0x200 (reverb: probably a tunnel) or 0x2000
    char           pad31[0x40 - 0x31];
    CTexture      *mask;                // +0x40 "radialblurmask"
    char           pad44[0x50 - 0x44];
    float          bloom[4];            // +0x50 the `view` of RenderBloom and CompositeView (render/water.cpp); [2] is how much of the
                                        // last frame's bloom stays, more in a boost
    SBlurParams    blur;                // +0x60
    float          fogEnd;              // +0x90 the environment's, each frame
    float          f94;                 // +0x94 0
    float          f98;                 // +0x98 1.0
};
typedef char CheckSize_SBlurView[sizeof(SBlurView) == 0xA0 ? 1 : -1];

#endif
