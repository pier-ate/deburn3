// _ftol2 (CRT, 0x244DF0) compiled without /GL (esc691; as render_006.ftol2.nogl.cpp): Render_Begin 0x38D10 calls
// it three times in the fog block. The default harness stub is seen through by LTCG.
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
