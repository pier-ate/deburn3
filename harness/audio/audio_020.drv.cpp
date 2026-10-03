// Harness driver for src/audio/audio_020.cpp.
#include "audio/musicplayerdata.h"

CMusicPlayer g_musicPlayer;
char g_path[64];

extern "C" __declspec(dllexport) int HarnessEntry(CMusicPlayerImpl *p, CgsID track)
{
    int r = 0;
    if (p->Func_1538D0())               // 0x154EFF (this=EAX)
        r++;
    r += p->Func_153580();              // 0x154C3B
    if (p->Func_153890())               // 0x154BD0 (this=ECX)
        r++;
    p->Func_1532D0();                   // 0x15477A
    p->ReleaseHandle();                 // 0x154998 (this=EDI)
    ((CMusicPlayer *)p)->Func_1552E0(); // 0x14AD9 (this pushed)
    ((CMusicPlayer *)p)->Func_1553D0(); // 0x153E05 (this=ECX)
    BuildTrackBankPath(track, g_path);  // 0x15567D
    return r;
}
