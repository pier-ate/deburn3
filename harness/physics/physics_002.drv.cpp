// Harness driver for src/physics/physics_002.cpp: call sites shaped like the originals.
#include "physics/partfx.h"
#include "audio/trackaudio.h"
#include "audio/ambientaudio.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/align.h"
#include "gamemodes/carparts.h"

static void (*volatile g_fp2)();
CTrackAudio g_trackAudio;                   // 0x0040F270
void *g_ambientBank;                        // 0x0040FAF0
int g_partSlotTable[8];                     // 0x003EBFAC
int g_partPairTable[8];                     // 0x003EBF8C
PIN_FUNC(Func_1293D0);
float g_breakerRandScale;                   // 0x0054F46C
float g_partWearHi, g_partWearLo;           // 0x005A8284, 0x005A82A4
void *volatile harness_escape[] = {&g_trackAudio};
volatile int g_sinkI;
CVec4 g_sinkV;
volatile int g_sinkP;

// PartPos's caller has an aligned frame (0x128d40: and esp,-16); keep that frame out of
// HarnessEntry, or the alignment mode reaches the 0x14ECB0 call chain and EBX is lost (see report esc1).
static __declspec(noinline) void CallPartPos(CPartFx *fx, int part, CVec4 *out)
{
    *out = fx->PartPos(part);               // 0x128d5a: push edi(this); mov edx,esi; lea eax,[..]
}

static __declspec(noinline) void CallAnchor(CPartFxEnd *fx, bool wide, CVec4 *out)
{
    *out = fx->PartAnchor(wide, false);
}
CVec4 g_dA, g_dB, g_dC, g_dOut;
float g_dF1, g_dF2;
static __declspec(noinline) void CallDyn(CPartDyn *p, float t, CVec4 *bounds, CVec4 *pa, CVec4 *pb, CVec4 *pc, int sel)
{
    p->Func_12C530(t);                      // 0x12e50c: push [edi+0x17c]; mov eax,edi
    if (p->Func_12F8E0((signed char)sel))   // 0x1247f3: movsx eax,byte; mov ecx,esi
        g_sinkI++;
    if (p->Func_12E450())                   // 0x12e52e: mov esi,edi; call; test al,al
        g_sinkI++;
    p->Func_12C5F0();                       // 0x12eb7c: mov esi,edi; call
    EdgeDots(pa, pb, pc, &g_dF1, &g_dF2);     // 0x12e665
    g_dOut = ClampToBounds(&g_dA, bounds);  // 0x129340 / 0x12dba6
    AddHit(p->m_150, p, &p->m_140, t);      // 0x12feba: edi = dir, esi = this
}

CMatrix g_p72m;
static __declspec(noinline) void CallP72(CPartFx *fx, int part, CVec4 *dir, float t, CVec4 *bounds, CMatrix *ma, CMatrix *mb)
{
    fx->MovePartClamped(part, dir, t, bounds);      // 0x12b07b: esi = part, edi = fx
    g_p72m = RotateAbout(ma, dir, mb);              // 0x12db24
}

CVec4 g_hullOut;
static __declspec(noinline) void CallHull(CPartHull *h, int a, int b, int c, int d)
{
    if (h->Func_1280C0(c, d, b, a))             // 0x128331: mov ecx,4; mov edx,8; push 6; push ebx
        g_sinkI++;
}
static __declspec(noinline) void CallPairs(CPartFx *fx, CPartDyn *dyn, int part)
{
    fx->Func_12E3A0(part);                  // 0x12ea96: mov ebx,edi (this); esi = part
    dyn->Func_12F820();                     // 0x12ba7: this=EDI
}

extern "C" __declspec(dllexport) void HarnessEntry(CPartFx *fx, int id, int part, float a, float t, CVec4 *out, int sel, int n, CPartDyn *dyn, CVec4 *bounds, CVec4 *pa, CVec4 *pb, CVec4 *pc)
{
    CallHull((CPartHull *)fx, id, part, n, sel);
    CallPairs(fx, dyn, part);
    CallDyn(dyn, t, bounds, pa, pb, pc, sel);
    CallP72(fx, part, pa, t, bounds, (CMatrix *)pb, (CMatrix *)pc);
    fx->MarkPart(id);                       // 0x129f97: esi = this, edi = id, both reused after
    g_fp2();
    g_sinkI += id;
    g_sinkP = (int)fx;
    CallPartPos(fx, part, out);
    CallAnchor((CPartFxEnd *)fx, n != 0, out);
    PosePart(fx, part);                     // 0x12926d: mov esi,3; call (edi = this)
    PosePart(fx, 0);
    g_sinkI += part;
    g_sinkP = (int)fx;
    ((CPartEffects *)fx)->FlashPart((CCarEntity *)out, part, a, t);   // 0x23d89: this=ESI, car=EAX
    for (int k = 0; k < n; k++) {           // 0x12b280: push edi; push ebx; mov ecx,4; mov eax,esi; call
        switch (sel) {
        case 0: fx->Func_12AD10(0, a, t); break;
        case 1: fx->Func_12ACC0(4, a, t); break;
        case 2: fx->Func_12AC00(4, a, t); break;
        case 3: fx->Func_12AC70(4, a, t); break;
        }
    }
}
// HARNESS-LINK: /d2:-inlT60
