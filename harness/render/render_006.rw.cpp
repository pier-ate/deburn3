// Shared RenderWare stand-ins for FlushFlareB/FlushFlareA. RwXbSetVertexShader / RwXbSetPixelShader come
// native from render_006.rwshader.nogl.cpp: RW is not LTCG, and an IL copy got inlined into FlushFlareB
// once FlushFlareA (a second caller) was added (match_m13).
#define RW_STANDINS_NATIVE_SHADERS
#include "render/rw.standins.cpp"
