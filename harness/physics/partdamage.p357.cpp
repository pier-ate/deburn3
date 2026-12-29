// Stand-ins and data for 0x12BEB0 / 0x12C860 (SCarPartFx::UpdateFlyingBitsBones, UpdatePartStates), batch p357_phys.
#include "core/consts/randomconsts.h"
#include "game/b3game.h"
#include "core/random.h"
#include "core/vec4.h"

// 0x48760 CRandom::Float (this=EAX, result on x87): leaf.
// The game's Float writes the generator state, so this is the real body (w24a: replaces the esc372 read-only leaf;
// 0x12C860 stays 1017 and 0x12E4D0 251 either way, 0 changed / 0 lost).
extern inline __declspec(noinline) float CRandom::Float() { return (float)Int() * krRandomIntToUnit; }
