// The 1.0 that CVec4::Normalise (0x11640) and CVec4::NormaliseLength (0x2C0D0) divide by, for files that need a copy of such a
// body of their own. The game reads the krUnitScale of one particular file for each: app/carviewer.cpp's (0x3832AC) for Normalise and
// track/roaddebug.cpp's (0x386194) for NormaliseLength. Through these functions a copy does too, because the linker keeps each of them
// only once, as the first file that uses it has it, and kVec4One is that file's krUnitScale (core/vec4.h); the two files named use
// them at their end for that reason. Naming krUnitScale itself would read the copy's own file.
// Include it behind core/vec4.h.
#ifndef CORE_NORMALISEONE_H
#define CORE_NORMALISEONE_H

#include "core/vec4.h"

__forceinline __m128 NormaliseOne()
{
    return _mm_load1_ps(&kVec4One);
}

__forceinline __m128 NormaliseLengthOne()
{
    return _mm_load1_ps(&kVec4One);
}

#endif
