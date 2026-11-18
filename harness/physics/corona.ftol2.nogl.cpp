// _ftol2 (CRT, 0x244DF0) compiled without /GL, like the original (see harness/hud/C_vt_003AB374.ftol2.nogl.cpp):
// LTCG cannot see into it, so callers assume it clobbers the SSE registers and EAX/ECX/EDX (it leaves ECX zero).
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
