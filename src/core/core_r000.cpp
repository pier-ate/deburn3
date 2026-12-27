// core_r000: the game's source file of row 0 of config/xcu/header_profiles.csv. Part of loadqueue.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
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
// No header that brings D3D8.h (q37x): the game has its tables (D3DDIRTYFROMTEXTURESTATE 0x3A8088 ..) behind the named constants, so they are a later file's.
// Those of the first file on the link line would stand in front of the constants.

typedef void *(__fastcall *PFNELEMENTCTOR)(void *);   // the element constructor: `this` in ECX (a __thiscall pointer type does not compile)

// FUNCTION: 0x00011000 VectorConstructorIterator (MATCH w58a: the loop advances the `first` parameter itself; a copy `char *p = first` loads first before the js and shifts the saved-register order, score 16)
// The compiler's `vector constructor iterator` (??_H@YGXPAXIHP6EPAX0@Z@Z): runs the element constructor over `count`
// elements of `size` bytes. In the game it is a COMDAT kept from the first object in link order (callers in game and
// non-/GL code), so it keeps the standard stdcall convention (four pushes, ret 0x10); tools/finallink.py generates
// the original for the whole-program link, this body only documents it and scores against the bytes.
void __stdcall VectorConstructorIterator(void *first, unsigned size, int count, PFNELEMENTCTOR ctor)
{
    while (--count >= 0) {
        ctor(first);
        first = (char *)first + size;
    }
}
