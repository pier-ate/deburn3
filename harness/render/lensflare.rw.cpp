// Shared RenderWare stand-ins for DrawSunForReflections/TestSunSeen. RwXbSetVertexShader / RwXbSetPixelShader come
// native from lensflare.rwshader.nogl.cpp: RW is not LTCG, and an IL copy got inlined into DrawSunForReflections
// once TestSunSeen (a second caller) was added (match_m13).
#define RW_STANDINS_NATIVE_SHADERS
#include "render/rw.standins.cpp"
