// Callees of FixupLoadedModel (0x310F0): the real CPackedTexture::Fixup (needs the real d3d8ltcg.lib, linked
// by the driver) and the real CEngineSoundCfg::Relocate (this in EDI).
#include "cg1/packedtexture.h"
#include "audio/enginesoundcfg.h"
#include "../../src/cg1/render2d/packedtexture.cpp"
#include "../../src/audio/enginesoundcfg.cpp"
