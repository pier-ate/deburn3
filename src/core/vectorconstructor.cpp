// The first source file of the game. All that is left of it are the constants of its headers and a helper of the compiler.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
// No header that includes D3D8.h may stand here: its tables (D3DDIRTYFROMTEXTURESTATE 0x3A8088 on) would then lie in front of the
// constants.

typedef void *(__fastcall *PFNELEMENTCTOR)(void *);   // the element constructor: `this` in ECX (a __thiscall pointer type does not compile)

// FUNCTION: 0x00011000 VectorConstructorIterator
// The compiler's own helper for arrays of objects (??_H@YGXPAXIHP6EPAX0@Z@Z): runs the constructor over `count` elements of
// `size` bytes. The compiler writes the real one; this body only shows what it does. It must be __stdcall.
void __stdcall VectorConstructorIterator(void *first, unsigned size, int count, PFNELEMENTCTOR ctor)
{
    while (--count >= 0) {
        ctor(first);
        first = (char *)first + size;
    }
}
