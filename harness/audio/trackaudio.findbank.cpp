// 0x1C99D0 FindBankSound (id=EAX, bank and flags on the stack, ret 8): the real body (cg1/audio/audioengine).
// Tried (2026-10-26) to see whether it gives FindSound the game's id=EBX in this link: no change (FindSound
// still takes id on the stack), so it is off; to use it, define SOUNDCORE_OWN_FINDBANK both here and in
// the driver (before its soundcore.standins.h include).
#ifdef SOUNDCORE_OWN_FINDBANK
#include "audio/soundparams.h"
#include "audio/musicplayerdata.h"
#include "cg1/audioengine.h"
#include "cg1/cgsid.h"

extern "C" unsigned __int64 __stdcall func_00244A20(unsigned __int64 a, unsigned __int64 b);
CSound *__stdcall FindBankSound(void *bank, const CgsID *id, int flags)
{
    char *entries = (char *)bank;
    int count = entries[0x3A9];
    CgsID key = *id - func_00244A20(*id, 1600);
    if (!*id || !count)
        return 0;
    int lo = 0;
    int hi = count - 1;
    if (hi < 0)
        return 0;
    int mid;
    for (;;) {
        mid = (lo + hi) >> 1;
        CgsID e = *(CgsID *)(entries + mid * 16);
        CgsID ekey = e - func_00244A20(e, 1600);
        if (ekey < key)
            lo = mid + 1;
        else if (ekey > key)
            hi = mid - 1;
        else
            break;
        if (lo > hi)
            return 0;
    }
    if ((unsigned char)flags) {
        char name[16];
        unsigned char count2, base;
        CgsIDToTrimmedString(*(CgsID *)(entries + mid * 16), name);
        if (Base36DigitValue(name[11], (unsigned char *)&flags) && Base36DigitValue(name[10], &base)) {
            count2 = (unsigned char)flags;
            mid += (g_soundRandom.Int() + count2) % count2 - base + 1;
        }
    }
    return (CSound *)(entries + mid * 16);
}
#endif
