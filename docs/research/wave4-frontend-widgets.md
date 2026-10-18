
# Wave 4 W4D: front-end widgets (partial; session ended early)

Harness flags `/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL`. Per-function MATCH is harness evidence only.

| va | size | status | attempts | note |
|---|---|---|---|---|
| 0xB52A0 | 324 | MATCH | 4 | CFeBarSprite::Setup (CONV_STACK(edge), white CVec4 built before pos) |
| 0xB53F0 | 890 | NONMATCHING | 1 | bar draw callback, CVec2 temp order |
| 0xBEB10 | 107 | MATCH | 3 | CFeLobby::SlotIndex; index via `(char*)this + slot*12` row view |
| 0xBEB80 | 138 | MATCH | 1 | Init, Register(3) |
| 0xBF4C0 | 291 | MATCH | 1 | RefreshTargets (ClampF) |
| 0xBF5F0 | 500 | MATCH | 3 | Update; `CVec2 *p = &s->invSize; p[0]=..; p[1]=uv` fixed regalloc |
| 0xBF7F0 | 106 | MATCH | 1 | Slot0 |
| 0xBF860 | 628 | NONMATCHING | 5 | inlined root free tail: ecx/edx order |
| 0xBF650 | - | not a function | - | inside 0xBF5F0 (split correction) |
| 0xBEC10 | 2211 | deferred (>=0x600 is 1536; not attempted) | | |
| 0xD3860 | 530 | MATCH | 2 | FreeSprites; loop uses FreeInline |
| 0xD3A80 | 76 | MATCH | 2 | Release; out-of-line Free |
| 0xD3AD0 | 30 | NONMATCHING | 2 | extra `push ecx` (aligned callee Layout) |
| 0xD2C40 | 258 | NONMATCHING | 5 | needs aligned caller (0xD3590 not done) |
| 0xD3590,0xD3060,0xD2D50,0xD3590 | | not attempted | | |
| 0xB5A40 | 155 | NONMATCHING | 4 | Slot0 realigns because callee 0xB7E60 is aligned |
| 0xBFAE0 | 47 | MATCH | 1 | AtanDeg out-of-line copy |
| 0xBFB10 | 56 | MATCH | 1 | CVec4::operator-= (added to core/vec4.h) |
| 0xBFC40 | 107 | MATCH | 1 | Init |
| 0xC0020 | 54 | MATCH | 2 | SetSelection(CgsID, bool): CgsID is why args are on the stack |
| 0xC0060 | 32 | MATCH | 2 | param must be `int` (char/bool go to a register) |
| 0xC01E0 | 73 | MATCH | 1 | UnregisterValues via UnregisterValue inline |
| 0xC1270 | 45 | MATCH | 1 | StartFlash |
| 0xC12A0 | 169 | NONMATCHING | 5 | one swapped operand pair |
| 0xC1530 | 256 | NONMATCHING | 2 | vptr load scheduling |
| 0xC2DF0, 0xC2ED0, 0xC3260, 0xC32A0 | | NONMATCHING | 1 | C_vt_003AB4B8 first pass, conventions/inlining differ |

Totals: 16 matched / 28 attempted in 5 TUs (widgets_001, C_vt_003AB578, C_vt_003AB5C8, C_vt_003AB488, carstats, C_vt_003AB4B8 partial).
Not started: widgets_004/005/009(0xED6C0)/011/010/007/002, C_vt_003AB518/588/5B8/5D0/4C8/5A0/558/530/538/4D0/500, C_vt_003AC1B0, and the large functions listed above.

## Rules found
1. A caller gets `and esp,-8` + `push ecx` padding when its callee has an aligned (CVec2) frame without `and esp` (0xB5A40, 0xD3AD0, 0x693F0). Reproducing needs the real callee, not a stand-in.
2. A function can inline FeFree in loops and call 0x1C68C0 out of line elsewhere in the same TU; one `inline` definition inlines all sites. Added `CFeTexDict::FreeInline` (feheap.h) for loop sites.
3. `CgsID`/__int64 parameters explain "args on stack" (SetSelection). A `char` param used for a byte store is on the stack as `int` only.
4. Extra callers in a harness can change other functions' conventions (5C8 FreeSprites went this-on-stack); keep drivers minimal.
5. Escaping a global (`void *volatile` of its address) stops LTCG sinking its load past a call.
6. Float `+` operand order of a stack-homed float param cannot be controlled with `dt + x`; CONV_STACK loads dt first.

## Merge items
- include/core/vec4.h: added CVec4::operator-= (0xBFB10).
- include/frontend/feheap.h: CFeWidget::Register(int layers=5), CFeTexDict::FreeInline.
- C_vt_003AB5D8.h CFeSprite: split pad, added `float time` at +0x28.
- New headers: febar.h, felobby.h, C_vt_003AB578/5C8/488/4E8/4B8.h (widgetmgr.h now includes them; opaque classes removed).
- harness/frontend/widgets/widget_standins.h: FE_REAL_FREEROOT option (inline FeFreeRootSprite + node view).

## Proposed symbols.csv rows
0x000B52A0,CFeBarSprite::Setup,func,"this=esi edge=stack mid=edi ret 0x14",matched,src/frontend/widgets/widgets_001.cpp,
0x000BEB10,CFeLobby::SlotIndex,func,"this=ecx slot=eax",matched,src/frontend/widgets/C_vt_003AB578.cpp,
0x000BEB80,C_vt_003AB578::Init,func,"this=eax",matched,src/frontend/widgets/C_vt_003AB578.cpp,
0x000BF4C0,C_vt_003AB578::RefreshTargets,func,"this=edx",matched,src/frontend/widgets/C_vt_003AB578.cpp,
0x000BF5F0,C_vt_003AB578::Update,func,"this=ecx dt=stack ret 4",matched,src/frontend/widgets/C_vt_003AB578.cpp,
0x000BF7F0,C_vt_003AB578::Slot0,func,"thiscall ret 4",matched,src/frontend/widgets/C_vt_003AB578.cpp,
0x000D3860,C_vt_003AB5C8::FreeSprites,func,"this=ebx",matched,src/frontend/widgets/C_vt_003AB5C8.cpp,
0x000D3A80,C_vt_003AB5C8::Release,func,thiscall,matched,src/frontend/widgets/C_vt_003AB5C8.cpp,
0x000BFAE0,AtanDeg,func,"x=stack ret xmm0",matched,src/frontend/widgets/carstats.cpp,
0x000BFB10,CVec4::operator-=,func,"this=ecx o=stack ret=eax ret 4",matched,src/frontend/widgets/carstats.cpp,
0x000BFC40,CB3CarViewComponent::Init,func,"this=esi",matched,src/frontend/widgets/carstats.cpp,
0x000C0020,CB3CarViewComponent::SetSelection,func,"this=eax id,flag=stack ret 0xC",matched,src/frontend/widgets/carstats.cpp,
0x000C0060,CB3CarViewComponent::SetSlotFlag,func,"this=eax v=stack ret 4",matched,src/frontend/widgets/carstats.cpp,
0x000C01E0,CB3CarViewComponent::UnregisterValues,func,"this=stack slot=esi ret 4",matched,src/frontend/widgets/carstats.cpp,
0x000C1270,CB3CarViewComponent::StartFlash,func,"this=eax len=stack ret 4",matched,src/frontend/widgets/carstats.cpp,
