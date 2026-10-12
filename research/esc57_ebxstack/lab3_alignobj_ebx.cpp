// esc57 lab: an 8-aligned object in an ancestor takes EBX away as a parameter register (R11 extended).
// main() -> noinline Lab3Mid -> CSoundMgr::Func_1CA620 (0x1CA620) -> CListenerSet::Release (0x1CA220, this=EBX in
// the game). Build: compile this file and src/cg1/audio/audioengine.cpp with the game flags (/GL) and LTCG-link
// both into a DLL (build/agent_esc57/cc.py + sublink.py: /DLL /NOENTRY /OPT:NOREF /LTCG /FORCE:UNRESOLVED).
// Results (Release's convention):
//   no knob          regs[ebx]               (game shape)
//   /DK1 (CVec2)     stack[+4] ret 4         (EBX re-homed: push ebx; mov ebx,[esp+8])
//   /DK2 (_controlfp) regs[ebx]
//   /DK1 /DK2        stack[+4] ret 4
//   /DK4 (double)    regs[ebx]
#include <float.h>
#include "cg1/audioengine.h"
#include "audio/soundmgr.h"
#include "core/vec2.h"
#include "core/conv.h"

extern CSoundMgr g_soundMgr;
extern int g_lab3A;
int g_lab3A;

__declspec(noinline) void Lab3Mid()
{
    g_lab3A = 2;
    g_soundMgr.Func_1CA620();
    g_lab3A = 3;
}

extern "C" int main()
{
#ifdef K1
    CONV_ALIGN_OBJ();
#endif
#ifdef K2
    _controlfp(_PC_24, _MCW_PC);
#endif
#ifdef K4
    { double d = 0.0; (void)d; }
#endif
    Lab3Mid();
    return 0;
}
