// Stand-ins and data for 0x12BEB0 / 0x12C860 (CPartDyn::Func_12BEB0, Func_12C860), batch p357_phys.
#include "game/raceobj.h"
#include "core/random.h"
#include "core/vec4.h"

CVec4 g_partAngleAxis0 = CVec4(_mm_set_ps(0, 0, 0, 1));   // 0x0040AF60
// 0x48760 CRandom::Float (this=EAX, result on x87): leaf.
// esc372: the game's Float writes the generator state; the matched body (`(float)Int() * kRandScale`) traded
// 0x12C860 1021 -> 1017 against 0x12E4D0 654 -> 657, so the read-only leaf stays.
extern inline __declspec(noinline) float CRandom::Float() { return (float)(unsigned)a * 2.3283064e-10f; }
