// Stand-ins for CModelFx1::Update (0x17CBB0, src/fx/C_vt_003B122C.cpp): the debug-draw helpers of render/shadow.cpp
// (real bodies), the RW state caches, the shader-constant / RwXbDrawWithState stand-ins (physics_003) and
// CQuatPos::ToMatrix (real, app_001).
#include "../physics/physics_003.render.cpp"
#include "../physics/physics_003.shadowdeps.cpp"
#include "../assets/assets_004.app001.cpp"
#include "race/playerflow.h"

// g_playerFlows (0x004CFB20) as raw storage: CPlayerFlow is polymorphic.
extern "C" __declspec(align(16)) char g_playerFlowsStorage[2 * 0xC50];
__declspec(align(16)) char g_playerFlowsStorage[2 * 0xC50];
#pragma comment(linker, "/alternatename:?g_playerFlows@@3PAUCPlayerFlow@@A=_g_playerFlowsStorage")
CVec4 g_fxModelExtent;                  // 0x00415EC0
CVec4 g_fxModelColour;                  // 0x00415EF0
CVec4 g_fxModel2Colour;                 // 0x00416010
bool g_752D81;                          // 0x00752D81
struct SModelFxUV { float u, v; };     // as in src/fx/C_vt_003B122C.cpp
extern SModelFxUV g_fxModelUV[];              // 0x00415ED0
extern SModelFxUV g_fxModelUV2;                // 0x004A3ED0
extern float g_debugQuadAlpha;                 // 0x004A1D34
