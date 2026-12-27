// _ftol2 (CRT, 0x244DF0) compiled without /GL, like the original (see harness/hud/scorelist.ftol2.nogl.cpp): the
// callers keep their values in callee-saved registers across it (CFeBarSprite::Setup's this=ESI, outer=EDI).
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
