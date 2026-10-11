// _ftol2 (CRT, 0x244DF0) compiled without /GL: callers must assume it clobbers the SSE registers,
// like the original, instead of seeing through a naked LTCG function. (Same stand-in as
// harness/world/trafficmodels.ftol2.nogl.cpp; FeViewPassA 0x41480 converts the blur strength with it.)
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
