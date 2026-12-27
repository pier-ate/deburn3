// Stand-in callees for src/hud/pos.cpp (shared definitions in hud_standins.h; GetAlignPos in the shape of the real
// body, which clobbers XMM0 only: it stands in src/hud/hudmanager.cpp).
#define HUD_ANCHORPOS_SRC_SHAPE
#include "hud_standins.h"
