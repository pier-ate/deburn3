// The screen effects of one view: the speed blur, the bloom and the radial blur (src/render/viewsetup.cpp sets them up).
#ifndef RENDER_BLURVIEW_H
#define RENDER_BLURVIEW_H

#include "core/vec2.h"
#include "core/vec4.h"

class CGtTexture;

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
// SetupBoostFx (score/boostfx.cpp) works it out each frame, in the menus FeEndView sets it; DrawSpeedBlur (render/viewrender.cpp) draws it.
struct SBlurView
{
    float          centreX, centreY;    // +0x00 centre of the mask, 0.5 = middle of the screen; a car that turns shifts the first
    float          sizeW, sizeH;        // +0x08 size of the mask: 1 for a standing car, 0.45 at speed
    float          tapX, tapY;          // +0x10 factor of the distance between the samples (0.985 to 0.995)
    float          f18;                 // +0x18 1.0; no reader found
    float          strength;            // +0x1C 0..1, by the car's speed
    CVec4          dir;                 // +0x20 the car's direction in the last frame; the bumper view works out the centre from it
    bool           oneQuad;             // +0x30 the mask covers the whole picture; else only the lower half, and the upper half is
                                        // blurred evenly. True in the menus; in the race when the ground under the car has flag 0x200
                                        // (reverb: probably a tunnel) or 0x2000
    char           pad31[0x40 - 0x31];
    CGtTexture      *mask;                // +0x40 "radialblurmask"
    char           pad44[0x50 - 0x44];
    float          bloom[4];            // +0x50 the `view` of RenderBloom and CompositeView (render/viewrender.cpp), set by SetupBoostFx:
                                        // [0] the track's threshold, which nothing reads (RenderBloom always takes 0.75), [1] the
                                        // track's intensity, [2] how much of the last frame's bloom stays, more at speed
    SBlurParams    blur;                // +0x60
    float          fogEnd;              // +0x90 the environment's, each frame; no reader found for this one and the next two
    float          f94;                 // +0x94 0
    float          f98;                 // +0x98 1.0
};
typedef char CheckSize_SBlurView[sizeof(SBlurView) == 0xA0 ? 1 : -1];

#endif
