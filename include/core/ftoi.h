// FloatToInt: float to int, rounding towards zero like a cast, but in inline asm as in many places of the
// game (0x152B00, 0x159240, the skid colours at 0x3BCB4). A plain (int) cast gives other code.
#ifndef CORE_FTOI_H
#define CORE_FTOI_H

#pragma warning(push)
#pragma warning(disable : 4035)         // no return value: the asm leaves it in EAX
inline int FloatToInt(float f)
{
#if defined(_M_IX86) && _MSC_VER < 1400     // only this compiler may leave the result in EAX; the cast below is the same instruction
    __asm cvttss2si eax, f
#else
    return (int)f;
#endif
}
#pragma warning(pop)

#endif
