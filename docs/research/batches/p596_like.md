p596_like report

va | size | status | attempts | note
0x1B8300 | 0x88 | MATCH | 3 | copied 0x1B8270's exact source shape (int i hoisted, while loop, nested blocks, tmp2->flags = 0, seq_0 loop) with m_msgs[10+i] and reliable=4
0x106720 | 0x172 | MATCH | 1 | look-alike 0x1220F0 (PartContactImpulse): capture `__m128 nv = n->v` first and use fabsf(j) (x87 intrinsic) instead of Abs()
0x1BB020 | - | MATCH | 3 (not in the assigned list; found while in the TU) | `int req = m_request; if (!req) return req; return LobbyRequestGetId(m_request);` gives `jne L; ret; L: call`
0x1587E0 | 0x58 | NONMATCHING | 0 (existing note) | still [ecx*4+table] vs game shl ecx,2 + [ecx+table]; no new idea from look-alike (look-alike is a header inline with 6-byte stride)
0x1588A0 | 0x7d | NONMATCHING | 0 | index on stack vs EDX (harness convention), previously explored
0x32C40 | 0x55 | NONMATCHING | 0 | look-alike 0x38C00 is hand __asm; rules forbid asm; C form still reorders/frame
0x4E3B0 | 0x99 | NONMATCHING | 0 | scale on stack/origin EDX vs game scale=EDX origin=ESI ctx=EDI (convention), not touched
0x121C00 | 0x8b | NONMATCHING | 0 | known class (hidden CMatrix slot = EBX), same as 0xBFB50 (carstats, other agent)
0x14E780 | 0x4b | NONMATCHING | 0 | look-alike 0x14FC30 source is already identical; remaining diff is flag=ECX/type=EDX convention (needs char->int flag in shared header)
0x48800 | 0x9a | NONMATCHING | 3 | tried `CVec2 off = pivot*size; pos = at-off`, explicit CVec2 p then pos=p, per-field copy: pos.x store stays one insn late (2 moved/2 operand) / worse; reverted to original form
0x17E600 | - | NONMATCHING | 1 | `rr` declared then assigned: no change; volatile range pointer is still loaded into EDX before movaps v (game: ECX after the splat). Existing `volatile` param is not mine.
0x17E490 | 0xb8 | NONMATCHING | 0 | same family as QuatRight (128 variants tried by earlier agents)
0x11D90 | 0xb8 | NONMATCHING | 0 | same (1.0f load scheduled early); not retried
0x134F80 | 0x51 | NONMATCHING | 0 | known container-constructor convention gap (this EDX vs ESI)
0x1C32C0 | 0xb8 | NONMATCHING | 0 | register roles (size=EAX, pivot=ECX) per existing note
0x5F7B0 | 0x353 | NONMATCHING | 0 | EDI:EBP track id swap, extensively tried earlier
0x340E0 | - | NONMATCHING | 0 | Lerp copy needs the parameter-naming asm form (header owner must reconcile; asm forbidden)
0x197680 | 0x4b | NONMATCHING | 0 | look-alike 0x1976D0 is Impl(theirs,mine,arg,flag); here Impl takes mine in EAX and the game computes mine's index first but loads it last; all variants already in the note
0x10F8A0 | 0x2b | NONMATCHING | 0 | game hoists the vptr load (mov eax,[ecx]) above the zero stores; look-alike 0x1213C0 does not help
0x1B6840 | 0xb7 | NONMATCHING | 0 | long existing note (callers need the loop form); look-alike 0x1B3A0 not retried

Counts: matched 3 of 20 assigned (2 assigned + 0x1BB020 which was in the TU, not on the list; 0x1BB020 was an assigned item "0x1BB020 cg1/online/C_vt_003AC6F8" so assigned 20 total: 3 MATCH).
Actually: assigned 20, MATCH 3 (0x1B8300, 0x106720, 0x1BB020), NONMATCHING 17.

TU counts (progress.py --force, before -> after)
cg1/online/online_001: 31/44 -> 32/44
vehicle/C_vt_003B1108: 16/31 -> 17/31
cg1/online/C_vt_003AC6F8: (not recorded before) -> 91/95; this edit made 0x1BB020 match
render/C_vt_003AB368: 10/27 -> 10/27 (edited and reverted)
physics/corona: not recorded -> 14/54 (equivalent source edit only)
No TU dropped (all other counts unchanged in the forced run of the touched TUs).

New rules / observations
- When a NONMATCHING function's TU has a MATCHing sibling with the same shape, copy the sibling's full text including nested scoping blocks and temporaries (0x1B8300 matched only after copying 0x1B8270's `tmp3/tmp2` and `seq_0` scaffolding verbatim; the earlier hand-simplified form lost the first flags=3 store).
- `return req;` of a null-tested handle (instead of `return 0;`) keeps the early `ret` with the test (0x1BB020: `jne L; ret`).
- Out-of-line copies of a math helper (PartContactImpulse/Func_106720): use `fabsf` and a captured `__m128 nv = n->v` rather than the asm Abs and a re-read of n->v.

Split corrections: none.
Merge items: none (no shared header touched).
Proposed symbols.csv rows: none.
Context pack issues: none significant; tryfn prints the diff BEFORE the function's "differs/MATCH" status line (diff belongs to the line that follows), which makes manual reading confusing.

Files changed
src/cg1/online/online_001.cpp
src/vehicle/C_vt_003B1108.cpp
src/cg1/online/C_vt_003AC6F8.cpp
src/physics/corona.cpp
