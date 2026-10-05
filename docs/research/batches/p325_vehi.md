p325_vehi report
va | size | status | attempts | note
0x0010AC20 | 0x5EA | NONMATCHING | 7 | CollideHulls (src/vehicle/vehicle_004.cpp). Structure/ops agree (in-body asm transform loops, out-of-line CMatrix*, TransformPoint, Normalise, ClipSegmentsToPlanes, ClipRayToPlanes). Differs: frame 0xfd8 vs 0xff8, hull/matrix pointer locals loaded in a different order, CMatrix products go straight into relA/relB where the game builds a temp at [ebp-0x130] and copies with 4 movaps.
0x0010FCE0 | 0x594 | NONMATCHING | 6 | SegmentSegmentDistance (src/vehicle/surfaces.cpp). Same ops/frame (0x3c EBP, no and esp with ALIGN_PROVIDER in the driver) and tail; stack-slot/XMM roles of d1/d2 temporaries differ (game d1.x=XMM2,d1.y=XMM1,d2=XMM5/XMM3, return temp at -0x38). Permuter candidate.
0x00109EA0 | 0x59B | not-attempted | 0 | out of the tool-call budget (CVtCar::Func_109EA0, no src yet)
0x00110AF0 | 0x631 | not-attempted | 0 | out of budget. Notes below decode the body for the next agent.

0x110AF0 decode (world=EBP stdcall ret 8: world, ctx): (1) slots at +0x70 (0x30 each, count +0x1CB70): type!=5 -> InitCrashSlot(slot). (2) sort list at +0xE5F0 (8-byte entries: float key, short slot @+4, byte isStart @+6), count +0x1CB74: key = isStart ? slot.x0(+0x10) : slot.x1(+0x20); qsort(list, n, 8, CompareFloatsDescending 0x110AD0). (3) sweep and prune: pairCount (+0xE9C90)=0; active short[] on stack; start event: for each active b: overlap on slot+0x28/+0x18 (z1>z0 both ways) and slot+0x24/+0x14, pairCount<0x100 and CanSlotsInteract(&slotB+0x70.. esi=b, edi=a) -> pair record at +0xE6C90+n*0x30: +0x24=slot*[Min idx], +0x28=slot*[Max idx] (calls to Min 0x114E0 / Max 0x11510 out of line), then append; end event: find+memmove (rep movsw). (4) per slot IsCar: obj=slot.obj; if (!obj->+0x20E || type==7) if(!slot.dirty) obj->vcall[4](); obj->+0x211=0. (5) for pairs: 0x111CD0(eax=record, push world) [NOT decompiled; the pack mislabels it Func_10E690]. (6) zero byte at +0x1DED3 (stride 0x4AD0, count +0xE6C80), +0x27473 (0x1580, +0xE6C84), +0x2DFF3 (0x1560, +0xE6C88), and ptr[i]+0x1353 for ptrs at +0xE6B80 (count +0xE6C8C). (7) BuildNearLists(esi=world); 0x10D1C0(push 0x64ACE8, push ctx) [a stdcall ret 8 fn; the pack's "Func_10CD10" label is the callee inside it]. (8) vcall[0](ctx) for each object in pools +0x1CB80 (0x4AD0, n0), +0x26120 (0x1580, n1), +0x2CCA0 (0x1560, n2), ptrs at +0xE6B80 (n3); then 64-bit masks at +0xE9CA0 over 0x20 objects from +0xC4380 (0x780) and +0xE9C98 over 0x40 from +0xD3380 (0x4E0): vcall[0](ctx) when the bit is set. (9) per racer (g_raceState.numRacers 0x73A19C) car=slot[i].obj(+0xC): if (car+0x212 && car+0x198==1 && car+0x210) { racer=car+0x13F4; mode from switch(racer+0x1920) table 0x111124 {0:2,1:0,2:1,3:0} (>3:0); SpawnDebrisPiece(eax=car->+0xCC4, ecx=0xC, block=cc4+0x300, car, car->+0xCC0, owner={racer+0x1970,+0x1974}, mode, 1, car+0x160, car+0x170, car->+0x194, 0) (physics_001.drv.cpp stand-in decl; 0x12FA40); cc4->+0x344=1 } else cc4->+0x344=0.

New matching rules
- A function whose pointers sit in an EBP frame with `mov esi,[ebp-N]` reloads before the SSE loops is an inline __asm block naming locals (Criterion's TransformPointsSSE expanded in place); write the asm in the body with block-scope locals and a per-site label (a macro with a label parameter), not a __forceinline asm helper (VC does not inline it: it stays a call).
- Under inline_depth(0) every CVec4 array local runs its (empty) constructor out of line per element and operator= is a call: for 'CMatrix*, TransformPoint, Normalise out of line, copies inline' use the driver's HARNESS-LINK /d2:"-inlT56 -inlfcsw20" instead of the pragma, and raw __declspec(align(16)) float buffers for big CVec4 arrays.
- CVec2 segment code with an EBP frame and no `and esp` needs ALIGN_PROVIDER() in the driver HarnessEntry (otherwise ours realigns with `and esp,-8` and addresses locals off ESP).

Split corrections: none (0x10AC20 lies in vehicle_004 0x10A9D0-0x10C3B0, 0x10FCE0 in surfaces 0x10F8D0-0x115FC0).

Merge items for header owners
- include/vehicle/collisionhull.h: CCollisionPair gained trailing fields after f1E4: pad1E8[0x1F0-0x1E8], CVec4 contactNormal (+0x1F0), CVec4 contactPoint (+0x200). No existing offset moved. (Note surfaces.h has its own different CCollisionPair, pre-existing.)
- include/vehicle/surfaces.h: added `struct CVec2;` and SegmentSegmentDistance declaration (0x10FCE0).
- src/vehicle/surfaces.cpp now includes core/vec2.h and core/maths.h.
- Harness edits: harness/vehicle/vehicle_004.drv.cpp (CollideHulls stand-in removed, TransformPointsSSE stand-in + PIN_FUNC added, GenerateContacts called, HARNESS-LINK /d2 line), new harness/vehicle/vehicle_004.vec4.cpp (out-of-line vec4.cpp + app_001.cpp copies), harness/vehicle/surfaces.drv.cpp (HarnessEntry41 for 0x10FCE0).
- Progress after: vehicle_004 4/12, surfaces 15/27 (no regressions; vehicle_004 baseline was 3/11 per pack, surfaces 15).

Proposed symbols.csv rows
0x0010AC20,CollideHulls,function,custom(stack pair; EBX frame),medium,p325_vehi,hull-vs-hull contact search; called by GenerateContacts 0x10ABC0; writes pair+0x1F0 normal/+0x200 point
0x0010FCE0,SegmentSegmentDistance,function,custom(ecx=R edx=S edi=outA esi=outB; stack P Q tA tB; caller-pop),medium,p325_vehi,2D closest points between two segments; returns distance or 1000
0x00110AF0,Func_110AF0,function,stdcall(world,ctx) ret 8,medium,p325_vehi,per-frame world update: slot reset, sweep-and-prune pairs, object updates (see report decode)
0x00111CD0,Func_111CD0,function,custom(eax=pair record; stack world) ret 4,low,p325_vehi,pair processor called from 0x110AF0; calls 0x10E690

Pack errors / gaps
- 0x110AF0 callee list: "0x111cd0 Func_10E690" and "0x10d1c0 Func_10CD10" are wrong (decls are of callees inside them); 0x111cd0 and 0x10d1c0 are undecompiled functions.
- 0x110AF0 size: pack header says 0x644, disassembly ends at 0x111121 (0x631); the ret at 0x11111E.
- 0x10AC20: pack names it GenerateContacts; the existing src names 0x10ABC0 GenerateContacts and the 0x10AC20 stand-in CollideHulls.
- Pack missed that CollideHulls's 0x38C00 callee is also expanded inline twice (hand asm), and the 0x31330 TransformDirection / 0x13CA0 TransformPoint are header inlines needing out-of-line copies.
