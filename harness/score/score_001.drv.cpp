// Harness driver for src/score/score_001.cpp: call sites shaped like the originals.
#include "score/boostbar.h"
#include "game/raceobj.h"

// Stand-ins for globals owned by other TUs.
CRaceObj g_race;                        // 0x004A71A0

// 0x17310 CRaceObj::IsShowingReplay (this=EAX, ret AL): the real body's shape (virtual calls).
class CReplayRules
{
public:
    virtual void V00(); virtual void V01(); virtual void V02(); virtual void V03();
    virtual void V04(); virtual void V05(); virtual void V06(); virtual void V07();
    virtual void V08(); virtual void V09(); virtual void V10(); virtual void V11();
    virtual void V12(); virtual void V13(); virtual void V14(); virtual void V15();
    virtual void V16(); virtual void V17(); virtual void V18(); virtual void V19();
    virtual void V20(); virtual void V21(); virtual void V22(); virtual void V23();
    virtual void V24(); virtual void V25(); virtual void V26(); virtual void V27();
    virtual void V28(); virtual void V29(); virtual void V30(); virtual void V31();
    virtual void V32(); virtual void V33(); virtual void V34(); virtual void V35();
    virtual int  S36();
    virtual int  S37();
};
bool CRaceObj::IsShowingReplay()
{
    if (!current)
        return false;
    CReplayRules *r = (CReplayRules *)current->mode;
    if (!r)
        return false;
    if (r->S36() == 6 || r->S37() == 3 || r->S37() == 4 || r->S37() == 5)
        return true;
    return false;
}

struct CBoostCaller
{
    char       pad[0x119C];
    CBoostBar  bar;                     // +0x119C
};

// 0x29e7e: lea esi,[edi+0x119c]; push [edi+0x11d0]; call  (fill the bar)
// 0x1946d9 etc: push value; call
extern "C" __declspec(dllexport) void HarnessEntry(CBoostCaller *r, float v)
{
    r->bar.m_full = true;
    r->bar.Add(r->bar.m_size);
    r->bar.Add(v);
}
