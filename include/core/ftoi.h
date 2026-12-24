// Float to int through an inline-asm `cvttss2si eax, f`: the argument is named in the asm, so it
// is stored to its stack slot and converted from memory, and the result is always EAX (a caller
// moves it on). 65 of the game's ~110 memory-operand cvttss2si are `eax, [esp+N]` (0x152B00,
// 0x159240, the skid colour conversions at 0x3BCB4..). A plain (int) cast converts from XMM.
// TODO(merge): belongs in core/maths.h next to the other asm helpers.
#ifndef CORE_FTOI_H
#define CORE_FTOI_H

#pragma warning(push)
#pragma warning(disable : 4035)         // no return value: the asm leaves it in EAX
inline int FloatToInt(float f)
{
#if defined(_M_IX86) && _MSC_VER < 1400     // g6: the result left in EAX is VC 7.1's; the cast is the same instruction
    __asm cvttss2si eax, f
#else
    return (int)f;
#endif
}
#pragma warning(pop)

#endif
