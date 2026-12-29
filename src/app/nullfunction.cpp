// The empty function.
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "game/input.h"

// FUNCTION: 0x00020cd0
// The one copy of all empty functions of the game: the linker folds functions with the same code into the first of them. 11 calls lead
// here, two from the game's code and nine from RenderWare, and it stands in tables of functions and as a callback that does nothing.
void NullFunction()
{
}
