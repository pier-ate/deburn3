// Stand-ins for 0x17F7E0 CoronaFxDraw's callees and data (conventions from the brief's call sites).
#include "core/inobject.h"
#include "core/vec4.h"
#include "render/trails.h"
#include "render/graphicsmgr.h"
#include "world/environment.h"
#include "fx/screenflash.h"
#include "common/conv.h"

static void (*volatile g_cfClob)();
static volatile int g_cfSink[8];

// 0x2FFE0 CGraphicsManager::DrawScreenQuad: this=EAX, colour/mode on the stack, ret 8.
void CGraphicsManager::DrawScreenQuad(const CVec4 *colour, int mode)
{
    CONV_STACK(colour);
    CONV_STACK(mode);
    g_cfSink[0] = (int)this;
    g_cfClob();
    g_cfSink[1] = (int)colour + mode;
}
// 0x35A80 CParticleType::Update, 0x34130 CParticleType::DrawList, BeginTrails and EndTrails: the real bodies, lensflare.streak.cpp (h18b).
// 0x188750 CScreenFlash::Update: this=EAX.
void CScreenFlash::Update()
{
    g_cfSink[7] = (int)this;
    g_cfClob();
}

// esc330: 0x17F7E0's nine effect-pass callees had no definition, so /FORCE:UNRESOLVED sent all nine to one address
// (tools/foldaudit.py FOLD/CALL/unres). Opaque cdecl stand-ins (the game's are non-leaf, caller-pop), each with a
// distinct body so the linker's identical-COMDAT folding keeps them apart.
#include "render/glowpool.h"
#include "render/sparkpool.h"
void ResetEffectStates();
void ResetEffectStates()       { g_cfSink[2] = 12; g_cfClob(); }
void DrawGlowPool(CGlowPool *pool, C2DTexture *tex) { CONV_STACK(pool); CONV_STACK(tex); g_cfSink[3] = (int)pool + (int)tex; g_cfClob(); }
void BeginGlowSprites()     { g_cfSink[4] = 14; g_cfClob(); }
void EndGlowSprites()       { g_cfSink[5] = 15; g_cfClob(); }
void BeginSparks()             { g_cfSink[6] = 16; g_cfClob(); }
void DrawSparks(CSparkPool *pool) { CONV_STACK(pool); g_cfSink[7] = (int)pool; g_cfClob(); }
void EndSparks()               { g_cfSink[0] = 18; g_cfClob(); }

// The game globals 0x17F7E0 reads at raw addresses (per-view race flags stride 0xC50, the racers' bytes
// stride 0x27E0, the environment's light direction table).
// `struct`, as every header declares it (esc350: effectsmanager.h once said `class`, which decorated g_playerCar as PAV
// and left this definition unresolved: tools/unresaudit.py MANGLE).
struct CCarEntity;
#define g_flowFlagsC20 IN_OBJECT(g_game, 0x295a0, unsigned char (*)[])  // 0x004D0740 (lensflare.drv.cpp)
#define g_player1Crashing IN_OBJECT(g_world, 0x12d0ca, bool *)  // 0x0073BACA
#define g_playerCar IN_OBJECT(g_world, 0x12dc10, CCarEntity **)  // 0x0073C610
extern bool   g_trailsCrashing;           // 0x0045D190 (streaks.cpp)
extern bool   g_trailsLookingBack;            // 0x0045D191 (streaks.cpp)
#define g_aftermathTint IN_OBJECT(g_world, 0x144381, bool *)  // 0x00752D81
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_trailsCrashing, g_trailsLookingBack
// esc329: re-escaped g_aftermathTint (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_cfEscape[] = { &g_graphicsManager.m_coronaPassOn, g_flowFlagsC20, &g_player1Crashing, &g_playerCar, &g_aftermathTint };
