// The settings of the 24 types of particles: smoke, fire, dust, glass, debris (CParticleDef, render/trails.h; the particles are in streaks.cpp).
#include "core/consts/barrier.h"
#include "core/consts/mathconsts.h"
#include "core/consts/unitscale.h"
#include "core/consts/smallranges.h"
#include "render/trails.h"

// The file's own constants, in the game's order (0x386C90): the numbers in the last three columns of the table below (CParticleDef::f74, f78, f7C),
// where the last two have 1, 0.8 or 0.6 in nearly every row as a pair. The names are ours.
const float krParticleF74      = 0.5f;
const float krLargeParticleF78 = 1.0f;
const float krLargeParticleF7C = 1.0f;
const float krMiddleParticleF78 = 0.8f;
const float krMiddleParticleF7C = 0.8f;
const float krSmallParticleF78 = 0.6f;
const float krSmallParticleF7C = 0.6f;

// Keeps the constants in the file, like the headers' inline functions: the table has the numbers.
inline float UnplacedConstants68(float r)
{
    return r * krParticleF74 + r * krLargeParticleF78 + r * krLargeParticleF7C + r * krMiddleParticleF78 + r * krMiddleParticleF7C + r * krSmallParticleF78
         + r * krSmallParticleF7C;
}

// Read by CParticleType::Init. The compiler does not fold a product with krUnitScale, so everything behind the first one is filled at
// start-up (0x25EE20).
CParticleDef g_particleDefs[24] = {                                         // 0x004182A0
#include "streakdefs.inc"
};
