// CRT stand-ins for DrawRaceMessages (0x1A1E0), compiled without /GL so the caller treats them as opaque
// (callers must assume they clobber the SSE registers, like the original):
//  - ceil (0x243373): cdecl, the double argument on the stack, result in ST0;
//  - _ftol2 (0x244DF0): ST0 -> EDX:EAX (same stand-in as viewrender.ftol2.nogl.cpp).
extern "C" __declspec(naked) double ceil(double x)
{
    __asm
    {
        fld     qword ptr [esp + 4]
        ret
    }
}

extern "C" __declspec(naked) void _ftol2()
{
    __asm
    {
        fistp   qword ptr [esp - 8]
        mov     eax, [esp - 8]
        mov     edx, [esp - 4]
        xor     ecx, ecx
        ret
    }
}
