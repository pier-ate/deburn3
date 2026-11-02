// Stand-ins for race_001's callees outside the TU.
#include "race/flowrecord.h"
#include "race/playerflow.h"
#include "game/raceobj.h"
#include "common/pin.h"
#include "common/conv.h"
#include "common/align.h"
#include "fx/fxtypes.h"
#include "game/racers.h"
#include "core/matrix.h"
#include "render/water.h"
#include "common/xmmparam.h"

#include "core/vec4.h"
#include "core/vec2.h"
static void (*volatile g_fp)();
CVec4 *volatile g_vecEsc;
CVec2 *volatile g_vec2Esc;
CVec4 *volatile g_vec4Esc77;
volatile int g_sink2;
volatile float g_fsink, g_fsinkA;
int (*volatile g_replayModeSlot)(void *mode);

// 0x17310 CB3Game::IsShowingReplay: this=EAX, ret AL.
bool CB3Game::IsShowingReplay()
{
    ALIGN_NEED();
    CLink *cur = current;
    if (!cur)
        return false;
    CB3GameMode *m = cur->mode;
    if (!m)
        return false;
    if (g_replayModeSlot(m) == 6)
        return true;
    if (g_replayModeSlot(m) == 3)
        return true;
    if (g_replayModeSlot(m) == 4)
        return true;
    if (g_replayModeSlot(m) == 5)
        return true;
    return false;
}

// 0x162440: plain cdecl, two stack args.
bool Func_162440(const CVec4 &p, int v)
{
    g_sink2 = (int)&p;
    g_sink2 = v;
    g_fp();
    return g_sink2 != 0;
}
PIN_FUNC(Func_162440);

// 0x175570: ECX unused, id in EDX, idx and ctx on the stack, ret 8 (a plain __fastcall: pinned).
CKeyHandle * __fastcall KeyLookupP(unsigned short *idxHint, unsigned id, unsigned short *idx, CKeyCtx *ctx)
{
    *idx = (unsigned short)id;
    g_sink2 = (int)ctx;
    g_fp();
    return (CKeyHandle *)ctx;
}
PIN_FUNC(KeyLookupP);

// 0x164080: decompiled in race_001.cpp (mvploop78).

// 0x1659A0: this=ESI, dt on the stack, ret 4. (The real body is in race_001.cpp under B3_MVP: harness-visible it
// moves this to EBX and costs Update 0x165940 its match, p474_mix; its callee stand-ins are in race_001.timer.cpp.)
void CFlowPartState::Func_1659A0(float dt)
{
    CONV_STACK(dt);
    CVec2 v(1.0f, 2.0f);
    g_vec2Esc = &v;
    g_fp();
    g_fsinkA = dt + m_18;
    g_fp();
    g_fsinkA = m_1C;
}

// 0x165FA0 and 0x1664E0: decompiled in race_001.cpp (mvploop77, mvploop79). 0x1662A0 is decompiled too,
// but only under B3_MVP: harness-visible it costs Update 0x165940 its match (see race_001.cpp).
// 0x1662A0 (and esp,-16): this=EAX, p on the stack, ret 4.
__declspec(noinline) bool CFlowPartState::Func_1662A0(void *p)
{
    g_sink2 = (int)this;
    CONV_STACK(p);
    CVec4 v;
    v.x = (float)(int)p;
    g_vec4Esc77 = &v;
    g_fp();
    return g_sink2 != 0;
}
// p553: the real body harness-visible: 18/41 (Update 0x165940 lost; this arrives in EDI direct, p/cur registers swapped).

// 0x15B170: dst=EAX, snapshot=ECX; keeps EAX.
void CFlowSnapshot::Apply(void *dst)
{
    *(int *)dst = 0;
    g_sink2 = 1 << (int)this;
}

// 0x167CE0: this in ESI, what on the stack, ret 4.
void CPlayerFlow::Func_167CE0(int what)
{
    CONV_STACK(what);
    g_fp();
    g_sink2 = m_b70;
    g_sink2 = m_b80 + what;
}

// 0x17E150: state=EAX, car=ECX (shift count busies ECX at entry; integer-only, XMM registers untouched).
void BreakerAddHit(C_vt_003B122C *state, char *car)
{
    g_sink2 = (int)state;
    g_sink2 <<= (int)car;
}

// 0x1942F0 (b=EDI, a=ESI; bool in AL). The original leaves XMM4/XMM5 alone: the opaque calls here are
// integer-only helpers that LTCG can see (no XMM clobber).
// esc203: the game's leaf body (no calls, XMM0 only); the older IntTouch stand-in built with no register
// params at all (standinaudit --conv DIFF: build regs[-], orig regs[esi edi]).
bool RacerAhead(CRaceProgress *b, CRaceProgress *a)
{
    int half = g_raceState.numSplits / 2;   // 0x73A188
    int d = b->split - a->split;
    if (d == 0) {
        if (b->splitFrac > a->splitFrac)
            return true;
        if (a->splitFrac > b->splitFrac)
            return false;
        return *(*(char **)((char *)b + 0xC8) + 0x19BC) > *(*(char **)((char *)a + 0xC8) + 0x19BC);
    }
    if (g_raceState.pointToPoint)       // 0x73A198
        return d > 0;
    if (d > 0)
        return d < half;
    if (d < 0 && d >= -half)
        return false;
    return true;
}

// 0x162EF0 CCamCtl::Select (this=ESI, s=EAX): copy of the matched body (src/camera/cameratuning.cpp) with
// its Emit stand-in (0x162F60, ctl in ESI), so `this` takes the same register.
#include "camera/cameratuning.h"
CMatrix *volatile g_ctlEsc;
void Emit(CCamCtl *ctl, CShotSubject *s, const CVec4 *pos)
{
    CONV_STACK(pos);
    CONV_STACK(s);
    g_ctlEsc = (CMatrix *)ctl;
    g_sink2 = *(int *)ctl;
    g_fp();
    g_fsink = pos->x;
    g_sink2 = (int)s;
    g_sink2 = *(int *)ctl;
}
static inline CVec4 SubjectPos(const CShotSubject *s)
{
    if (0.1f > s->m_timer) {
        CVec4 r;
        r.v = s->m_live->m_pos.v;
        return r;
    }
    return s->m_cached;
}
void CCamCtl::Select(CShotSubject *s)
{
    CVec4 pos = SubjectPos(s);
    Emit(this, s, &pos);
}

// 0x40AE0 NormaliseLook: matrix on the stack, ret 4.
// esc186: the real leaf body plus asm clobbers of XMM3-7 (score-neutral against the old g_fp stand-in); the real
// body alone cost 0x166790 375->399, an asm-clobber stand-in without the copy 0x165750/0x165840 8->16.
#define NORMALISELOOK_XMM_CLOBBER
#include "render/normaliselook_real.h"

static void __fastcall FSinkFS(int a, int b) { g_sink2 = a; g_sink2 = b; }
static void (__fastcall *volatile g_fsinkFS)(int, int) = FSinkFS;
// 0x159E80: ECX = 1, EDX = position, XMM0 = fov, the other 13 dwords on the stack, ret 0x34.
struct CFlowShotCtl;
void __fastcall FlowShotSetup(int one, const CVec4 *pos, float fov, CMatrix *out, int six, CFlowEntry *e,
                              float a, float b, float c, float d, CFlowShotCtl *ctl, CMatrix *look,
                              int x74, int idx, bool one1, bool one2)
{
    ALIGN_NEED();
    CONV_STACK(out); CONV_STACK(six); CONV_STACK(e); CONV_STACK(a); CONV_STACK(b); CONV_STACK(c); CONV_STACK(d);
    CONV_STACK(ctl); CONV_STACK(look); CONV_STACK(x74); CONV_STACK(idx); CONV_STACK(one1); CONV_STACK(one2);
#ifndef FLOWSHOT_OLD
    // esc127: like the game's body (0x159E80), store `one` (ECX) and copy the look matrix and *pos (EDX) into
    // out before the opaque call, so the callers' CVec4 temporary / look stores are read (esc122).
    char *o = (char *)out;
    *(int *)(o + 0xCC) = 1 << one;   // shift count: pins one to ECX (a plain store swaps one/pos to EDX/ECX)
    *(float *)(o + 0xB0) = fov;
    *(float *)(o + 0xC0) = fov + 1.0f;
    *(int *)(o + 0x90) = ((const int *)pos)[0];
    *(int *)(o + 0x94) = ((const int *)pos)[1];
    *(int *)(o + 0x98) = ((const int *)pos)[2];
    ((CVec4 *)o)[0].v = ((const CVec4 *)look)[0].v;
    ((CVec4 *)o)[1].v = ((const CVec4 *)look)[1].v;
    ((CVec4 *)o)[2].v = ((const CVec4 *)look)[2].v;
    ((CVec4 *)o)[3].v = ((const CVec4 *)look)[3].v;
    g_fp();
    *(int *)(o + 0xA0) = 0;     // out used after the call, as in the game (out in EDI)
#else
    g_fsink = fov;
    g_fsinkA = fov + 1.0f;
    g_fsinkFS(one, (int)pos);
    g_fp();
#endif
}

// 0x175570 with its real signature (idxHint in ECX unused by the callee, id in EDX, ret 8).
CKeyHandle * __fastcall KeyLookup(unsigned short idxHint, unsigned id, unsigned short *idx, CKeyCtx *ctx)
{
    *idx = (unsigned short)id;
    g_sink2 = (int)ctx;
    g_fp();
    return (CKeyHandle *)ctx;
}
PIN_FUNC(KeyLookup);

// 0x166790: decompiled in race_001.cpp (mvploop78).

// 0x164AD0 query callback: decompiled in race_001.cpp (mvploop79).

// 0x164DB0: this=ESI (a direction), two stack args, ret 8, result in XMM0.
// 0x159D60 CCamRig::Start: this on the stack, mode=EAX, owner=ECX, pos=EDX, five more stack args, ret 0x18; 8-aligned frame.
#include "camera/C_vt_003A93D0.h"
// esc353: still two register params here (pos pushed) whatever the body: field stores like the real
// body, `this` live across the call, no `this` use, ALIGN_NEED on/off, an aligned local, `a` unpinned;
// without CONV_STACK_THIS LTCG gives this=ESI, mode=EAX, owner=ECX (pos still on the stack).
void CCamRig::Start(CRigOwner *owner, int mode, const CVec4 *pos, int a, float f, int b, int c, bool flag)
{
    CONV_STACK_THIS();
    CONV_STACK(a);
    CONV_STACK(f);
    CONV_STACK(b);
    CONV_STACK(c);
    CONV_STACK(flag);
    ALIGN_NEED();
    g_sink2 = mode;
    g_sink2 = *(int *)owner;
    g_fsink = pos->x;
    g_fp();
    g_sink2 = a + b + c + flag;
    g_fsink = f;
}

// (0x164DB0 is now decompiled in race_001.cpp; its data:)
struct SFlowSlot { void *m_entity; int m_04; char m_disabled; char pad09[7]; };
SFlowSlot g_flowSlots[20];
unsigned char g_flowSlotCount;
float g_flowReachSqA, g_flowReachSqB;

// 0x1B0820 SphereTest: node=EAX, query=ESI, out buffer on the stack (caller-pop).
volatile int g_stRet;
int SphereTest(SSphereNode *node, const CVec4 *query, SSphereHit *out)
{
    CONV_STACK(out);
    g_sink2 = (int)node;
    g_fp();
    g_sink2 = (int)query;
    g_fp();
    out->a.x = query->x;
    return g_stRet + (int)query;
}

// 0x1BF6E0 / 0x1BF640: copies of the matched bodies (src/cg1/render2d/render2d_001.cpp).
void CSphereQueryTree::Visit(SSphereNode *node, int mode)
{
    SSphereHit box;
    int result = mode;
    if (mode == 1) {
        result = SphereTest(node, m_query, &box);
        if (result == 0)
            return;
    }
    if (node->m_numChildren == 0) {
        m_callback(node, result, &box, m_ctx);
        return;
    }
    for (SListLink *l = node->m_children.m_next; l != &node->m_children;) {
        SSphereNode *child = (SSphereNode *)((char *)l - 0x14);
        l = l->m_next;
        Visit(child, result);
    }
}

void CSphereQueryTree::Query(const CVec4 *query, SphereQueryFn fn, void *ctx)
{
    SSphereHit box;
    m_query = query;
    m_callback = fn;
    m_ctx = ctx;
    for (SListLink *l = m_roots.m_next; l != &m_roots; l = l->m_next)
        Visit((SSphereNode *)((char *)l - 0x14), 1);
    for (SListLink *l = m_pending.m_next; l != &m_pending; l = l->m_next) {
        SSphereNode *leaf = (SSphereNode *)((char *)l - 0x14);
        int result = SphereTest(leaf, m_query, &box);
        if (result)
            m_callback(leaf, result, &box, m_ctx);
    }
}

// 0x1AF280 BuildFrustumPlanes: cam=ECX, window=EDX, out/offset/near/far on the stack (caller-pop).
#include "cg1/frustum.h"
// esc314: a pinned __fastcall sink homes cam=ECX, window=EDX (esc293); without it window took EAX.
static void __fastcall BuildFrustumPlanesRegs(const CMatrix *cam, const CVec2 *window)
{
    g_fsinkA = 0.0f - window->x;
    g_fsink = cam->row[0].x;
}
void *volatile harness_pin_BuildFrustumPlanesRegs = (void *)&BuildFrustumPlanesRegs;
void BuildFrustumPlanes(CFrustumPlanes *out, const CMatrix &cam, const CVec2 &window, const CVec2 &off,
                        float nearDist, float farDist)
{
    CONV_STACK(out);                    // esc203: out on the stack as in the game (+4)
    CONV_STACK_ASM(off);
    ALIGN_NEED();
    BuildFrustumPlanesRegs(&cam, &window);
    g_fp();
    out->m_far.x = nearDist;
    out->m_far.y = farDist;
    out->m_near.x = off.x;
    out->m_near.y = off.y;
}

// 0x1645A0: decompiled in race_001.cpp (mvploop77).
volatile int g_sink3;

// 0x1BF0B0 CSphereTree::Update: this=EBX.
int g_updArr[8];
int g_updN;
void CSphereTree::Update()
{
    g_fp();
    g_sink3 = m_numNodes;
    int *p = g_updArr;
    for (int n = g_updN; n; n--, p++) {
        g_fp();
        *p = n;
    }
    g_sink3 = m_numFree;
    g_sink3 = m_numLevels;
}

// 0x194400 CRaceProgress::GetLapProgress (score.cpp): the plain copy of LapProgress (R6e), real body.
float CRaceProgress::GetLapProgress()
{
    if (lapStart == -1.0f)
        return 0.0f;
    return LapDistance() - lapStart;
}
