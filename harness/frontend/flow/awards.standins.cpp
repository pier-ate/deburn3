// Stand-ins for the callees of ShowNextAwardTakedowns (0x64BD0) that this unit's link has no definition for: NextNewTarget
// (0x627B0), NextNewTargetGroup (0x62830), NextNewSignature (0x62880), NextNewSeries (0x62A10) and CB3AwardPresentationPage::Show
// (esc251: ported from decompdecomp's live harness).
#include "frontend/raceresults.h"
#include "frontend/screenmgr.h"
#include "common/conv.h"

static void (*volatile g_snClob)();
static volatile int g_snSink[16];
static volatile int g_snN[16];

// 0x627B0 NextNewTarget: req and cur on the stack, plain=AL, key=EDI (callee-pop, ret 8).
int __stdcall NextNewTarget(CFrontEndRequest *req, int cur, int key, bool plain)
{
    CONV_STACK(req);
    CONV_STACK(cur);
    int v = g_snSink[7];        // esc77: a busier local takes ESI, so key keeps EDI
    g_snSink[0] = plain;
    g_snSink[3] = key;
    g_snClob();
    g_snSink[1] = (int)req + key;
    g_snSink[2] = cur;
    g_snSink[7] = v;
    g_snSink[8] = v;
    g_snClob();
    g_snSink[9] = v;
    g_snSink[3] = key;
    return g_snSink[1];
}

// 0x62830 NextNewTargetGroup, 0x62880 NextNewSignature, 0x62A10 NextNewSeries: plain=AL, req=ESI, cur=EDI (cdecl).
// esc372: the matched read-only bodies of all these callees (NextList*, NextNewTarget, FindCarOfClass, GetCarId)
// were neutral for 0x64BD0/0x655A0/0x65BF0 (15 each, a register choice); kept the old forms.
#define NEXTLIST_BODY(base)                         \
    g_snN[base] = plain;                            \
    g_snClob();                                     \
    g_snN[(base) + 1] = *(volatile int *)req;       \
    g_snClob();                                     \
    *(volatile int *)req = g_snN[(base) + 2];       \
    g_snN[(base) + 3] = cur;                        \
    g_snClob();                                     \
    g_snN[(base) + 1] = *(volatile int *)req;       \
    return g_snN[(base) + 2] + cur;
int NextNewTargetGroup(CFrontEndRequest *req, int cur, bool plain) { NEXTLIST_BODY(0) }
int NextNewSignature(CFrontEndRequest *req, int cur, bool plain) { NEXTLIST_BODY(4) }
int NextNewSeries(CFrontEndRequest *req, int cur, bool plain) { NEXTLIST_BODY(8) }

// CB3AwardPresentationPage::Show: this=EAX, index=ESI, bool result.
bool CB3AwardPresentationPage::Show(int index)
{
    g_snSink[4] = (int)this;    // this only before the calls (EAX), index across them (ESI)
    g_snClob();
    g_snSink[5] = index;
    g_snClob();
    g_snSink[6] = index;
    return true;
}
