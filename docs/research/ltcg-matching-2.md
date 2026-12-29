<!-- docsplit:part 2 -->
# ltcg-matching, part 2 (archive)

Era: esc146 to esc399, dated headings 2026-11-02 .. 2026-11-04; sections 151-278 of the doc in its original order (`esc146: SetHelpOne/SetHelp `b` as bool in one step (esc144's merge item)` to `esc399: re-read globals are escaped; by-value helper params hold a global across a call; per-call CVec2 scopes (2026-11-04)`).

Archived verbatim from [ltcg-matching.md](ltcg-matching.md) by `tools/docsplit.py` to keep each file under the merge gate's 1 MB limit. Citations keep naming the main file (`ltcg-matching.md "<section>"`); its [section index](ltcg-matching.md) maps every heading to the file that holds it. Do not add sections here: new sections go at the end of ltcg-matching.md.

<!-- docsplit:header-end -->

## esc146: SetHelpOne/SetHelp `b` as bool in one step (esc144's merge item)

The game's `CB3HelpBarComponent::SetHelpOne` (0xC9F10, b=CL) forwards `b` to `SetHelp` (0xCA090, b on the
stack), which forwards it to `CFeHelpBox::Setup(text, bool, bool, float)`. All three take bool. esc144
found that SetHelpOne alone as bool matches its caller 0x707E0 (the game's `xor cl,cl`, ours `xor ecx,ecx`
for an int) but costs 0xC9F10 itself a `movzx ecx,cl` before the push to an int SetHelp. esc146 changed the
whole chain together: the declarations in include/frontend/helpbar.h, both definitions in
src/frontend/widgets/helpbar.cpp, and every harness stand-in (the two SS_CA090 bodies in
harness/frontend/screens/screen_standins.h, 9 driver-local SetHelp bodies in frontend/{flow,online,screens},
4 SetHelpOne bodies). The ~55 call sites all pass a constant and needed no edit (`0` converts to false).

Result (incremental progress.py, 179 TUs rebuilt, compared per function against the saved ledger): 0x707E0
MATCH (1 -> 0), SetHelpOne 0xC9F10 kept MATCH, SetHelp 0xCA090 43 -> 24 (its raw push of b to Setup now
agrees; left: the inlined AddChild colour stores and `mov al,1`, i.e. SetHelp returns bool, another
all-stand-ins step), no other function changed status (2910 -> 2911).

Rule: when a narrow parameter is forwarded, type the whole forwarding chain at once; a half-converted
chain moves the widening `movzx` from one function to the next and hides the fix.

## esc147: a callee's store through a plain pointer kills the caller's forwarding (Jitter's `int *seed`)

Report build/reports/esc147.txt; scratch build/agent_esc147/ (t.sh: scores of a scratch copy of the TU with a
scratch driver, a015.cpp; dlldis.py: disassemble a function of build/ltcgfull/game.dll).

The blockscan cluster `fmul mov mov mov fild test jge` (11 functions of audio/trackaudio) is the sample-rate read
`(float)params.m_sound->m_data->m_sampleRate` after `Jitter(0.1f)` (0x14A6B0). The game reloads `params.m_sound`
from its stack slot (`mov ecx,[esp+N]`, the first of the three movs); ours kept the FindBankSound result in a
callee-saved register (EBP/EDI/ESI) and read through it.

**Cause: the callee's mod set, not the caller.** Probes in a scratch copy (0x14F3E0):
- params escaping earlier (`g_probeEsc = &params` before FindBankSound, or `g_probeFn(&params)` passed to an
  opaque function before FindBankSound or after Play): still forwarded. `SOUNDCORE_PLAY_NOESCAPE`: much worse.
- the caller's `this` from an unknown pointer (`ta->` instead of `g_trackAudio.` in the driver): no change.
- Jitter writing a plain global (`g_probeInt = 0`): no change. Jitter writing through an unknown pointer
  (`*g_probeP = 0`): 0x14EEA0, 0x14F130, 0x14F3E0 MATCH.
- Jitter's own generator step through `int *seed = &m_randA;` (seed[0], seed[1]) instead of the named
  members: the same three MATCH and **Jitter still matches** (its code is identical). Also `(int *)((char *)this
  + 0x520)`: identical results.
So LTCG summarises a member store `this->m_randA = ..` as a write to that field (field-typed: it cannot hit
a CSoundParams field of an escaped local), but a store through an `int *` as "may write any escaped object":
every caller then has to reload the escaped `params.m_sound` after the call. The callee's source form decides
the caller's code; the full LTCG link (build/ltcgfull/game.dll, 0x1002bf90) forwarded too with the member form.

Other forms the members needed once the reload was right:
- `float rateScale = Jitter(k) * pitch; params.m_frequency = rateScale * (float)rate;`: the game's
  `fmul st(1)` / `fstp st(0)` product (one expression gives `fmulp` and a late `fmul [pitch]`). 0x14FC80,
  0x14FE60 MATCH.
- `#define SOUNDCORE_FINDBANK_NOGL` in the audio/trackaudio driver: the FindBankSound stand-in calls a .nogl.cpp
  helper (the real 0x1C99D0 calls non-LTCG 0x244A20), so callers spill the x87 pitch before the out-of-line
  CgsSoundParams ctor as the game does.
- One `Play(&params)` after `if (replay) {...} else {...}`: the compiler duplicates the call and epilogue into
  both arms by itself; two Play calls in the source hoist the shared `mov esi,player; lea edi,params` above the
  branch and push EDI in the prologue (0x14EB00 62 -> MATCH, 0x14ECB0 12 -> MATCH).
- The volume as a multiply per arm (`if (flag) v = a * level; else v = b * level;`): `(flag ? a : b) * level`
  is sunk past the ctor call; per arm it is computed before the pitch (0x150480 18 -> MATCH). With
  `m_volume`/`m_20` stored before FindBankSound and a `jitter` local: 0x150040, 0x150260 77 -> MATCH.

Results: audio/trackaudio 21 -> 31 of 48 (progress.py; nothing lost). 0x14F690 276 -> 139 (its two in-line generator
steps through the same seed pointer: 142 -> 139; left: the in-line step's register choice and a [voice+0xC]
reload), 0x14D2C0 132 -> 122, 0x14E510 156 -> 145, 0x14DDF0 474 -> 455 from the Jitter change alone.

Rule: when the game reloads a local struct field after a call that ours forwards across, look at what the
callee writes: a store through a plain pointer (not a named member) in the callee is what makes LTCG assume
the call may modify the caller's escaped locals. Check the callee still matches with the pointer form.

## esc148: the ClearAhead block (`movzx lea mov and add cmp je`): an unsigned short counter decremented first

The blockscan cluster "movzx lea mov and add cmp je" (15 blocks in 9 functions) is one inlined function:
CRoadTrack::ClearAhead 0x173C60 (MATCH, aiplanner.cpp), the "no type-5 node in the next `count` nodes" walk
over 10-byte road nodes:

    movzx eax, cx / lea eax,[eax+eax*4] / mov al,[nodes+eax*2+3] / and al,7 / add edx,0xffff / cmp al,5 / je

Its source form is `while (count != 0) { count--; if ((nodes[from].m_flags & 7) == 5) return false; from++;
if (from >= m_count) { if (!m_loops) return true; from = 0; } } return true;` with `unsigned short count`.
Two details make the block:
- `add reg,0xffff` is an `unsigned short` decrement; a `short` counter gives `dec reg` in the same slot
  (race/crashcamera FlowRouteHasType5 had `short ahead`: 0x165FA0 165 -> 63, which also removed the ESI-held
  constant 6 its note blamed).
- The decrement sits between `and` and `cmp` because it is the first statement of the body. A
  `do { ... } while (--n)` puts it at the loop bottom (0x15EF20 CChaseState::Setup had that: 79 -> 71).
  With a constant count (1 at every call site) the entry test folds away and `mov edx,1` precedes the block.
- Where the game shows the whole loop, the source is ClearAhead (inline copy or call), not a single
  `(flags & 7) == 5` test, even with count 1 (same semantics, different code): UpdateCurrentSegment
  0x176290's lane hop 1227 -> 1169 with ClearAheadInline. CalculateEdgePosition 0x177B90 has two expanded
  copies too (0x177CB4, 0x177DA0), but its EdgeNodeClear with the full loop scored 858 -> 896 (its walks'
  loop shape is still wrong: the game's loop is not rotated), so it keeps the one-test form for now.
- Inline vs call per site: the game mixes them in one function (AILaneAfter 0x178B80 calls ClearAhead
  for the peeled first step, 0x178BEF, and expands it in the loop; 0x16D420 calls it 5 times and expands
  it 3 times). Write each site as the game has it: AILaneAfter rewritten that way (first step peeled, the
  pass-through as `*out = *at` for the game's `and esp,-16` frame) 315 -> 192.

In CB3AICar 0x170B30, ai/aiavoidance 0x16F6C0/0x16D420, ai/aiplanner 0x1742F0/0x178B80 the block already had the
game's shape; their remaining differences in it are register names (counter in ESI/EDX vs the game's
EDI/ESI) from the rest of the function, plus layout in 0x16D420/0x1742F0 (the copies exist in ours at
other offsets).

## esc149: a register `this` set up last = a member function; one source-invariant free-list tie

Block batch of ten score-4 near-misses (plus 0x97EE0 at 27). One MATCH plus its two callees:

- **Member call, `this` set up last.** SideFlags 0x173E40 differed only in the set-up of its calls to
  0x174610/0x174680: game `push out; mov eax,ebx; mov ecx,esi; call` (i in EAX first, the view in ECX last),
  ours the reverse with `bool __stdcall AILaneRight0(unsigned short i, CAILaneView *v, CVec4 *out)`.
  R9 (right to left in declaration order) would want `(v, i, out)`, but that declaration moved the callee's
  registers (v=EAX, i=EDX). Declared as members, `bool CAILaneView::Right0(unsigned short i, CVec4 *out)`,
  the callee keeps this=ECX, i=EAX, out on the stack (ret 4) and every call sets `this` up last: SideFlags,
  Right0 and Right1 all MATCH (tryfn). Precedent in the same class: SegLength 0x1748D0 (this=ECX, i=EAX).
  The six other game call sites (sv65_08) were mixed (three ECX last, one EAX last), so read the set-up
  order off the function you are matching, not a vote over all sites, when one of the registers is the
  object. Rule: an ECX pointer param set up *after* a lower-numbered scratch param, with R9's swap breaking
  the callee, is a `this`: make the function a member.
  Merge item: b3aicar.cpp (0x170B30, one call each) and
  cameratuning.cpp (2 + 2 calls) still call the free forms; they compile against the transitional free
  declarations in include/ai/airoad.h (no address, nothing defines them) and their harness stand-ins.
  Switch them to `v->Right0(i, out)` / `v->Right1(i, out)` (stand-ins too) and delete the free declarations.
- **The free-list push tie (four functions, source-invariant).** 0xC3620, 0xEA640, 0xB5AE0 and 0x1C9DE0 all
  end with the same inlined push `block->next = list->heap->freeList; if (block->next) block->next->prev =
  block; list->heap->freeList = block;`: the game loads the heap into ECX and the head into ECX again
  (`mov ecx,[x]; mov ecx,[ecx+0x10]`), then the final store's heap into EDX; ours EDX/ECX then ECX. Scored
  with tryfn --variants on 0x1C9DE0 (40 instructions): `old` declared at the top, a heap local, next/prev
  copy locals, assignment inside the `if` - all 4; on 0xC3620 the real FreeChildren 0x1C1740 body in the
  driver instead of the stand-in - 4. The matched FeFreeRootSprite 0x1C1610 has the same source but a
  list pointer in ECX, so it never meets the choice. Treat it as an allocator tie until something outside
  the function is found to move it.
- **Head-merged first pushes.** PollPrompt 0x97EE0: both arms of `if (m_mode == 1)` start by pushing
  m_persona and ours hoisted the push above the compare. A `char *rec = g_lobbyRecord;` local used only by
  the first (inlined TagFieldStartString) call makes the arms' first IL differ and the game's per-arm loads
  come back (27 -> 22); rec used for all three calls is worse (40).
- **Callee-side causes found, not fixed.** MeshClosest 0x1309F0 (4): TriProject 0x130700's own body loads
  its stack v0 into EAX at entry so n takes ECX (game v0=ECX, n=EAX; identical live ranges); fix TriProject
  (91) first. FxSub188600 0x188600: all four game call sites set tbl (EAX) then vel2 (ECX) last, but the
  R9 declaration `(vel2, tbl, arg, ...)` scored worse (10 -> 12, FxImpact 4 -> 12), so that order is
  scheduling, not the declaration.

## esc150 (block batch of near-misses)

- **A float constant the game compares from memory without folding is opaque to LTCG.** SnapToGround
  0x1630D0 and SnapToGroundShort 0x1631E0 keep `best = FLT_MAX` in XMM4 from entry and still run
  `ucomiss xmm4, [0x3B172C]` on the no-hit path; with the literal `3.402823466e+38f` (or an `extern const
  float` defined in the /GL driver, which LTCG folds the same way) our build jump-threads the no-hit path
  past the compare (46). Declaring `extern const float g_k3B172C;` and defining it in a harness file built
  without /GL (`harness/camera/cameratuning.fltmax.nogl.cpp`) brought 46 -> 27; a mutable `float` in the
  driver gave the same 27. Rule: when the game compares a register against a .rdata float it also loaded
  that register from, and our build folds the compare away, reference the constant as a `g_k<hex>` object
  LTCG cannot see (rdataconst.h convention; the final link aliases the name to the original address).
  Caveat: 0x3B172C lies inside the LTCG float pool (0x3B1684-0x3B2354), so the game's source probably had
  some other unfoldable FLT_MAX (a value the compiler could not prove constant); the opaque object
  reproduces the code, not necessarily the original spelling.
- **`&g[i]` written in each call vs one pointer local.** The rest of the same two functions (27 -> 0):
  `WorldSectionAt(&g_worldStreams[stream], pos)` and `g_worldStreams[stream].ReadyB(slot)` give the game's
  `imul ecx, ecx, 0x1cc` in place + `lea esi, [ecx + base]`; a `CWorldStream *ws = &g_worldStreams[stream]`
  local gives `mov esi, ecx; imul esi; add esi, base`.
- **A dead store kept by the game = the overwriting store goes through another access path.** Func_86D90
  0x86D90 has `mov word [esi], 0; mov word [esi+2], 7; ...; mov word [esi], bp` (the first store is dead).
  Writing all three through `list` (= `&view->m_list`) lets our build drop the dead store and swap the
  this/list registers (40); writing the last one as `view->m_list.pos = pos` keeps the dead store and the
  registers (40 -> 4).
- **Clamp of a global against a cap: read the cap into a local after the add.** BreakerAddHit 0x17E150:
  `g += n; int cap = Cap(p); if (g > cap) g = cap;` gives the game's `add total, n; mov cap; cmp; store total;
  jle; store cap` with total in the first register (40 -> MATCH). `if (g > Cap(p)) g = Cap(p);` (re-read in the
  store) and `int t = g; t += n; g = t; if (t > Cap) ...` both swap the total/cap registers.
- **float -> signed char store = cvttss2si; float -> unsigned char = x87 + _ftol2.** Func_117F90 0x117F90:
  the steer byte `((signed char *)m_pack)[1] = (signed char)(m_1408 * 127.0f)` gives the game's
  `mulss; cvttss2si` (33 -> 27); the same store into an `unsigned char` field with an `(int)` cast goes
  through `_ftol2`.

## esc151: the SetupTextBox cluster (`movss xmm6; push x7; mov esi,eax; mov [m_30],eax; call 0x1C2790`)

The block differed the same way in 8 online front-end functions: the game pushes the text from EDI and keeps
the panel texture in EBX, ours pushed ESI / held the texture in EDI, and in several a spare EBX cached 0
(`push ebx` for SetupTextBox's last argument, `mov byte [..], bl`).

- **Cause: the sprite variable.** BuildText (include/frontend/textpanel.h, inline twin of 0xEDAF0) wrote
  `CFeSpriteDef *spr = Alloc(...); m_30 = spr; spr->SetupTextBox(...)`. The game writes
  `m_30 = Alloc(...); m_30->SetupTextBox(...)` (the member is store-forwarded, so the bytes look the same:
  `mov esi,eax; mov [0x554990],eax`). With the member form the sprite value becomes a web that wants ESI over
  the whole Alloc-to-call range, and since the text pointer is pushed after Alloc returns, the text moves to
  EDI and the texture copy to EBX, leaving no free register for a 0 constant. With the local, the sprite was
  a short EAX temporary copied into ESI at the call and the text took ESI. One header change: 0xA5EE0 4 ->
  MATCH, 0x98BC0 39 -> 4, 0x962C0 94 -> 33, 0x977D0 132 -> 102. The same form in the written-out copies:
  0xB3840 98 -> MATCH (with a harness fix, below), 0xB3E70 111 -> 95, 0xAA4D0 200 -> 196, 0x9D580 144 -> 140.
  Rule: when the game stores an allocation into a member and then calls through it, write it through the
  member; a local for "the same value" changes which web gets the callee-saved register.
- **A harness global storage too small for the class** (online_standins.h `g_widgetMgrStorage[0x7640]`, but
  m_w7634 sits at +0x7634 with m_panel at +0x764C): the next harness global (0xB3840's g_fe_56F598) overlapped
  it and the harness reported "addresses map inconsistently" (`new X <- orig 0x56f598 and 0x55757c`). Size
  raw storage from the class (sizeof or a bound past the last member). 0xB3840 2 -> MATCH.
- **Data identity: anchor/size statics swapped.** 0x98BC0 passed s_helpAnchor (512,96) as the panel anchor;
  the game passes 0x405180 (64,304) in ESI (anchor) and 0x405188 (512,96) in ECX (size), and the box height
  is size.x - 16 (`movss xmm6,[0x405188]; subss`). The harness flagged it the same way ("orig 0x405188 -> new
  X and Y"). 4 -> MATCH.
- **A char parameter fed from an int global: declare it int.** 0x962C0 pushes `g_language` straight from EAX
  for CBuddyClient::Create 0x1BDA80 (which stores it as a byte). With `char language` our build reused EAX
  for the next argument first and copied the byte with `xor ecx,ecx; mov cl,al`. `int language` (header,
  definition in online_007.cpp, still 12/12) gives `push eax`: 33 -> MATCH.
- PollTermsText 0xA5AA0 178 -> 16: cdecl library stand-ins (LobbySessionGetId, TagFieldSetNumber,
  LobbySessionSend) had picked up register conventions (standinaudit DIFF); `PIN_FUNC` them. The scroll arms
  load `pos` before NumRows and store pos/count after it: `int pos = m_list.pos; int n = NumRows();
  m_list.pos = pos - 1; m_list.count = n;`. Left: the game releases m_w0D80 through the vtable; the
  `CFeWidget *w` form gives the call but a function-wide EBX zero.

## esc152: callee-first on three blocked callers (TriProject, PickOffset, FxSub188600)

No MATCH; one rule, two open ties recorded with what does not move them.

- **One address-taken temporary per dot store.** TriProject 0x130700 expands its dots by hand
  (`TRI_DOT`) and stores each through `_mm_store_ss(&d, x)`. The game re-forms the address before every
  store, `lea eax,[esp+0xc]` / `lea ecx,[esp+0xc]` / `lea edx,[esp+0xc]` in rotation (all dots share one
  slot), where one reused `float d1` let our build keep `&d1` in EAX and copy it (`mov ecx,eax`, +0x147).
  Storing through a fresh block-local temporary inside the macro (`float r_; _mm_store_ss(&r_, ln_); out =
  r_;`, the shape an inlined `float Dot()` returns) gives the game's per-store `lea` (91 -> 82, harness
  physics/partdamage). A `static __forceinline float TriDot()` instead was far worse (412: the function's own
  `#pragma inline_depth(0)` keeps it out of line). Rule: rotating `lea reg,[same slot]` before each store =
  distinct address-taken temporaries sharing one slot, not one variable.
- **Open tie: register pointer param vs a stack pointer param loaded at entry.** TriProject (game n=EAX, the
  stack v0 loaded into ECX; ours v0 -> EAX, n=ECX) and FxSub188600 0x188600 (game vel2=ECX, stack vel1 ->
  EDX; ours vel2=EDX, vel1 -> ECX) are the same tie: the two pointers have identical live ranges, the game
  gives the register parameter the lower scratch register, ours gives it to the stack load. On TriProject
  none of these moved it (scores with the new dots): declaration (v1,n,v2,out) and (n,v1,v2,out) (82; the
  second makes MeshClosest 0x1309F0 9), CONV_STACK order, CONV_STACK_ASM, no pin at all (82-85), v0 or n
  read into a local early or late (82-192), sum operand order (82-98), separate locals for each vector
  temporary (82). MeshClosest stays 4 until the tie moves.
- **PickOffset 0x1A6680: `this` arrives in EAX and is copied to EDI; the game takes it in EDI direct and
  never saves EDI.** The extra `push edi` shifts every stack slot (33 of the stack-slot rows). Ruled out by
  probes (build/agent_esc152/probe.py, `--dump` of a TU copy): the CRandom::Float stand-in (an opaque
  noinline function-pointer call in its place still copies), the driver's second direct call (removed:
  same), and six tail forms (ternary, return local, `k = 0` reset, `<`/`>=`, count local). Removing the
  arms' third Float call does not change it either; removing the tail moves `this` to the stack (different
  shape). The condition chain written as `numLinks == 1 || m_scripted || t >= *pos || rnd * r <= t` with
  `*pos = t` as the then-arm gives the game's block layout (fall-through into `*pos = t`, the loop after;
  208 -> 201).

## esc153: the online text-box cluster, second pass (ShowTextPanel written out and by reference)

- **A written-out ShowTextPanel reads the texture twice.** 0x9A3A0/0x9A8D0 (C_vt_003ABECC) expand
  ShowTextPanel by hand: the header inline is declined there (with it the call stays out of line, 186 vs 223
  instructions). The game's block is `mov ecx,[0x557A34]; ... mov ebx,ecx; push ecx; call Alloc`: two reads
  of g_feTexDict.m_textureId (ShowTextPanel's `root` for the panel, BuildText's own for the box) that CSE into
  one load plus a copy. Writing them as one `texture` local left text in ESI, texture in EDI and a spare EBX
  caching 0 (`push ebx` for the zeros); with `int root = tex; { m_active..; int texture = tex; params..;
  m_30 = Alloc(texture, ..); m_30->SetupTextBox(..); m_34 = 0; } panel = Alloc(root, ..)` the block is
  the game's: 0x9A8D0 82 -> 6, 0x9A3A0 99 -> 28. Rule: hand-expanding a header inline, keep every local the
  inline declares, even duplicate reads of the same global; the copy between them decides the registers.
- **The same data mix-ups as esc151, in another TU.** C_vt_003ABECC had its panel statics the wrong way round
  (0x405300 (64,304) is the anchor in ESI, 0x405308 (512,96) the size in ECX, height = size.x - 16) and the
  pivot is 0x4A2F90, not 0x4A3000 (tryfn's `DATA? WRONG orig 0x4a2f90` line). Fixing those and taking
  `sel = &m_6f0` before the lo/hi loads in case 2: 0x9A8D0 MATCH.
- **A global height passed to an inline is read where the inline uses it: pass it by const reference.** In
  0xAA2F0, 0x98E80 and 0x9C360 the game loads the box height g_fe_56F024 (`movss xmm6,[..]`) after the text
  sprite's Alloc returns, right before SetupTextBox. A by-value `float` parameter of the inline ShowTextPanel /
  BuildText is read at the call, before the Alloc (a call may change the global, so it cannot sink). With
  `const float &a8` the load moves to the use; callers that pass an expression (`s_helpSize.x - 16`, 0x98BC0)
  get a temporary and still load early (MATCH kept). 0xAA2F0 72 -> 64, 0x98E80 72 -> 64, 0x9C360 181 -> 173,
  0xA9590 201 -> 193; no frontend/online MATCH lost.
- **Harness stand-ins that changed a whole function's convention.** ShowJoinProgress 0xAA2F0 took `this` on
  the stack (ret 4) because the ONL_WSTRFORMAT stand-in took dst/fmt/arg1 in EAX/ECX/ESI (standinaudit DIFF);
  the real WStrFormat body (gamebrowser.wstring.cpp, as the ABE04/ABE34 harnesses do) gives this=ECX and
  128 -> 72. The online_002 / ABE7C harness lacked the R11 SetupPanelEx caller (sv36_05) that makes the panel
  `this` a stack argument (`push eax`): 0x98E80 64 -> 60. The Login stand-in (AC0C0 driver) had `this` on the
  stack (ret 0x10) with Touch() as its only use; a first use of `this` gives ECX: 0xA52F0 129 -> 124.
- Open: dead stores into stack slots the game keeps and ours drops: g_profile into region's home before
  PickRandomTrackInRegion (0x9A3A0, the same in 0x79590), `&name` and `spare[0] = 0` around WStrFormat
  (0xAA2F0 [ebp-0x4C]/[ebp-0x88], 0x98E80 [ebp-0xC]/[ebp-0x48]), two at [ebp-8] before CreateIdentGame
  (0x98E80). Tried for the first: an inline member wrapper on g_profile (by value and const ref), an unused
  `prof = g_profile` local, `region = (int)g_profile` first; none kept the store. These look like
  address-taken (memory-homed) locals of a shape not yet found.

## esc154 (block batch of near-misses): driver call-site count, virtual stand-ins, `a || b` as an int

Report build/reports/esc154.txt; variant files build/agent_esc154/v*.cpp.

- **One driver call site propagates constant stack arguments.** C_vt_003AB5B0::Setup 0xCB470 (count=EAX,
  colours=EDX, seven stack args, ret 0x1C) had the right convention but the game's prologue schedule only
  once the driver called it from two noinline helpers with different pointer arguments (the game has three
  sites, 0x7CC63, 0x817A9, 0x82695): 28 -> MATCH. One helper with a stack-local `ids` array (the game's first
  site) was still 28, so the cause is the single site, not the argument kinds: with one site LTCG knows the
  pointer values (constant globals) and schedules Setup's entry around them. Rule: when the game has several
  call sites with different arguments, the driver needs at least two.
- **A virtual override stand-in gets a register `this` unless its vtable is emitted.** NextSoundtrack 0x84BA0
  calls CB3HeadingComponent::Release 0xC97F0 directly (`mov ecx,0x5509C8; call`); the stand-in, a virtual override
  never address-taken in the harness (no object of the class is ever built), took this=ESI (standinaudit
  DIFF), and the caller kept `&g_widgetMgr.m_w0A98` in ESI for the following SetText instead of reloading the
  constant. PIN_METHOD did nothing: `&C::Release` of a virtual is a vcall thunk. Defining `CB3HeadingComponent
  g_nsPinWidget;` (plus its Slot0) in the stand-in file emits the vtable and pins Release to thiscall: 29 -> 25
  (harness/frontend/screens/soundtrack.widgets.cpp). The rest is scratch rotation (EAX/ECX/EDX).
- **`test al,3; jne; xor eax,eax; jmp; mov eax,1` = an int-valued logical or.** CRoadNode::Init 0x1A5680 stores
  that 0/1 into a byte. `(f & 3) != 0`, a switch, `? 1 : 0`, if/return helpers all give `and al,3; neg al; sbb
  eax,eax; neg eax`; `(f & 1) || (f & 2)` (the compiler merges the two tests into one `test al,3`) gives the
  branchy form; as a bool it materialises `xor al,al / mov al,1` (8), as an int (helper return, int local or
  `? 1 : 0` around it) `xor eax,eax / mov eax,1`: 34 -> MATCH.
- **Array element written at each use vs a pointer local.** CGraphicsManager::SetView 0x2F380: the game's
  `lea esi,[edx+edi]` (edx = view*0xA0) with +0x90 folded into each field displacement (`[esi+0xF0]`) comes from
  `((SGmViewSlot *)(self + 0x90))[view].field` written out at every use; `SGmViewSlot *v = &arr[view]` and an
  array-pointer local `views[view].field` both give `lea esi,[edx+edi+0x90]` (36 -> 17).
- **A constant sub-expression the game computes first = a named vector local.** CB3HUDCrashCombo::UpdateTransition
  0x4EF50 computes `kLetterboxBottom - 32` before `t * 0` and `height * t`; `CVec2 base(0, bottom - 32)`
  declared after the fade flip, with `p.x = t * 0; p.y = height * t + base.y` gives the order (26 -> 16; left a
  pure XMM rotation). Declared at the top or before the flip: 31-35.
- Not moved (recorded in the notes): FlowState170_Mode6 0x6E410 (lazy save; the callee 0xA4900 does preserve
  EDI, so it is not a clobber), Func_12E450 0x12E450 (an opaque g_k3A55F8 fixes the second mix's load order
  only, 18), V67 0x24400, CVoicePool::Init 0x1CBE00, UpdateCarParts 0x23DE0 (forceinline detach helper 68).

## callsiteaudit.py (single-call-site specialisation)

Under /GL + /LTCG a function with exactly one call site in the linked program is specialised to that site
(the prologue schedule changes; esc156 showed the arguments play no part, see "esc156: call-site lever results"
below; esc154, 0xCB470 Setup: game 3-4 sites,
driver 1 site, score 28; two noinline driver helpers passing different pointers -> MATCH). `python
tools/callsiteaudit.py` lists every non-MATCH function in `src/` that the game calls from >= 2 direct sites
(`build/map/calls.csv`) while our TU build has <= 1: our sites are the E8/E9 targets in the last built
`build/harness/src__<tu>/case.dll` (symbol from `case.map`; post-inlining, which is what LTCG sees), with a text
count of call expressions in the src file and `harness/<tu>.*.cpp` as the fallback (`via` = txt; over-counts
same-named methods). `game_args` says whether the game's sites pass different push/`mov reg, imm` constants
(`diff`: reproduce them with distinct noinline helpers; `same`/`none`: a second site may still be needed, but
its arguments need not differ). Since esc157 it counts only the pushes the callee's stack arguments account for
(`ret N`, else the caller's `add esp, N`, counted back from each call) plus the `mov reg, imm` within a few
instructions of them, closest write wins; before, the caller's unrelated pushes made identical sites read `diff`
(0x115FC0, 0xEA640, 0x509B0 now `same`). **`pushlate`** is the lever's signature (esc156): YES when the game's
function pushes all its callee-saved registers (ESI/EDI/EBX/EBP, those it pops) before its first conditional jump
and ours (the function in the built `case.dll`) pushes at least one after it, or saves fewer before it than it
restores; `pushinfo` = `game / ours` as `before[+Nlate]`. `--pushlate` lists only at-risk rows that are pushlate
(apply the second-site lever there first); `--pushlate-any` lists every NONMATCHING function that pushes late
whatever the site counts (written to `build/reports/callsiteaudit_pushlate_any.tsv`; the shape has other causes
too, e.g. 0x6E410 FlowState170_Mode6 has game 1 site / ours 2 and still pushes EDI late). 2026-10-17: 1317
NONMATCHING checked, 180 at risk, 10 at risk AND pushlate, 51 pushlate-any. `--dll-dir DIR` takes `case.dll` and
`case.map` from another build directory. Validation: with the pre-fix driver of 0xCB470 built (harness.py on the
src file + `git show 3dfb09e8~1:harness/frontend/widgets/pictures.drv.cpp`) the row reads game 4 / ours 1,
AT RISK, pushlate YES, `4 / 3+1late`; with HEAD's driver, ours 2 and `4 / 4`. Output `build/reports/callsiteaudit.tsv`,
sorted by `scores.tsv` score, ~7 s.
**`alignfix`** (esc161 tool work; `--alignfix` lists it, `build/reports/callsiteaudit_alignfix.tsv`) automates the
esc160 rule. It is computed for pushlate=YES rows only (and for any `--va`, to inspect a MATCH). Skipped: our entry
block already saves as many registers as the game's (`ours before >= game before`: 0xA0BF0, 0x6AAC0 shape), game
`alignscan` mode not ALIGNED (MIS / `-`), realign16, or no aligning caller in the game. A game caller aligns when its
`alignscan --callers` row is `A` at the call and it has a realign8/realign16/ebp8 frame, a `push ecx` pad, or is itself
mode ALIGNED (a plain frame, e.g. 0x14D80 for 0x188CF0; such a row alone is flagged `[weak: plain ALIGNED callers
only]` in `alignnote`), or a code function that is aligned takes the function's address (datarefs.csv; 0xFAC70 via
0xDDCF0). The missing half in our build is then read from the DLL by running alignscan's esp simulation over the DLL's
code (alignscan's `insns()` is redirected to `case.dll`, the cdecl helpers' stack-argument bytes are taken from the
`add esp, N` after their call): **`caller`** = no direct caller (or address-taker, the ALIGN_TAKE shape) of the
target has an aligned frame / pad / ALIGN_PROVIDER leaf calls with an `A` call to it (fix: ALIGN_PROVIDER() helper in
the driver, ALIGN_TAKE for an address-taken one); **`callee`** = no callee of the target in the DLL is W (an
aligned frame in the DLL, or ALIGN_NEED / `*_NEED` / ALIGN_PROVIDER / `double` / `CVec2` in its definition in the src
file, driver or harness headers the TU includes; stand-ins generated by a macro are not seen) and the target has no
`*_NEED` marker of its own; `alignnote` lists the game callees that have padding callers (the stand-ins to give
ALIGN_NEED) or says to put CONV_ALIGN_NEED() in the body when none has (0x188CF0's case); **`both`**. ~10 s
tree-wide. 2026-10-17 run (after esc160): 1310 NONMATCHING checked, 40 pushlate-any, **5 flagged**: 0x1C8510
Set2DScissor `callee` (Flush2D 0x1C69C0; esc160 only tried the caller half), 0x142CD0 AmbientLoopStartSkid `callee`
(weak aligner, CONV_ALIGN_NEED body), 0xA30D0 UpdateHints `callee` (0xD4700), 0x1AA720 Func_1AA720 `both`,
0x1AA100 EntityMgr_LoadStep `caller` (weak). The other 35 are skipped (17 entry pushes equal, 8 no aligning caller,
4 realign16, 3 MIS, 3 mode `-`). Validation (old DLLs cannot be rebuilt, so game side plus
the current build): `--alignfix --va 188cf0 --va d1440 --va fac70 --va 85700 --va 18ee10` gives game-side aligners for
all five (0x14D80; 0x64580/0x68620/...; 0xDDCF0 takes the address; 0x6B380; 0x1AE340) and "both halves present" in
ours (ReleaseIfShown provider, ALIGN_TAKE Take(), W callees Free / FeViewPassA/B / SetText... / HudBeginBatch),
i.e. none is flagged now; a pre-esc160 build lacked the provider helper and the NEED stand-in, which is `both`.
**`alignpad`** (`--padshape`, `build/reports/callsiteaudit_padshape.tsv`, ~10 s tree-wide) automates esc187's shape
(a bigger local area by exactly one slot is the alignment pad, see "esc187"): for every NONMATCHING function with a
built DLL it compares the game's and our frame (`sub esp,N` before the first call/jump, plus a leading `push ecx` pad;
after the `and` in realigned frames) and the sorted `[esp+k]` displacements. Flagged when game = ours + 4 (exactly;
"4 mod 16" in realigned frames was tried and only matched unrelated big frames such as 168/20), at least 75% of the
displacements (of the longer list) are ours + 4 and more of them match shifted than unshifted (needs >= 2 operands:
0x86D90 has just +0x17/+0x18 vs +0x13/+0x14), and `alignscan(va).mode` is ALIGNED. The missing half is then named by
the same code as `--alignfix`: `caller` / `callee` / `both`, `present` = both halves exist yet the pad differs (the
shape has other causes), `padnote` = frame numbers, game aligners, our callers, W callees and the game callees to give
`ALIGN_NEED()` (or CONV_ALIGN_NEED in the body) plus "call the target from an ALIGN_PROVIDER() helper". Side fix in
`ours_side`: a callee's W test now reads the qualified definition (`CB3VSelectComponent::Setup`) before the bare name, whose
key merges every same-named method of the TU (0xF0EA0's Setup was read as W through C_vt_003AB580::Setup's CVec2);
`--override REL=FILE` is also honoured by the source-side checks. Validation: harness.py on a copy of the src file +
the pre-esc187 driver (`git show b8849bf0~1:harness/frontend/screens/pausemenu.drv.cpp`, built under
`build/agent_padshape/`; `/I harness/frontend/screens` for its includes) then `--padshape --tu
frontend/screens/pausemenu --dll-dir <that build dir> --va 86d90 --override
harness/frontend/screens/pausemenu.drv.cpp=<the old driver>` flags 0x86D90 (frame 12/8, disp+4 2 of 2, `callee`:
give Setup 0xF0EA0 ALIGN_NEED); the current build (MATCH, frame 12/12) is not flagged. 2026-10-18 tree-wide: 1292
checked, 4 flagged (caller 2, callee 0, both 1, present 1): 0x1C0790 UpdateUiList (score 12, frame 4/0, `present`),
0x174960 KeyAcquire (95, 8/4, `caller`, game aligners realign16 0x18D0E0/0x18D790), 0x1CCED0 PoolVoiceUpdate (100, 8/4,
`both`), 0x149B30 CVehicleSoundBank::Stop (161, 84/80, `caller`, no game aligner: weak).
Treat it as a candidate list, not a verdict: a site in the game that was itself inlined away, or a callee that
the game reaches through a vtable, does not need a second driver site. Validation: `--va 0xcb470 --tu
widgets/pictures --override harness/frontend/widgets/pictures.drv.cpp=<the 3dfb09e8~1 driver>` reports
game 4 / ours 1, `diff`, AT RISK; HEAD's driver reports ours 2 (DLL and text agree).

## esc156: call-site lever results

Report build/reports/esc156.txt; scratch drivers build/agent_esc156/cb_*.drv.cpp. Twelve of callsiteaudit's top
candidates (scores 2-20) got game-like second driver sites; **none moved** (0 new MATCHes, every score unchanged).
A controlled experiment on 0xCB470 then corrected what the lever is:

- **It is the number of call sites, not the arguments.** C_vt_003AB5B0::Setup 0xCB470 (harness
  `src/frontend/widgets/pictures.cpp` + a scratch driver): one site with the game's constant tables 28; one
  site with every argument a run-time value (this, colours, count, five table pointers all loaded through a
  parameter) 28; one noinline helper called twice (still one `call Setup` instruction) 28; two distinct helpers
  with the same all-variable arguments MATCH. So "constant arguments are copied in" (esc154) is not the mechanism:
  LTCG treats a function with one call site differently whatever it is passed.
- **The single-site signature is a late callee-saved push.** At one site our Setup pushed ESI/EDI after the
  first test (`push esi; mov esi,[esp+0x2C]` moved past `test eax,eax`, `push edi` past the loop set-up, every
  stack slot 4 lower in between: 4 stack-slot, 2 moved, 2 missing/extra); with two sites both are pushed at
  entry as in the game. Use the lever when ours saves ESI/EDI/EBX later than the game and the driver has one
  site. Diffs without that shape did not respond in any of the twelve (SIB operand order, ECX/EDX ties, store
  order, a `push esi` the game schedules *later* than ours).
- **Identical noinline helpers fold.** Two copies of the same helper (`InitLetterbox` / `InitLetterboxAgain`,
  0x509B0) were merged by /OPT:ICF and the DLL still had one site; make the second helper's body differ (one
  extra store) and confirm with `python tools/callsiteaudit.py --all` (our_sites column) after the build.
- **callsiteaudit's `game_args` over-reports `diff`.** 0x115FC0 (both sites `push 0x64B310`, index from memory),
  0xEA640 (all four `mov ecx, 0x555A88`) and 0x509B0 (both `push 0; mov eax,6; xor ecx,ecx; mov esi,0x3FF2C8`)
  are identical but report `diff`: `args()` walks up to 96 bytes back to the previous call/jump and keeps every
  push and `mov reg, imm` in that window, including the caller's prologue saves (`push edi` before 0x11FEA8),
  unrelated stores' set-up and register pushes (None), so tuples of different length compare unequal. Its
  site counts (game and ours) were right for all twelve. Fix: keep only as many pushes as the callee has stack
  arguments (convprobe's `stack[...]`) and only its argument registers. (Fixed in esc157, see the tool's section above.)

| va | function | game sites (constants) | before | after |
|---|---|---|---|---|
| 0x115FC0 | CEntityTable::ResetRacerSlot | 2, same (push 0x64B310) | 2 | 2 |
| 0x1C67D0 | CSpriteView::Render | 3, same (Render(0, numPools)) | 2 | 2 |
| 0x1C6850 | CFeTexDict::Alloc | 380, differ (layer 0 vs computed) | 2 | 2 |
| 0x1C7710 | Draw2DTexturedStrip | 67, differ (stack arrays vs globals) | 6 | 6 |
| 0x1C7C90 | Draw2DStrip | 5, differ (count 4/3, global pts) | 6 | 6 |
| 0xEA640 | C_vt_003AB520::Release | 4, same (this 0x555A88) | 4 | 4 |
| 0x1C9DE0 | CSoundBankList::Unload | 16, differ (global vs member list) | 4 | 4 |
| 0x40660 | UpdateViewBlock | 3, differ (global vs ESI manager) | 6 | 6 |
| 0x122500 | Func_122500 | 4, none (car = ESI) | 11 | 11 |
| 0x509B0 | CLetterboxWidget::Init | 2, same (0, 0, 6) | 15 | 15 |
| 0x1BEF30 | CPool::Init | 4, differ (EBX 0x50/0x40/0x3B0/0x198) | 17 | 17 |
| 0x18EF10 | CHudCar::DrawTag | 2, differ (0.5 vs memory scale) | 20 | 20 |

The second sites stay in the drivers (they are how the game calls these functions; no MATCH changed in the nine
TUs). Draw2DStrip 0x1C7C90 was already at 6 (the addss order now matches); it and 0x1C7710 share one leftover,
the join copy's `[edx+0x14]` load scheduled before the `[+0x10]` store.

## esc158: late pushes (answers "Lazy saves")

Report build/reports/esc158.txt; labs build/agent_esc158/lab*.cpp; survey script build/agent_esc158/entryscan.py.

- **Where VC7.1 puts a callee-saved push (lab5).** In a function with no stack-alignment frame, the save of a
  register goes into the nearest block that dominates every block using it: one use deep in an arm -> the push
  sinks into that arm (shrink-wrap); uses in two sibling arms (Mode5 0x6E3E0's two cases, an if/else that calls
  an ESI-this callee on both sides) -> the push stays at their branch point. Caller context does not change it
  (lab3: one site, three callers, in a loop, in a nested loop, on a cold branch: all sink), nor do /EHsc /GX /Oy-
  /Os /O1 /Ox /Ob2 /G7 /Zi /GS (lab1, lab5).
- **An aligned frame keeps every save at entry.** A function in stack-alignment mode (it calls a NEED callee, or
  a caller aligns for it; R7b) has one fixed frame and pushes all its callee-saved registers in the entry block,
  whatever the dominators say. In the game 326 MATCHed functions push above the dominator of their uses
  (entryscan.py); the small ones all show it (`push ecx` pad at 0x6EBA0, 0xAC720, 0x42AD0, 0x90EB0). The
  frame need not have a pad: `ret + push esi` is already 8-aligned (Finish 0x6A100).
- **So a late push in our build where the game saves at entry = our function is not aligned and the game's
  is.** Check `python tools/alignscan.py 0x<va>` (mode=ALIGNED, `calls: x:A`) and give the stand-ins of the
  aligned callees `ALIGN_NEED()` (or `W4A_NEEDS_ALIGNED()` in the flow drivers). Results: C_vt_003AC1F0::Finish
  0x6A100 11 -> MATCH (both Start stand-ins), FlowState170_Mode6 0x6E410 12 -> MATCH (OnlineListOpen 0xA4900
  stand-in), CLobbyFlowState::ApplyHostResult 0x6D9C0 21 -> 12 (Open 0x9EA20 stand-in; the `struct { int pad;
  SLobbyGameInfo info; }` that had been added to get the 0x40 frame without alignment had to go back to a plain
  local). The esc23 "Lazy saves" cases (0x7DEE0, 0xB15A0, 0xAB750) and esc81's 0x6A100/0x6E410 are this.
- **The second-site lever (esc156) does not fix this shape.** Second distinct driver sites raised our_sites to 2
  for 0x188CF0, 0xD1440 (0 -> 2: the driver called Release through the vtable), 0xA6140, 0xEF170, 0xCE140,
  0x7A030: no pushinfo or score changed. 0xCB470's two-site fix was a different mechanism: with one site its
  Setup allocated one callee-saved register fewer (no EDI at all in the entry block), so the "late push" was a
  register-allocation difference, not save placement. In high-score functions (0xA6140 85, 0xCE140 136: ours
  pushes 2 registers where the game pushes 1) a late push is usually a missing or extra variable in the body.

## esc160: the alignment fix for late pushes needs both halves

Report build/reports/esc160.txt. The esc158 rule applied to the --pushlate-any list: +5 MATCH.

- **An aligned entry needs two things: the function is NEED, and an aligned caller aligns for it.** R7b: a
  callee is AE only if an AE (or provider) caller makes an aligned call to it, and callers align only for NEED
  callees (W itself, or a direct call to a W). So check both in the game: `alignscan.py 0x<va> --callers`
  shows whether a caller aligns for it (`realign8`/`ebp8` callers, `pad=yes`); `alignscan.py 0x<callee>
  --callers` with `pad=yes` rows says which callee is W/NEED. Then in the harness: ALIGN_NEED in that callee's
  stand-in (or CONV_ALIGN_NEED in the body when no callee explains it) AND call the target from an aligned
  driver helper (`noinline` helper with ALIGN_PROVIDER(), or a NEED helper called from a provider). Either half
  alone changes nothing (0x188CF0: CONV_ALIGN_NEED alone 12, provider alone 12, both MATCH).
- Cases: CEnvironment::ResetLighting 0x188CF0 12 -> MATCH (CONV_ALIGN_NEED: no callee explains it, Normalise
  0x11640 is 16-class; caller 0x14D80 aligned); CB3MessageBoxComponent::Release 0xD1440 19 -> MATCH (CFeTexDict::Free
  0x1C68C0 stand-in ALIGN_NEED; its callers pad); FeEndView 0xFAC70 20 -> MATCH (FeViewPassA/B 0x41480/0x41EC0
  NEED: 0x42AD0 pads for both; the address is taken in aligned code, so ALIGN_TAKE instead of PIN_FUNC, R7c);
  C_vt_003AC0E0::Activate 0x85700 30 -> 6 (SS_R7B) -> MATCH (indexed loop); DrawHudCarTags 0x18EE10 56 -> MATCH
  (HudBeginBatch 0x1C72F0 NEED: 0x1AD00/0x20B30 pad for it; caller 0x1AE340 realign8); NameEntryActivate
  0x7A4F0 49 -> 25 -> 8; COnlineScreen3ABDFC::Activate 0xA6140 85 -> 29 -> 15 (ONL_SETUP_F0EA0_NEED, esc98's
  "Setup is W").
- **Once the frame is aligned, the rest of a high score is often small.** The late push moves every later
  instruction; 0x85700, 0x7A4F0 and 0xA6140 were 30-85 and dropped to 6-29 with no source change. Fix the
  alignment first, then read the remaining blocks (blockdiff.py).
- **Not alignment:** 0xA0BF0 (pushes already at entry; the pushlate flag comes from a tail register choice),
  0x6AAC0 (pad present in ours; a CSE'd zero), 0x15790 (alignscan mode=MIS: a constructor loop unrolled in the
  game, a loop in ours), 0x1C8510 (aligned caller added: 120 unchanged; frame 0x1C vs 0x14, a body difference),
  0x175190 (leaf, no calls), 0x13B270 (MIS), 0x15C070 (realign16, not AE).
- Second driver sites that only existed for the site lever (esc156/esc158) were replaced by the aligned
  callers (0x188CF0, 0xD1440, 0xA6140).

## esc163: validating callsiteaudit --alignfix on its five flagged rows

Report build/reports/esc163.txt. Each flagged function got the half the tool named, was rebuilt, and was
re-checked with `callsiteaudit.py --va <va> --alignfix`. All five late pushes went away (the entry pushes now
agree with the game's) and every score went down, but the named half was right in only 3 of 5:

| va | tool said | what fixed the entry | score |
|---|---|---|---|
| 0x1C8510 Set2DScissor | callee, mark Flush2D 0x1C69C0 | CONV_ALIGN_NEED in the body | 120 -> 108 |
| 0x142CD0 AmbientLoopStartSkid | callee, CONV_ALIGN_NEED body (weak) | as said | 201 -> 191 |
| 0x1AA720 CB3World::Update | both | as said (NEED alone: 235, tested) | 235 -> 224 -> 181 |
| 0xA30D0 UpdateHints | callee, mark 0xD4700 | as said | 248 -> 218 -> 203 |
| 0x1AA100 EntityMgr_LoadStep | caller (weak) | both halves (caller alone and NEED alone: 377, tested) | 377 -> 370 -> 368 |

- **A realign16 callee is not W.** The tool counts any callee whose DLL frame is `realign16` as W
  (`W_KINDS = ('ebp8', 'realign8', 'realign16')`). R7b says W is an 8-aligned object (CVec2/double), not a 16-byte
  one, and the test agrees: EntityMgr_ComputeBounds 0x1AB1A0 (CONV_ALIGN16_OBJ, `and esp,-16`, also realign16 in
  the game) did not make 0x1AA100 NEED. With the aligned driver caller added the late pushes stayed (377); with
  CONV_ALIGN_NEED in the body as well they went (370). So `realign16` should come out of the tool's W kinds for the
  callee test, which turns 0x1AA100 into `both`. (It can stay in the caller test: a realign16 frame aligns its
  calls.)
- **"Game callees with padding callers" names the wrong callee when a co-callee explains the pad.** Flush2D's
  padding callers 0x1AD00/0x20B30 pad for HudBeginBatch 0x1C72F0 (NEED since esc160), which they also call;
  Flush2D itself is mode MIS in the game and a src body that matches, so it was not marked. The callee half
  was still the missing half: CONV_ALIGN_NEED in Set2DScissor's body moved its pushes to the entry. Before
  naming a callee, the tool should check that the padding caller has no other NEED/W callee (or that its pad
  falls at that callee's call).
- **A late push in the game too.** 0x142CD0's game frame pushes EBX at +0x35, EBP at +0x46 and ESI/EDI at
  +0x102, so not "all saves at entry". After CONV_ALIGN_NEED the frame totals agree (game sub 0x48 + 4 pushes,
  ours sub 0x4c + 3); the remaining push difference is a body difference (the game keeps the CSoundParams ctor's
  dead x/y/z/volume/looped stores and a zero in EBX for them).
- Body findings on the way: two dword fields read as `a | b` for a zero test load in the game's order only as
  one 64-bit compare (`Field<CgsID>(m, 0x12B790) == 0`: `mov edx,[+790]; or edx,[+794]`; the int form loads
  +794 first whichever way round it is written; 0x1AA720, 0x1AA100). A bool member compared with
  `status == 2` (`xor edx,edx; cmp eax,2; sete dl; cmp ecx,edx`) is the comparison written inline, not an int local
  (ours used the `sub/neg/sbb/inc` idiom; 0xA30D0 218 -> 203). Undefined externals in a harness keep default
  conventions: three stand-ins for 0x1AA720's callees (GetPads this=EDX/out=EDI/player=AL as a copy of the matched
  body, CEnvironment::Update, CTexAnimator::Update; harness/world/entitymgr.update.cpp) took it 224 -> 203.

## esc155: dead stores to stack locals

Three online functions keep stores into stack slots that nothing reads; our sources dropped them. Two different
causes, one solved.

- **An aggregate whose address escapes keeps every member store (solved).** The WStrFormat callers' dead
  `&name` and `spare[0] = 0` stores are members of one struct local. The matched 0x9EA20 (C_vt_003ABF34 Open)
  already wrote it: `struct { UTF16 empty[0x1E]; UTF16 *name; UTF16 out[0x40]; } s; s.empty[0] = 0;
  s.name = <text>; WStrFormat(s.out, fmt, s.name ? s.name : s.empty, 0, 0, 0);`. When `name` is the struct's
  own buffer the ternary folds to the buffer, but the stores to `empty[0]` and `name` stay: a local
  aggregate whose address escapes to a callee is not dead-store-eliminated member by member, while separate
  scalars and arrays are (esc153 had `UTF16 name[0x20], spare[0x20]` and lost both stores and the frame
  size). The member order follows the game's offsets: ShowJoinProgress 0xAA2F0 `[ebp-0x88]` empty (0x3C
  bytes), `[ebp-0x4C]` name, `[ebp-0x48]` buf[0x20] (frame 0x8C); OpenOnlineScreen98E80 0x98E80
  `[ebp-0xC8]` buf[0x40], `[ebp-0x48]` empty, `[ebp-0xC]` name (frame 0xCC). The struct alone: 0xAA2F0
  64 -> 50, 0x98E80 60 -> 93 (worse: the dst load moved). Then read fmt and dst into locals before the stores
  (`const UTF16 *fmt = ...; UTF16 *dst = ...; s.empty[0] = 0; s.name = s.buf; WStrFormat(dst, fmt, ...)`), as
  the game loads both before the pushes: 0xAA2F0 50 -> 9, 0x98E80 93 -> 31 (tools/tryfn.py --variants, six
  orders; build/agent_esc155/alts_wsf.txt). The same block (`mov word [x],0; mov [y],ptr; jne; lea eax,[x]`)
  shows in 0xB3E70 (C_vt_003ABE34) with a real ternary.
- **What does not keep a dead store** (0x98E80's two `mov [ebp-8],eax` of g_tourTrack/g_tourEvent's low
  dwords before CreateIdentGame, slot shared with ShowTextPanel's CVec2 temporary, so a block- or
  inline-scoped memory local): CgsID locals read through `(unsigned *)&id` casts, `>> 32` shifts, one reused
  CgsID, an `SIdPair` struct copy, a union, an unsigned local, a CgsID store into the params, const struct
  references. All are eliminated (none escapes). Open.
- **A dead store of a hoisted call argument (lead, not solved).** 0x9A3A0 stores `g_profile` into region's
  home `[ebp-0xC]` just before the region store, and 0x79590 stores g_goalSet (same address 0x44CFBC) into
  the slot `i` uses later. IsTrackOpen 0x1BCC0 has exactly two callers, 0x9A660 and 0x797A6, which are in these
  two functions, while 0x8D020 and 0x78DD0 run the same track loop without IsTrackOpen and have no store.
  So the stored value is IsTrackOpen's dropped profile argument (or `this`): loop-invariant, hoisted into the
  loop preheader, given a spill slot, then left behind when the argument went away. Harness stand-ins
  (thiscall and __stdcall members called on g_profile, a stand-in with a dead `*(int *)this` read, a free
  function with an unused first pointer parameter) all have the argument removed before the caller is
  optimised, so the load goes too (20 unchanged). Next to try: the real 0x1BCC0 body as a profile member, or
  a body whose use of `this` dies only late.
- **A stand-in that clobbers a register the real callee keeps changes the caller.** The game's caller of
  CNetSession::Func_1B81B0 copies `this` with `mov edi,ecx` after the call (the real body never writes ECX, so
  LTCG lets the caller reuse it). The stand-in called Touch() and clobbered ECX. A leaf body (one store
  through `this`) plus `PIN_METHOD` to keep this=ECX gives `mov edi,ecx`: 0x98E80 31 -> 28. Without the pin
  the leaf took `this` in EAX.
- 0xAA2F0's last difference is WStrFormat's arg4 on the stack instead of EBX. It is the harness context: with
  ShowJoinProgress's call removed, the HarnessFormat sites alone give EBX. These did not help: 3 more arg4=0
  sites, ALIGN_PROVIDER in the plain caller, and a separate export outside HarnessEntry's CVec2 frame.

## esc157: the esc155 name struct on the other WStrFormat callers; the IsTrackOpen lead

- **The struct rule carries over where the dead stores are missing.** 0xB3E70 (C_vt_003ABE34): `none[32]` + a
  `name` scalar became `struct { UTF16 empty[0x1E]; const UTF16 *name; } s` (game `[ebp-0x54]` / `[ebp-0x18]`):
  the `mov [ebp-0x18],eax` spill is back, 95 -> 89. 0xC8CD0 (CB3HeadingComponent FeTitleApplyStyle): the same struct
  gives the dead `mov [ebp-0x18],0x73bb54` next to `push 0x73bb54` (the ternary folds the constant, the member
  store stays): 284 -> 257. Keep `buf` outside the struct when the game's buffer is not adjacent (inside: 263).
  0xD6250 and 0x615D0 already had the struct (their diffs are elsewhere). 0xA3D80's game layout is the
  struct `{ empty[0x1E] [esp+0x18]; name [esp+0x54]; buf[0x80] }` overlapping `info`, but its harness WStrFormat
  takes dst/fmt differently, so no form scores (306 every way); fix the harness first.
- **An EBP frame without `and` in a WStrFormat caller = CVec2 locals (R7b).** FeTitleApplyStyle's pos/pivot
  were `CVec2f` (no alignment); as `CVec2` (align 8) the function gets the game's `push ebp; mov ebp,esp`
  frame: 257 -> 195. `tools/alignscan.py 0x<va> --hint` said so ("EBP frame without and esp: entry-aligned").
- **A leaf stand-in can pick the wrong argument registers.** The Utf8ToUnicode leaf stand-in in
  CB3HeadingComponent.apply.cpp took src in ECX (game EDX); including the real body (`#include` of
  src/cg1/string/unicode.cpp in a harness file) gives `lea edx,[eax+4]` like the game.
- **WStrFormat's arg4 leaves EBX by R7a parity, not by a missing caller.** With the CVec2 frame,
  FeTitleApplyStyle saves only ESI/EDI (game EBX/ESI/EDI) and our WStrFormat re-homes arg4
  (`push ebx; mov ebx,[esp+0x1c]`, six pushes at the call). That is R7a: the callee fixes the stack parity of
  an aligned caller by moving a register parameter onto the stack. Both states are self-consistent (EBX arg4
  forces the caller to save EBX, which makes the call aligned), so the harness lands in the other one. A
  HarnessFormat caller with real %1..%4 args (as in gamebrowser.wstring.cpp) and a second CopyToNextArg
  caller did not change it. 0xAA2F0's arg4 on the stack (esc155) is likely the same thing. Open.
- **Tool trap: `tools/harness.py` without `--flags` builds without `/Ob1`.** Its DEFAULT_FLAGS lack `/Ob1`;
  tryfn and progress pass the project flags. A `--dump` without `--flags "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL"`
  shows inlined callees that the real build keeps out of line (CopyToNextArg inside WStrFormat).
- **IsTrackOpen lead (0x79590, 0x9A3A0): not reproduced.** Tested in C_vt_003AC0F8's harness with the real
  body as a member of a struct cast from g_goalSet: (1) `this` passed only to an out-of-line member: kept,
  passed as a stack argument, loaded inside the loop (49, not the game's hoist+dead spill); (2) the same
  member `__forceinline`: `this` dropped with its load (51); (3) a folded `self != this` use: dropped (51);
  (4) g_goalSet not escaped and written in HarnessEntry: still not hoisted, because the loop's stand-ins call
  through clobber pointers that may write any global. The game's hoist of `[0x44CFBC]` above
  PickRandomTrack*InRegion needs LTCG to know none of the loop's callees writes g_goalSet, so a harness
  reproduction needs real (non-clobbering) bodies for every callee in that loop. Reverted.
- 0x71F30: `FormatOneString(arg, dst, fmt)` parameter order (to evaluate fmt first) left the score at 36.

## esc159 (block batch of near-misses): field reloads, x87 constant folds, bool params

Ten near-misses (score 19-53); no new MATCH, four improved. Evidence is the tryfn attempt log
(build/attempts/0x<va>/).

- **A field the game loads twice.** EngineListenerResponse 0x149DB0: the game loads `m_speed` ([esi+0x64]) into
  the `m_vel * m_speed` scale early and again into XMM5 after the squared-length `mulps` for `Abs(speed)`; ours
  had one `float speed` local before the product and the compiler shared the load. Writing the product as its own
  statement (`CVec4 rel = SRC->m_vel * SRC->m_speed; rel.v = _mm_sub_ps(rel.v, listenerVel.v);`) and reading
  `float speed = SRC->m_speed;` after `rel.Length()` gives both loads in the game's places (49 -> 12; speed read
  after the subtract 32, no local at all 25/60). Left: two `movss xmm0,[esp+0x10]` in the CVec3f-to-CVec4
  listener copies scheduled one load earlier than the game.
- **x87 constant fold.** CPartDyn::Func_12C670 loop 2: `MinF((r + 1.0f) * 0.5f * a * 0.02f, 0.5f)` compiled to
  `fmul a; fmul [0.01]` (VC7.1 reassociates the two constants); the game multiplies by 0.5, a and 0.02 in turn.
  `float t = (r + 1.0f) * 0.5f; MinF(t * a * 0.02f, 0.5f)` keeps them apart. With that, the game's `mov ecx,edx`
  copy of the part table before the second loop came from re-reading `m_owner->m_40` in the test and the loop
  bound instead of reassigning the `src` local, and `((float *)(pose + 0xf78))[i] += bump` replaced
  `*f = *f + bump` (45 -> 9). Left: base/index order in three SIB operands ([edi+esi] vs the game's [esi+edi]);
  `(i << 6)`, `i*0x40 + pose`, a `struct SRows { CVec4 r[4]; }` index, `m_f90[i-6]` and named offset induction
  variables (81) don't move it.
- **bool param from the push.** UpdateEffects 0x1803C0 stores `m_210` with `mov byte [esp+8],al` and later pushes
  the whole dword `push dword [esp+0x10]` for FxWheelEffect's flag; ours had `movzx ecx, byte [..]` because the
  flag was declared `int`. Declaring it `bool` (effectsmanager.h) gives 45 -> 35 and FxWheelEffect 0x1807C0 itself
  509 -> 438. UpdateEffects' remaining gap is FxUpdatePoints 0x181900's convention (game car=EAX, pts=EDI
  direct, fx on the stack; ours keeps pts on the stack and car in EDI), so fx lands in EDI instead of EBX.
- No effect: removing PollBack 0xB15A0's direct driver call (the game's only site is in Slot0; the `pop edi` at
  every exit stays shrink-wrapped in ours, esc23 "Lazy saves" still open); a second driver call site for
  CBoostBar::Update 0x17A480 (game 2 sites, callsiteaudit at-risk, but no push-late shape: 48 -> 48, as esc156
  predicts); string locals loaded before the g_eaTraxDisplay stores in 0x1530D0 (the compiler sinks them again, 50).

## esc161: large functions (two front-end functions with a bigger budget)

Report build/reports/esc161.txt; variant files and generators build/agent_esc161/ (gen.py applies a JSON list of
text substitutions to a base copy of the function and writes a `tryfn.py --variants` file; mkp.py / mkt2.py are
the generators used here). Results: Func_C0960 0xC0960 (carstats, the showroom intro camera) 191 -> 58,
CB3EventSummaryComponent::Show 0xC4AC0 626 -> 364 (instruction count 697 -> 715 = the game's). No MATCH; nothing lost.

**Method that worked.** Read the full aligned diff once (`harness.py --show --full --only`, to a file under
build/), list every differing region by cause, then test several hypotheses per build with `tryfn --variants`
(three to six variants per run, about a minute each). Ghidra's pseudo-C was decisive for one semantic error (the
Lerp argument order). Fix causes in order of the regions they touch, re-read the full diff after each kept change:
a fix early in the function often moves later registers (Show's per-case `extra = 0` changed the footer's whole
register set).

Rules found:
- **Product read from its slot = a named copy.** After `call 0x116E0` (CMatrix::operator*, hidden slot) the game
  reads the product with `movaps xmm0,[esp+k]` (the slot), ours with `movaps xmm0,[eax]` (the returned pointer):
  `cam = cam * r2;` reads through EAX; `CMatrix r = cam * r2; cam = r;` reads the slot (the matched Fill 0x15E060
  writes it so: `CMatrix r = b * rot; b = r;`). In 0xC0960 it also gave the game's frame size (0x37C -> 0x33C).
  Check the callers of a hidden-slot callee with `xbedis --callers` and the instruction after each call: both
  forms exist in the game (0xC05FB/0xF34C0 through EAX, 0x15E221/0xFF8E9 from the slot).
- **A load scheduled before inline asm was written before it.** MinF/ClampF are asm blocks; the game loads
  `b[2]` (`movss xmm3,[edi+0xe88]`) before the MinF slot stores and adds it after, so the source reads it into a
  local before the MinF call (`float bz = b[2]; ... m = MinF(..); y = m + bz;`), 191 -> 124 -> 72 in three cases.
- **Constant-zero register = a variable assigned 0 per path.** Show's game code re-zeroes EBX (`xor ebx,ebx`)
  after FeSplitTitleText and after the row loops, even where EBX was already 0 (case 12, after a loop that compared
  against BX): that is a fresh `extra = 0;` at the end of each case, and the compiler then uses that register for
  the case's other zero stores (`mov [esi+0x64],ebx`). With one `extra = 0` at the top, extra was spilled and the
  zero went to EDI: per-case assignments 545 -> 438 and the footer's `test ebx,ebx` / `push ebx` / `[esi+4],ebx`
  now match.
- **A position built twice.** FeTitleLine's shrink reloads `kCentreA` after SetPromptText and the game keeps `y`
  in a stack slot (`movss [esp+0x18],xmm1` in both arms): the pivot/position are constructed again in the shrink
  block (block-scoped locals for the call, new ones after), not one pair of locals reused: 438 -> 364.
- `CVec2 size = (*slot)->size;` + `(*slot)->size = size;` (integer struct copies, a `*slot` reload before the pos
  store) instead of a sprite local and a two-float constructor: 626 -> 614.
- A call result passed as an argument after constant pushes in the game (`call AddTime` before `push 0;
  push str`) = the result was a local first (`s = AddTime(t); BuildRow(i, s, ...)`): 614 -> 594.

Open (recorded in the NONMATCHING notes): 0xC0960's four Lerp result temporaries get frame slots in the reverse
order of the game's (case 0 at the highest address in the game, lowest in ours; named locals, a wrapper, `.v`
copies and reordered cases do not change it) and its case-3 zero stays live in XMM2 across the Lerp/StartFlash
calls (both callees leave XMM2 alone, real bodies), which breaks the shared `m_ec = 0` tail; Show's entry zero
(EDI vs EBX), and the title loop's text[i], which the game reloads at every use (three loads, one with no call in
between) while ours caches it: the game behaves as if `text` were globally escaped.

## esc162: the buddy list (CB3BuddyDisplayComponent) Prepare and SetupBuddyData

Report build/reports/esc162.txt; variant files and the generator specs build/agent_esc162/ (s*.json / sb*.json
for build/agent_esc161/gen.py; promote.sh applies one variant and writes its full diff). Results: Func_BAB00
0xBAB00 691 -> 254, Func_BBB90 0xBBB90 713 -> 70 (all but one loop), Slot0 0xBB320 1240 -> 1235 (stand-in only).
No MATCH; nothing lost.

- **A stand-in with the wrong convention costs a whole function.** The harness GetBuddyState 0x1BDCD0 stand-in
  (this=ECX, name=EAX, out=ESI in the game) used `this` in arithmetic and took it on the stack; the game's
  callers do `lea esi,&state; lea eax,name; mov ecx,0x57C1CC; call`. The real body (online_007.cpp) in the
  stand-in file fixed the call sites (713 -> 698 alone, and the rest of the work only scored once it was in).
  standinaudit flags these; read every call site's set-up in the full diff first.
- **Row index written at every use.** 0xBBB90 recomputes `i - m_scroll` from a fresh `[edi+0xE80]` load before
  every row access (`mov edx,[edi+0xe80]; mov eax,ebx; sub eax,edx; lea/shl`): the source indexes
  `m_names[i - m_scroll]` each time, no `row` local (the stores through `this` may alias m_scroll). Where the
  game keeps the row in a stack slot (`mov [esp+0x20],ecx` before the name comparison) that block has a local.
- **Bool locals in stack bytes = address-taken outs of an inlined helper.** `pending` lives in `[esp+0xB]`
  (`mov [esp+0xb],al` on both arms) because it is GetBuddyFlag 0x1BDD50's `bool *out`, inlined here and called
  out of line from 0x93FA4 (R6e twin: a static inline copy in the TU). The `known` byte (`sete [esp+0x1f]`) is
  the result of a second inlined helper (status text + GetBuddyState + "Offline" fallback).
- **WStrNCpy inlined.** The `saved` name copy (`mov cx,[edx]; ... sub edx,esi; ... cmp eax,ebx; mov [eax],cx;
  jb`) is WStrNCpy 0x1B2E20's body (`*dst = *src; while (dst < last) { if (!*src) return; *++dst = *++src; }
  *last = 0;`), not a for loop with the bound test first (713 -> 698 together with the stand-in).
- **An else-if arm the game lays out last.** `test eax,eax; je <state0>; jle; cmp 5; jg` with the state==0
  block after the 1..5 block = `else if (state != 0) { if (state > 0 && state <= 5) ... } else { state 0 }`.
  The plain `else if (state == 0) ... else if (1..5)` chain lays it out first, and listing the 1..5 arm first
  tests it first (176 -> 78; that order 109).
- **A clamp whose constant store the game shares** (`cmp eax,9; mov pos,cx; jge <the other branch's
  mov word [..],9>`) is `if (count < 9) m_list.count = count; else m_list.count = 9;`, not `count < 9 ? count :
  9` (182 -> 176).
- **Kept dead stores through the same register.** 0xBAB00 initialises the new root node twice (pos, size,
  colour) and the game keeps both sets of stores through EAX. Two `ResetSprite(root)` drop the first pos/size
  (dead-store elimination); `ResetSprite(root); m_root = root; ResetSprite(m_root);` keeps them, because the
  load of m_root (forwarded to EAX, no instruction) may alias the first stores (392 -> 349). esc150's
  "another access path" rule, with the path folded away after DSE.
- **Hoisted white temporaries.** `movss [esp+0x60..0x6c],1.0` x4 before the loop and `movaps xmm2,[esp+0x60]`
  / `movaps [eax+0x210],xmm2` inside = a block-local `CVec4 white; SetWhite(white); ic.colour = white;`
  (the constant stores are loop-invariant and hoisted; operator= copies `.v`). Four scalar stores into the
  member (349) or a function returning CVec4 (int copies through EBX/ESI, 377) are other code (349 -> 269).
- **Data fixed by reading the stores:** the table anchor is (0, 1) (`movss [esp+0x5c],xmm0` with XMM0 = 1.0,
  Ghidra `local_44 = 1.0`), the name/state text pivots are (0, 0.5), and `name` is `char[0x10]` (the slot
  ends at the frame top; 269 -> 254). Func_BAB00 returns bool true (`mov al,bl` / `mov al,1` at its exits)
  and Func_BBB90's flag is a bool (`mov al,[ebp+8]`).

Open: (1) the name comparison in 0xBBB90 and WStrCmp 0x1B3150 itself: the game's loop is not rotated (test at
the top, `jmp` back), ours always is (pointer, index, hand-written, while/goto, result-variable forms); one cause
for both. (2) 0xBAB00's panel invSize: the game divides x, stores and copies it out, then divides y; every
CVec2-building form divides y first. (3) 0xBAB00's strength-reduction bases in the row loop (names+0x20,
icons+0x30, rows+0x28 in the game) and its EBX zero re-materialised per j iteration.

## esc164: loop rotation

Report build/reports/esc164.txt; labs build/agent_esc164/ (vv.cpp: WStrCmp variants selected with
`/DV=n` in `--flags`; wait.cpp: a wait loop, read with `--dump _Wait`; loopscan.py / loopcmp.py: scanners).

**c2 rotates every `while`, `for` and `for (;;)` loop**, and goto loops too: the head test is copied in
front of the loop and the loop ends in a backward conditional jump. Flags do not change it (/O1, /Os,
/O2 /Os, /Og alone, /Ox, /G5, /Op: WStrCmp lab, all rotated, 22-36). `do { } while (1)` rotates as well
(38). **A loop stays unrotated (test at the top, `jmp` back) when it is a `do { } while (cond)` whose
`cond` is already decided by an exit inside the body**: the bottom test folds into an unconditional
`jmp` to the top. WStrCmp 0x1B3150: `do { c = *a; if (!c) {...} d = *b; if (!d) return 1; if (c < d)
return -1; if (c > d) return 1; a++; b++; } while (c <= d); return 1;` MATCH (`c > d` returned, so
`c <= d` is true: `ja exit; add; add; jmp top`). `while (c == d)` is NOT folded (27: c2 does not derive
== from !< and !>); `while (c >= d)` and `while (!(c > d))` fold (4). For a wait loop the same shape is
`int s; do { s = g; if (s == K) break; Poll(); } while (s != K);` (wait.cpp V2: `cmp [g],0x17; je;
call; jmp`), where `while (g != K) Poll();` and its goto/for-break forms rotate (V1, V4, V5).

Side findings on WStrCmp:
- With `d = *b` loaded before the `!c` test (and `return d ? -1 : 0`), LTCG gives b the EAX home
  (copied to ESI) and a EDX, the reverse of the game (score 4). Loading d after the test, with
  `if (*b) return -1; return 0;` in the `!c` arm, gives the game's a=EAX->ESI, b=EDX: MATCH (vv.cpp
  V21; a `const UTF16 *q = b` copy for the walk also fixes it, V16/V19/V20). c2 still schedules the
  single *b load before the `je` out of line.
- The two returns of the `!c` arm also matter inlined: `(d ? -1 : 0) == 0` after inlining keeps a
  `neg ax; sbb eax,eax; test eax,eax` (0xBBB90 66), the two-return form folds into the game's
  `cmp word [esi+eax],0; jne`.

Open (0xBBB90, 70 -> 61 with the do-while WStrCmpInline twin): ours pads the unrotated loop's head
(`jmp +n; lea ebx,[ebx]`, c2 aligns the head of the folded do-while; the wait lab pads too) and walks
`saved` with the roster name as the offset; the game neither pads nor walks saved. The do-while form
with d loaded before the c test walks the right pointer and does not pad (64), so both follow the
loop-head block's contents. Whether the game's form is a different source shape (no padding in the
game anywhere in these loops: 0xD97E1, 0xBC1B6) is open. A guess not confirmed: the game's unrotated
loops are rotated loops whose peeled head test and bottom test came out identical and were
tail-merged; in our wait lab the two never come out identical (`mov eax,[g]; cmp eax,ecx` vs
`cmp [g],ecx`), so it could not be tested.

Scanner (build/agent_esc164/loopcmp.py, could become a tool): for each NONMATCHING function, count
unrotated loops in the game (a backward `jmp` to a head T; no backward conditional jump into [T, jmp);
a conditional exit inside; no `ret` or outward `jmp` inside, which removes cross-jumped tails) and in
our harness build (build/harness/src__<tu>/case.dll), and list those where the game has more. Result:
0x16D420, 0x175B10, 0xD9730, 0xD9860, 0xDD9C0, 0xDAED0, 0xDB4E0, 0xEAC60 (plus 0xBBB90 before this
batch). loopscan.py lists every game function with an unrotated loop (116, 30 of them MATCH; most of
the MATCH ones are `for (;;)` loops whose head test is not an exit, e.g. 0x1BEFF0, which c2 does not
rotate either).

## esc165: the track-region cluster (CgsIDToString 0x1AECC0 + `cmp al,'A'/'E'/'U'`)

Report build/reports/esc165.txt. The blockscan pair `mov mov push push lea call mov add cmp je` /
`xor cmp sete dec and mov jmp` is the expanded GetTrackRegion (0x1586A0) or CIdList::GetRegion
(0x157630): CgsIDToString (0x1AECC0, id on the stack, buf=EDI, cdecl; its convention was already right in
every harness: the stand-ins are the real valuedb/cgsid body) into a 16-byte stack buffer, then the first
letter of the track variant's name ("US_C1_V1", g_trackVariants 0x39EBC0, 36 x 8 bytes): 'U' 0, 'E' 1,
'A' 2, else 3 (ETrackRegion). The helper block itself was already right in 0x158400, 0xB2520 and
0xD8530 (only its stack offset differed, i.e. the frame); the cause was in the helpers around it:

- **The game expands plain functions at some sites and calls them at others** (R6e dual helpers):
  GetEventTrack 0x1582D0 is called from 0x158400 but expanded in CountCourseEvents 0x157CE0; CIdList::Find
  0x1575F0, FindTrackIndex 0x158640 and CIdList::GetRegion are called from Func_8D020 but expanded in
  Start 0x8C920 (same TU). The expanded copies now come from one header of inline twins,
  include/assets/trackregion.h: IdListIndexOf, TrackIndexOf, TrackIdRegion, TrackRegionAt, EventTrackOf,
  TrackVariantRegion (index + region), EventTrackRegion (event -> track -> index -> region).
- **Write the chain through named locals, not nested arguments.** In 0x157CE0
  `TrackRegion(FindTrackVariant(EventTrack(EventId(e))))` scored 73 (the index in ESI instead of ECX,
  `lea eax,[esp+..]` instead of the game's `mov eax,edi` for CgsIDFromString's buffer, other byte-load
  order); `CgsID track = EventTrack(..); int index = FindTrackVariant(track); TrackRegion(index)` (in
  the caller or inside a wrapper inline) matched. Same bodies, `static inline` vs `__forceinline` made
  no difference.
- **A call result used as a subscript of a read-modify-write**: `g_courseEventCount[GetEventCourse(..)]++`
  keeps the element address (`lea eax,[eax*4+base]; mov [eax],edx`); the game indexes twice
  (`mov edx,[eax*4+base] .. mov [eax*4+base],edx`) = `int course = GetEventCourse(..);
  g_courseEventCount[course]++;`. 0x157CE0 7 -> MATCH.
- **Index-or-default text as one ternary**: `int text = 0x4E9; if (v > -1) text = tbl[v];` puts the
  `cmp -1` on the loop exit; the game's not-found exit loads 0x4E9 directly and the found path tests
  -1 out of line = `x = v > -1 ? tbl[v] : 0x4E9;` with v from the return-form TrackIndexOf. 0xB2520
  62 -> 12.

Results: 0x157CE0 113 -> MATCH; 0xB2520 83 -> 12 (only the frame left: 0x20 vs 0x18, two dead dwords;
suspect the `int &` field references); 0x8C920 778 -> 613; 0xD6D20 1468 -> 1328; 0xC5B20 1288 -> 1224
(its this=EBX entry is the main cause). 0x158400 (94), 0xD8530 (1538) and 0x1D4C0 (1022) were not caused
by the helper: 0x158400 keeps the profile in EBP and `best` on the stack, with
`movsx eax,byte [esi+ebp+0x386]; test eax,eax` where ours tests AL; 0x1D4C0 zeroes its count tables with
unrolled stores where ours has memset (rep stosd), and adds per region through a switch.

## esc166: loop-head padding and the merged pointer walk

Report build/reports/esc166.txt; labs build/agent_esc166/ (pad.cpp: a wait loop behind P byte stores,
`/DP=n /DV=1|2`; walk.cpp: an inlined WStrCmp, `/DV=1..10`, read with `--dump Find`; padstats.py).

**Loop-head padding follows the head's offset, not the loop's shape.** pad.cpp moves the esc164 wait loop
by 7 bytes per step: c2 pads the head to 16 exactly when <= 8 bytes are needed (need 1 `nop`, 3 `lea
ecx,[ecx]`, 4 `lea esp,[esp]`, 6 `lea ebx,[ebx]`, 7 `lea esp,[esp+0]` (7-byte form), 5 and 8 `jmp head` +
lea), never at need 9-15; rotated loops (V1) behave the same. Over the game (`python tools/loopcmp.py
--padrule`, ~4,700 heads in the LTCG regions) the rule is statistical: heads reached by fall-through are
padded ~95% of the time at need 1-7, 43% at 8, 20-30% at 9-10 and almost never at 14-15; bigger loops
pad at larger needs more often (padstats.py: loops <= 16 bytes pad 5/43 at need 8, 0/33 at 10; loops >
64 bytes 51/97 and 27/82), and heads behind a `jmp`/`ret` or also entered by a forward jump are almost
never padded. So the exact threshold depends on something we have not modelled (loop size/weight), but
the practical rule holds: **padding in ours that the game lacks means the bytes in front of the loop
differ.** 0xBBB90 SetupBuddyData: the WStrCmp loop head sits at +0x626 in the game (need 10, no pad);
ours had one extra `mov ecx,eax` (2 bytes) in front, need 8, `jmp; lea ebx,[ebx]`. Fixing that
instruction removed the padding. loopcmp.py lists PAD/NOPAD functions; read them as size differences.

**c2 merges two pointers walked in step into one register plus an offset and keeps the SECOND one.**
WStrCmp's `a++; b++` inlined into a caller becomes `b` in a register, `a` as `[off + b]` (walk.cpp: ten
forms, all the same: increment order, declaration order, local copies p/q in either order, int c/d,
both loads at the top, swapped call arguments (then the other string is `b`), reversed parameter
declaration). The kept pointer is the one the body dereferences second (`d = *b`), whatever its value
or position in the parameter list. 0xEAC60's two copies follow this (`WStrCmp(g_defaultRecordName,
name)`: name walked). 0xBBB90's copy walks the FIRST-loaded string (the roster name, `mov dx,[eax]`
first, `cmp word [esi+eax],0` in the `!c` arm), which no two-pointer form gives (61, or 40 with the
call swapped). Written with one walked pointer and a byte offset (`int off = (const char *)b - (const
char *)a; ... d = *(const UTF16 *)((const char *)a + off); a++;`) it gives the game's code with only a
register swap left (9: off/m_scroll in EDX/EAX vs the game's ESI, c in SI vs DX; off declaration order,
`UTF16 d, c`, int-cast offset, `i - m_scroll` inline: all 9). Treat the offset form as the recipe for a
game walk whose first-loaded pointer is the register one; the original source probably differs
(another string helper), but no natural form was found.

**Applying esc164's do-while to the listed functions.** 0xEAC60 FeListScroll (widgets/recordlist): the two
inlined copies are the mode 1/2 tests in front of the `L"$ "` copy, not the mode 3/4 ones; with a
TU-local do-while WStrCmpInline there both loops come out unrotated, 1237 -> 1190 (at mode 3/4: 1350,
the loops land at the end). 0x16D420 AIAddSweptBox (ai/aiavoidance): `for (;;) { f = KeyNodeFlags(); if (f == 0
|| ++iter == 0x80) break; ... }` peeled the call; `do { ... } while (f != 0);` keeps one call at the head
like the game (1936 -> 1945: the game sets the call's arguments up in a shared latch block, from stack
slots, ours at the head). Its other three unrotated game loops are `while (id != 0xFF)` walks whose
condition changes at the end of the body, so the esc164 fold does not apply; open. 0x175B10
UpdateTarget (ai/aiplanner): the draft has 2 of the game's 5 loops (291 vs 363 instructions), so the loop
shape is not its first problem; not attempted. For CB3SatNavComponent's loader waits (0xD9730, 0xD9860,
0xDD9C0, 0xDAED0, 0xDB4E0, held by esc165) use esc164's `int s; do { s = FeLoaderRaw<int>(0x23C); if
(s == 0x17) break; WidgetStreamPoll(); } while (s != 0x17);`; in 0xD9730 the game loads 0x17 into EDI
before the loop (`cmp [g],edi`), and any padding there will follow the bytes in front.

**tools/loopcmp.py** (from build/agent_esc164/loopcmp.py): per NONMATCHING function, unrotated loops
(the LAST backward branch to a head is an unconditional `jmp`, a conditional exit inside, no `ret` or
outward `jmp` in the range; esc164's version also rejected any backward conditional jump into the
range, which hid loops with a `continue` edge or an inner loop) and padded heads, in the game and in
our last harness DLL. Output build/reports/loopcmp.tsv; `--va` lists every head with its pad and need;
`--padrule` prints the game's statistics above. First run: 1304 NONMATCHING functions, ROT 16 (0x16D420,
0x16F6C0, 0x1742F0, 0x175190, 0x175390, 0x175B10, 0x176290, 0x178630, 0x1B7EF0, 0x93B60, the five
CB3SatNavComponent waits, 0xEAC60), PAD 143, NOPAD 149; after this batch ROT 14, PAD 143, NOPAD 148.

## esc167: trackregion.h consolidation and the loader wait loops

Report build/reports/esc167.txt (docs/research/batches/esc167.md).

**trackregion.h takes every private copy without a score change.** widgets_004/005 (EventRegionOf ->
EventTrackRegion), CB3SatNavComponent (TrackRegionOf -> TrackVariantRegion), C_vt_003ABECC and C_vt_003AC0F8
(TrackRegionOf -> TrackIdRegion), profile/profile (TrackRegion -> TrackRegionAt, FindVariantIdx/TrackVariantSlot
-> TrackIndexOf) and camera/regions (`GetTrackRegion(FindTrackIndex(GetEventTrack(e)))` with harness inline
copies -> `CgsID track = GetEventTrack(e); TrackVariantRegion(track)`, GetEventTrack stays a call there):
every MATCH kept, every score equal (0x1D4C0 1022 -> 1021). The switch-form TrackIdRegion and the
`default:`-inside-switch or if-chain private bodies compile the same; `inline` vs `__forceinline` too.

**The game's unrotated wait loops are rotated loops whose two tests were cross-jumped.** Evidence in the
game: 0xD97DC, 0xDA05F and 0xDDCBC load the constant into a register first (`mov edi,0x17; cmp
[0x4D4244],edi; je out; mov esi,..; call StreamReady; jmp back`). c2 puts a constant in a register only
when it is used more than once at register allocation (as with 0x1A in ESI in the same functions, used by
the `!= 0x1A` test and the store), so these loops had two `cmp [g],0x17` (peeled + bottom) that a late
pass merged. 0xDB891 (Func_DB4E0) is the same loop left rotated: the guard `cmp [g],0x17; jne` jumps
straight into the body, and the peeled test has other instructions scheduled between it and its `je`.
0xDB080 (Func_DAED0) is reached only by jumps from both if/else arms and is padded (`lea ebx,[ebx]`), so
esc164's "the game never pads these heads" does not hold there. In our builds the rotated forms
(`while`, explicit peel `if (g != K) do Poll(); while (g != K);`, a `while` on a separate symbol for the
state) keep `mov edi,0x17` too, but the peeled load is scheduled above the preceding 0x1A store (`mov
eax,[g]; mov edi,0x17; cmp eax,edi; mov [+0x240],esi; je`), so the two tests differ and nothing merges
(0xD9730 28). Why the game's scheduler kept `cmp [g],edi` behind the store (it does at all four sites) is
open; it is not volatile in our forms, nor the store through a separate symbol.

So esc164's do-while is the closest form, not the original one: 0xD9730 28 -> 11, 0xD9860 208 -> 154,
0xDD9C0 141 -> 133. What is left in each is the same three-row tail: the game's `mov edi,0x17` (5 bytes)
where ours has the immediate in the cmp, and therefore head padding in ours (esc166: the 5 missing bytes
move the head to need <= 8). 0xDAED0's wait loop already matched (its head is a join point).

Side finding (0xDAED0 568 -> 455): the movie chosen for the picked vehicle was inverted in our draft (the
game stores 0x80 for a LOCKED entry: `movzx edx,[sel]; ..; cmp eax,-1; je m08; mov dl,[eax+g_unlocked];
test dl,dl; sete al; test al,al; jne 0x80` = `if (!IsLocked(entry re-read)) m_08 else 0x80`, the
re-read because two calls intervene); `CVec2 box = GetLayoutBoxPos(..)` before the quotient sum (the
game calls first); the 0x571740 and 0x571750 pairs are stored as CVec2 copies (integer moves). Left: the
game also copies the call result and the quotient pair into temporaries with integer moves before the
`addss` (a by-value sum; by-value CVec2 parameters do not compile, C2719 align(8)). The padding register
also differs at 0xDB07A (game `lea ebx,[ebx]` 6 bytes, ours `lea ecx,[ecx]` 3 bytes after a 3-byte-larger
block), i.e. a size difference in front, per esc166.

## esc168: three scheduling/convention near-misses closed

Report build/reports/esc168.txt (docs/research/batches/esc168.md). Three MATCHes from three different causes.

**A pointer made from raw byte arithmetic is an alias barrier; a member access is not.** NameEntryActivate
0x7A4F0 (score 8): the game loads `view->name[0]` (+0x40) after the two word stores to the menu header
(+0x48/+0x4A) and the title chain; ours hoisted the load above the stores. Written as `view->header.count =
0` the compiler knows the stores and the load are different fields of one object and may reorder them.
Written through `SMenuHeader *header = (SMenuHeader *)((char *)screen + 0x48);` (the form the look-alike
ShowMenu functions 0x8D330/0xB2E50 use, `header = (SMenuHeader *)(p + 0x18)`), the stores go through an
unrelated pointer, the load can't pass them, and the function MATCHes. `SMenuHeader *header =
&view->header` (a typed member address) was worse (31): the address-of keeps the field identity. Use it when
the game keeps a load below stores that ours hoists above them (the reverse of the "store forwarded" cases).

**c2 emits the last of a run of independent global copies first.** ApplyHostResult 0x6D9C0 (12, all
instructions agree, only "addresses map inconsistently" over three globals): the source `tour = s[0x28]; b70
= s[8]; b74 = s[0xC];` came out in the order b74, tour, b70; the game's order tour, b70, b74 comes from
writing `b70; b74; tour` (MATCH). When only the address mapping of a block of `g = x` copies disagrees, rotate
the statements: the game's first copy is the source's last.

**esc44's wrapper also covers a non-aligned callee's EBX param under a body-local CVec2 temporary.**
ShowJoinProgress 0xAA2F0 (9): WStrFormat's arg in EBX (`xor ebx,ebx` before the call) went to the stack
in ours; esc155 had shown that the HarnessFormat call sites alone give EBX. The cause was ShowJoinProgress's
own body: the inline ShowTextPanel's CVec2 temporary makes it an aligned caller (R11/esc43). Calling
WStrFormat through `static __forceinline void JoinFormat(dst, fmt, name) { WStrFormat(dst, fmt, name, 0, 0,
0); }` (no aligned object) gives the game's code (MATCH, the other 9 MATCHes in the TU kept). Other
WStrFormat callers with an inline CVec2/CVec4 and `push ebx`-style arg setup (the "ebxhunt" final-link
losses) are candidates for the same wrapper.

Not closed: 0xBBB90 (9, pure register swap off/m_scroll ESI vs EDX/EAX; a name local and split c/d
declarations: 9); 0xB2520 (12, frame 0x20 vs 0x18: the `int &` field references were not the cause, a
TU-local SSelectionView struct gives the same 12; without the TrackIndexOf line the frame grows to 0x28, so
the two dead dwords are spill-allocation leftovers); 0x12C670 (9, SIB base/index order does not follow the
source's operand order: three address forms all 9); 0x149DB0 (12, a by-value CVec3f helper and a reused temp
both 12); 0xA6140 (15 -> 14 with C_vt_003ABDEC's named `items = m_items` copy after item 0; the list/items
EAX/ECX swap remains); 0xC0960 (58) not attempted.

## esc169: the done-flag wait loop

Report build/reports/esc169.txt (docs/research/batches/esc169.md); labs build/agent_esc169/ (w2.cpp: a wait
loop behind a store, `/DV=n`, read with `--dump _Wait`; tu.cpp: CB3SatNavComponent with `/DV= /DW=` variants).

**An unrotated loop with its constant in a register is a done-flag loop.** The game's waits at 0xD97DC
(Slot0), 0xDA05F (Release) and 0xDDCBC (Func_DD9C0) are `mov edi,0x17; L: cmp [0x4D4244],edi; je out;
mov esi,0x4D4008; call StreamReady; jmp L`. The source is

    bool idle = false;
    while (!idle) {
        if (state == 0x17)
            idle = true;
        else
            Poll();
    }

(`do { ... } while (!idle);` gives the same code). c2 threads the flag away: both tests of `idle` become the
same `state == 0x17` compare (so 0x17 has two uses at register allocation and gets a register), and the
two identical compare blocks are merged afterwards, leaving the test at the top and a `jmp` back.
w2.cpp, all behind a `g_req = 0x1A` store:

- `while (g != K) Poll();`, explicit peel `if (g != K) do Poll(); while (g != K);`, goto with two tests,
  `for (; g != K;)`, `for (;;) { if (g == K) break; Poll(); }`, `int s = g; while (s != K) { Poll(); s = g; }`:
  all rotated, and the peeled test is always split (`mov eax,[g]; mov ecx,K; cmp eax,ecx`) even with
  nothing in front of the loop or at a join point; only the bottom test is `cmp [g],ecx`. So esc167's
  "the peeled load is scheduled above the store" was a symptom: c2's rotated copy never folds the load,
  whatever the aliasing (volatile store and load: still split).
- esc164's `int s; do { s = g; if (s == K) break; Poll(); } while (s != K);` and `do { s = g; if (s != K)
  Poll(); } while (s != K);`: unrotated, `cmp [g],K` immediate (the bottom test folds before register
  allocation).
- `do { if (g == K) break; Poll(); } while (g != K);` and a do-while on an inline `IsIdle()`: rotated,
  both loads split, immediate (c2 CSEs the bottom load into the next top test).
- `bool idle; do { idle = g == K; if (idle) break; Poll(); } while (!idle);` (and `for (bool idle = false;
  !idle;)`, `bool busy = g != K`): unrotated, K in a register, but the flag stays (`sete al; test al,al`);
  as `int`: `xor eax,eax; cmp; sete; test eax,eax`.
- `if (g == K) idle = true; else Poll();` inside `while (!idle)` or `do .. while (!idle)`: `mov ecx,K; L:
  cmp [g],ecx; je out; call; jmp L` = the game.

Results: 0xD9730 Slot0 11 -> MATCH (with the case-2 colour reset written through a `CGt2dFrame *node =
m_228` local: `node->colour` keeps the node in EBX and adds 0x10 with `lea`, where the `(CVec4 *)(m_228 +
0x10)` cast form loaded into EAX and `add eax,0x10`; `&node->colour` through a CVec4 pointer local also
4). 0xD9860 Release 154 -> 148 (its wait loop now equal, no head pad). 0xDD9C0 133 -> 129 (loop equal
except a `lea ecx,[ecx]` pad caused by the register differences in front, esc166). 0xDAED0 455 = 455: at
0xDB080 the head is a join of two if/else arms and the game's 0x17 is an immediate; the done-flag form
gives exactly that too, so all four sites now share one source form. 0xDB4E0's loop (0xDB891) is a
genuine rotated `while` (guard threaded into the body from an earlier `state == 0x17` test, immediates)
and stays a while.

What the loops wait for: CB3FrontEnd +0x240 is the background movie index, +0x23C its state (0x18 closed,
2 buffer set up, 0x17 open; StreamReady 0x151D0 advances it one step per call). Movie 0x1A is
`D:\tracks\_FEMain.xmv` (g_feMovieNames 0x383600[0x1A] -> 0x3A8E04), 0x80 is `D:\tracks\Static.xmv`
(0x3A8480), 0x1B `D:\ovid\complock.xmv`. Slot0/Release/Func_DD9C0 switch the background back to the
front-end main movie when it is not already playing (Func_154A0 closes the current movie, StopMovie
stops its soundtrack) and block until it is open; Func_DAED0 switches to the picked vehicle's preview
movie, or static noise for a locked one.

Scan for more: a game loop head preceded by `mov r,imm` and tested as `cmp [mem],r` with a `jmp` back
(tools/loopcmp.py --va lists unrotated heads) is a done-flag candidate.

## esc170: the WStrFormat1 wrapper and the other WStrFormat callers

esc168 matched 0xAA2F0 by calling WStrFormat (0x1B2FF0: 5 stack args + arg4 in EBX, caller pops 0x14)
through a TU-local `static __forceinline` wrapper. esc170 checked the seven NONMATCHING WStrFormat callers
left by esc155/esc157 for the same symptom: ours pushes a sixth argument and pops 0x18 (`push eax; push eax`
zeros, `add esp,0x18`) where the game has `xor ebx,ebx` and pops 0x14.

1. Only FeTitleApplyStyle 0xC8CD0 had it (its body holds two CVec2 locals: an AE W function, R7b). Through
   the wrapper, 195 -> 138. The other six already pass arg4 in EBX (0x98E80, 0xD6250, 0x71F30's caller
   pattern, 0xB3E70, 0x615D0, 0xA3D80); in 0x615D0 and 0xB3E70 a wrapper changes nothing (104, 89), so a
   wrapper is not a general cure for differences near a WStrFormat call.
2. The wrapper is now shared: `WStrFormat1(dst, fmt, arg)` in include/cg1/wstring.h; 0xAA2F0 (esc168's
   JoinFormat) moved onto it and still matches. Use it only where the symptom above shows.
3. `heap += n` versus `heap = p + n` (a bump allocator): `UTF16 *t = g_feTextHeap; g_feTextHeap += 0x40;`
   gives the game's `mov ecx,[g]; mov esi,ecx; add ecx,0x80; mov [g],ecx` (load, copy, add on the loaded
   register). `g_feTextHeap = t + 0x40` gives `mov esi,[g]; lea ecx,[esi+0x80]` (0xC8CD0 91 -> 38). In
   0x71F30 the game shows the same shape and `+=` was already there; `= dst + n` cost 10.
4. A common load hoisted above a two-arm branch in the game (`mov ecx,[g_textBank]; mov edx,[ecx+0xc]`
   before `cmp eax,2; jge`) = a local read before the branch and used by both arms (`const UTF16 **strings =
   g_textBank->strings;`): 0xC8CD0 118 -> 101; with the per-arm `fmt = strings[752]` read before the name
   stores, 91.
5. A call argument the game loads before another one (`mov ecx,[tex]` before `movsx eax,[w+8]` for
   `Alloc(g_feTexDict.m_textureId, w->m_layer + 2)`) = that argument read into a local first (0xC8CD0 38 -> 22).
6. 0x615D0: the game's flagB arm pushes its own WStrFormat args and jumps into a shared `lea edi; xor
   ebx,ebx; push edi; call` tail = two source calls (one per arm, each with its own fmt local), cross-jumped
   by c2 (135 -> 104). 0xA3D80 is the opposite: the game keeps two near-identical calls apart (the text in
   ECX in one, EAX in the other) where ours cross-jumps them into one (264 vs 286 insns): open.

Left in 0xC8CD0 (22): the `strings` local lands in ECX (game EDX) and the pivot push / `w->m_14` store
schedule before SetPromptText.

## esc171: the done-flag form for walks and pumps

Report build/reports/esc171.txt (docs/research/batches/esc171.md); labs build/agent_esc171/ (tu16.cpp,
tu16b.cpp, tu14.cpp, abf94.cpp, onl1.cpp: TU copies with `/DV=n` variants; run.sh / run2.sh).

**esc169's done-flag loop is the general source of the game's unrotated loops, not only of wait loops.**
The value tested need not be a constant in a register: a NULL test of a call result (PollDialog10 0x93B60
`name = BuddyApiNameAt(..); if (!name) ...`), a `size <= 0` test (receive pump 0x1B7EF0) and the AI's
`id == 0xFF` road walks all come out top-tested with a `jmp` back when written as

    bool done = false;
    while (!done) {
        id = nodes[node].m_seg[link]; next = ..;    // loads at the head (0x175190, 0x93B60, 0x1B7EF0)
        if (id == 0xFF)
            done = true;
        else {
            ...                                     // break / return / goto for the other exits
        }
    }

or with id/next loaded in front of the loop and again at the end of the else, when the game's head is the
compare alone (`cmp al,0xff; je`: the kind-4 walks of 0x16F6C0, the three walks of 0x16D420). esc164's
do-while (`do { ..; if (id == 0xFF) break; ..; } while (id != 0xFF);`) gives the same code where the test
follows the loads (0x175190 91 = 91, 0x93B60 106 = 106, 0x1B7EF0 59 = 59), and `do .. while (!done)` too.
`while (id != 0xFF)` with the loads at the bottom, `for (;;) { ..; if (id == 0xFF) return; .. }` and the goto
loop all rotate.

**In the AI walks the segment address comes after the ClearAhead test.** The game indexes
`g_roadSegs[id].m_track` for the expanded ClearAhead (`shl esi,3; mov ebx,[esi+0x60EA30]`) and makes
`&g_roadSegs[id]` (`lea edi,[esi+0x60EA2C]`) only after it. `if (!ClearAheadInline(g_roadSegs[id].m_track,
n, 1)) break; CRoadSeg *s = &g_roadSegs[id];` instead of `CRoadSeg *s = &g_roadSegs[id]; if
(!ClearAheadInline(s->m_track, ..))`: 0x16F6C0 293 -> 220 (with the done flag; 327 before), 0x16D420 1837 ->
1789 (but 1953 without the done flag: the two changes go together).

Results: 0x1B7EF0 158 -> 2 (also a harness fix, below), 0x93B60 173 -> 106, 0x16F6C0 327 -> 220, 0x16D420
1945 -> 1789, 0x178630 193 -> 157, 0x175190 123 -> 91. Not taken: 0x1742F0 AILaneLength (189; the done flag
is unrotated but c2 merges the id load into the head as well, 196-244) and 0x175390 AILanePoint (108; the
done flag flips the LTCG parameter homes to lane=EAX/seg=ECX, 111). 0x176290 (its two lane-hop walks are
written as one `for (link)` loop over MvpLinkSeg; the game has two `id == 0xFF` walks) and 0x175B10 (draft
has 2 of the 5 loops) need restructuring first.

Limits seen:
- **A second flag loop in the same function may not be threaded.** 0x178630 RoadLinkReaches: the link-0
  walk comes out right, the link-1 walk (loads at the head, exits `return false` / `goto step`) keeps its
  flag as a stack byte (`mov byte [esp+0x1c],0 .. test al,al`), with the same or a separate flag variable;
  esc164's do-while there duplicates the walk (302).
- Harness: 0x1B7EF0's CheckPacketParity stand-in (g_sink body) was given pkt=EAX/len=ECX by LTCG where the
  game has ECX/ESI; with the real body (src/cg1/online/xnetlink.cpp, copied into
  harness/cg1/online/netpeers.drv.cpp) the convention is right and 59 -> 2. What is left there is the
  order of the two argument moves before DispatchMsgSlot (`mov ebx,ebp; mov esi,eax` in the game, reversed in
  ours; `if (CNetPlayer *p = ..)` and a msg copy local: same).
- 0x93B60: with the loop right, ours pads the loop's exit block (`lea esp,[esp]` before the m_150 test) and
  the game pads a later loop head (+0x14F); one EDX/EAX choice in the 0x4D text arm.

## esc172: the two esc161 large functions, second session

Report build/reports/esc172.txt (variant specs build/agent_esc172/*.json for build/agent_esc161/gen.py).
Results: Func_C0960 0xC0960 (carstats, showroom intro camera) 58 -> 0 MATCH; CB3EventSummaryComponent::Show 0xC4AC0
364 -> 298. Nothing lost (progress.py on both TUs: only 0xC0960 changed).

- **An out-of-line header inline needs a COMDAT stand-in (R8 applied to a harness).** 0x340E0 is the out-of-line
  copy of vec4.h's asm `Lerp`, so the game's callers assume it clobbers every XMM register (R8 "COMDAT callees
  hide their clobbers"). The carstats driver defined the stand-in as a plain function; LTCG then knew it writes
  only XMM0/XMM1, and 0xC0960 kept case 3's `c.z = 0.0f` in XMM2 across Lerp and StartFlash and reused it for
  `m_ec = 0` (so case 3's tail was not shared with cases 1/2, and the zero sat in XMM2 instead of XMM0). Defining
  the stand-in `inline __declspec(noinline)` (with one driver call so the COMDAT is emitted) gave the game's code:
  58 -> 28. A quick diagnostic was `xorps xmm2..xmm7` in the stand-in's asm (also 28; only xmm2: 91, the zero moved
  to XMM3). Symptom to look for: a float constant or value kept in XMMn (n >= 2) across a call where the game
  re-materialises it, with the callee being an out-of-line header inline (Lerp 0x340E0, CVec4 operators, ...).
- **A scaled member assigned in two statements.** Case 4's `cam.row[3].y = (s*0.4f + 0.75f) * (lo - hi);` gave
  `mulss xmm0,xmm1` and the s/lo/hi spills in other slots; `cam.row[3].y = s*0.4f + 0.75f; cam.row[3].y *= lo - hi;`
  (or a local `y` with `y *= ...`) gives the game's `mulss xmm1,xmm0` and all three slots: 28 -> 4. The operand
  swap, `hi` first, folding the scale into s and a `k` local (esc161) all gave identical code.
- **Block-scoped vector locals reorder the call-result temporaries.** The last 4 points were the four Lerp result
  temporaries (no direct reference, only `lea eax,[esp+k]`) in the reverse order of the game's (game: case 2 lowest,
  then 1, 3, 0). The a/c argument vectors were function-scope; declaring `CVec4 a, c;` inside each of cases 1-3
  gives the game's order: MATCH. Neither the temporaries' own form (named, assigned, wrapper, case order: esc161)
  nor `c, a` order or a/c before `cam` moves them; the scope of *other* locals does.
- **Show: a variable's initial value is the entry's constant register.** The game zeroes EBX first and stores
  `m_0B`, `m_68` and `big` from BL, then uses EBX for `m_rows = 0` in the call-free cases. That is `extra`'s
  initialiser: `unsigned short *extra = 0;` with no assignment in cases 3/8/9/17 (which reach the footer with the
  initial 0) and the per-case `extra = 0;` (esc161) kept only after loops/calls: 364 -> 304. Removing every per-case
  assignment instead: 587. One function-scope `int i` for the six row loops (the title loop keeps its own): 298.
  Left: a separate constant-zero web in EDI (free-list compares/stores, m_rows = 0 in 3/9/17/15) where the game
  uses EBX; extra declared first, assigned after the flag stores, `big` assigned late: no change.
- **Show's text[i] reloads are not an escape.** Storing `text` into a global (a hard escape) keeps the reloads
  CSE'd (`lea edi,&text[i]`, then `cmp word [eax],0` on the loaded value), while the game reloads `text[i]` even
  between `test` and `cmp` with nothing in between. So the escape idea of esc161 is ruled out; the two loads are
  separate expressions to the compiler (a source shape not yet found).

## esc174: audit of stand-ins for out-of-line header-inline copies

Report build/reports/esc174.txt. Follow-up of esc172's COMDAT finding (R8, ltcg-conventions "COMDAT callees hide
their clobbers"): the game's callers of an out-of-line header-inline copy (a COMDAT) assume the full standard
clobber set, EAX/ECX/EDX and every XMM register. A stand-in that LTCG can see through gives the caller a narrower
set, and the caller then keeps values in those registers across the call.

**Where the plain stand-ins were.** Most out-of-line copies are reached through the real header inline, which is
a COMDAT already: `#pragma inline_depth(0)` around the call, or a harness side file that includes
src/core/vec4.cpp or src/app/mathcopies.cpp under inline_depth(0) (harness/*.vec4.cpp, *.max.cpp). The audit found
the plain ones only where src calls the copy under **another name**:
- `Min_114E0` (extern "C", aliased to `?Min@@YAHHH@Z` with /alternatename; screens/groupboard BoardApply 0x8BFF0 and
  CB3SatNavComponent Func_DC3E0 0xDC3E0). Its driver bodies were `{ sink = a; return b; }`. The fix is the driver's
  opaque clobber call added to the body: 756 -> 741 and 1458 -> 1393. So the full-clobber rule matters for
  integer registers too, not only XMM.
- `Vec4LengthPlain` / `Vec4NegPlain` / `Vec4LerpPlain` (camera/blendcamera, CFlowTimer::Update 0x15D340).
  These stand-ins already ended in `g_fp()`, which gives the full clobbers, but they were plain functions, so LTCG
  gave them register conventions. As COMDATs with the originals' bodies (Length from the header, the
  operator- asm, the carstats Lerp asm; `inline __declspec(noinline)` plus an EmitPlain driver function that
  calls all three, reached through a volatile function pointer so the COMDATs are emitted) they gave
  195 -> 171. The original's call order in the
  acc update then gave 171 -> 160 -> 125 (`pull = d * gain; len = Length(d);
  acc = Vec4Add(Vec4Add(acc, pull * len), Neg(vel) * damp)`). What is left: LTCG schedules the side-effect-free
  Length COMDAT call after the Neg call, while the game calls Length first.
- src-side wrappers `static __declspec(noinline) float LengthOf(const CVec4 &v) { return v.Length(); }`
  (vehicle/cartags 0x18EA50, audio/trackaudio 0x150D40) stand for the out-of-line Length 0x13C10. `static` makes them
  local functions that LTCG can see into. Making them `inline __declspec(noinline)` gives 0x18EA50 323 -> 284.
  For 0x150D40 the harness reports "symbol not found", so its score can't be read; nothing else in audio/trackaudio
  moved.

Classified as already clobbering (no change): carstats Vec4LerpPlain (esc172), race/crashcamera/traffic/trafficvehicle
NormaliseLength (`g_fp` calls), and every real-body include. C_vt_003AAE48 ClampTop calls MinF under
inline_depth(0), so it is a real COMDAT. render/blursetup's LengthV is called only by the driver and doesn't matter.

**Not resolved: is NormaliseLength (0x2C0D0) a COMDAT?** Our src defines it as a plain member
(gamemodes/normaliselength, intrinsics with no asm), and 11 harness side files include that real body. trafficaxle.vec.cpp,
however, adds `xorps xmm4-7` to its copy because 0x19DF4A's caller spills its XMM values across the call.
The original's body writes ECX, EDX and XMM0-3. If the game's copy is a header inline (symbols.csv calls it "CVec4
header inline; out-of-line copy"), then all 54 callers assume full clobbers, and the 11 real-body includes give
them a narrower set. Test: make the copy `inline` in one TU's side file (e.g. a local
`inline __declspec(noinline)` definition in place of the include) and score that TU.

**Detection (scriptable).** For every harness function definition, or src declaration plus harness
definition, whose VA (from a comment on its line or the line above, a src
`/alternatename`, or a symbols.csv name match) is a header-inline out-of-line copy, flag it if its body is
none of the following: (a) `inline` together with `__declspec(noinline)`; (b) a call to a real header inline
under `#pragma inline_depth(0)`; (c) an indirect call through a volatile function pointer (`g_fp()`). The VA
counts as a header-inline copy when it has a `HEADER_INLINE(...)` marker under a `// FUNCTION:` line in src, or
its symbols.csv note says "header inline ... copy" or "out-of-line copy" (but not "plain copy"/"plain twin": the
R6e plain copies are real non-COMDAT functions with exact clobbers). Also flag src `static __declspec(noinline)`
wrappers whose whole body is one call to a header inline (`return v.Length();`). Form (c) is enough for
clobbers, but (a) also gives the original's convention.

## esc173: volatile policy

User policy (2026-10-17, docs/RULES.md): `volatile` in game code is a documented exception like hand asm. It is spelled
`MATCH_VOLATILE` (include/core/conv.h, `#define MATCH_VOLATILE volatile`; a PC build may define it empty) and only where
it is the only form found that matches, with a comment. Sweep of src/ + include/ (list: docs/research/batches/esc173.md):
all 58 code uses were rebuilt without it; 11 stayed plain (MATCH or the score equal/better: e.g. audioengine.cpp spill
0x1CCED0 100 -> 76, SyncSnapshotToSession `changed` 0x2AF10 126 -> 116, crashcamera.cpp 0x164FB0 95 = 95), the rest went
back as MATCH_VOLATILE after the plain form lost a MATCH or raised the score (e.g. 0x2A180 286 -> 720 plain, 0x13DE10
848 -> 901). A header use needs `#include "core/conv.h"` in that header (random.h, input.h, filedevice.h, carview.h,
musicplayer*.h got it). `g_timeNow` stays MATCH_VOLATILE because ~10 harness drivers define it `volatile float` (C2373).
Tooling uses (g_linkEscape*, harness_escape, g_fp) stay plain `volatile`. Method that worked: strip every use, one
forced full progress.py run (~20 min, background), compare per function with a pre-run snapshot, restore only the losers.

## esc175: Lerp 0x340E0's convention and NormaliseLength 0x2C0D0's stand-in form

Report build/reports/esc175.txt (scripts and score snapshots in build/agent_esc175/: scores.py runs
`harness.py --score all` per TU, cmp.py diffs two runs, livexmm.py, lerpsites.py).

**Lerp (vec4.h): the sv57_02 header change is rejected.** The game's 0x340E0 takes the result slot in EAX and a, b, t
on the stack (all 19 call sites push t, b, a), and reads them as `mov esi,[ebp+8]` / `mov edi,[ebp+0xc]`. Our
header's pointer-local form (`pb = &b; pa = &a; mov esi, pa; mov edi, pb`) gives b in ECX and both locals spilled
(score 19). Naming the params in the asm (`mov esi, a`) gives 0x340E0 MATCH, measured over all 28 Lerp TUs: also
math/intersection 0x1B1370 211 -> 190, 0x1B1780 518 -> 459, 0x1B24A0 105 -> 94, but 6 MATCHes lost (0xCA700, 0xE8B70,
0x4F630, 0x51970, 0x520D0, 0x59BD0) and 0x5A640 6 -> 120, 0x59850 19 -> 98, 0xE8A70 30 -> 105, 0x542D0
268 -> 396. Cause: the inlined copies. lerpsites.py lists every copy of the asm body in .text (~95): almost all
store both addresses to stack slots and reload ESI/EDI from them, even for constant globals
(`mov [esp+0x14],0x54fa20; mov [esp+0x18],0x54fa50; mov esi,[esp+0x18]; mov edi,[esp+0x14]`, 0x51A29), which
only pointer locals give; params named in the asm (references or pointers, tested at 0x51970) are folded to
`mov esi, imm`. Other forms: `mov esi, pa` + `mov edi, b` (sv23_05) loses the same 6; `pa` declared before `pb`
loses 3 (slot order; the game stores b's slot first); reference locals `const CVec4 &pa = a` give exactly the
pointer-local code; 15 more out-of-line Lerp call sites in render/streaks's driver change nothing for 0x340E0.
What the inlined copies also show: the locals are coalesced with a caller's incoming stack parameter when the
argument is one (0x1B15EF `mov esi,[ebp+8]`), and a const global (0x3FFB40) is folded into `mov edi, imm` while
a non-const one (g_hudManager 0x54FA20) is stored to a slot. So the game's 0x340E0 is the pointer-local body with both
params left on the stack and coalesced; our LTCG gives one of them a register (ECX). Why the game's LTCG kept
them on the stack is open (not the number of call sites). The 4 out-of-line callers named by esc174 (0x542D0,
0x5C380, 0xE8A70, 0xC6720) stay blocked on that.

**NormaliseLength 0x2C0D0 is an out-of-line header-inline copy (COMDAT).** livexmm.py lists, for every call site
of a function, the XMM registers read after the call before any write. 0x2C0D0: none at any of its 54 sites,
though the body writes only XMM0-3, ECX and EDX. A plain LTCG callee for comparison, 0x194380: callers keep XMM4
or XMM4/5 across it (0x50501, 0x16A1BE, ...). So the callers assume the full clobber set (R8 "COMDAT callees hide
their clobbers"), with this in EAX (an LTCG convention). The 14 harness copies (11 real-body includes of
normaliselength.cpp, world/trafficaxle real body + `xorps xmm4-7`, race/crashcamera/traffic/trafficvehicle `g_fp` stand-ins) are now one
shared definition, harness/common/normaliselength.h: `inline __declspec(noinline)` with the original's body
plus an extern emitter function (external linkage, so the front end emits the COMDAT in that module without a
driver call). Scores: 0x16A0A0 153 -> 147, 0x16A4E0 44 -> 30, 0x1AB820 1426 -> 1374, 0xFF270 87 -> 80, 0x12E4D0
689 -> 681, 0x1965F0 473 -> 465, 0x2C640 1488 -> 1413; 0x19DDF0 75 -> 79 (its first differences are the frame
size and an XMM2/XMM3 swap before the call); race/crashcamera/traffic/trafficvehicle unchanged (their g_fp stand-ins already gave
full clobbers). No MATCH status changed (progress.py, 13 TUs).

Test for "is this out-of-line function a COMDAT?": run build/agent_esc175/livexmm.py on its VA. If no caller keeps
any XMM register (other than the result) live across the call, and the function is large enough that a plain
callee would leave registers free, give its stand-in the COMDAT form.

## esc176: the 2D text-draw cluster (offsets passed by reference to draw helpers)

Report build/reports/esc176.txt. Cluster from blockscan: a 20-insn block (`xorps mov movss x6 mulss ... cmp
movss mov mov je`: shadow colour, offset product, inlined Set2DTexture) and an 11-insn draw block shared by
render2d/sprites 0x1C2110/0x1C5230 (shadow text), 0x1C2210/0x1C5330 (4-way outline text), 0x1C23E0 (caption) and
hud/awardmessage 0x55400.

- **Slot evidence for reference temporaries.** In the game every draw after the first passes a CVec2 that lives
  in ONE slot shared by all the draws' offsets: 0x1C2110's zero origin reuses the first offset's slot
  ([esp+0x18]); in 0x1C2210 the two ring offsets and the zero share [esp+0x28], while `origin` (modified in
  place, `origin.x = nx`) keeps its own. Ring offsets are built in a separate slot and copied in with two
  integer moves. Named CVec2 locals (src before) give the wrong sharing (a named ring offset shares the product
  temp's slot). Passing the offsets as rvalues to `inline` helpers taking `const CVec2 &` reproduces every slot:
  the CVec2 ctor `CVec2(0, 0)` builds directly in the reference temporary, and a maker that returns through a
  named local (`inline CVec2 Vec2(float x, float y) { CVec2 r; r.x = x; r.y = y; return r; }`, no NRVO in VC7.1)
  gives the build-then-copy. Helpers in include/cg1/twodtext.h (DrawStripRef/DrawTexStrip for 0x1C7710,
  DrawRectsRef/DrawTexRects for 0x1C7430; the Tex variants call Set2DTexture inside, after the offset argument is
  evaluated, so the product stays before the compare). Results: 0x1C2110 33 -> 30, 0x1C5230 33 -> 30, 0x1C5330
  129 -> 54, 0x1C2210 129 -> 56 (every slot now equal), 0x55400 1030 -> 1021. No MATCH lost (progress.py on
  render2d/sprites, strikeout, flow/awards).
- **Ruled out: callee mod/ref.** A Draw2DTexturedStrip/Draw2DRects stand-in that only reads `*origin` (no
  `g_esc2 = origin` escape) changed no score in render2d/sprites with either named-float or recomputed negations;
  VC7.1 LTCG does not CSE a local's fields across a call that received its address. The game's reuse of
  `0 - origin.x` / `0 - origin.y` after the calls is named floats (`nx`, `ny`) in the source. Reading `colour->w`
  in that stand-in even cost three MATCHes (it moved colour off ECX): keep the shift pin as the first use.
- **Open (shared by all four): the Set2DTexture compare schedule.** Game: `mov edi,[font+4]` between the product
  and the offset copy, then `cmp edi,[g_2dTexture]` folded; ours keeps the fold off (`mov eax,[g_2dTexture]`
  hoisted, `cmp edi,eax` last). Not moved by: tex param first/last in the helper, early-return Set2DTexture, a tex
  local (folds, but tex lands in EAX and is spilled: 46), `g_2dTexture != tex` (esc99, worse), a read-only callee.
  Also open in 0x1C2210/0x1C5330: the product's operand loads (game x loads scale first, y loads size first);
  source operand order and an explicit ctor don't move it.
- flow/awards 0x655A0/0x65BF0/0x64BD0 are not part of this helper (their shared block is a `call 0xC9F10` text
  set-up with table loads the game hoists above the branch); not attempted.

## esc178: the Set2DTexture compare schedule is the font pointer read into a local

Report build/reports/esc178.txt (follow-up to esc176, render2d/sprites draw callbacks).

- **The compare form (0x1C5230, 0x1C2110: 30 -> MATCH).** Game: `mov edx,[ctx]` early, then after the offset
  product `mov edi,[edx+4]` between the product copy's stores and `cmp edi,[0x4A1B78]` folded. Ours with
  `DrawTexRects(&shadow, spr->size * scale, n, ctx->font->texture)`: `mov eax,[g_2dTexture]` scheduled between
  the copy stores, `mov edi,[edx+4]; cmp edi,eax` last. The source form is the font pointer read into a local at
  the top of the `n > 0` block, before the shadow colour stores: `const CFont *font = ctx->font;` and
  `font->texture` as the helper's argument. Both functions then MATCH with no other change (esc176's helpers in
  include/cg1/twodtext.h unchanged). Other forms tested on 0x1C5230 in the same build: a `C2DTexture *tex` local
  just before the call (43: folds, but tex takes EAX and is spilled across Flush2D), a helper taking the texture
  first (30), a helper taking the font (`Set2DTexture(font->texture)` inside, 89), a helper taking the texture
  by `C2DTexture *const &` (199), the offset as a named CVec2 zeroed for the second draw (35). esc176's
  "font local first" test was done before the by-reference helpers, when the offset was still a named local,
  which is why it didn't show.
- **Not enough for 0x1C5330/0x1C2210 (54/56 -> 53).** Their first offset is the named `origin` (copy-initialised
  from the product, reused for the ring). The font local does not move the compare there, nor does a texture local
  before the product (68, EAX + spill) or after it (54), the assignment inside the call argument
  (`DrawTexRects(&shadow, origin = product, ...)`, 54), a texture-first helper, Set2DTexture + DrawRectsRef
  (54), `CVec2 &origin = product` (MSVC rvalue-to-non-const-ref extension, 165), or an outline helper taking
  origin by value (C2719: CVec2 is aligned, so cannot be a by-value param) or by reference (not inlined, ~300).
  The y product's operand order (game loads size.y then folds `[ctx+0x14]`) follows the schedule, not the source:
  an explicit `Vec2(scale.x * size.x, size.y * scale.y)` still loads scale.y first. A `const CVec2 *scale`
  pointer instead of `(const CVec2 *)(scale + 4)` is worth 1 in each.
- **Read-only stand-in, again (whole TU).** Replacing `g_esc2 = origin` in the Draw2DRects/Draw2DTexturedStrip
  stand-ins with reads of origin->x/y changed no score of any of the 51 render2d/sprites functions (harness.py
  `--score all` before/after identical). Reverted.
- **0x1C23E0 DrawFeCaptionText 360 -> 288.** Each step is one build: the draws through `DrawStripRef` with
  `outline + shadow` / `shadow - outline` / `Vec2(nx, ny)` / `CVec2(0, 0)` rvalues (331); `col.w = col.w * a2`
  instead of `style->colour.w * a2` (302); one CVec2 first holding the scaled size and then the outline
  (`CVec2 outline = spr->size * ctx->scale; CVec2 shadow = style->shadow * outline; outline = style->outline *
  outline;`) because the game copies the outline into the size's slot [esp+0x20] (293); the y sums named
  (`float y1 = outline.y + shadow.y;` before draw 1, `y2 = shadow.y - outline.y` before draw 2, draws as
  `Vec2(outline.x + shadow.x, y1)`), because the game's draws 3 and 4 take y from spill slots [esp+0x14]/[0x18]
  written in draws 1 and 2 while re-reading outline.x/shadow.x from memory (288). VC7.1 will not CSE those y
  sums itself across the calls, as outline's address is passed to the later black draws. Left: per offset the game computes x, stores r.x, and only then
  computes y; ours computes both first (the same as 0x1C5330's nx/ny), and the x sums come out commuted. Not
  moved by a Vec2 maker with `const float &` params or a ctor body, or ny before nx (all on 0x1C5330).

## esc177: the `mov mov mov mov xor xor cmp jg` cluster is FeSetPrompt, and has no shared cause

**The block** (0x97F71, 0x98A92, 0x9C602, 0x93375, 0xB0CC1) is FeSetPrompt (include/frontend/online/onlinefe.h),
the inlined C_vt_003AB5A0::SetPrompt 0xCBDE0: `mov r,[g_textBank]; mov eax,[r+0xC]; mov esi,[g_promptButtons[n]];
mov edi,[eax+text]; xor edx,edx; xor ecx,ecx; cmp esi,9; jg`. build/agent_esc177/scan.py lists every site of it in
the original: 113, about 70 of them in MATCHing functions. The helper is already right. What differs per site is
only (a) whether the g_textBank temp takes ECX or EDX and (b) whether the text or the button index is loaded
first. Both variants occur in MATCHing functions, even inside one function (0xA1250: 0xA1355 ECX, 0xA13B3 EDX;
0xA2DC0, 0xA7D50, 0xAF9E0, 0xAC9A0: first site ECX, second EDX). They are symptoms of each function's register
state, not of the helper. **Rule:** before working on a blockscan cluster, scan the original for every site of the
block and check the status of the functions that contain it. If the block matches in many MATCHing functions, it
is a shared inline that is already right, and the cause is per function.
`python tools/blockdiff.py --scan` now does this check: every cluster in build/reports/blockscan_clusters.txt/.tsv
carries its game-wide copy count, how many sit in MATCHing functions (build/progress.json) and a verdict
(`shared-cause?` >= 60% of copies in non-MATCHing functions, `already-right`, `mixed`), shared-cause? first. Work only
on `shared-cause?` clusters. `--clusters-only` redoes the report from the last scan's blockscan_shapes.json in seconds.

**Per-site class (esc182).** The copy count alone still flagged esc181's cluster `shared-cause?`. `--scan` now also
compares each differing block with our paired block instruction by instruction and stores the class per site in
blockscan_shapes.json: `frame` (only `[esp+N]`/`[ebp-N]` displacements differ), `reg` (only register choices, plus frame
offsets), `code` (mnemonic, other operands, order or count differ, or the block has no partner). Cluster verdicts:
`frame-only` (every site frame), `regalloc` (every site frame or reg), otherwise the copies verdict; `shared-cause?`
clusters sort with the most `code` sites first, and the txt report shows `[class]` per site (the tsv has
frame_sites/reg_sites/code_sites columns and `va@block:class` sites). A frame-only or regalloc cluster is a per-function
frame-layout or register-state symptom: do not look for a shared cause. A block whose pairing is wrong is re-paired
with any block of ours with the same mnemonic sequence (best class wins). Validation (first scan with this version):
esc181's cluster is 2 frame + 2 reg + 1 code, so it stays `shared-cause?`: the code site is 0x4B4D0, where the function
is structurally off (our block at that place is a different block, no block of ours has the game's mnemonic sequence);
the 4 other sites are slot/register differences. esc177's FeSetPrompt cluster (8 insns) is 2 reg + 1 code
(0x932B0, `already-right` by copies); its 5-insn sub-shape `mov xor xor cmp jg` is `regalloc` (5 reg). Read a
`shared-cause?` cluster with 1 code site among frame/reg sites as "per-function, plus one structurally different
site". Needs a --scan made with this version (~13 min,
--jobs 6); an older shapes file gives the copies-only verdict with sites marked `[?]`.

**0x989F0 MATCH (215 -> 0)**, COnlineScreen3ABE54::Func_989F0 (keyboard text taken into name/password):
- The game re-reads the keyboard widget's text pointer (m_w0F40 + 0x30D4 = 0x553F44) at every use
  (`mov ecx,[0x553F44]` before each WStrNCpy). A `name` local kept it in EDI across the calls. With EDI taken,
  `this` (EDI in the game, R3 direct) went to the stack (ret 4): 215 -> 198. The KBD_TEXT macro re-reads it.
- The password check is written as the game's fall-through: `if ((len < 4 || len > 0x11) && len != 0)
  { FeSetPrompt(...); m_e0 = 5; } else {...}`, using FeSetPrompt instead of the hand-expanded prompt: 198 -> 77.
- The EBX zero register (`xor ebx,ebx; push ebx` at entry, `cmp word [eax],bx`, `mov [edi+0xE0],ebx`) appeared
  only with `m_e0 = 0` written on each of the three paths (case 0, copy, clear). Tail merging leaves one store in
  the binary, but before the merge that makes 5 zero stores (the esc50 ">= 4 zero stores, counted before tail
  merging" rule). The same change also fixed the frame size (0x24 -> 0x28; the buffer moved to esp+4): 77 -> 9.
- The menu item's type is read straight off the array (`mov cl,[ecx+edx*4+0xD]`). An `item` pointer local gave
  an extra `lea`: 9 -> 0.

**0x9C360 173 -> 141.** The two name copies into this+0x15C4/0x15A4 are the strcpy intrinsic, which compiles to a
pointer-difference loop: `mov ecx,this; sub ecx,src; lea esi,[ecx+0x15C4]; l: mov cl,[eax]; mov [eax+esi],cl;
inc eax`. A hand-written indexed do/while gave `mov cl,[edx+eax]; mov [eax],cl`. (0x9D490 matches with a
hand-written pointer loop, so check the shape before converting.) The SelectRoom stand-in
(harness/frontend/online/joingame.enter.cpp, which online_002/online/rankresults also include) did not use `this`;
it does now, without any change in score. Still open: the text-heap load comes before the title WStrLen loop
(the game loads it after; moving the load after the loop strength-reduces the loop to a pointer walk, 169), and
Func_9E160 takes `this` in ECX (the game uses EAX).

**0x97EE0 stays at 22 (head merging is post-RA).** Writing the record start as an inline member that takes the
record as `this` (`((CTagRec *)g_lobbyRecord)->StartString(size, "PERS", persona)`) gives arm 1 the game's
registers (persona EAX, record ECX). But arm 2's persona is then EAX as well, and the identical
`mov eax,[esi+0x4C]; push eax` heads of both arms are hoisted above `cmp m_mode,1` (27). In the game, persona is
EAX in arm 1 and ECX in arm 2, which is why the game does not hoist it. Identical-instruction head merging runs
after register allocation, so a hoist of a common first push is a register symptom, not a statement-order one.
Tried as well: an inline ReportPlayer wrapper (plain or __forceinline, 16-17 diff lines), both arms through
helpers (45), switch on the result (35), and pos/persona locals (no change).

## esc179: a by-value result read through EAX = a direct call, assigned (no inline wrapper)

The blockscan cluster `lea push mov lea call` (12 functions, 14 copies, none in a MATCHing function) is the call
set-up of RandPointInRange 0x17E600 / RandVec4InRange 0x17E6E0 (13 of the 14; the 0x109190 copy is a Mat3Mul
0x109040 call, a shape-only match). The set-up itself (range pushed, `mov ecx,rng`, `lea eax,[slot]`) was already
right since esc101; what differed was the block's operands (range register, slot offsets) and the next block. All
31 game call sites, after the call: 28 read the result through the returned pointer (`call; movaps xmm,[eax]`,
then a copy to the destination); 3 read the slot directly (0x181F56, 0x189FCF, 0x18AE1D). Ours read the slot at
31/31: the calls went through `__forceinline CVec4 CRandom::PointInRange(r) { return RandPointInRange(this, r); }`,
and through an inlined `return f(...)` the compiler knows the result is in the slot.

**Rule.** For a callee returning a struct by value (hidden slot), the caller's next instruction tells the source form:
- `movaps xmm,[eax]` (read through EAX, then a copy) = a direct call whose result is a temporary: used inside an
  expression, or assigned to an already-declared local (`CVec4 q; q = RandPointInRange(rng, &r);`: CVec4's
  user-defined operator= takes the temporary by reference). FxHitVelocity 0x17E550 at 0x1845CA (`vel2 = ...`) is
  the same shape, and ours already matched it.
- the slot read directly, no EAX = an initialised named local, built in place (`CVec4 q = f(...)`, ResetAnchor
  0x17F670 MATCH with PlacementDirection).
- An inline wrapper that returns the call's result (`return f(...)`), forceinline or not, gives the slot form at
  every site, whatever the caller writes. A wrapper with a named local (`CVec4 r = f(); return r;`) does not
  give the EAX form either (corona 0x182920 220 -> 246, mixed elsewhere).
The wrappers were removed from include/core/random.h; every site now calls the free functions directly, assigned
where the game reads EAX and initialised where it reads the slot. Our build now has the EAX form at 28/31 sites
(build/agent_esc179/sites.py: our and the original's sites side by side). Scores (tryfn): 0x182920 220 -> 208,
0x183140 262 -> 244, 0x1824C0 272 -> 237, 0x1820D0 283 -> 264, 0x186E70 339 -> 331, 0x18AB50 465 -> 450,
0x1834E0 467 -> 405, 0x184BE0 650 -> 649, 0x181A80 656 -> 637, 0x182CB0 371 -> 356, world/vehiclefire 0x189D50 375 -> 370,
0x18A170 917 -> 875. 0x17E600/0x17E6E0 stay MATCH; no MATCH lost over the 88 TUs rebuilt.

Ordering detail (0x182920, 0x183140 `w = q*s + Rand(...)`): the game makes the call before the q*s product.
`w = Rand(...); w.v = _mm_add_ps((q*s).v, w.v);` gets the order in 0x182920 (230 -> 208) but not in 0x183140
(244 -> 247, the same as a named temporary), so 0x183140 keeps the in-expression call.

Not the cause, for 0x109190: Mat3Transpose 0x108F90 never writes EAX, yet both of its callers re-`lea` the
matrix address after the call, where ours reuses EAX. Declaring it `CMat3 *Mat3Transpose(CMat3 *)` returning m
changes nothing (31), so it is not a return value that kills EAX. Still open.

## retslot.py (return-slot reads)

`python tools/retslot.py` (esc179's lever as an audit, ~46 s cold, game side cached in build/retslot_game.json).
For every direct call whose set-up has a `lea eax,[esp+N]` (the hidden by-value slot; any `lea r,[esp+N]` /
`[ebp-N]` when none targets EAX) it classifies what the caller reads after the call: `eax` ([eax], `mov r,eax`,
`push eax` within 3 instructions), `late` (the same EAX read 4..40 instructions on: an in-expression temporary),
`slot` (a read or `lea` of the slot within 40 instructions, esp tracked through push/pop/add esp) or `none`
(scanning stops at the next call/branch). The game's sites come from every caller in build/map/calls.csv; ours from
the last built case.dll of each NONMATCHING function; sites are paired by callee (identified by symbol name) and
order within the function. Output: build/reports/retslot.tsv (disagree=YES rows first) and a stdout table of callees
by disagreements: game eax/slot/late, ours eax/slot/late over NONMATCHING callers, disagreeing functions. `--va`
prints one function's sites with the instructions after each game call; `--game-only --callee VA` lists the game's
classes. Caveats: out-parameter callees returning ints (`Normalise`, `_snprintf`) are classified too, and agree or
disagree like any other (read the callee's definition before acting); a slot read after another call shows as
`none`. Validation on RandPointInRange 0x17E600 / RandVec4InRange 0x17E6E0: the game has 28 `eax` + 3 `late`
(0x181F56 +23, 0x189FCF +6, 0x18AE1D +26: the game does read `[eax]` there, only later; the "slot" in esc179's text
means ours, which reads the slot at those sites), and after esc179 ours agree at 27 of 31 (0x186E70 0x1870D8 reads
[eax] at +5 where the game reads it at +1, and the three `late` sites, where ours has no `[eax]` read).

## esc180: the `fabs` + compare cluster, and the one-slot unit sign

The blockscan cluster `movss movss fld fabs fstp movss comiss jbe` (8 copies in 7 NONMATCHING functions: 0x303D0,
0x120F30, 0x10D490, 0x1206D0, 0x1205E0, 0x11ECF0, 0x19F560) is just `Abs(x) > k` with the core/maths.h asm Abs
(`movss xmm0,src; movss [slot],xmm0; fld; fabs; fstp; movss; comiss; jbe`). The 7-instruction variant has 12 copies in
MATCHing functions, so Abs is right. Per copy, `blockdiff.py <va> --rows 300` shows what differs: only the stack slot
(0x19F560 +0x1C vs +0x24, 0x1205E0/0x1206D0 +8 vs +0xC), the source operand's slot (0x19F560 [esp+0x54] vs +0x44),
or the surrounding control flow (0x10D490: the game tests `Abs(a) > 10` once and nests both turn arms under it), or
ours not having Abs inline at all (0x11ECF0 under `inline_depth(0)` uses `fabsf`, a CRT call in ours). No shared
cause, so nothing in core/maths.h changed.

What the 0x1205E0/0x1206D0 copies did reveal is the unit-sign rule. The game:

    movss xmm0,[d.y]; movss [esp+0xC],xmm0; fld; fabs; fstp [esp+0xC]; movss xmm1,[esp+0xC]; comiss; jbe call
    movss xmm1,[t.y]                 ; second value pre-loaded
    movss [esp+0xC],xmm0             ; first value (still in xmm0) into THE SAME slot
    mov ecx,[esp+0xC]; and ecx,0xBF800000; or ecx,0x3F800000; mov [esp+0xC],ecx; movss xmm0,[esp+0xC]
    movss [esp+0xC],xmm1; mov edx,[esp+0xC]; and; or; mov [esp+0xC],edx; movss xmm1,[esp+0xC]
    ucomiss xmm0,xmm1; lahf; test ah,0x44; jp call      ; add falls through, call last

Every plain spelling (a union reused for both values, `*(unsigned *)&f` on a by-value helper param, a pointer-pun
helper, a `float[1]`, a `const float &` helper, a two-param SameSign with a union inside) compiles the same way in
ours: VC7.1 turns the pun into float<->int moves through fresh temporaries (no `movd` under /arch:SSE), so the two
signs get two slots (+8, +0xC) and the second sign is folded into `ucomiss xmm0,[slot]`. Only a union that must stay
in memory (`MATCH_VOLATILE union { float f; unsigned int u; } s;`, reused for both values) gives the single slot,
the program-order round trips and the register-register compare. The block order is a separate cause: the game's
`jp` to the call with the plain add falling through comes from a bool flag,

    bool plain = state == 2 || state == 1 || (Abs(d.y) > 3.0f && SameSign(d.y, t.y));
    if (plain) car->m_force = Vec4Add(car->m_force, force); else car->ApplyForce(force, point);

where every `if` on the chain itself (either polarity, goto, early return, nested if/else; sv76 and esc180 tried 8
forms) puts the call first with `jnp` to the add. Both are needed: the bool flag with a plain union scores 30, the
volatile union with an `if` 34.

Results: 0x1206D0 ApplyForceCapped 58 -> MATCH (SameSign helper in the TU, MATCH_VOLATILE), 0x1205E0
ApplyImpulseCapped 72 -> MATCH (the same, hand-expanded under its inline_depth(0), which keeps ApplyImpulse out of
line and blocks even __forceinline). Validated outside the batch's TUs as tryfn variants (src not changed):
0x12F8E0 CPartDyn::Func_12F8E0 37 -> MATCH (one volatile union, d's sign first, then m_150[0]'s, compare
`sd == s.f`), 0x16A4E0 AIBehaviour_AimAtTarget 30 -> 10 (the Dot result goes straight into the volatile union;
what is left is the owner/target load order and an `xor ecx,ecx` for AIBehaviour_CanOvertake's 0 argument).
0x197F90 already matched with this form (esc173). Not every unit sign is like this: making trafficmodels'
UnitSignOf volatile left 0x1A0B70 at 184, so check the game's code for the single-slot round trip first.

Other findings:
- 0x10D490 (crashprops): its `else if (Abs(a) > 10.0f) { if (a > 0 ...) else if (a < 0 ...) else ...; } else ...`
  with `car->m_steer` re-read at every use (no `steer` local; the game reloads [esi+0x1164] each time): 462 -> 408.
  The CRandom::Float stand-in in harness/vehicle/crashdirector.p301.cpp returned a float global, so LTCG gave it an
  XMM0 return and ours did the `(Float() - 0.5f) * 10 + angle` in SSE; the game's Float (0x48760) returns in ST0
  and the caller stays on x87 (`fsub; fmul; fadd; fstp`). A body that converts an unsigned (`return
  (float)(unsigned)g_s301 * 2.3283064e-10f;`) returns on x87: 408 -> 350. Calling `Int()` in the stand-in instead
  lost 0x10D1C0 (MATCH -> differs), so keep the stand-in's global store and only change the return. Other
  CRandom::Float stand-ins (harness/score/score.drv.cpp, partdamage.p357.cpp already right) are worth checking.
- 0x11ECF0: the game inlines the asm Abs twice while calling CListCursor::Next/Prev and CVec4::Dot out of line;
  ours is under `inline_depth(0)` for the latter and therefore uses `fabsf`, which is a CRT call here. Hand-expanding
  the Abs asm would fix those two blocks, but new asm in a body was out of scope for this batch.

## esc181: the `push lea push push mov lea call` cluster is the draw call itself, already right

Report build/reports/esc181.txt. Cluster from blockscan: 6 functions, 10 copies, none in a MATCHing function
(0x1C5500, 0xF29B0, 0xF7C20, 0xF6DC0, 0x55400, 0x4B4D0). The block is the full call of Draw2DRects 0x1C7430 or
Draw2DTexturedStrip 0x1C7710 with the shared arrays: `push g_2dUVs; lea r,[esp+origin]; push n; push r;
mov eax,g_2dCorners; lea ecx,[esp+colour]; call`. Our builds already emit that shape at every site: blockdiff
scores the block 1 (0x1C5500), 0 after the rewrite (0xF29B0), 6 (0xF7C20), 4 (0xF6DC0) and 2 (0x55400), and the
difference is only the `[esp+x]` offsets of the colour and the origin. In 0x4B4D0 the pairing is a mismatch (our block
lines up with an unrelated one; score 25). So the callee declarations (cg1/twod.h, esc99/esc100 order) and the
call form are right. The offsets are frame-layout symptoms, and those were fixed per function with the esc176/esc178
forms. Same verdict as esc177: **check the block's score in each function before you look for a shared cause. A
cluster whose block scores 0-6 everywhere is a slot difference, not a call-form difference.** A 10-copy cluster with
0 copies in MATCHing functions can still be "already right" when every copy sits in a large function that is far
off for other reasons. blockdiff's verdict counts copies but not block scores.

What carried over from esc176/esc178 (scores from tools/tryfn.py):
- **0x1C5500 DrawFeCaptionTextB 252 -> 111.** The draws now go through DrawRectsRef with Vec2(...) reference
  temporaries, and y1 and y2 are named before the first ring loop (the game keeps y1 in EBX across the loop and y2
  in a slot): 252 -> 136. The black ring is `float nx = 0 - outline.x; DrawRectsRef(&black, Vec2(nx, ny), n);
  outline.x = nx;`, and the game stores nx in a slot and copies it to outline.x after the call. The operand order
  `shadow.y + outline.y` / `shadow.x + outline.x` gives the game's load order: 131. `outline = shadow *
  style->outline; shadow = shadow * style->shadow` gives 111. Still open: the game computes the shadow product
  first, with its r temporary in outline's slot, and builds the outline afterwards from the old size, which it holds
  in XMM0/XMM1. That cannot happen in sequential source unless something is copy-propagated; a copy-then-multiply
  outline is worse (variants.py 65 vs 39 lines). Also open: the folded Set2DTexture compare, and the first loop
  carrying outline.x in XMM0 across its back edge (the game reloads it).
- **0xF29B0 DrawFeMenuText 602 -> 283.** Rewritten in the same form: DrawTexStrip(&shadow, s * 3.0f, n,
  font->texture), the ring `DrawStripRef(&outline, o, n); nx...; DrawStripRef(&outline, Vec2(nx, ny), n); o.x =
  nx`, and Vec2 for the m-branch offsets (372). Two layout facts gave the next 89. (1) The game reuses the
  shadow/outline colour slots ([esp+0x60], [esp+0x50]) for the m branches' colours, so the first half sits in an
  inner `{ }` block. VC7.1 shares a slot between locals of disjoint scopes, and a scope is the only way to get
  that. (2) The game re-reads `m` ([ebx+0xC]) at every use, because the stores into address-taken colour locals
  may alias it. Reading `f[3]` at each use keeps ctx live in EBX, puts the loop counter on the stack as the game
  does, and brings the frame from 0x94 to 0x64. Still open: every slot below the colours sits 8 lower than the
  game's (one fewer 8-byte temporary at the bottom).
- **0xF7C20 FeTextDrawA 1075 -> 1030, 0xF6DC0 FeTextDrawB 1359 -> 1355.** The same head: g_font read into a local
  before the strip builder (the game loads [0x4D6180] first and keeps it in a slot until the compare), scale built
  through Vec2, and the offsets as DrawStripRef/DrawRectsRef temporaries with ny hoisted. The rest of their scores
  is the gradient/glow tail.

**Rule (slot reuse = scope).** Two locals in the game that share one stack slot and are never live at the same time
are locals of disjoint block scopes in the source. Put the first group in an inner `{ }` block (0xF29B0: frame
0x94 -> 0x64, 372 -> 283). **Rule (re-read = alias).** If the game re-reads a ctx field from memory at every use
while stores to an escaped local come in between, the source reads the field each time; it does not keep a float
local. A float local keeps the value in a register, and the pointer then loses its register.

## esc182: return-slot read forms, applied from retslot.py

retslot.py disagreements went from 219 to 181 (VelocityAt 19 -> 8, PartMatrix 13 -> 6, TransformDirection 11 -> 8,
Rotation 7 -> 6, PartAnchor 4 -> fixed at 2 functions, BlendKeys 4 -> 0, Mat3Mul 6 -> 0, SnapToGround 3 -> 1).
None of the callees had a wrapper: every disagreement was a per-site source form. What we found:
- `CVec4 x = f(...)` (initialised, constructed in place) reads the slot. Where the game reads `[eax]`, write
  `CVec4 x; x.v = f(...).v;`. `x = f(...)` also works, but only while CVec4::operator= (0x116A0) is inlined. In
  big functions our build calls it out of line (`call; push eax; call operator=`: FxHitContact 0x183BD0 298 -> 311),
  and `.v` gives the EAX read without it (298 -> 292).
- Use inside an expression reads EAX: `f(...).Length()` (0x1868A0 212 -> 205), `PartAnchor(..) * 0.5f` (EdgeAnchor
  0x12D460 47 -> 42, DrawOverlay 0x131F60 923 -> 915), `_mm_sub_ps(f(...).v, p.v)` (BlendKeys sites in
  0x15F5E0 1126 -> 1105; VelocityAt pair `vA = ..; rel = sub(VelocityAt(B).v, vA.v)` in 0x113960/0x1121F0).
- A reference bound to the temporary (`const CMatrix &t = CMatrix::Rotation(..)`) reads the slot. A pointer to it
  (`const CMatrix *t = &CMatrix::Rotation(..)`, then row copies) reads `[eax]`, and needs no inlining: 0x170B30
  under inline_depth(0) 475 -> 454 (`rot = Rotation()` there calls operator= 0x11AF0 out of line, 521).
- `CVec4 pa; pa = PartMatrix(i).row[3];` (inlined operator=, a reference into the returned temporary) reproduces
  the game's dead `add eax,0x30` after `movaps xmm0,[eax+0x30]` (NearestParts 0x128A20 85 -> 81). The same dead
  add is in 0x12A8B0 (`.v` form there: 297 -> 282) and in 0x1318F0 after ModelPartMatrix (score 14). For
  0x1318F0, direct `m_050 = ModelPartMatrix(..)->row[3]` scores 51 and `.v` scores 69, so the helper stays.
- The reverse form: the game reads Mat3Mul 0x109040's slot at 0x109270, 0x109560 and 0x122270. The fix is
  `CMat3 t = Mat3Mul(a, b); dst = t;`, as in the matching 0x121D70 (0x109270 115 -> 73, 0x122270 609 -> 603).
  Where the game reads EAX (0x109190, 0x10A490, 0x121EB0), `dst = Mat3Mul(..)` was already right.
- Not every agreeing site lowers the score. 0x126D40: all four sites now agree, but 520 -> 537, because of the
  block layout elsewhere. It was kept for the form. 0xDAED0 (GetLayoutBoxPos `box = ..`): agrees, 455 -> 467;
  reverted.
- 0x12E4D0 is the game calling CVec4::operator= out of line 5 times (`push eax; call 0x116A0` after
  PartAnchor/TransformDirection). Wrapping the draft in inline_depth(0) cost 681 -> 735 (reverted). It needs a
  rewrite.

## esc184: the two large front-end functions, third session

Report build/reports/esc184.txt (variant specs build/agent_esc184/s*.json / sp*.json for build/agent_esc184/mk.py
`gen`; `mk.py tu` + vfull.sh write one variant's full aligned diff). Results: CB3EventSummaryComponent::Show 0xC4AC0
298 -> 196, CB3BuddyDisplayComponent Func_BAB00 (Prepare) 0xBAB00 254 -> 250. No MATCH; nothing lost.

- **A leaf callee's stand-in must not call through an opaque pointer.** The harness stand-in for MeasurePromptText
  0x5DFD0 (a leaf in the game: no calls) called `g_show480Clob()` through a `volatile` function pointer. LTCG then
  assumed the call may write every global, so Show's footer loaded `kCentreB` (a TU static, 0x5705AC) before the
  call and kept it in a stack slot (`movss [esp+0x48],xmm0` ... `movss xmm0,[esp+0x48]`), where the game re-reads
  the global after the call (`movss xmm0,[0x5705AC]` at +0xA83). A plain leaf stand-in (no clobber call) then let
  LTCG keep y in XMM6 across the call (364: it knew the exact clobbers); asm clobbers without a call
  (`__asm xorps xmm0..xmm7`, `xor ecx/edx`) give both the full XMM clobber and no memory effect: 298 -> 279.
  Symptom: a global's value parked in a stack slot across a call where the game reloads the global itself.
- **Inlined setter: the stores follow the source order.** FeInlinePromptText (SetPromptText 0x5AA60 expanded in
  Show) stores font, text, scale, m_0c, a (+0x10), c (+0x11), m_12, d (+0x13) in the game's Show; the out-of-line
  0x5AA60 schedules d early, which is where the old order came from (279 -> 267).
- **A float assigned whole on both arms is stored at each def.** The title loop's `y` is stored to its slot in each
  arm in the game (`addss xmm1,[140]; movss [esp+0x18],xmm1; jmp` / `addss xmm1,[220]; movss [esp+0x18],xmm1`):
  `if (m_rows > 0) y = i*36 + 140; else y = i*36 + 220;`. The `y = i*36; if (..) y += 140; else y += 220;` form
  joins first and spills once before the call (266 -> 202; the ternary forms 279/284). The same shape for a
  CVec2 member: the footer's `pos.y` set per branch (`if (big) pos.y = 360; else pos.y = 400;`) is stored into
  pos's own slot ([esp+0x4c]); a `float y` parameter or `pos(kCentreB, big ? 360 : 400)` spills y elsewhere.
- Small orders: `root` read before the `m_0B`/`m_68` flag stores (202 -> 201); the title loop's slot as
  `&m_48[i]` inside the loop (or `for (i = 0, slot = ..)`) stores `i = 0` before the slot pointer (201 -> 196).
- **Show's zero web (open).** The game has one zero register (EBX) for the entry byte stores, the free-list
  compares and stores, `m_rows = 0` in cases 3/8/9/15/17, case 12's length loop and the case 1/2 loop counters
  (no `xor` before them); ours has EBX = extra's initial 0 and a second CSE'd zero in EDI, which also takes cases
  4/5's `i = 0` (the game has `xor edi,edi` there). Without the initialiser and with `extra = 0` in every case the
  byte stores become immediates and the zero is still EDI (358). Not found: which source shape makes extra's
  initialiser and the CSE'd zero one web.
- **Prepare's frame (open, one cause).** With the list pivot/anchor in a block (254 -> 250) the only frame
  difference left is the icon white at [esp+0x10] (game 0x50), and it follows from the inner j loop's registers:
  the game spills the &m_nameB[i] walker to [esp+0x10], keeps j in ESI and a CSE'd zero in EBX that it re-zeroes
  at the inner loop head (`xor esi,esi; jmp test` skips the first `xor ebx,ebx`), testing `cmp esi,ebx` for j == 0
  and storing EBX for both `draw = 0`. Ours spills j, keeps the walker in ESI, and copy-propagates j into the
  j == 0 arm (`mov [edx],ebx` with EBX = j) with `test` for the compare, so no zero is CSE'd. `nb = m_nameB[i]`
  gives the game's slots (stack-slot rows 58 -> 18) but a function-wide EBX zero (323); r.cell[j], a cell
  pointer, `!j`, hoisting `r`: no gain.
- **Audit for the stand-in call-shape rule: `standinaudit.py --leaf`.** RULES.md item 6 (original calls -> `g_fp()`,
  original is a leaf -> a leaf of the same shape) is now checked mechanically, without builds (~10 s). The game
  side is read from the original bytes (call or tail jmp out = `calls`, else `leaf`; absolute-address stores =
  gwrite, register-pointer stores = ptrwrite); the stand-in side from its source (`opaque-call` = g_fp / function
  pointer / .nogl.cpp callee, `asm-clobber`, `plain`, `plain-calls`, `real-body`). LEAF-OPAQUE is the esc184 kind,
  CALLS-PLAIN the esc172 kind; each row lists the NONMATCHING functions of the TU that call the VA in the original
  and their best blockscan score (build/reports/standinaudit_leaf.tsv). Check: esc184's fixed MeasurePromptText
  0x5DFD0 stand-in (CB3EventSummaryComponent.show.cpp) is OK (leaf / asm-clobber), its HEAD~1 form classifies as opaque-call,
  and the same stand-in in CB3PostEventComponent.stubs.cpp and rewardtext.prompt.cpp still calls through g_fp (flagged).
  Note the game's 0x5DFD0 gwrites (it stores to 0x7547B4/B8/BC/0x75481C) yet the memory-effect-free asm-clobber
  matched better: gwrite is information, not a requirement. Rows are "look here" candidates (a stand-in may call
  because a global it must not cache is written inside the real callee), not proven faults.
  **After esc186 (classification fixes).** (1) A call through any function-pointer variable counts as `opaque-call`:
  the tool collects the names declared as `R (*name)(...)` (volatile/const/__cdecl, and variables of a typedef'd
  pointer type) in the TU's harness closure and matches `name(` in the stand-in body, not only g_fp*/g_*Clob*
  naming (g_mpFp, g_rwHook ... were 409 of the 849 CALLS-PLAIN rows). CALLS-PLAIN 849 -> 433. (2) A LEAF-OPAQUE row
  whose game leaf writes (gwrite / ptrwrite) is `LEAF-OPAQUE-WRITES`: the stand-in has to reproduce those stores (or
  keep the opaque call), LEAF_CLOBBER() alone cost callers in esc186 (0x1705F0, 0x125100/0x125380). Plain
  `LEAF-OPAQUE` is the nowrite leaves, where LEAF_CLOBBER() is the fix. `LEAF_CLOBBER()` in a body classifies as
  `asm-clobber`. Counts 2026-10-18: LEAF-OPAQUE 122 (86 with NONMATCHING callers), LEAF-OPAQUE-WRITES 342 (206),
  CALLS-PLAIN 433 (55), LIB 329, OK 3348 (the fnptr fix also reclassifies former-OK leaf rows as opaque).

## esc185: the last mile (score 1-3): three callee-side causes

Fifteen NONMATCHING functions at score 1-3, most with several earlier sessions of caller-side forms in their notes.
The three that matched were all fixed on the CALLEE side (its declaration or its harness stand-in), with the
caller's source unchanged or only its call expression rewritten:

1. **A register callee's argument set-up order is its declaration order (R9), even when the registers come from its
   body.** 0x1B7EF0 (CNetSession pump) calls DispatchMsgSlot 0x1B7100 with msg=EBX, player=ESI; the game sets EBX
   first (`mov ebx,ebp; mov esi,eax; call`), ours set ESI first. Declared `(CNetMsgHeader *msg, CNetPlayer *player)`
   the call is evaluated right to left, player first; declared `(CNetPlayer *player, CNetMsgHeader *msg)` msg is set
   first and the callee keeps msg=EBX, player=ESI (its body decides the registers). 0x1B7EF0 MATCH (2 -> 0),
   0x1B7100 still MATCH; esc171's msg-copy local and `if (CNetPlayer *p = ..)` forms could not do it. One caller,
   so R9b's "all sites agree" is trivially met. Check: `convprobe.py xbe <callee> --callers N` shows the order.
2. **Two ints read from one array element as `[base+off+4]`, `[base+off]` with the SIB base/index swapped = the
   callee takes the pair as ONE struct by value.** SetLanesFromData 0x1A2770 pushes `keyA, keyB` of
   `e[slot]` to SetLaneByKey 0x1A2860; the game has `mov ecx,[eax+ebx+4]; mov edx,[eax+ebx]` (entries pointer as
   the base), every int-pair form gives `[ebx+eax]` (sv39_09, sv63_10: ~20 forms, best 2). With
   `SetLaneByKey(SLaneKey key, int slot)` (fx/fxtypes.h's real type of g_laneKeys) and
   `SetLaneByKey(*(SLaneKey *)&e[slot].keyA, slot)` the by-value copy forms the address the game's way: 0x1A2770
   MATCH, 0x1A2860 still MATCH (the callee's code is the same: the struct is on the stack either way). Same family as
   esc46_sib's FeFree: the SIB order follows how the operands were created, here by the aggregate copy.
3. **A trick stand-in can cost a caller a scratch register even with the right convention.** V17 0x2BCB0 loaded
   the format string for FormatWithText 0x2C080 into EAX (`mov edx,[g_textBank]; mov eax,[edx+0xc]; mov eax,
   [eax+0xbb8]; push eax`), the game into ECX (three distinct registers). The stand-in pinned name=ECX with a
   shift count (`g_sink14 << (int)&name`); its convention was right (standinaudit SAME). Linking the real body
   (gamemodes_015's FormatWithText, MATCH, with the real Utf8ToUnicode/WStrFormat: harness/gamemodes/
   onlinemode.fmt.cpp) gives ECX: 0x2BCB0 MATCH, 62 -> 63 in the TU, nothing lost. Before more caller forms on a
   one-register tie right before a call, link the callee's real body when it MATCHes somewhere (esc157/esc174 say
   the same for leaves and COMDATs; this is a plain out-of-line function). Did not help where tried with other
   callees: FindCarIndex 0x158A60 real body for 0xB4B10 (3), and earlier sessions' real 0x167CE0 (0x168BF0/0x168D60)
   and real-shaped 0x17310 (0x13FA60).

Not matched (all register or schedule ties; forms tried are in each NONMATCHING note):
- 0x135350 ApplyOptions: the g_sfxScaleB load sits above two volume stores in the game. The game never takes the
  address of g_sfxScaleA/B (0x153B80 writes them directly; 4 plain reads), but unescaping them in the driver (a
  noinline loader writes them) hoists the load AND the mulss (7); 8 source forms are 3 escaped, 7 unescaped.
- 0x119C00 / 0x12BEB0: the same `ps->state[i]` array at +0x4B2, the game has the index as the SIB base in both (a
  loop counter in one, an inlined search result in the other); esc46_sib's branch-context finding stands; the
  address form does not move it (5 more forms on 0x12BEB0).
- 0x168BF0 / 0x168D60 (`m_b70 = m_racer` before Func_167CE0: game EAX, ours EDX), 0x6AE80 (vcall vtable EDX vs
  EAX after a loop), 0x8B180 (ECB60 arg `lea edx` vs `lea ecx`; the real callees 0xCCC90/0xECB60/0xED6C0 are all
  NONMATCHING, so the real-body lever is not available yet), 0x1C4750 / 0x1C4850 (pivot `lea` ECX vs EAX before
  SetupCaptionTextB, whose real body already MATCHes in the harness), 0x13FA60, 0xB4B10, 0x732E0: no new lever.

## esc186: fixing the standinaudit --leaf rows (how reliable the flag is)

Report build/reports/esc186.txt (score snapshots build/agent_esc186/{base,base2,base3,r1..r11}.json, written by
build/agent_esc175/scores.py; build/agent_esc186/cmp.py compares them; fpcheck.py = the false-positive count below).
Result: 0xD6250 MATCH (6 -> 0), 0xECE60 119 -> 83, 0xECB60 263 -> 250, 0x5A010 200 -> 197, 0x9CB60 780 -> 777;
no MATCH lost (full progress.py before/after).

- **The game's callers keep nothing in XMM0-7 (or ECX/EDX) across a leaf call, even a leaf that uses no XMM.**
  The real Utf8ToUnicode 0x1B2C60 body (integer only) as the hud stand-in cost 0x5A010 200 -> 294 and 0x5A640
  6 -> 40 (the callers kept float values in XMM across the call); the same body followed by `xorps xmm0..7` asm
  gave 0x5A640 6 and 0x5A010 197. IntToWStr 0x1B2EF0's opaque stand-in with only `xor ecx/edx` asm cost 0x4FA10
  20 -> 80; with XMM0-7 too it is score-neutral. NormaliseLook's real body (asm, XMM0-2 only) cost 0x166790
  375 -> 399, + XMM3-7 neutral. So the esc184 form (full XMM + ECX/EDX asm clobber, no call) is the leaf stand-in;
  now `LEAF_CLOBBER()` in harness/common/leafclob.h. (Why the game's LTCG does not use a leaf's real register
  usage is open; the evidence says callers assume the full caller-saved set.)
- **The memory side still matters: keep the opaque call when the leaf writes what the caller reads.** AIResetShared
  0x16A9F0 (writes 0x3F7290/0x3F72D8/0x3F72C0 and g_aiRandom) and ResetModelState 0x18D020 (writes the model) with
  LEAF_CLOBBER instead of g_fp: 0x1705F0 8 -> 55. CCarEntity::ApplyForce 0x106500 (writes this->m_force/m_torque):
  0x125100 13 -> 118 and 0x125380 MATCH lost. Mat3Transpose 0x108F90: LEAF_CLOBBER and the real body +
  LEAF_CLOBBER both 0x121EB0 16 -> 20 (kept g_clob). The tsv's game_writes column (gwrite/ptrwrite) is the warning.
- **A real-body copy can get a different convention in another harness.** IntToWStr's matched body in the hud
  harness took dst on the stack (game: EAX; `harness.py --dump IntToWStr`), also with CONV_STACK on its two stack
  params: 0x4F630 MATCH lost. Utf8ToUnicode kept the game's (dst=EAX, src=EDX). Check `--dump` before keeping one.
- **Kept, neutral** (no caller score moved): real NormaliseLook in surfaces/C_vt_003AC6E8, real FeTextCharPos in
  widgets/textpanel, real Utf8ToUnicode (+XMM) in eatos/C_vt_003AC0F0/C_vt_003AB560, real UnicodeToUtf8 in
  C_vt_003ABE7C, real CRandom::Float in traffic/trafficwreck, LEAF_CLOBBER in EntityMgr_StartRace / ResetMenuSelection
  (gameobj), CNetMsgVoiceState::Post (C_vt_003ABF34), CB3AICar::Func_1711B0 (vehiclemodel), ScrollDown
  (C_vt_003AC0C0), MeasurePromptText's esc184 asm in CB3PostEventComponent/C_vt_003AB478, full asm IntToWStr in hud and
  C_vt_003ABF84 (its real body there: 0x97520 15 -> 24).
- **Flag reliability.** Of 21 LEAF-OPAQUE stand-ins changed, 3 improved callers (Utf8ToUnicode x2 incl. the MATCH,
  FeTextCharPos), 14 were neutral, 4 had to stay opaque (writes: AIResetShared/ResetModelState, ApplyForce;
  Mat3Transpose). CALLS-PLAIN: 409 of 849 rows (198 of the 253 with NONMATCHING callers) are stand-ins that DO
  call out, through a function pointer whose name the audit's regex (`g_fp*`, `g_*clob*`, `*FnPtr*`) misses:
  g_mpFp (audio/musicplayer: CAudioStream::Play/Resume), g_rwHook (rw.standins.cpp: RwXbSetVertexShader/PixelShader,
  which already have the game's shape: compare, store, call). Those rows are not faults; standinaudit's
  standin_class should treat any call through a `(*name)(...)` pointer declared in the file as opaque-call.

## esc187: the last mile (score 4-6): one alignment pad, one load order

Twelve NONMATCHING functions at score 4-6; report build/reports/esc187.txt (docs/research/batches/esc187.md).

1. **A bigger local area by exactly one slot is the stack-alignment pad.** Func_86D90 (C_vt_003ABEEC) had
   `sub esp,0xc` in the game and `sub esp,8` in ours, every stack slot 4 higher (HasHeadset's bool at +0x17 vs
   +0x13, the uninitialised `text` at +0x18 vs +0x14). esc150 read it as a missing 4-byte local and tried ~10
   forms (inline helpers, bool locals, struct copies). `alignscan.py 0x86D90 --callers`: mode=ALIGNED, both
   callers (0x85F70 realign16, 0x863F0 realign8) align for it, and `alignscan.py 0xF0EA0 --callers` shows
   CB3VSelectComponent::Setup's callers padding (pad=yes): Setup is NEED. With esc160's two halves in the driver (a
   local Setup stand-in with ALIGN_NEED() instead of screen_standins.h's SS_F0EA0, and the target called from a
   noinline ALIGN_PROVIDER() helper) 0x86D90 MATCH; 0x86E70 (also Setup's caller) 47 -> 36. Before chasing an extra
   local, check whether the frame parity (entry esp + pushes + locals) is what an aligned function would have.
2. **A reference to the sub-struct reorders the member loads.** ReceiveSnapshot 0x2AEA0 reloads `base` and
   `hdr.size` after Prepare; ours loaded size first. Writing the header through `CSnapHeader &h = g_snapshot.hdr`
   (the copy, the memcpy size and the sum all through h) puts base first: 5 -> 1. The remaining `lea [edx+ecx]`
   vs `[ecx+edx]` did not move with size+base, `+=`, char*/int casts, member/reference stores or a helper (16
   forms). The real Prepare body (score.cpp 0x190220, MATCH) in the driver cost 2 (memcpy src/dst homes).
3. **LTCG removes a dead parameter before assigning registers.** 0x1293D0 takes part in EDX with ECX unread.
   Unpinned and not `__fastcall`, the dead first parameter disappears and part moves to ECX (v to EDX): so the
   game's callee was not a plain LTCG function with an unused first parameter; the pinned `__fastcall` dummy
   (score 4, the `xor ecx,ecx`) stays.

Not matched (ties; the forms are in each NONMATCHING note): 0x12E3A0, 0x169490, 0x11B10 (shared header inline),
0x17450 (loop-1 IV order), 0x179D0 (constant hoist order), 0x18440, 0x3A3C0 (a second driver site made it worse,
6 -> 46), 0x40660, 0x9EE60, 0xA7FF0.

## esc189: standinaudit --leaf, second round (what the flag misses)

Batch report: docs/research/batches/esc189.md. 20 rows worked; no MATCH gained or lost, every kept change neutral,
three reverted. Per-function scores: build/agent_esc189/base1.json, base2.json, r*.json, final.json.

1. **LEAF_CLOBBER's XMM part is per callee, not universal.** FormatTitleText 0x5A920 (matched in hud/timer) calls only
   the leaf WStrNCpy 0x1B2E20 and touches no XMM register; the game's 0xC4170 keeps a zero in XMM1 across it (the
   `xorps xmm1,xmm1` comes only after the later SetPromptText 0x5AA60 call). LEAF_CLOBBER in the
   resultheading.prompt.cpp stand-in: 0xC4170 24 -> 68 (an extra `xorps xmm0,xmm0` per SetPromptText site). The
   integer-only clobber (`xor ecx,ecx; xor edx,edx`) is neutral there and in the CB3HeadingComponent / CB3PostEventComponent
   copies. So esc186's "callers keep nothing in XMM across a leaf" (IntToWStr, Utf8ToUnicode) does not hold for every
   leaf: try LEAF_CLOBBER and the ECX/EDX-only form, and look at the caller's diff for a zero/constant kept in XMM
   across the call.
2. **An `__asm` clobber can cost a stand-in its LTCG convention.** CKeyHandle::Score 0x173790 (game: idx=EAX,
   this=ECX, ctx on the stack, ret 4, float in XMM0): with LEAF_CLOBBER, or with XMM1-7 + EDX only, our stand-in in
   the cameratuning harness became a plain `__thiscall` (`movzx eax, word [esp+4]` ... `fild` ... `ret 8`) and
   KeyUpdate 0x1633F0 lost its MATCH (0 -> 24 / 15). The same body without asm keeps the custom convention (ret 4,
   cvtsi2ss xmm0) but also loses the MATCH (0 -> 50): the opaque g_fp form stays. A small experiment
   (build/agent_esc189/asmconv.cpp: free and member functions, int and float returns, one call site each) keeps the
   custom conventions with LEAF_CLOBBER, so the trigger is not just "has asm" (Score has four call sites and
   ALIGN_NEED; not isolated). Rule: after adding LEAF_CLOBBER, `--dump` the stand-in and compare with
   `convprobe.py xbe`. Also: LEAF_CLOBBER in a float-returning stand-in spills the result around the `xorps xmm0`
   (asmconv FreeFlt): use XMM1-7 there.
3. **Real-body copies can change the register homes.** CFeLobby::SlotIndex 0xBEB10 (game this=ECX, slot=EAX): the
   matched body from carstatbars.cpp + LEAF_CLOBBER took this=ESI, slot=EDX in the C_vt_003AC044 harness
   (0x717B0 459 -> 469, 0x71AF0 90 -> 111); reverted to the shift-pinned opaque form.
4. **False positives of the CALLS-PLAIN flag** (no fix needed): a real body whose 64-bit shift calls the CRT
   `__allshl` (CPlayerFlow::TestFlag 0x36220, race/rollingstartcamerastate.statemachine.cpp and score/boostfx: `--dump` equals the game's
   bytes); a body that makes virtual calls (CB3Game::IsShowingReplay in score/replay.standins.h); a helper that
   follows a comment naming another function's VA (FmSink170 under "0x63F50 FormatMoney", cartags.p170.cpp; the
   FormatMoney stand-in itself calls out).
5. **False positive of the LEAF-OPAQUE flag:** RwStreamGetState 0x1F9400 is RenderWare, outside LTCG: the game's
   caller cannot know it is a leaf, so an opaque cdecl stand-in is the right model (cg1/audio/audioengine.drv.cpp).
   Treat every callee outside the LTCG ranges (RW, CRT, XDK) as opaque.
6. Neutral but kept (faithful to the game): Func_1204C0 0x1204C0 and C_vt_003B1188::Reset 0x125BF0 now end in an
   opaque call (they call out in the game); CMusicPlayer::Func_153230's `!m_useStream` arm and RaceCheck (0x17310)
   call out in training.music.cpp; FindListener 0x1CA270, CountKind1 0x1CC110 (real body), FeLobbyPageTextId
   0xBCEF0 (real body), FindCarIndex 0x158A60 and FindVehicleIndex 0x157720 (carstats, statkeys, screen_standins.h
   SS_FINDVEHICLE) are LEAF_CLOBBER leaves. The callers' remaining diffs are scheduling/regalloc ties unrelated to
   these callees (0x104A90: g_worldTime load order; 0x11FC60: regalloc after IsShowingReplay; 0x18EF10: prologue
   load order; 0xC4170: struct init store order).

## esc188: the SetCurrentScreen head `mov; call; xor; mov; jmp` (split EBX zero web)

Cluster (blockscan, 7 functions, every site class `code`): the game's screen-activation head is

    cmp [g_feCurrentScreen], &g_screenMgr.m_s0BFC ; jne L1
    mov eax, &g_feFade ; call Reset ; xor ebx, ebx ; mov [g_feFlag_55927D], bl ; jmp L2
    L1: xor ebx, ebx
    L2: ...

The source is the same in every function (the `SetCurrentScreen` inline of frontend/screenmgr.h or the
same four lines written out; both forms match elsewhere: 0xA4900, 0xB3020, 0xADFE0, 0x7E0D0, 0x7F040, 0x9EA20,
0xA6EE0). The zero in EBX (esc50: >= 4 zero stores) is materialised once per arm, after the Reset call, because
its web is split: somewhere later the function loads EBX with a callee's register argument (`mov ebx, X; call`)
and zeroes it again afterwards. Every one of the 14 functions with this head (7 MATCH, 7 cluster) has such a call:
SetHelp 0xCA090 (help=EBX), Setup 0xD0150 (pos=EBX), Func_CA3A0 / Func_EE710 / Func_C5B20 / Func_D8530 (this=EBX).
Ours either has no zero register at all (the function's own `this`/param took EBX) or one `xor ebx,ebx` hoisted
above the branch (a single unsplit web). So the head diff is never in the head: it says that one EBX-argument
callee below the function does not take EBX in our build. Check it with `harness.py ... --dump <callee>`
(`push ebx; mov ebx,[esp+N]` = re-homed on the stack; another register = wrong stand-in body).

Causes found and fixed:
1. An 8-aligned object up the chain (esc57): ONL_ALIGNED_FRAME's CVec2 in the driver caller (0xA9590:
   AlignedActivate; 0xA52F0: HarnessEntry) re-homed SetHelp's help. Replace it with CONV_ALIGN_NEED (a dead
   double keeps the caller aligned without taking EBX); when other targets need the CVec2 frame, split the driver
   (0xA52F0: AlignedEntry keeps ONL_ALIGNED_FRAME for 0xA5EE0/0xA5500, TermsShowCaller holds the double).
   0xA9590 193 -> 99 (+ `this` on the stack, CONV_STACK_THIS: 187), 0xA52F0 124 -> 89.
2. The target's own CVec2 temporary (0xB4770 `*(CVec2 *)&caption->textScale = CVec2(..)`): move it into a
   `static __forceinline` helper (esc73: aligned objects in inlined helpers keep EBX). 76 -> 70. A 4-aligned
   struct temporary instead loses the game's EBP frame (133).
3. A stand-in with the wrong register for the EBX argument: Setup 0xD0150 came out this=ESI/pos=EDI (game
   this=EDI, pos=EBX): one more-used local makes it take ESI (R3), 0xA66A0 115 -> 91; Func_CA3A0 came out this=ECX:
   two locals live across its clobbers take ESI/EDI and `this` arrives in EBX (match_m7 form), 0x72A30 276 -> 161.
Not fixed: 0x8D790 (Func_EE710 this=EDI; the two-locals form re-homes it on the stack under 0x8D790's own
aligned frame: 199 -> 201, reverted) and 0x74940 (Func_C5B20/Func_D8530 this=EBX; not attempted).

## esc190: two callsiteaudit --padshape rows

Report build/reports/esc190.txt (docs/research/batches/esc190.md).

1. **KeyAcquire 0x174960 95 -> MATCH.** padshape said `caller`: frame 8/4, all 13 slots 4 higher; the W callee
   CKeyHandle::Score was there, the aligned caller was not (both game callers 0x18D0E0/0x18D790 are realign16).
   Calling it from a noinline `ALIGN_PROVIDER()` helper in harness/ai/aiplanner.drv.cpp fixed the whole frame
   (95 -> 69). Two body differences were left:
   - The game's `xor al,al; pop...; ret` block sits right after the KeyFind call (`test edx,edx; jne` past it),
     and the zero-ctx/empty-table guard jumps there too. Ours had it at the end, from
     `if (ok) { ... return true; } return false;`. Writing the guard as an early return at the top
     (`if ((c0 == 0 && c1 == 0 && c2 == 0) || n <= 0) return false;`) puts the merged block where the game has it
     (69 -> 4).
   - `fstp [edi]` vs `movss [edi],xmm0` after `call Score`: the callee returned on x87 because its body used
     `sqrtf`. The game's Score has `sqrtss xmm0,[ebp+8]`, which is core/maths.h's asm `Sqrt`; with it Score returns
     in XMM0 (KeyAcquire 4 -> MATCH; Score 0x173790 itself 431 -> 342). **A caller's diff can come from how its
     src callee returns a float:** check the callee's tail before you blame the caller.
2. **UpdateUiList 0x1C0790 stays at 12 (the missing `push ecx` pad).** padshape said the halves were `present`.
   Probes in the driver (a callback whose address is taken with ALIGN_TAKE, calling one function with global
   arguments; such a callback pads when its callee is NEED):
   - a CVec2 leaf, or UiItemIsLeaf 0x1C0890 (W): pads;
   - DrawUiItem 0x1C07F0 (holds two SUiItem = CVec2 structs, recursive, calls UiItemIsLeaf): **no pad**, so ours
     does not class DrawUiItem as NEED, and UpdateUiList has no reason to pad;
   - a driver copy of DrawUiItem: no pad; with the UiItemIsLeaf call replaced by a global test it pads; a
     non-recursive src DrawUiItem (two leaf draws instead of the self-calls) also makes the probe pad. It takes
     both the recursion and the UiItemIsLeaf call. Toys with a recursive SItem holder that calls a W leaf with a
     register convention and asm Sqrt (build/agent_esc190/toy3-5.cpp) all padded, so the trigger is still
     unidentified (UiItemIsLeaf's asm Abs/MaxF, its EAX convention, or the realign16 co-callees are left to try).
   - Driver-side forms that changed nothing: no data pin, reaching it only through `m_update` (Init's realign16
     address-take, the game's only reference), ALIGN_TAKE of its address. CONV_ALIGN_NEED in the body gives
     `and esp,-8` (45), so in ours it isn't AE either, even with the ALIGN_TAKE.
   - Even with UpdateUiList AE, ProbeT2 (a driver copy of its body, loop and clock update included) did not pad
     after the non-recursive DrawUiItem change made the simple probe pad. That variant also moved two of
     DrawUiItem's arguments into registers, so it does not settle whether a second factor is in UpdateUiList's
     own body.

## esc192: labs for the zero registers of Show 0xC4AC0 and Prepare 0xBAB00

Report build/reports/esc192.txt (docs/research/batches/esc192.md). Labs: build/agent_esc192/lab1.cpp (Show's
shape: switch, `extra = 0`, inlined free-list pop with null compares, call loops), lab2.cpp (Prepare's inner j
loop); `lab.sh <lab>` builds one with harness.py --dump and zsum.py counts `xor r,r` per function. Variant specs
show*.py / prep*.py for gen.py (tryfn --variants files; note that Git Bash turns a `//`-leading argument into `/`:
set MSYS_NO_PATHCONV=1 when you pass `// FUNCTION:` markers). Result: Show 196 (unchanged), Prepare 250 -> 178.
No MATCH gained or lost (progress.py --force on both TUs before and after).

1. **Show's callees take no EBX argument.** convprobe of all 11 callees (IntToWStr 0x1B2EF0 EAX/ECX, AddTime
   0x64180 EDI, FormatMoney 0x63F50 EAX/EDX, FormatInt 0x589E0 EAX, GetStats 0x18C280 EAX, FeSplitTitleText
   0xC5A20 ECX, FeFormatByteText 0xC5AC0 EAX, Alloc 0x1C6850 EAX/ECX, SetPromptText 0x5AA60 EAX/ECX/EDI,
   MeasurePromptText 0x5DFD0 EAX, BuildRow 0xC4690 EAX) and `standinaudit.py --conv --tu CB3EventSummaryComponent` (SAME,
   the DIFFs are stack-subset rows) rule esc188's cause out. In the game EBX holds `extra` the whole function:
   the case 1/2 row-loop counters start from it (no `xor`), the `xor ebx,ebx` after FeSplitTitleText (0xC51EA)
   is the per-case `extra = 0`, and the zero is not used after the switch (the title loop's `i = 0` and all its
   `push 0` are immediates). Ours: EBX = extra, EDI = a separate CSE'd zero (cases 4/5 then take EDI's 0 for i,
   where the game has `xor edi,edi`).
2. **Lab 1: the local's 0 and the CSE'd zero merge only if the local is not live across a loop after the
   switch.** ShowA (Show's shape) gives two webs (EDI zero, EBP extra). One web (a single `xor` at the head, the
   per-case `extra = 0` as a re-`xor` of the same register, exactly the game's pattern) with: the tail in a
   noinline call (E), the footer before the title loop (G), the title loop unrolled into two blocks (H, M), a
   Show-like high-pressure title loop that spills extra (R). Two webs with every title-loop form: `for (int j)`,
   function-scope i (I), do-while (J), slot pointer with a derived index (K), counter started from a global (L,
   so it is not the loop's own constant 0). On Show itself: footer first gives one web, but in EDI (905: layout
   changes); unrolled stays two (952). So the game's EBX web is not reproduced: whatever the game's allocator
   did to merge them across its title loop, no source form here found it.
3. **Lab 2: `cmp j, zeroreg` needs the zero register to exist already.** In an if-chain `j == 3 / 2 / 0 / 1`
   whose 0 and 1 arms store `draw = 0`, c2 emits `test j,j` and stores j itself in the `j == 0` arm (it knows
   j == 0 there) and an immediate in the `j == 1` arm, unless a zero register exists for other reasons: with two
   more dword zero stores in the row body (InG/InH) it emits `xor esi,esi`, `cmp edx,esi` and `mov [eax],esi` in
   both arms, the game's shape. `const int zero = 0`, a `void *none = 0` local and `unsigned j` are folded to
   the same code as the literal (InB/InC/InE); `j <= 0` gives `jg` and an immediate store (InD). In Prepare the
   game has the same zero stores as our source (nm/st m_2C are immediates there too), so the remaining
   difference is the allocator's, not the zero-store count.
4. **Prepare: the walker spilled across the j loop.** The game loads m_nameB[i] once (`mov esi,[esi]`: the
   &m_nameB[i] walker's last use), keeps j in ESI and restores the walker from [esp+0x10] after the j loop; ours
   reloaded m_nameB[i] twice through the walker, so the walker stayed live and j was spilled. Writing the
   terminator as `*m_nameB[i] = (unsigned short)st.m_2C;` (the 0 just stored) makes the second load the walker's
   last use: walker spilled, j = ESI, frame and slots right (stack-slot rows 54 -> 1; 250 -> 178). It is a scoring
   device, not the original's form; the original-looking single load (an nb local, `*(unsigned short *)st.text
   = 0`) gives 308, `m_nameB[i][0] = 0` 250, chained `*m_nameB[i] = st.m_2C = 0` 250, `= nm.m_2C` 185.

## esc193: two blockscan clusters: TransformPoint out of line, and the expanded CInput::Jolt

Report build/reports/esc193.txt (scratch build/agent_esc193/: sweep.sh runs tryfn per `-inlT/-inlfcsw` pair and
lists the MATCHes a pair loses against a progress.json snapshot). No MATCH gained or lost (C_vt_003B1188 17/28,
playercarrumble 29/58, corona 17/54 before and after).

**Cluster A, `movaps add lea push lea mov movaps call` (5 sites) = the copy-out of an out-of-line TransformPoint
0x13CA0** (`call 0x13CA0; movaps xmm0,[eax]; add esp,8; ...` then the next call's set-up). All 5 game sites call
0x13CA0; the harness expanded the asm inline. Cause: the drivers of C_vt_003B1188 and playercarrumble had no
inliner thresholds (RULES "Game calls an `inline` helper out of line", esc27). Fix in the drivers only:
- harness/traffic/carbody.drv.cpp `/d2:"-inlT56 -inlfcsw20"`: 0x125E20 596 -> 400, 0x126520 1542 -> 1316,
  0x107950 1615 -> 863, 0x126D40 520 -> 537 (far from the game anyway: this=ESI in the game, EBX in ours).
- harness/vehicle/playercarphysics.drv.cpp `/d2:"-inlT57 -inlfcsw20"`: 0x11AEF0 2038 -> 1798, 0x11D460 2738 ->
  2576. **-inlT56 loses 0x11A330** (CVec4::Length goes out of line; the game expands it there); T57-T60 keep it,
  T57 is the lowest that keeps it and gives 0x11AEF0 its best (T58-T65: 1898). So the esc27 pair is a per-TU
  approximation: sweep T upward from 56 when a TU loses a match with it.
- 0x120F30 (traffic/trafficwreck) is not this cause: its site is inside the undrafted tow-link block (ours 64 insns vs
  274).
Follow-ups in the same functions: 0x125E20 400 -> 334 (the wheel radius read from the wheel at each use: a
`radius` local made VC CSE `1/r` into a reciprocal multiply and give it a slot; the wheel pointers computed per
iteration (`c + 0x87C + i*0xC0`) put their set-up after the count guard, as in the game); 0x126520 1316 -> 1057
(the MVP draft's per-lane scalar mid point, gravity and three `tq += r x f` written as CVec4 operators:
`Vec4Add(ha, hb) * 0.5f`, `*(const CVec4 *)kPartGravity * mass` with the table 16-aligned,
`tq = Vec4Add(tq, Vec4Cross(Vec4Sub(P, pos), f))`, `lv.Length()`; the game's code there is all packed).

**Cluster B, `movss movss movss movss movss comiss movss jbe` (7 sites) = CInput::JoltLarge (0x17F60) expanded
inside an expanded CInput::Jolt (0x17EC0).** The game's corona sites show Jolt's shape: the player is a dword load
(`mov ecx,[racer+0x27D0]`) that becomes a char only inside (`movsx eax,cl`), the amount is scaled before the
`sub eax,0; je; dec eax; jne` mode switch, and 0x185360 has two whole expansions (one per tuning set,
0x185E13/0x185F1A). Ours had `char player` at the call (a byte load) and 0x185360 a hand-merged mode/strength/fade
tail. effectsmanager.cpp now has `FxJolt(type, int player, amount, time, delay, fade, mask)` over FxJoltSmall/FxJoltLarge:
0x183EF0 264 -> 258, 0x184590 350 -> 288, 0x185360 2175 -> 2030. **Still different in the block itself:** ours
loads the fade global before the mode switch (the game: each tuning global right before its store) and has no
`lea ecx,[eax*4+level]`. Neutral (all identical code): a level pointer before or inside the if, `*level` compare,
const-ref time/fade, the mask/delay parameters. The playercarrumble copies (0x117870, 0x11FC60 score 14) store in
yet another order (amount first), so the order follows each caller's schedule, not the source.
Rule: a rumble tail with `mov ecx,[racer+0x27D0]` (dword) + `sub eax,0; je; dec eax; jne` + `movsx eax,cl` is
CInput::Jolt expanded: call an inline Jolt with the int player, one call per tuning set, never a merged tail.

## esc194: the `push ebp; mov; and esp; sub; mov; test; push; push; jne` entry cluster (four causes, not one)

Report build/reports/esc194.txt (docs/research/batches/esc194.md); scratch build/agent_esc194/. Blockscan flagged the
same 9-instruction entry block in 0x176150, 0x96520, 0x76110 and 0x17CBB0. Each has a different cause; no MATCH was
gained or lost (scores in the table).

| va | entry difference | cause | score |
|---|---|---|---|
| 0x176150 CAIPlanner::UpdateBrakeDistance | `sub esp,0x28` vs 0x18 | `#pragma inline_depth(0)` placed for the next function (ApplyLaneChoice 0x1769E0) started above this one, so MinF (core/maths.h asm block: a, b, r stack slots) was called out of line | 75 -> 43 (pragma moved) -> 28 (`d = span - LateralOffset(..)` local) |
| 0x17CBB0 CModelFx1::Update | `mov ecx,[ebp+8]` in the entry block | `CONV_STACK(player)`: the pin forces an early load of a parameter that is on the stack anyway (game: ret 4, read at its use) | 254 -> 163 (no CONV_STACK, `.v` copies, `right * 1.4f`) -> 135 (UV pairs as 8-byte structs) -> 35 (named CMatrix, stores in index order) |
| 0x96520 COnlineScreen3ABE44::PollAuth | none of it (ours 25 instructions) | the body is `#if defined(B3_FINAL_DRAFTS)`; the harness built the driver's stand-in | draft 244 -> 85 under `/DXBL_POLLAUTH_DRAFT` |
| 0x76110 C_vt_003ABE6C::Func_76110 | `push ecx` pad vs `and esp,-16; sub esp,8` | open: the game function realigns 16 although both callers align for it | 36 (unchanged) |

1. **A pragma region that starts too early.** The `inline_depth(0)` comment named a tail jump to Normalise that
   0x176150 does not have; the pragma was one function too high. Under inline_depth(0) every header inline is a
   call, so the asm MinF went out of line (cdecl, two pushes) and the frame lost its three 4-byte slots. Rule: when
   the game expands an asm-block helper (`movss [esp+a]; movss [esp+b]; movss xmm0,[a]; minss xmm0,[b]; movss [r];
   movss xmm0,[r]`) and ours calls it, look for an `inline_depth(0)` around the function first.
2. **CONV_STACK on a stack parameter is not free.** It takes the parameter's address; VC7.1 then loads the value
   right after the frame set-up (inside the entry block, before the first `push`), where the game reads `[ebp+8]` at
   its first use. Use CONV_STACK only to stop a register convention, never on a parameter that is already on the
   stack (`convprobe.py xbe` shows `stack[+4]` and the function still uses it). Two more body facts from 0x17CBB0:
   `right * 1.4f` (CVec4::operator*: `float t = s` stored, `lea; movss; shufps`) is the game's form, not
   `_mm_mul_ps(v, _mm_set1_ps(..))`; floats that the game copies with integer moves (`mov eax,[uv]; mov [v+0x10],eax`)
   are struct copies (an 8-byte `{u, v}` pair), not float members.
3. **A disabled draft looks like a total entry mismatch.** The xblserver driver defines a PollAuth stand-in because
   the real body breaks Slot0 0x964F0 (this=EBX). The block is now also enabled by `XBL_POLLAUTH_DRAFT`, and the
   driver drops its stand-in under the same macro, so the body can be scored without touching the normal build
   (`harness.py ... --flags "... /DXBL_POLLAUTH_DRAFT"`; B3_FINAL_DRAFTS itself cannot be used in a harness: other
   included src files have their own drafts, panelexsprite.cpp's DrawFePanelEx clashes). Body fixes: an inline
   `PollLinkState()` (unsigned short clock, returns g_fe_57BC3C) gives both the `dec eax; je` switch of phase 0 and
   the dead g_fe_57BC3C read in phase 1 (0x966BF); `CONV_ALIGN_OBJ()` gives the `and esp,-8; sub esp,8` frame; the
   0x1B9480 stand-in needed CONV_STACK on all six parameters (game pushes them all, this=ECX). Left: `this` in EAX
   (body EDI, `started` in BL) where the game has EBX and spills `started` to [esp+0xf]: the game's 0x1B7A40 takes
   `link` in EDI (`regs[eax ecx ebx edi]`), which keeps `this` out of EDI; our stand-in takes link on the stack. A
   stand-in with link live across its clobber call still put link on the stack (g_onlClob is an indirect call).
4. **0x76110 stays open.** alignscan: realign16, mode=ALIGNED (callers 0x76010 plain and 0x76270 realign8 align for
   it), no stack use in the body at all (`sub esp,8` + two pushes = 16). The match_m22 FeFaderBegin form (fader block
   in a `static __forceinline` helper with CONV_ALIGN16_OBJ) removes our pad and does not realign (45, reverted).
   PollAuth has the same shape at 8 (`and esp,-8` while Slot0 aligns for it). Both are "aligned-entry functions that
   still realign", which R7b says does not happen; the callees of both (0xC9240/0xC8F10/0xBA100/0xD3AF0 ebp8,
   0xB9C30/0xC4170 realign16, all mode=ALIGNED themselves) show it is common in the game. Worth a lab: which object
   (live CVec4 in an inlined helper? 16-byte by-value argument?) makes an AE function keep `and esp,-16`.

## esc195: the CB3PostEventComponent row set-up clusters are one EBX re-home (FeRowSetLabel 0xE4340)

Report build/reports/esc195.txt. The two blockscan clusters (`mov movss push push mov mov call`, 10 sites, and
`mov mov mov xorps push push push mov mov call`, 11 sites, all in 0xE6C40/0xE6200/0xE6F60/0xE7640) are the call
set-ups of FeRowSetLabel 0xE4340 (spr=EBX, index=ECX, w=EDX, scale=XMM2, slot/offset pushed, ret 8) and
FeRowSetText 0xE41A0. FeRowSetText already matched; FeRowSetLabel took spr on the stack (`push ebx; mov
ebx,[ebp+8]`, ret 0xC), so every caller pushed it.

- **Bisect first.** Removing callers in a scratch copy (a `#define FeRowSetLabel FeRowSetLabelX` over a line range,
  harness.py on the copy): with only the driver calling it, FeRowSetLabel MATCHed. Any one of three caller groups
  brought the re-home back: E6C40 (no aligned object of its own) when it was reached from E6CB0 (CVec4 copies,
  `and esp,-16`) or from the driver's CVec2 AlignedHelper chain; and the aligned bodies E5570/E68F0/E7640/E6F60
  (CVec2/CVec4 locals) and E5270 (an align(8) pair). E6C40 called only from an ALIGN_PROVIDER helper under the
  unaligned HarnessEntry: FeRowSetLabel and E6C40 both MATCH. Removing E6CB0's CVec4 copies, its other calls, or
  moving its driver call did not help by itself; only all of E6CB0's aligned content gone did.
- **Fix (esc44 form, at every call site).** `static __forceinline` wrappers that hold no aligned object:
  FeRowLabel for all 16 FeRowSetLabel calls, FeRowSetup for E6CB0 -> E6C40, and the two direct Func_E6C40 calls
  removed from the driver's aligned CallerA/AlignedHelper (the game's only caller is E6CB0). The pre-inlining direct
  caller decides the callee's register params, so a wrapper is enough even though the post-inline code is the same.
  The same wrapper on FeRowSetNames 0xE79A0 (index=EBX in the game) and FeAddPromptSprite 0xE4410 (this=EBX)
  helped their callers too.
- **Then R9 on the declaration.** Every game site sets EBX after the two stack pushes and before ECX/EDX (0xE49E1,
  0xE4A10, 0xE5337, 0xE5B10's two sites); ours set ECX, EDX, EBX. `FeRowSetLabel(w, index, spr, slot, scale,
  offset)` (spr third) gives the game's order: 0xE53E0 24 -> 9, 0xE5B10 6 -> 3, 0xE7640 233 -> 213.
- **Then a stand-in clobber.** The callers hold 1.0f in XMM4 across FeRowSetLabel; ours XMM3. The game's
  SetupFontText 0x1C1B20 computes `1/w` in XMM3; the harness's real-body copy didn't touch XMM3. `XmmBusy4()` at
  its end (FE_FONTTEXT_XMM3, only the CB3PostEventComponent stubs define it): 0xE5B10 MATCH, 0xE53E0 9 -> 6.

Results (harness --score all, before -> after): 0xE4340 27 -> MATCH, 0xE6C40 22 -> MATCH, 0xE5B10 35 -> MATCH,
0xE4990 46 -> 15, 0xE53E0 41 -> 6, 0xE6CB0 31 -> 12, 0xE6200 124 -> 88, 0xE5270 183 -> 141, 0xE7640 263 -> 213,
0xE6B70 46 -> 37, 0xE79A0 82 -> 75, 0xE68F0 179 -> 171, 0xE5570 416 -> 413, 0xE84E0 209 -> 206, 0xE4410
103 -> 102, 0xE6F60 1362 -> 1360; 0xE9C50 110 -> 113 (the FeRowNames wrapper). TU 28 -> 31 MATCH, none lost.

**Rule.** An EBX (callee-saved) param re-homed on the stack is decided by the callee's callers, not its body:
bisect the callers (scratch copy, rename the call over a line range) before touching the callee. When the
re-homing callers are aligned bodies, or functions reached from aligned bodies, route every call through a
`static __forceinline` wrapper with no aligned object, at the call sites in those callers. Then fix the
register set-up order by the declaration (R9) and the stand-ins' XMM clobbers.

## esc196: CB3PostEventComponent row helpers: the field read order picks the scratch register params

Report build/reports/esc196.txt. TU 31 -> 36 MATCH (progress.py --force CB3PostEventComponent before/after, none lost):
0xE48E0, 0xE53E0, 0xE6CB0, 0xE4410, 0xE4990.

- **The esc195 wrapper again, plus the driver.** Func_E48E0 (icon on the stack) and Func_E6CB0 (index on the
  stack, ret 0xc) were called directly from the aligned E5570/E7640 bodies and from driver helpers in the
  CVec2 AlignedHelper chain. A wrapper at the src call sites alone did not fix E6CB0 (12 -> 12); moving its driver
  call to a provider called from HarnessEntry did (12 -> 5). For E48E0 both were needed (48 -> 39). Func_E46D0
  (this copied to EBX) needed the wrapper at both aligned callers (E6CB0 and E68F0) plus the driver move.
- **Which scratch register each param takes follows the body's first instructions, not only R3 order.** With the
  params in the game's registers except for a swap, the cause was the order of the first two field reads. Game
  0xE48E0: `lea ecx,[ecx+ecx*8]; mov edi,eax; movsx eax,word [edx+8]; lea esi,[edx+ecx*4+0xc]`. That is, it reads
  the layer (`m_layer + 2`, the Alloc argument in EAX) BEFORE it computes the item address, so `this` stays live
  until the `lea` and its register is reused for `item->m_08`. With the item computed first (ours), `this`
  died in EAX at the movsx: this=ECX, index=EAX, icon=EDX in every declaration order tried (member and three
  free orders). Writing `int layer = m_layer + 2;` first gives this=EDX, index=ECX, icon=EAX: MATCH. The same
  edit on FeAddPromptSprite 0xE4410 (`w->m_layer + 3` first) moved flag from CL to AL and index from EAX to ECX:
  48 -> MATCH. On Func_E46D0 it took 64 -> 27, and 27 -> 8 once the wrapper was in place.
- **Then R9 on the declaration.** Every 0xE4990 site sets ECX (index) before EBX (w):
  `FeAddPromptSprite(flag, w, index, dst, src)` (w before index) gives 0xE4990 MATCH and 0xE5270 141 -> 133.
- **A stand-in that does not read its pointer params loses them.** The CB3PostEventComponent.prompt.cpp SetPromptText
  stand-in declared pos/pivot/colour `const CVec2 *volatile` and never read them. LTCG dropped all three
  (standinaudit: build stack 6 dwords/ret 0x18 vs orig 9/ret 0x24) and with them the callers' pos/pivot stores
  and the v (XMM2) math. Func_E46D0 was 45 insns vs 66 and E6CB0 lacked its `xorps xmm2`. Reading the values
  (`g_sink = pos->x + pos->y + pivot->x + pivot->y + colour->x`, after the clobber call) fixed both: E46D0
  107 -> 64, E6CB0 5 -> MATCH.
- **An escaped global that the game hoists.** 0xE48E0 loads g_fe_571A24 above the item store; ours loaded it
  after the store because `&g_fe_571A24` was in the driver's escape array. Nothing in src writes it. Dropping it
  from the array: 8 -> MATCH (R6c).
- FeSummaryRow `__forceinline` (the game expands those rows inline): 0xE6F60 1360 -> 893.

**Rule.** If a register-param callee has the game's register set but two params swapped, compare the first 4-6
instructions: a field of `this` that the game reads before the address arithmetic on another param (often the
`m_layer + k` Alloc argument) is read first in the source. Write that read as the first statement. The register
that dies first is the one the allocator reuses, and that decides which param arrives where.

## esc197: the table column loop cluster (`movss; movss; mov; add; dec; jne`)

Report build/reports/esc197.txt (docs/research/batches/esc197.md). The blockscan cluster is the column-geometry
fill of the front-end tables (10-column / 5-row grids of {float x, float w, bool flag} records):
`lea ecx,[this+first.w]; mov edx,N; L: movss [ecx-4],x; movss [ecx],w; mov [ecx+4],zeroreg; add ecx,0xc; dec edx;
jne L`, N = columns left after the ones set one by one (8 in 0xAAD00/0x9E160/0xA86D0, 4 in 0x7C210, 9 in
0xC1BD0, 3 in 0x837F0, where N shares the register of the stored column count). The loop itself was already
right in five of the six functions (`for (k = first; k < 10; k++) cols[k].x = ..;` rolls, counts down and walks
the `.w` field); the cluster was "shared" because all six are written in the same table set-up style, and the
cause sits in the code around the loop.

1. **A pointer local in a small constant-trip loop makes c2 unroll it fully.** 0xAAD00 had
   `SOnlineColumn *c = (SOnlineColumn *)(p + 0x15B0) + n; c->a = ..; c->b = ..; c->flag = false;` and came out as
   24 stores; `((SOnlineColumn *)(p + 0x1598))[n].a = ..` (same trip count, start 0 or 2 both) stays rolled
   like the game (452 -> 388). The same function also stored 5.0f where the game stores 1.0f (the harness masks
   constants: check `xbedata.py --as float` on the loop's XMM source).
2. **No index local in front of arms on the inner counter.** `int r = j * 5 + k; if (k == 0) .. else if (k == 1)
   Label(r) ..` computes r once (`lea eax,[edx+edi]`) and spills j*5; the game folds the arm's k into each
   address (`lea esi,[ecx+ecx*4+5]` = Label(j*5+1)) and keeps j*5 in ECX and k in EDX. Writing `Label(j * 5 + k)`
   at every use: 0xAAD00 388 -> 134, 0x9E160 442 -> 228. The same applies to `CListCell *c = &cells[row*3+col]`
   and `SStatsCall *k = &l->rowTab[row].col[col]` in 0x7C210 (657 -> 535 with the case-0 loops too).
3. **No pointer/reference local for a sub-object of `this`.** `SOnlineBar &bar = Bar(i - 1);` held the bar in a
   register (`lea esi,[edi+eax+0xfa0]`, stores `[esi+0x10]`); the game keeps `i*64 + this` and every store has
   the full displacement (`[esi+0xfb0]`): `Bar(i - 1).x` per statement (0x9E160 156 -> 112). In 0xAAD00 a
   `char *row = p + j * 64` local did the same for the 4-word copy; a `static inline TableBar(s, i)` accessor used
   per statement fixed it. `SStatsList *l = &v->list` in 0x7C210's InitStatsList inline made `this+0x6C0` a base
   register (`lea ecx,[edi+0x6c0]`, stores `[ecx+0x18]`) where the game stores `[esi+0x6d8]`: 886 -> 818.
4. **A 16-byte integer copy whose first two words use a folded address is two 8-byte struct copies.** The game
   copies g_fe_557740 into each bar as `add edi,0x3f; shl edi,6; mov [edi+eax],ebx; mov [edi+eax+4],ebx; ..
   mov [esi+0xfc8],edi; mov [esi+0xfcc],edi`: c2 folds `this + 0xFC0 + i*64` into `(i + 0x3F) << 6` only for the
   8-byte copy whose offset divides by 64 (0xFC8 does not). Four int stores: the second word went through ESI
   (100); one 16-byte struct: all four through a `lea edi,[esi+0x20]` (112); two `struct { int w[2]; }` copies:
   the game's block (0x9E160 -> 78, 0xAAD00 -> 76). esc194's "integer moves are struct copies" with a size.
5. A swapped pair of field names shows only as schedule: 0x9E160 stored 10.0f as rowData[2].w and 105.0f as .x
   (the game: 10 at +0x1328 = .x); score unchanged, values now right.

Left in 0xAAD00/0x9E160 (76/78, same cause): the entry schedule. The game loads 238/-1/24/11 into XMM1/0/3/2
before the first store, rotates the single-use widths through XMM1 and -1/7/5/1 through XMM0, and materialises
the 0.0f in XMM1 only after the last width (70.0f); ours hoists `xorps xmm1,xmm1` to the top (0.0 has the loop's
CVec2(0,0) uses too) and rotates every single-use constant through XMM0, which serialises the stores. Not
tried: the order of the 0.0f store against the width stores, a CVec2 constant for the loop's (0,0).
0xC1BD0 (304 -> 284): `int tex = g_feTexDict.m_textureId` read once (ESI across both Allocs, as the game);
its EBX zero vs our BL=1 is open (an explicit `block->next = 0` in the expanded AddChild: no change).
0x837F0 (955) is the same style with `cols`/`cells`/`t`/`style` pointer and reference locals; applying item 3
there is the next step (its NONMATCHING note already says the game addresses every field from `[esi+off]`).
0xA86D0 (407): the loop is right except the zero register (game DL, ours BL) that follows the unrolled 9-record
second loop's frame (0x14 vs 8); not changed.

## esc198: CB3SatNavComponent (World Tour map): a CVec2 temporary as the EBX thief, and the dt-first float param

Report build/reports/esc198.txt. TU 17 -> 19 MATCH (progress.py --no-map --force CB3SatNavComponent, none lost):
0xD8400 RefreshStatus, 0xD7E00 FeSetPulseRect. Scores (harness --score all, before -> after): 0xDD850 72 -> 12,
0xE0CA0 111 -> 68, 0xE0080 178 -> 156, 0xE1F10 134 -> 123, 0xE0250 104 -> 101, 0xDB4E0 1475 -> 1428.

- **Caller bisection by knobs.** Instead of a scratch copy, wrap each call in `#ifndef KXn ... #endif` (src or
  driver) and run `harness.py <cases> --flags "/O2 ... /GL /DKXn" --score all`. RefreshStatus 0xD8400 (69):
  callers D8530 (src), E0E80 (src), HarnessEntry. With E0E80's call removed it MATCHed, whatever the others.
- **A CVec2 temporary is W (R11/esc57) even when it is only stored.** E0E80 holds no CVec2 local, but
  `*act = CVec2(x, 0.0f)` builds a temporary in its own body. That moved GetCourseStatus 0x157B40's EBX
  profile param (two levels down: E0E80 -> RefreshStatus -> GetCourseStatus) to the stack and with it
  RefreshStatus's homes (game this=EBP, profile=EBX). Moving the store into a call-free `__forceinline`
  helper (PickStoreActive) fixed that path; the aligned D8530's direct call also had to go through a wrapper
  (PickRefreshStatus, esc195 form): with either one alone it stays 69. The GetCourseStatus stand-in was also
  made recipe 5 (EBX: used after a call and twice after a loop, never inside it); it built all-stack before
  (standinaudit --conv DIFF). Whether that change was needed was not isolated.
- **R11 wrapper for a three-register free function.** FeSetPulseRect 0xD7E00 takes spr/anchor/size in
  EAX/ECX/EDX and t in XMM1; its only src caller DB4E0 is aligned (`and esp,-16`), so spr went to the stack.
  A `static __forceinline` FePulseRect forwarder at the four DB4E0 sites, plus the colour copy (`CVec4 c =
  *(CVec4 *)g_feCameraTarget`) as the first statement (the game copies it through ESI before the size math),
  gives MATCH (31 -> 29 from the wrapper alone, 0 with both).
- **The float param that stays on the stack because it is the memory operand.** E0080 and E0250 take dt in
  XMM0 in the game (`addss xmm0,[esi+0x708]` as their first float op). With `timer = dt + timer` or
  `timer += dt` ours emits `movss xmm0,[timer]; addss xmm0,[esp+dt]`: dt's first use is a memory operand, so
  by R2 it stays on the stack and the whole convention follows (ret 4, this copied). `float t = dt; t +=
  Raw<float>(0x708); Raw<float>(0x708) = t;` loads dt first: E0080 now has the game's convention (this=ESI
  direct, dt=XMM0, caller-pop), 178 -> 156; E0250 gets dt=XMM0 too, but `this` goes to ESI where the game
  has it on the stack (copied to EBX), 104 -> 101. DD850 shows the same operand order (`movss xmm0,[ebp+8];
  addss xmm0,[timer]`) with dt on the stack in the game, and none of `dt + timer`, `timer += dt`,
  `v = dt; v += timer` reproduces it there (12 left), so the order there is set by something else.
- **A `CVec2 *` view makes the stores alias the members.** E0CA0 stores the scale pair at +0x18/+0x1C and the
  game then re-reads m_region/m_pos for the box lookups. With `Raw<float>(0x18) = s` ours forwarded the
  earlier loads. `CVec2 *sc = &Raw<CVec2>(0x18); sc->x = s; sc->y = s;` gives the game's reloads: 111 -> 68.
  The same view on the +0x20 offset pair is worse (131), so only the stores the game reloads after use it.
- **Semantic fix found by the diff:** DD850's colour reset loop walks the entries' +8 sprite (game `lea
  eax,[esi+0xac]`), not the +0 one. With that, the ternary ramp and `*entry` uses: 72 -> 12.

Not solved: E0740 0xE0740 (300) takes this on the stack and copies it to EBX; the game has this=EBX direct.
These changed no score at all: dropping the driver's aligned CallE0080/CallE0250/CallE0740 helpers, a
`__forceinline` helper for E1F10's `CVec2 p`, one for Slot0's `CVec4 c`, and the CVec2 locals of E0250
moved into helpers (E0250 107, worse). So its R11 ancestor is not in that chain, or the cause is in its own
body (it starts with `CVec2 zero(0, 0)` and calls FeSlotSlideTo with `slot` in EDI).

## esc200: physics/partdamage (part effects): member reloads, source-before-destination copies, GetBox expansions

Report build/reports/esc200.txt (docs/research/batches/esc200.md); variant files build/agent_esc200/*.txt.
TU 23/58 -> 24/58 (progress.py --force before/after, no other status change). Shared causes, in order of
effect:

1. **A member pointer the game reloads per arm = no pointer local.** PartAnchor 0x128C30 loads `m_model`
   (`[edx+0x18]`) separately in each arm of `if (fromModel)` (EDI in one, EAX in the other) and again after the
   join; this stays live in EDX. Ours cached `SPartModelFx *m = m_model` / `CMatrix *mat = &m_pose->mats[..]`, so
   c2 CSE'd one load, hoisted the scale load above the branch and let EDX die. Writing every access as
   `m_model->ent[idx].a * m_model->scale[idx]` (no locals) gave 85 -> 11; the same edit in EdgeAnchor 0x12D460
   (`pose = m_pose` dropped) moved `this` from EDI to the game's ESI entry register (42 -> 37). It is esc197's
   rule for vector code: a pointer local is a base register for its whole live range.
2. **Ternary for a scaled adjust.** The last 11 of 0x128C30 were the tail: `if (wide) d *= 0.4f; else d *= 0.5f;
   v.y += d;` loaded v.y into a register before the result copy; `v.y += wide ? d * 0.4f : d * 0.5f;` (or
   `d = d * k + v.y` per arm) gives the game's `addss xmm0,[v.y]` and the copy order: MATCH.
3. **Source before destination in a row copy.** PF_ROWS (0x129D00, 0x12A210) took `CVec4 *d_ = dst` before
   `const CVec4 *s_ = src`, where src is a call (Func_129640 returning a CMatrix): the dst pointer (m_pose + off)
   was computed and kept across the call, the game reloads m_pose after it (`call 0x129640; mov ecx,[esi+0x14]`).
   Declaring s_ first: 0x129D00 116 -> 37, 0x12A210 461 -> 385. 0x129D00's rest: three clamp/spill slots in a
   different order (declaration order inside the clamp block changes nothing) and the game's row-store address
   form (`[ecx+edi]`, `[ecx+edi+0x10]`, then `add ecx,edi` for rows 2-3).
4. **GetBox expanded into a local box.** 0x129770 (95) open-coded GetBox's maths for part 6; the game's
   "by-value copies of ext/pos at esp+0x20/0x30" before the min/max asm are the `out->min = pos; out->max = ext;`
   stores of GetBoxFrom into a local CDebugBox, and the final compare reads the sorted `box.max.y` (esp+0x34),
   not the unsorted ext.y. `CVec4 r = slot.pos; CDebugBox box; GetBoxFrom(this, 6, r, &box); ... if (p3.y >
   box.max.y) return false; return true;` 95 -> 29 (passing the slot expression directly: 70). The same block-local
   `CVec4 r` copy before each of 0x12EBA0's five GetBoxFrom calls gives the game's integer-move anchor copy
   (1137 -> 957). In GetBox 0x128D40 itself `CVec4 p; p = PartPos(part);` (assigned, then passed by reference)
   fixed the frame 0x54 -> 0x44 (`CVec4 p = PartPos(part)` 58), 67 -> 33 with item 1 in its ModelAnchor.
5. **A wrong field caught by the diff.** PartAnchor's pose arm read rows 0/1 of mats[0x1C+idx]; the game reads
   +0x720/+0x730 = rows 2/3. The harness masks displacements only when they are relocations, so `!i` rows on
   plain offsets are worth reading as semantics first.

Not moved: 0x12BEB0 (1, SIB order of `state[idx]`), 0x12E3A0 (4, the dead fastcall ECX of 0x1293D0),
0x12C530 (17, block layout: no-local and both-defaults forms 17-43), 0x1318F0 (direct `m_050 =
ModelPartMatrix(..)->row[3]`, a row pointer, `.v` copies: 51-69 vs 14), GetBox 0x128D40's part/this ESI/EDI and
pos/scale XMM swaps (GetBoxFrom parameter order, part/self copies: no change), the min/max asm pointer slots in
0x129770 (a separate `pb = &out->min` local in GetBoxFrom: 0x128D40 33 -> 90, reverted).

## fieldcheck.py (wrong fields and constants)

esc197/198/200 each found a semantic bug by reading `!i` rows: PartAnchor read matrix rows 0/1 (`[eax+ecx+0x720]` in
the game, `[eax+edx+0x90]` ours), Func_DD850 read the entry's +0 sprite where the game reads +8
(`lea eax,[esi+0xac]` vs `[esi+0xa4]`), 0xAAD00 stored 5.0f for 1.0f. The harness masks only relocated addresses, so
plain displacements and immediates are compared as text and a wrong member shows as one more `!i`. `python
tools/fieldcheck.py [--va VA ..] [--tu SUBSTR ..] [-v] [--swaps] [--maxdelta N]` lists them for every NONMATCHING
function from the last harness builds (about 35 s tree-wide, no compile; build/reports/fieldcheck.tsv, one row per
finding). It aligns the two listings like `harness.diff_rows` (difflib over mnemonics), pairs same-mnemonic,
same-operand-shape instructions and reports `FIELD` (same base register, displacement differs by at most 0x1000),
`FIELDR` (base register differs as well: weaker), `IMM` (mov/push/cmp/add/sub/and/or/xor/test/imul immediates, masked
to the operand size, not an esp adjustment or an image address) and `FLOAT` (game's pool literal vs ours, both
values printed: rounded literals such as 0.416666657 vs 0.416667014 show up here). Stack slots and absolute data
addresses are skipped (frame layout; tools/datacheck.py). Functions are sorted by `other` (rows that differ in any
other way) so those whose only non-register differences are findings come first.

False positives it already filters (hidden unless `--swaps`, counted into `other`): `swap`, where the game's operand
value also occurs elsewhere in our function and ours in the game's (the scheduler exchanged two loads: 0x127CC0 had
eight such rows, 0x128C30's row 0x720 is one); `rebase`, two or more FIELDR rows with the same delta (the game
addresses a sub-object through `lea esi,[edi+0x30]`, we through edi: 0xA7FF0). `conf` is `hi` when a neighbouring pair
agrees, `lo` when it does not (read with the diff open: a heavily different function mis-pairs), `near` for a pair
difflib did not align because an extra instruction shifted it (a second pass looks within 8 rows). Validated on the
pre-fix sources (built with harness.py into build/harness/build__fcval__*): 0x128C30 (esc200~1) flags `[edi+0x730]`
vs `[esi+0xa0]` (hi; the +0x720 row is `swap`), 0xDD850 (esc198~1) flags `lea eax,[esi+0xac]` vs `[esi+0xa4]`
(near). Run `--swaps` (or `--all`) when a function with a plausible wrong field shows nothing.

**Effective-address filter (esc205).** esc204 checked the top 15 and found 1 bug in them: 14 rows were the same field
reached another way (same base register value + displacement on both sides, one shared delta, a `lea`/`add` on that
base). `track()` follows each register linearly as (root, offset) through `lea r,[s+k]`, `mov r,s`, `add|sub r,imm`,
`inc|dec r` (sum roots for `lea r,[b+i*s+k]` / `add r,s2`) and a finding whose two sides have corresponding roots and
equal totals, or whose addresses both occur on the other side with the same operation (exchanged stores), is class
`ea-same`: hidden like `swap`/`rebase`, counted into `other`, shown by `--swaps`/`--all`, `--no-ea` restores the old
output. A `lea` row is explained when a memory row proved ea-same with the same base shift (FE520's `lea
[edi+0x30816]` vs `[edi+0x30814]`). Roots correspond when both are entry values of one register, or both defined by
instructions that read alike (registers/addresses masked) within 12 rows. Re-checked against esc204's table: of the 12
artefact functions still NONMATCHING (53AA0, CD560, 159D60, 15B100, EEFD0, 4BFC0, C9F50, 1C17F0, 72600, 10EFB0,
100F00, CA090) nine now show no finding (all rows `ea-same`); 72600 (a one-byte `lea` difference compensated by a
different register), 10EFB0 (the game's base is a popped register, ours a load) and 100F00 (a `lea` shift whose
compensating rows are not paired) stay listed. 0xFE520, 0xC4620 and 0x18C3D0 are MATCH now. Side fix: `rebase` used to
count `swap` rows towards its two-rows-with-one-delta rule, which hid 0x128C30's real `[edi+0x730]` row (the +0x720
partner is a swap); only non-swap rows count now, and the pre-fix 0x128C30 and 0xDD850 are flagged again. Limits: the
scan ignores control flow (a branchy function accumulates both arms' `add`s), and unmatched roots keep a finding
visible, so it errs on the side of showing.

## esc202: CB3PostEventComponent third round: an `__m128` copy as the entry pad, the bar set-up form, arm order

Report build/reports/esc202.txt. TU 36 -> 37 MATCH (progress.py --no-map --force CB3PostEventComponent before/after, none
lost): FeRowSetNames 0xE79A0. Scores (harness --score all): 0xE79A0 75 -> 0, 0xE6200 88 -> 14, SetRowType 0xE3F20
119 -> 24, 0xE68F0 166 -> 130, 0xE6320 251 -> 182, 0xE5570 410 -> 380, FeFindRowSprite 0xE5B90 1064 -> 1047,
0xE6F60 893 -> 883.

- **A semantic error first.** FeRowSetNames read the second text-bank string only `if (first)`; the game reads
  `strings[id + 0x2F5]` whenever g_fe_463D4D is set and tests `first` only before the first FeRowSetText call
  (`mov eax,esi; test eax,eax; mov esi,[edx+ecx*4+0xbd4]; je`). 75 -> 16.
- **An `__m128` copy in a body is an aligned object.** The rest of 0xE79A0 was a `push ecx` entry pad (and `pop ecx`)
  the game does not have. Knobs on both callers (0xE6200, 0xE6B70) did not change it: the cause was in the body.
  `colour.v = g_fe_4A3490.v` (esc30's fix for the `and esp,-16` that `CVec4::operator=` gave) still writes an
  `__m128` temporary in the function's own body. The same copy in a call-free `static __forceinline` helper
  (`FeCopyColour(d, s) { *d = *s; }`) leaves the plain entry: 16 -> MATCH (R11: an aligned object inside an inline
  helper that calls nothing does not count).
- **R9 on a real body.** Both game sites of 0xE79A0 set EBX (index), then EAX (a), then ECX (w).
  `FeRowSetNames(w, a, index)` (w first) gives that order; the body kept a=EAX, w=ECX, index=EBX (0xE6200 86 -> 80).
- **A pointer-arithmetic form decides a register param.** FeFindRowSprite 0xE5B90 (index=EAX, the rest on the
  stack) built `(unsigned short *)w + 0xEC + index * 2` and LTCG gave index EDX (`lea edx,[ecx+edx*4+0x1d8]`).
  The game keeps the short index as an integer (`lea eax,[eax+eax+0xec]`, stored to [esp+0x14] for a later
  `tags[0]` store): `int t = index * 2 + 0xEC; tag = (unsigned short *)w + (t + mode);` makes index EAX
  (0xE6200 88 -> 86, the call set-up `mov eax,[edi+0x138]` now as in the game).
- **Arm order of a two-condition else.** Game 0xE6200: `test al,al; je normal; call FeFindRowSprite; test eax,eax;
  jne two-sprite-arm`, with the E5B10 arm placed after the normal arm. `if (!D4D || !(spr2 = Find(..)))`, `if (D4D
  && (spr2 = ..))`, a nested if with `goto`, per-arm `m_138++` and a do-while all compiled to the E5B10 arm inline
  (80). A null-initialised variable and one test: `spr2 = 0; if (D4D) spr2 = Find(..); if (!spr2) {normal} else
  E5B10(..);` gives the game's layout: 80 -> 14.
- **The front-end bar set-up form (4 copies in this TU).** SetRowType 0xE3F20 and its open-coded copies in
  0xE68F0, 0xE6320 (twice) and 0xE5570 lay out a HudDrawBar sprite. The game: (1) folds `pivot.y * 30` into
  15.0f (0x3B16B4), so the height is a literal, not the `extern const float g_k3A7964`; (2) computes k*19 and
  k*38 first, then `1/width`, then `k? * inv * h` (left-to-right, the 30.0 kept in an XMM register); (3) builds
  pos through stack temporaries, i.e. the CVec2 operators: `spr->pos = anchor - pivot * sz;`.
  The form: `CVec2 sz(width, 30.0f); float k = 1/(..); float ky = k*19; float kx = k*38; float inv = 1/sz.x;
  invSize.x = kx*inv*sz.y; invSize.y = ky*inv*sz.y; .. pos = anchor - pivot * sz;`. A literal alone did nothing
  (119): VC folds `k * 19.0f * inv * 30.0f` into k*inv*570 when both constants sit in one expression. ky/kx
  locals: 91. The operator form: 32. Re-reading `item->m_04` after FeCopySprite (the game reloads `[esi+4]`): 24.
  SetRowType 119 -> 24, 0xE68F0 166 -> 130, 0xE6320 251 -> 182, 0xE5570 410 -> 380. hud/ and widgets/recordlist/009
  have the same texScale maths (`k * 19.0f * inv * sz.y`); widgets/recordlist 0xECE60/0xECB60 already use sz.y but
  build pos from `off` fields, so check them for the operator form.

Left: 0xE3F20 24 (invSize.x's multiply and store are placed before the pos store; the game puts them after pos.x);
0xE6200 14 (after SetRowType/FeRowSetText the game takes EAX first for the bank chain and g_fe_571A54, ours ECX);
0xE6B70 37 (the game stores `a` to the outgoing slot before re-reading ref size+pos for `b`; six source forms tried);
0xE4270 6 and 0xE46D0 8 (schedule only, see their notes); 0xE66B0 29 (int sum reassociation); 0xE8A70 30 (the
out-of-line Lerp 0x340E0 vs vec4.h's COMDAT, a shared-header question).

## esc201: cg1/audio/audioengine: loop shape (rolled loops, index in the body), a stand-in register, R9 order

Report build/reports/esc201.txt (docs/research/batches/esc201.md); variant files build/agent_esc201/*.txt.
TU 64/80 -> 67/80 (progress.py --force before/after; no other status change). Causes:

1. **A rolled loop that VC unrolls itself; the counter type picks the trip counter.** Func_1CDBC0 0x1CDBC0 was
   written as a hand 2x8 unroll (`for (n < 2; fade += 8, out += 8) { Step(fade+0..7) }`, 441): two induction
   pointers, from[] reloaded. The game's `mov esi,2` trip counter with 8 copies is VC 7.1's own unroll of
   `for (unsigned i = 0; i < 16; i++) Step((SGroupFade *)(m_pad + 0x2644) + i, &g_streamGroupLevels[i], d);`.
   `int i`: unrolled 8x with a pointer-compare exit and no counter (73); `unsigned char i`: not unrolled (985);
   `unsigned i`: MATCH. Together with caching the target pointer and each `from` in locals in the step (the game
   keeps EDX = target across the out stores; 441 -> 110 -> 73 -> MATCH). Look for this whenever the game shows N
   copies of a body plus a small constant counter (N * counter = a round trip count).
2. **Index the element inside the loop body, not in the for-increment** (CSoundPlayer::Update 0x1CD620, 54 ->
   MATCH). With `for (..; i++, channel++)` our induction pointer anchored on the element base; the game's anchors
   on a field (+0x20 handleB: `lea esi,[edi+0x2324]`, Update gets `lea eax,[esi-0x20]`). `for (unsigned char i ..)
   { CPlayerChannel *channel = base + i; .. }` gives the game's anchor (54 -> 32); the second loop's
   `voice = self + 4 + i * 0x40` in the body put `lea esi` after `xor bl,bl` (6 -> MATCH). The switch: a `bool
   active = false` assigned `RwSoundHandleBusy(h) != 0` in case 0/1/3 (`setne al; test al,al`), case 2
   `continue`s directly (`test [flags],8; jmp` to the shared jne), and the keep bits as `(flags & 1) > 0`
   (`test; ja`). The plain switch/continue form and an inline twin of CSoundHandle::IsActive scored 27-43.
3. **standinaudit --conv DIFF on a stand-in with a register param** (CAudioStreamPool::Init 0x1CE050: game
   size=EAX, count=ECX; our stand-in put count on the stack): `g_sink = totalSize / count; g_cs1 <<= count;` (the
   shift pins ECX; using the shift *first* moved size to the stack instead). InitEngine 0x1CA350 42 -> 13.
4. **R9 on a matched real-body callee**: the game sets up CSoundBankList::Init's registers EDX, EAX, ECX (table,
   count, effects); declaring it `(effects, count, table)` made the call site right-to-left = the game's, and the
   callee 0x1C9B30 kept count=EAX/effects=ECX (by first use) and its MATCH. With (2) the player-init words
   written as config fields before the call (`cfg->m_20 = ..; cfg->m_24 = ..; m_player.Init(&cfg->m_20)`, the game
   stores `[eax]` and `[ebp+0x24]`): InitEngine 13 -> 6 -> MATCH.
5. **Inline return copies**: StartChannel 0x1CAE30's `mov eax,[g_serial]; mov ecx,eax; mov [ch+4],ecx; inc eax`
   is `ch->serial = NextChannelSerial();` with `static inline int NextChannelSerial() { return g_channelSerial++; }`
   (131 -> 114, entry now equal). The same call in StartVoice 0x1CC910 gives the copy too but sinks the global's
   store (131 -> 164), so StartVoice keeps `g_channelSerial++` for now.

Tried and not kept: CONV_ALIGN_NEED in PoolVoiceUpdate 0x1CCED0 (callsiteaudit --padshape `both`: the game
frame is `sub esp,8` with a dead byte store at [esp+7]); it made the callers align and cost 0x1CDB70's MATCH
(13) and 0x1CC3E0 (100 -> 118) while 0x1CCED0 stayed 76. A `MATCH_VOLATILE bool spill` gives the game's frame
and the dead store but rearranges the state-3 block (100). The game's 8-byte frame holds the spilled bool at +3
and the float at +4; the dead store looks like it belongs to a value read on a path the compiler removed later.

## esc204: fieldcheck.py's top findings checked (15 functions): one wrong literal, the rest addressing forms

Report build/reports/esc204.txt (docs/research/batches/esc204.md). progress.py --force on the 10 rebuilt TUs, per
function against the start snapshot: +3 MATCH, none lost: 0xFE520 ResetSlots (26), 0x18C3D0 C_vt_003B11C8::Slot7 (95),
0xC4620 CB3EventSummaryComponent::Init (24). 0x18C6F0 CB3PlayerCar::Slot7 100 -> 8.

**Hit rate.** Of the 15 functions' findings, one is a real semantic error in the source: the FLOAT row of 0x116A10
(`0.416667f` = 0x3ED5556B, the game's 0x3B1E88 holds 5/12 = 0x3ED55555; fixed, score unchanged because the harness
masks constants). The other 14 are addressing forms of the right fields (the same effective addresses on both
sides). Three of those still were the lead that solved the function (FE520, C4620 from FIELD; 18C3D0 from IMM), so
1/15 bugs, 4/15 useful. Two signature bugs turned up while reading the diffs, not from fieldcheck rows: SetHelp
0xCA090 ends `mov al,1` (returns bool true like its sibling Func_CA200; declared void: merge item, 14 stand-ins) and
CB3PlayerCar::Slot7 0x18C6F0 returns its Init result (the hoisted `mov al,1` is the `return true` and the value of
both flag stores; was declared void in include/vehicle/vehiclemodel.h, fixed).

How to tell an anchor artefact from a wrong field without reading the source: add each side's displacement to its
base register's value (lea/add before it). FE520 game `lea eax,[edi+0x30816]` + `[eax-0x16]` = ours `lea
eax,[edi+0x30814]` + `[eax-0x14]` = edi+0x30800, and every row of the run has the same delta: a strength-reduced loop
pointer anchored on another member. 53AA0/C9F50/CA090/1C17F0 are one `add eax,8`/`add eax,0x20` scheduled earlier
(the inlined AddChild's block-relative stores); 4BFC0, 159D60, 15B100, 10EFB0, 100F00 a pointer local formed earlier
or later (`lea edi,[ebx+0x6a0]`). A finding whose whole run shares one delta and which has a `lea`/`add` on that base
is an anchor; a single row with a different field (esc198/esc200) is the bug case.

Fixes for the anchor cases (the induction pointer sits on whichever address the IL forms first):
1. **ResetSlots 0xFE520**: the four bytes at +0x14..+0x17 cleared through one byte pointer (`unsigned char *b =
   &slot->m_14; b[0] = b[1] = b[2] = b[3] = 0` as four statements) moves the anchor to +0x16 as in the game: 26 ->
   MATCH (array-loop form 22, store reorders 22, indexing 22). Probably an array in the original struct.
2. **CB3EventSummaryComponent::Init 0xC4620**: `CFeItem480 *it = &m_items[i]; it->sprite = 0; it->m_0C = 0; memset(&it->pair..);
   it->m_10 = 0;` anchors on &pair (`lea eax,[ecx+0x10]; mov ebx,eax`) like the game: 24 -> 14; sprite before m_0C
   (the game's store order) 12; the first two m_48 words cleared by CFePair480::Clear (the game stores them before
   the pops, the other four after): MATCH. A per-store `m_items[i].` index anchored on item+0.
3. **Slot7 0x18C3D0 (IMM `cmp edx,0x708` vs `cmp edx,5`)**: 0x708 = 5 * 0x168: the exit test is on the byte offset
   of an *unsigned* index (`jb`); `int i` keeps `jl` on the pointer. With the claim inside the loop arm and `goto`
   to the `m_voice = found` store (the game places the arm after the return and jumps back), and a `CVehicleAudioSet
   *set = &g_vehicleAudioMgr.m_set` pointer (the found arm's `lea eax,[i*0x168+set]; [eax+0x615]=1; add eax,0x550`
   CSE base), and `CgsID id = ...` before the Init call (the game loads both id words before the vtable): 95 ->
   57 (int) -> 25 (unsigned) -> MATCH. 0x18C6F0 (two such loops) took the same form: 100 -> 58, plus its slot/id
   locals 8 (only the Init argument registers are left).

Not fixed (same addresses, the forms tried are in the annotations): 0xCD560/0xEEFD0 (the inlined FeFree: the game
hoists layer*16 and keeps +4 in the in-loop `lea`; an open-coded Free through a CFeHeapLayer pointer gives the
game's `mov edi,eax` but 13 still), 0x72600 (the SetupFull 0xC7F10 stand-in's ESI/EDI convention, known).

## esc208: fieldcheck IMM/FLOAT rows: constants are the high-yield class; rounded literals tree-wide

Report build/reports/esc208.txt (docs/research/batches/esc208.md). 31 functions with IMM/FLOAT rows read (lowest
score first plus the FLOAT rows); 11 had a real wrong value in the source (hit rate about 1 in 3, against esc204's
1/15 for FIELD rows): 0xA9590 four-char code byte-swapped (`'fles'` for `'self'`); 0x1EBD0 SResultEntry 0x34 bytes
for 0x30 (stride `add edi,0xc0` vs `0xd0`, `rep movsd` 12 vs 13 dwords); 0x57FA0 a 32.0f argument written 128.0f
(`push 0x42000000`, two sites); 0x7F1E0 Func_D4700(0x105, 0xF) written with 3 (`mov edx,0xf`); 0x1AE340 CLocalSlot
declared 0x219 bytes where the slots are 0x4AD0 apart (`imul eax,eax,0x4ad0`; include/gamemodes/onlinemodeglobals.h);
0x1A10E0 memset of 254 road nodes where the game clears 255 (`mov ecx,0x45ba` = 255*0x118/4); FLOAT rows: 0xF59B0
(13/12, 169/240, -43/60 rounded), 0x1797F0 (1/65), 0x184590 (2 sites), 0xD77A0 and 0xB6F90 (folded constants:
the game's -0.29999995 = 0xBE999998 is `1.0f - 1.3f`, -0.99999994 = 0xBF7FFFFF is `0.3f - 1.3f`; write the
subtraction, not -0.3f/-1.0f). Artefacts: a constant held in a register (0x778D0, 0x3D690: EBX=0 in the game, 1 in
ours), merged bit tests (`test cl,5` for `&1 || &4`, 0xA9A90), a loop VC unrolls (0x157680 `add eax,0x28` = 5x8),
anchors the ea filter cannot see because the base was shifted before the paired row (0x160080, 0x1B6E10 `mov
ebp,0xa0`), sign folding (`x * -0.05f + c` compiled as a subtract, 0x1A7910) and mis-pairs (0x179C90, 0x1A9C50).
Most fixes move the harness score by 0-5 (it masks pool addresses); they matter for the final link's .rdata pool.

**Rounded float literals, tree-wide** (build/agent_esc208/roundlit.py): a literal whose exact f32 occurs nowhere
in .rdata/.data while a float-pool value (0x3B1684-0x3B2354) lies within its printed precision is a rounded
literal. 43 hits in 21 files; fixed 37 of them (ai/aiplanner 1/150, audioengine pi/4, CB3CarouselComponent 231.902344,
hud/stylisedtext2d 2.77777791, gameobj 1/60, strikeout 17pi/19pi/32pi/23.3333359, corona 0.000810810830, physics/partdamage 1/4800,
C_vt_003AB368 20/3, 1/255, 8/7, render/glowsprites 1/65535 (0x37800080, not 2^-16), traffic/trafficvehicle 200pi, environment 1/480,
world/vehiclefire pi, pi/10, 2pi/5, 2pi, FLT_MAX). Print 9 significant digits for any constant that is not short in
decimal (`xbedata.py ADDR 1 --as float` and paste the value). Left: 29.97f/1.425f/2.225f/0.496f/124.0f/0.0013f (no
close pool value: probably right or an immediate), net/networkplayer.cpp:2317 (3.14159f, merge item for esc207).

**The degree-to-radian factor is the .rdata object 0x3A1248** (`g_k3A1248`, rdataconst.h). The float pool holds
only -pi/180 (0x3B1E7C); every positive deg->rad multiply in the game reads 0x3A1248 (build/agent_esc208/degscan.py:
26 source sites in 10 TUs, all of them, e.g. 0xB9317, 0xEA507, 0xC6AF8, 0x15F311, 0x3C4B1). A literal
`* 360.0f * 0.017453292f` lets VC fold 360*k into 6.2831879 (fieldcheck FLOAT 360 vs 6.28); the object keeps the
two multiplies. Use `g_k3A1248` with a non-/GL definition (`harness/<tu>.rdata.nogl.cpp`, esc203). Applied to
C_vt_003AB478, CB3GlobeComponent, widgets/recordlist (FLOAT rows gone; 0xB9180 210 -> 210, 0xEA220 143 -> 145, 0xC6720 large
either way); the other seven TUs (cameratuning:1320, CB3SatNavComponent, CB3PostEventComponent, corona:1206/1209, vehiclephysics,
render/shapeparticles, playercarrumble) are left for a batch agent. cameratuning:985 (`0.5f * 0.017453292f`) is folded in the
game too: leave it.

**Tool: `python tools/floatlits.py [--degrad]`** (promoted from the esc208 scratch roundlit.py/degscan.py). It scans
`src/` and `include/` (code only, comments stripped; `// floatlits-ok` skips a line) for float literals whose exact
f32 bits (either sign) occur nowhere in .rdata/.data while a float-pool value lies within `--ulps` (default 4) or
within the literal's printed precision (4+ digits). `ROUNDED` rows name the pool value, its address and, when it
recognises one, the rational or k*pi/q that produces it exactly, plus the 9-digit literal to paste. `FOLDED` rows
(1-2 ULPs off a literal of 3 digits or fewer) search for a short-decimal difference/sum whose f32 arithmetic gives
the pool value (`1.0f - 1.3f`). Output: build/reports/floatlits.tsv. A positive pi hit shows up as "-pi" (the pool
only holds -pi at 0x3B1874; positive pi is the object 0x39BF24, g_k39BF24). `--degrad` also lists every positive
deg->rad site with its enclosing `// FUNCTION:` and the `[0x3a1248]` operand the original function really reads
(or "no operand": folded in the game, leave the literal), and which TUs already use `g_k3A1248`.
State after esc208 (2026-10-18): 6 ROUNDED rows (widgets/crashtallysprites:988 `0.496f` is 1 ulp off 0x3B22A0 = 0.496000022;
net/networkplayer.cpp:2325 3.14159f x3 vs 0x3B1874 -pi; include/core/hconst/h2.h:6-7 `98.4985f`, `123.7237f` vs
0x3B2108/0x3B210C) and no FOLDED rows. `--degrad`: 18 literal sites in 7 TUs still unconverted (cameratuning:1320,
CB3SatNavComponent x4, CB3PostEventComponent x6, corona x2, vehiclephysics:257, render/shapeparticles:63, playercarrumble x2); cameratuning:985
is the folded one; already on g_k3A1248: C_vt_003AB478, CB3GlobeComponent, widgets/recordlist, race/crashcamera.

## esc203: race/crashcamera (flow camera): stand-ins first, then .rdata const objects

Report build/reports/esc203.txt (docs/research/batches/esc203.md); variant files build/agent_esc203/*.txt. TU
22/41 -> 23/41 (progress.py --no-map --force race/crashcamera before/after; no other status change): 0x164FB0. Scores
(harness --score all): 0x164200 213 -> 14, 0x166DA0 110 -> 37, 0x166790 375 -> 327, 0x1664E0 84 -> 74, 0x164830
44 -> 40, 0x164FB0 95 -> MATCH.

1. **Two stand-ins with the wrong convention (standinaudit --conv DIFF).** RacerAhead 0x1942F0 (game b=EDI,
   a=ESI) built as `regs[-] stack[-]`: the old body called a noinline IntTouch before reading its params, so they
   arrived nowhere useful. The game's leaf body (split compare, splitFrac compare, slot byte at +0xC8 -> +0x19BC,
   two globals; harness/race/crashcamera.standins.cpp) gives the callers the game's EDI/ESI set-up: 0x164200 213 ->
   104, 0x164FB0 95 -> 53. BuildFrustumPlanes 0x1AF280 (game cam=ECX, window=EDX, out/off/near/far on the stack)
   took out in EAX: `CONV_STACK(out)` and reading window first: 0x166DA0 110 -> 45, 0x166790 375 -> 327, 0x1664E0
   84 -> 76. It still builds window=EAX, cam=ECX; leaving out unpinned gives out=ESI (107, worse). The game's EAX
   is unused at entry, as if `out` held the first R3 slot and was then demoted to the stack.
2. **A stand-in's XMM clobber set.** The game's LapDistance 0x194380 calls RaceLength and uses XMM0-3, so
   FlowEntryScore keeps its score in XMM4 and the first GetLapProgress result in XMM5. The driver's LapDistance
   stand-in touched only XMM0; `XmmBusy4()` there: 68 -> 55.
3. **.rdata const objects, opaque.** The game reads 2.2369363 (m/s to mph) from 0x38994C, an object in a table of
   unit factors (0.447, 3.28, 0.000621, 0.01745 follow), loaded once into XMM0 at entry and used twice. Literals
   and a /GL-defined `extern const` (folded like a literal, esc150) are used as two memory operands. The
   definitions in harness/race/crashcamera.rdata.nogl.cpp (compiled without /GL) plus g_k38994C/3A2928/3A2808/3A340C
   in the source: 55 -> 19. build/agent_esc203/rdrefs.py lists, for every function of a src file, the `[0x3xxxxx]`
   .rdata operands outside the float pool 0x3B1684-0x3B2354: 15 of this TU's functions read such objects. Used
   TU-wide they are neutral (0x163E70, 0x164AD0, 0x164DB0, 0x1655A0, 0x166790, 0x166C90, 0x1662A0, and the MATCH
   0x1666A0, whose datacheck LIT finding is now gone), help 0x164830 (44 -> 40), and cost 0x166DA0 (37 -> 42):
   there the game folds its single use into `mulss xmm0,[0x3A55F8]`, while our opaque load is scheduled on its
   own (`movss xmm1,[g]; mulss xmm1,xmm0`). `score += g_k3A2928` in 0x164200 shows the same thing (ours `movss
   xmm0,[g]; addss xmm0,xmm4`, the game's `addss xmm4,[g]`). So the nogl model is right for loads used more than
   once and wrong for a single use folded into arithmetic. The literal is kept where the object costs (an
   annotation says so).
4. **Source forms.** 0x164200: no `car` local, since the game reloads `e->m_car` for every test (esc200 item 1;
   104 -> 68); `pa` before `pb` (19 -> 17); one exit: `if (car == cur) score += 100; else switch {..}; return
   score;`, with the replay arm `score = 100` (the game computes every result in XMM4 and copies it to XMM0 on a
   tail-duplicated epilogue: 17 -> 14). 0x164FB0: the game loads the car (`mov ebx,[ebp+0x28]`) above the
   `m_keep` test's `jne`, so the source reads `car = e->m_car` before `if (e->m_keep) continue;` (53 -> 8); the
   `+0x54 = -1` store after `m_keep = true` (8 -> MATCH). 0x166DA0/FlowSnapWeight: the game stores offset.x in
   each arm and multiplies y by 0.75 at the join (`offset.x = Tan(rad); y = offset.x / k;`): 45 -> 37.

Not moved: 0x165750/0x165840 (8, the m_28 load the game schedules first after the Func_166C90 call; four forms in
the annotation), 0x164830 (for loops unroll 4x: 572; the reload of the kind for the ==4 test not reproduced),
0x1643B0 (30, IV anchor e[0] vs e[1]), 0x163E70 (15).

## esc207: net/networkplayer (net player): constant-register votes by value, a COMDAT clobber, ushort params

Report build/reports/esc207.txt (docs/research/batches/esc207.md); variant files build/agent_esc207/*.txt. TU
37/58 -> 38/58 (progress.py --no-map --force C_vt_003AC6E8 before/after, harness --score all per function: no other
score changed): 0x100BB0 MATCH. Scores: 0x100440 207 -> 6, 0x102810 109 -> 26, 0x102730 76 -> 54, 0x100BB0 37 -> 0,
0x100F00 76 -> 71.

1. **A cast constant joins the register of its converted value.** Func_100440 (player reset) stores -1 to ints,
   to a char, and to the ushort at +0x6EA, and 0xFFFF to two other ushorts. The game keeps -1 in EBX (char -1 from
   BL, `mov word [+0x6ea],bx`), 0 in EBP, 0xFFFF in EDI; ours had 0 in EBX and -1 in EBP, which turns every zero
   byte into a BL store and every char -1 into an immediate (207). `NET_FIELD(unsigned short, 0x6EA) =
   (unsigned short)-1` is the constant 0xFFFF and went to EDI with the other 0xFFFF stores; `NET_FIELD(short,
   0x6EA) = -1` is -1 and gives -1 the use that wins it EBX: 207 -> 74. VC picks the callee-saved homes of CSE'd
   constants by use count, so the declared type of one store can flip which constant gets the byte register.
2. **A one-caller out-of-line member that its caller treats as clobbering everything = `inline` (COMDAT).** The
   same function's loop of 24 SMatPair::Init 0xFFD50 calls keeps the count in a stack slot (`mov [esp+0xc],0x18 ..
   mov eax,[esp+0xc]; dec eax; mov [esp+0xc],eax`) and reloads `this` from EBX each time, although Init (this=EAX)
   writes only XMM0 and memory; ours kept both in EAX/ECX across the call. `inline void SMatPair::Init()` on the
   src definition (still emitted, not inlined, MATCH kept, symbol unchanged) gives the game's loop: 74 -> 25. R6b
   and R8 already say a COMDAT callee clobbers all scratch registers; the sign here is a spilled loop counter with
   free scratch registers in the original.
3. **Statement order then fixes the rest**: the game's head order (hello byte, 0x5D8, 0x5DC) 25 -> 13, and the
   first SSeqBlock's store order a,c,e,f,b,g,d (the other six blocks keep e,f,d,a,b,g,c, because the first block's a
   and c take AL from the memset's zero EAX) 13 -> 6.
4. **A callee's 16-bit param shows as a 16-bit load at the call site.** 0x100BB0 passes `*(unsigned short
   *)(b+0x95E)` to SSampleRing::Add 0x100B00 as `mov dx,[esi+0x95e]` (no movzx): the parameter is `unsigned
   short`. Changing it made Add itself zero-extend before `now - last` (`movzx edx,dx`, 19); a `unsigned short diff`
   local restores Add's MATCH. 37 -> 34.
5. **A 16-bit register copy (`mov cx,ax`) before a compare chain = an inlined function's ushort parameter.**
   0x100BB0's two wrapped-stamp checks were open-coded; the game copies the old stamp to CX and loads the new one into
   AX. One `static inline bool StampNewer(unsigned short s, unsigned short o)` written as three early-return ifs
   (`if (s < 0x5555 && o > 0xaaaa) return true; if (o < 0x5555 && s > 0xaaaa) return false; if (s <= o) return
   false; return true;`) used for both checks, with the -1 test and the call in one `if (old == -1 ||
   StampNewer(..)) {..}`: MATCH. A single-expression helper folds the first test away (43), `return s > o` gives
   `seta` (37), keeping the old `goto done` structure with the helper 34.
6. **Stand-in register pinning via a fastcall sink** (standinaudit --conv DIFF): RegisterNetworkSlam 0x197680 and
   RegisterNetworkTradingPaint 0x1976D0 take flag=AL, racer=EDX, two stack args, ret 8; the stand-ins built racer=ECX.
   `g_fsinkS(0, racer)` through an address-taken `void (__fastcall *volatile)(int, const void *)` (recipe 3) gives
   EDX: 0x102810 109 -> 26.
7. AllPeersReady 0x102730: the two "find (id, 3) in the 8-entry table" loops as one inline PeerAcked helper give
   the game's block layout (no re-test of the index after the first loop, tail-duplicated `xor al,al` returns):
   76 -> 54. The registers are still different (game count=EAX across both loops, id=ESI).

Not solved: 0x101790 (7, scratch tie-break, four forms), 0xFFF00 (8), 0xFFDD0 (9, `add esp,0x14` placement),
0x101C90 (18, the `movzx eax,ax` before Func_100BB0: the game passes NetClockSinceBase's raw AX to an `int id`
whose callee matches as int; `unsigned short id` flips 100BB0's this/id to EAX/ECX, 46), 0x100F00 (71, the game's
p - m_e is a byte-offset IV divided by imul 0x38E38E39).

## esc205: render2d/batch2d (2D library): CSE copies are re-read expressions, two-temporary divides, a d3d stand-in local

Whole-TU session on src/cg1/render2d/batch2d.cpp: 17 -> 21 of 35 (+0x1C63A0 Step2DPool, +0x1C67D0
CSpriteView::Render, +0x1C61A0 DrawFeTwoToneRectB, +0x1C72F0 HudBeginBatch); no match lost (progress.py per function).

1. **A register-to-register copy of a pointer (`mov eax,ecx`) that the source has no variable for is a re-read
   expression the compiler CSE'd.** Step2DPool 0x1C63A0 loads `rec->m_0C` into ECX, compares it with acc (EAX), then
   copies it to EAX for the end sum (0x1C63B9) and later reloads `[esi+0xC]` + `add eax,0x20` for the hi corner.
   With one `clip` local our clip took EAX and pushed the acc parameter to ECX, which also cost the caller Render
   0x1C67D0 (its only diff). Writing `rec->m_0C` at every use (`if (rec->m_0C != acc) { if (rec->m_0C) { end =
   ((SClipNode *)rec->m_0C)->pos + ...`) gives the copy, acc=EAX and both MATCHes (70 -> 1 -> MATCH; the last point
   was `rec->m_0C != acc` for `cmp ecx,eax`). A `clip` local copied from it, an `acc = clip` reuse, a `cur` int
   local or an end helper taking the pointer all stayed at 14. Same family as R3b (named copy locals) and esc200
   item 1 (member reloads), seen from the other side: the copy instruction itself is the evidence.
2. **A component-wise CVec2 helper whose game code stores both results to float slots before building the
   CVec2 is `float x = ..; float y = ..; return CVec2(x, y);`, assigned to a pre-declared local.** Step2DPool's
   ClipMin/ClipMax over MinF/MaxF (asm): `return CVec2(MinF(..), MinF(..))` evaluates y first (constructor arguments
   go right to left, 73), member stores `r.x = ..; r.y = ..` interleave (49), the scalar-locals form with
   `CVec2 lo = ClipMin(..)` initialisation keeps no temporary (62), and `CVec2 lo, hi; lo = ClipMin(..);` gives the
   game's `x; y; temp; copy` (14).
3. **`x / x` with the divisor in a copied register (`movaps xmm2,xmm0; divss xmm0,xmm2`) is two separately built
   temporaries**: `out->invSize = CVec2((float)vp->width, (float)vp->height) / CVec2((float)vp->width,
   (float)vp->height);` (the second pair of cvtsi2ss is CSE'd into the copy). One `dim / dim` local, scalar `w / w`,
   `CVec2(w / w, h / h)`, a copied `ref` local: all the copy the other way round or none. CFeCamera::Setup 0x1C57C0
   21 -> 4, SetupScaled 0x1C58A0 26 -> 21.
4. **Commutative operand load order follows the parameter declaration order (esc156's 0x1C7710 finding,
   confirmed).** Setup 0x1C57C0 loads pivot before size in `*size * *pivot` whatever the source order; with the
   declaration `(out, anchor, colour, pivot, size)` (tested through a renamed copy, this harness) it MATCHes and
   pivot keeps EDI. The game's call sites set ECX (size) before EDI (pivot), R9 order for (pivot, size).
   SetupScaled 0x1C58A0 with `(out, anchor, colour, pivot, size, scale)`: 21 -> 16 and scale=EDI/pivot=EBX as in
   the game. Not applied: both need include/frontend/fecommon.h, the callers in C_vt_003ABEFC, C_vt_003AC06C,
   CB3BackgroundComponent and CB3SatNavComponent, and the stand-ins in harness/frontend/screens/movieupdate.drv.cpp,
   harness/frontend/widgets/background.drv.cpp and CB3SatNavComponent.daed0.cpp changed together (merge item).
   Locals do not follow the rule: Draw2DPool 0x1C6500's node/parent operand order did not move under any source
   order (20-27).
5. **A forceinline d3d8 stand-in reads the device global into a local first**, as the library's API bodies do
   (`D3DDeviceState *dev = DEV; *pViewport = dev->viewport`): HudBeginBatch 0x1C72F0 11 -> MATCH (the device
   pointer went to ECX with the global read inline; a field-wise copy gave 50, memcpy 11).
   harness/cg1/render2d/batch2d.d3d.cpp.
6. **A semantic bug in a corner order.** DrawFeTwoToneRectB 0x1C61A0 had q[1]/q[2] swapped against DrawFeTwoToneRect
   0x1C6020; with sv34_03's colour copies (`cols[2] = cols[0]; cols[3] = cols[1];`) and 0x1C6020's corners it
   MATCHes (98 -> 19 -> MATCH).
7. **An annotation `// FUNCTION: 0x<va> NONMATCHING` without parentheses** makes the tools read NONMATCHING as the
   map-symbol hint: 0x1C6660 InitSpriteView was "symbol not found" for its whole life (now scored: 94).

Draw2DTriangles 0x1C81C0: the inner loop written as `for (C2DVertex *v = .., *end = v + n; v < end; v++, pts++,
uvs++)` gives every register the game's (21 -> 12) but adds the entry test; every do-while form keeps the rotated
homes. Not moved: 0x1C7710/0x1C7C90 (6, the join copy's last load scheduled one slot early), 0x1C8510 (108, y0/y1
and a literal 0 in memory: `cmovl ebx,[esp+0x18]`), 0x1C6660 (94, totalSize - poolBytes spilled into the dead
`view` argument slot and never read).

## esc206: SetHelp 0xCA090 returns bool (esc204's merge item)

The game ends SetHelp with `mov al,1` (like its sibling Func_CA200), so it is `bool SetHelp(..., bool b)` with
`return true;` (include/frontend/helpbar.h, src/frontend/widgets/helpbar.cpp). Every harness
stand-in (shared SS_CA090 in screen_standins.h, 13 per-driver copies) became `bool ... { ...; return true; }`
with the register/clobber body unchanged. Result: SetHelp itself 24 -> 20 (still NONMATCHING), no MATCH lost in
any TU (the callers ignore the result). Rule: a function whose original sets AL at the end and whose siblings
return bool is declared bool, with the stand-ins returning true. Report build/reports/esc206.txt.

## esc209: CFeCamera::Setup / SetupScaled re-declared tree-wide (esc205 merge items); sink stand-ins had the wrong convention

esc205 found in render2d/batch2d's harness that the commutative pos multiply's load order follows the parameter
declaration order. Applied tree-wide (fecommon.h, the definitions, every caller with arguments swapped to keep the
same values, every stand-in): Setup 0x1C57C0 `(out, anchor, colour, pivot, size)` 4 -> MATCH, SetupScaled 0x1C58A0
`(out, anchor, colour, pivot, size, scale)` 21 -> 16. progress.py over every TU fecommon.h reaches: no MATCH lost.

Second finding: tools/argorder.py reported every caller site as CONV, and standinaudit --conv showed why: the
sink stand-ins of both in the caller harnesses (background.drv, movieupdate.drv, CB3SatNavComponent.daed0) built
as regs[eax ecx] + 3 or 5 stack args, not this=ESI/size=ECX/pivot=EDI(/scale=EDI, pivot=EBX); C_vt_003AC06C had
no stand-in at all (unresolved under /FORCE:UNRESOLVED, so all-stack). A sink body that only sums the pointers
gives LTCG no reason to keep `this` in ESI. Fix (R6h "leaf original: copy the matched body"): the real body in the
stand-in, plus a `DrawFeCameraSprite` sink where the driver lacks it. Callers: CB3BackgroundComponent::Slot0 0xBA6A0
254 -> 140, C_vt_003ABEFC::Slot0 0x787C0 167 -> 151, C_vt_003AC06C::Slot0 0x871D0 311 -> 305,
CB3SatNavComponent::Func_DAED0 0xDAED0 493 -> 454; Open 0xB9620 880 -> 881 and Func_DB4E0 0xDB4E0 1438 -> 1448 (its
call sites now set up ESI/EDI/ECX like the game; the rest is scheduling). Rule: when argorder says CONV for a
callee, fix the stand-in before reading the set-up order. Report build/reports/esc209.txt.

## esc212: floatlits findings applied (deg->rad object, rounded literals)

`g_k3A1248` replaces the positive `0.017453292f` multiply in the seven remaining TUs (cameratuning:1320,
CB3SatNavComponent x5 incl. the `(0.0f - m_10) * k` at :171 for 0xD77A0, CB3PostEventComponent x6, corona:1206/1209,
vehiclephysics:257, render/shapeparticles:63, playercarrumble:3120/3163), each with a `harness/<tu>.rdata.nogl.cpp`
definition. Zero status changes and zero weighted-score changes in all nine touched TUs (build/scoreall.py --only,
before/after): the harness masks pool addresses, so the gain is the final link's .rdata (no folded 360*pi/180, the
object is read from memory like the game). cameratuning:985 stays a literal (the game folds it). Rounded rows:
widgets/crashtallysprites `0.496000022f`, h2.h `98.4985046f`/`123.723732f`. net/networkplayer AngleByte (0x102CA0) reads +pi from
the object 0x39BF24 twice (min operand and the add) and -pi from the pool 0x3B1874 (max operand): `MinF(g_k39BF24,
MaxF(-3.14159274f, ang)) + g_k39BF24`; the old `3.14159f` x3 was a rounded literal. floatlits now reports 0 suspect
literals and `--degrad` only the folded cameratuning:985 (the AB4D0:171 row was converted too). Trap:
harness/vehicle/unregister_standin.inc includes src/physics/vehiclephysics.cpp, so vehicle/aicarphysics (and
playercarrumble) link that TU's code: vehicle/aicarphysics went 0/0 (LNK2001 g_k3A1248) until it got its own
`aicarphysics.rdata.nogl.cpp`; after adding a g_k* use to a src file, grep harness for includers of it. Report
build/reports/esc212.txt.

## esc211: audio/trafficaudio (vehicle/ambient sound): missing pads, real callee bodies, and an EBX param lost to two CVec4 callers

Whole-TU session, 34 -> 35/53 (report build/reports/esc211.txt, docs/research/batches/esc211.md).

- **A struct without its pad.** CVehicleSoundSlot::Set 0x14A0D0 and CVehicleSoundBank::Set 0x149730 declared
  `CSound3D *voiceA[4]; // +0x68` directly followed by `voiceB // +0x98`: the field sat at +0x78 and the later
  `voiceBOn` at +0xA8. The harness masks displacements in `!i` rows, so the scores barely moved (57 -> 58), but
  the loop's walker base (`lea edi,[ebp+0x98]`) cannot come out right with the wrong offset. Check every
  `// +0xNN` comment against the running offset when a local `struct Raw` has no pad between two fields.
- **The index form again (esc201).** 0x14A0D0's `float *gain = out[0]; ... gain += 20` walker took EDI from
  the voiceB walker; `Update3D(out[i], ...)` with no gain pointer MATCHes (the game keeps i*0x50 on the stack and
  `&voiceB[i]` in EDI). 0x149730 the same form: 79 -> 62.
- **Real callee bodies (R6h).** The opaque Update3D 0x159330 stand-in received `voice` in EDI (game EBX);
  including the matched src/audio/enginevoicemove.cpp (and enginecurves.cpp for EvaluateCurves 0x158E30) in
  harness/audio/trafficaudio.engparams.cpp: 0x149730 117 -> 84. The matched real bodies of GetEngineParamsOf 0x1594E0
  and LimitParamChange 0x1595A0 (standinaudit --leaf LEAF-OPAQUE-WRITES) cost 0x14A0D0 7 points and stayed
  stand-ins; CVoiceSlotPool::Alloc 0x1CD880 and FindSound 0x1C9E50 real bodies: neutral.
- **UpdateEngineDsp stand-in (standinaudit --conv DIFF).** `player + settings->m_mix` as the first statement
  sent settings to the stack (R2); `player + (int)settings` put settings in EAX; `player << (int)settings` pins
  ECX: 0x149730 123 -> 117.
- **fieldcheck FIELD row:** AssignAmbientSlot 0x147800 case 7 stores the squeak gap to +0x129 (src had m_128).
- **Open, the big one: FindSound 0x1C9E50 `id` re-homed to the stack** (`push ebx; mov ebx,[esp+8]`, ret 8;
  game id=EBX direct). Not the stand-in (the matched real body does the same). Bisected with knobs: removing the
  three FindSound calls of AmbientSlotUpdate 0x146530 AND the AmbientSlotStartHorn call of UpdateSlot 0x146FA0
  gives EBX back (either alone: no). Both callers are realign16 bodies with CVec4 locals compiled under
  `#pragma inline_depth(0)` (every CVec4 helper an out-of-line COMDAT taking aligned objects by address).
  Routing those two calls through `static __forceinline` wrappers (esc44) gave 0x147800 127 -> 57, 0x149B30
  161 -> 60, 0x148080 88 -> 59, 0x146360 111 -> 76, BUT under inline_depth(0) the wrappers stay out of line
  (extra functions, not game code), and dropping the pragma costs 0x146530 368 -> 504 / 0x146FA0 145 -> 384. Not
  kept. The game's own 0x146530/0x146FA0 are realign16 with vector locals and still leave FindSound EBX, so the
  fix is in those two bodies (which CVec4 temporaries are passed by address to out-of-line helpers), and it is
  worth ~260 score points over four functions. 0x146FA0's note already says Dot is inlined in the game and
  Length/IsNearZero are not: the inline_depth(0) region is broader than the game's out-of-line set.
- Tried for 0x149730 with no change (62-63): typed `groups[i]` kind read, `gain*(b*d)`, `d*b*gain` (emits
  b,d,gain: VC reorders the commutative SSE multiplies of stack args), split `vol *= d`, float locals for b/d.

## esc210: ai/aiplanner (AI road/lane code): re-read the table pointer at every use; a stack-arg order with register params last

Whole-TU session, 53 -> 56 MATCH (harness), no MATCH lost.

1. **Pointer locals for global tables are the dominant near-miss cause in this TU.** The game re-reads
   `m_track->m_04` / `m_track->m_points` / `g_pickupState[4]` at every use; a `dist`/`pp`/`pts`/`T`/`P` local
   (written once, read several times) hoists a common load above a branch or changes which scratch register a
   loaded value takes. Signs in the diff: a then-arm with a dead `lea ecx,[edx+esi*8]` and an else-arm with its
   own load of the same element (ours: one load hoisted above `jbe`); a 16-bit field the game loads into AX
   (`mov ax,[eax]` reusing the address register) where ours uses DX because EAX already holds the table base;
   a stack temp stored in each if/else arm where ours stores once before the branch.
   - DistanceTo 0x175860 14 -> MATCH, LateralOffset 0x174AF0 47 -> MATCH (the span-length helper:
     `len = node > 0 ? d[node] - d[node-1] : d[node]` written with `((const CRoadDist *)m_track->m_04)[...]` in
     each term; a pointer-phi form scored 10, ternary on a pointer 20).
   - UpdateBrakeDistance 0x176150 28 -> MATCH: `f` = the speed field re-read in each arm
     (`if (flag) f = m298 * 1.02f; else f = m298;`), not `f = m298; if (flag) f *= 1.02f;`.
   - Distance 0x175930 15 -> 7, AILaneLerp 0x178AD0 (part of 59 -> 11), Point 0x174740 150 -> 138, AILaneLength
     0x1742F0 189 -> 178, CalculateNearEdgePosition 0x1778C0 351 -> 313. Not everywhere: re-reading the link
     pointer `l` too (`v->m_links->m_links[node]` per use) is worse (31 vs 7), as is re-reading the pair pointer
     `p` in Point (170). Re-read the *global/table base*, keep the element pointer.
2. **A stdcall with register params mixed between stack params: put the register params after the stack ones
   they follow.** AILaneLerp 0x178AD0 (game: node=EDI, out=ESI, stack unk/view/t, ret 0xC) was declared
   `(node, out, unk, v, t)`; ours took `v` into EDI and pushed `node` (two callee-saved register params: the R11
   limit, see 3). `(unk, v, t, node, out)` gave the right registers (34 -> 11) but made the caller set up `node`
   before `t`, so AISplineEval 0x1792F0 walked the wrong array as its induction base (55 -> 106);
   `(unk, v, node, out, t)` keeps both: 11 and 0x1792F0 146 -> 9. So among equal candidates the later-declared
   params win the registers, and the argument evaluation order (R9, right to left) still has to match the
   caller: check both functions together. AISplineEval also needed `CONV_STACK(seg)`: the game reloads it from
   `[ebp+0x10]` for every call, and once AILaneLerp's CONV_STACKs were gone LTCG had moved seg into a register
   (ret 0x1C), which in turn re-homed CalculateSplineVectors 0x178E10's EBX `this` (126 -> 197); the esc58
   wrapper on UpdateTarget's call to it plus CONV_STACK(seg) brought 0x178E10 to 119.
3. **The R11 two-register limit seen through a knob.** CAILaneView::After 0x178B80 (game node=EAX, view=ECX,
   at=EDX) has only two register params in ours; with AILaneLerp's two calls removed (`#ifdef KX5`) it gets three
   (at=EAX, node=ECX, this=EDX). Removing AILaneLerp's own CVec4 code (KX1) changed nothing, and a forceinline
   wrapper on AISplineEval's call to AILaneLerp (KX6) made 0x178AD0/0x1792F0/0x178E10 worse, so the limiting
   aligned body is further up (AISplineEval/CalculateSplineVectors) and not fixable by a wrapper there. Even with
   three registers ours assigns them by first use (the KeyNodeFlags fastcall wants node=ECX, seg=EDX) where the
   game has plain declaration order: open item. LaneState 0x178520 (this=ECX/pl=EDX/node stack in the game,
   ours node=ECX/this stack) is the same pattern one level down.

## esc213: frontend/online C_vt_003ABF34 (lobby screen): block-scoped scratch structs, stores after a clamp

Whole-TU session, 29 -> 30 MATCH (harness, progress.py --force), no function lost.

1. **Disjoint block locals, not a union** (UpdateNormalPageMode 0xA07F0, 49 -> 5 -> MATCH). The game's frame
   is 0x40 with the head's GetGameInfo buffer and case 5's GetGameParams buffer both at `lea [esp+0xc]` (the
   frame bottom, after three pushes) and 4 unused bytes above. A `union { SLobbyGameInfo info;
   SLobbyGameParams params; } scratch` gave the same frame size but the union one slot higher (spare bytes
   below it); making `raw[0x40]` the union's size gave frame 0x48, so ours also had a 4-byte dead slot of its
   own. `{ SLobbyGameInfo info; lobby->GetGameInfo(&info); }` at the top plus a `{ SLobbyGameParams params;
   ... }` block in case 5 matches. Tried in UpdateHints 0xA30D0 (block-scoped info): no change; its spare
   bytes come from somewhere else.
2. **Kick prompt = one inline FeSetPrompt per IsGameOwner arm** (0xA07F0 49 -> 5), the form the
   UpdateSelectPlayerPageMode note already recorded. The open-coded SetPromptTexts blocks (strings local,
   button1/button2) and `FeSetPrompt(0, strings[0x39E], 0xF, false)` score the same here.
3. **A store written after a clamp** (UpdateSelectPlayerPageMode 0xA0BF0 7 -> 2). Game:
   `mov word [edi+0x1282],ax` before `jl`, then `lea edx,[eax-1]` in the clamp arm; ours (store first in the
   source) `dec eax`. Writing `At<ushort>(0x1282) = count` after the if/else keeps count live across the
   clamp, so the arm uses `lea` into a free register, and c2 hoists the identical store above the branch
   again (it also comes out when the store is duplicated into both arms). Left: the else arm's 16-bit sum
   is `add ecx,edx` (sel's register) in the game, ours `add edx,ecx`; 12 operand/declaration forms tried.
4. **One `case 10: case 12:` arm** (UpdateBuddyDetailsPageMode 0xA0EA0 42 -> 22): the game keeps the first
   copy of the shared FeSetPrompt(7) tail in case 10 and case 12 jumps back to it. Swapping the cases in the
   source changed nothing (42), a goto into case 10 is 51, and an `if (m_ids[pos] == 10)` inside one
   two-label arm gives the game's layout plus one extra `cmp ecx,0xa; jne` (22, kept as best).
5. **Stand-ins** (standinaudit --conv DIFF rows): AllPeersReady 0x102730 was unpinned (LTCG: p=EAX,
   caller-pop; game __stdcall ret 4): PIN_FUNC + LEAF_CLOBBER (a leaf in the game). SendPlayerList 0x102610
   (`__fastcall (int unused, CNetPlayer *p)`, game p=EDX, nothing in ECX): pinning keeps the caller's
   `xor ecx,ecx` for the dummy; unpinned with p routed into the pinned OnlFast sink LTCG drops the dummy and
   p arrives in EDX. SetItemDisabled 0xF1F90: the matched body with raw offsets (the sink built index on the
   stack, ret 4). Func_D4700 0xD4700: c through a pinned `__fastcall` sink (EDX; was EAX). UpdateNATData
   0xA05B0 330 -> 302, UpdateHints 0xA30D0 203 -> 191.
6. Open: Slot0 0x9EE60 (6: cmp/load schedule; `g + x` form, timer pointer and int state local tried), Func_9FA60
   0x9FA60 (10: the posted test after the loop; do-while in `if (count > 0)` 62, posted test inside the
   guard 78, `i > 0` 63, `count >= 1` 39), ShowRows 0x9FC20 (18, slots), Func_A01F0 0xA01F0 (43: the id-8
   `sete cl` from the test's flags, unfolded in the game), UpdateNATData (the `!= 3` constant hoisted into
   EDX in ours and the host-check block order).

## esc215: audio/trackaudio (track audio): source-level call duplicates, the esc147 seed pointer, a dead annotation

Whole-TU session, 31 -> 34 MATCH (0x14D2C0, 0x14C880, 0x150D40); 0x14E510 145 -> 122, 0x14E960 15 -> 9,
0x150E80 322 -> 317.

1. **Two calls where the source has one** (and the reverse). The game's CTrackAudio::Update 0x14C880 calls
   Func_150E80(active) twice: once inside `if (!active && m_8E0)` (then returns) and once at the end. A
   source with that second call pushes `0` there (the branch proves `active == 0`, and the front end
   constant-propagates); the game pushes `active` reloaded from its slot (`mov edx,[esp+0xc]; push edx`).
   The game's copy is the compiler's tail duplication of ONE call after the if/else (`if (!active) { if
   (m_8E0) m_8E0 = 0; } else if (m_8DD) active = false; Func_150E80(active);`): 10 -> 0. Tell-tale: a
   duplicated call whose argument is reloaded from memory where the branch already fixes its value.
   The reverse in 0x14D2C0: the game has `push 1; cmp edx,5; jae L; mov edx,[esi+0x880]; push edx; mov
   eax,&A; jmp C; L: mov eax,[esi+0x880]; push eax; mov eax,&B; C: call` (the bank pushed in each arm,
   one shared call) = two calls in an if/else that the compiler cross-jumped, not one call with a `?:` id
   argument (which selects the id first and pushes the bank once): 62 -> 2.
2. **The esc147 `int *seed` step applies to every in-line generator step** that reloads m_randA after
   storing m_randB, not only Jitter: 0x14D2C0's two steps 122 -> 62; in 0x14E510 it was part of the change
   that moved pos from EDX to EAX (with pos read first and the record read as `c->recs[idx].field`, no rec
   pointer local: 145 -> 122, and the caller 0x14E960 15 -> 9). 0x14D580 keeps the member form (MATCH).
3. **CMatrix from a call**: `CMatrix t; t = q.ToMatrix(); m.row[0..2] = t.row[0..2]; m.row[3] = pos;`
   loads all three rows before storing; the game's load/store pairs come from `CMatrix m; m = q.ToMatrix();
   m.row[3] = pos;` (0x14C880 31 -> 10). A `const CMatrix &t = q.ToMatrix()` is worse (46).
4. **64-bit id compare with both halves in registers** (`mov ecx,[eax+8]; cmp ecx,lo; mov eax,[eax+0xc];
   jne; cmp eax,hi`, ours `cmp dword [eax+8],imm`): a local defaulting to 0, `CgsID id = 0; if (event) id =
   event->id; if (id == K) return;` (0x150D40 MATCH). `(id ^ K) == 0` 23, 32-bit halves 21.
5. **Annotation format**: `// FUNCTION: 0x00150d40 NONMATCHING` (no parenthesis) makes progress.py/tryfn
   take `NONMATCHING` as the map-symbol substring, so the function is reported "symbol not found" and never
   scored. Write `// FUNCTION: 0x<va> (NONMATCHING ...)`. Same form found in src/camera/pathcamera.cpp
   (0x159750) and src/traffic/trafficwreck.cpp (0x121B50, 0x121560).
6. Stand-in: CChannelLevels::SetLevel 0x1CB9E0 (this=ECX, channel=EAX, ret 4) was PIN_METHOD'd, which kept
   the all-stack thiscall (ret 8; R6f). Unpinned with `__declspec(noinline)` on the definition it keeps the
   game's custom convention out of line (0x150E80 322 -> 317).
7. Open: 0x14E780/0x14E960 flag/type in EDX/ECX vs the game's ECX/EDX (9 each); 0x151B70 (8) / 0x151D30
   (20) stop tail `mov eax,[slot]; test; je; mov edi,eax`; 0x14D0F0 (40) m_speed copied via EDX not XMM0;
   0x14B3D0 (35) and 0x14CEC0 (44) store schedules; 0x150E80 (317) EBX=1 vs EBX=0 zero register;
   0x14A710 (196), 0x150670 (227), 0x14DDF0 (455), 0x14B600 (2146), 0x14F690 (139) not attempted.
   In 0x14E510 the source order of `g_breakerRandScale * At<float>(0x7B0)` does not change the emitted fmul
   order (VC7.1 without /Op reassociates).

## esc214: audio/trafficaudio: FindSound's EBX id is three R11 edges, and inline_depth(2) helpers replace inline_depth(0)

Follow-up to esc211 (report build/reports/esc214.txt, docs/research/batches/esc214.md). TU 35/53 -> 35/53 (no
MATCH lost, no new one); harness --score all before/after (build/agent_esc214/score0.txt, final.txt): 0x146530
368 -> 163, 0x146FA0 145 -> 121, 0x147800 127 -> 57, 0x148080 88 -> 59, 0x146360 111 -> 76, 0x149B30 161 -> 54
(-560 points over six functions, all others unchanged).

- **Three edges, each needed.** FindSound 0x1C9E50 (this=EAX, id=EBX, flag pushed, ret 4 in the game) took id on
  the stack. Knob bisection with the bodies restructured: (KX1) 0x146530's own CVec4s moved into a helper, (KX2)
  0x146FA0's own CVec4s moved into helpers, (KX4) the call UpdateVoice 0x147DF0 -> AmbientSlotUpdate 0x146530
  through an esc44 wrapper. Any two of the three leave FindSound on the stack; all three give EBX. UpdateVoice
  is a MATCH whose `CVec4 a, b` are passed by address to 0x146530: an aligned *grand*-caller of FindSound, so
  R11 is transitive in our build through a plain intermediate exactly as esc19 wrote, and a caller that
  passes vector addresses can still be fixed by a wrapper (the wrapper makes the call, holds no object).
  esc211 had seen only the first two because removing 0x146530's FindSound calls also cut the UpdateVoice path.
- **inline_depth(2) + depth-3 wrappers instead of inline_depth(0).** The game's 0x146530 expands CVec4
  operator*(float) (`movss [t]; lea eax,[t]; movss xmm0,[eax]; shufps`), Vec4Add/Vec4Sub, Abs, ClampF and
  CRandom::Int, but calls Dot 0x13C60 and NormaliseFast 0xFF030. Under inline_depth(0) none of the expansions
  can be written as calls and every helper stays out of line. Under `#pragma inline_depth(2)`: the body calls
  a `static __forceinline AmbSlotMeasure(..)` (depth 1) holding every vector object; inside it the header
  inlines sit at depth 2 and are expanded; `AmbDot(a, b) { return a.Dot(b); }` (forceinline) puts Dot at depth 3,
  so it stays `call 0x13C60`. With inline_depth(1) and the old HAND-ASM spellings 0x146530 was 210; the
  depth-2 form with the real header helpers is 185, and `CVec4 d2; d2.v = d.v;` instead of `CVec4 d2 = d`
  (a memberwise integer copy of the union) 163. `v->pos = Vec4Add(..)` then `Vec4Sub(*pos, v->pos)` gives the
  game's store-then-reload of [esi+0x10] (the `.v = _mm_add_ps` form forwards the register).
- **A missed else arm found by the restructure (0x146FA0).** The game sets the horn level to 0 when the car's
  speed is <= 15 (0x147223 `jbe 0x1472AE`: `xorps xmm1,xmm1; movss [esp+0x18],xmm1`); the source left the dot
  product in `along`. `else along = 0.0f;` plus the header ClampF at depth 1: 188 -> 121.
- **0x149B30:** with FindSound fixed, `m_looped = true` before `m_priority = 4` gives the game's byte-store
  order (60 -> 54). The dead counter still needs MATCH_VOLATILE (plain or CONV_STACK-pinned: 110).
- Not solved: 0x146FA0 hoists the car-velocity copy for its speed test to the entry (one load CSE'd with vel's
  copy, own slot at 0x70; the game re-copies [car+0xB0] into the geometry p's slot), neither `CVec4 p =`,
  `CVec4(..).Length()` nor an inline_depth(2) operator= form changes it; 0x147800 keeps a 0x1C frame (game 0x18)
  with the zero in EBX (game EDI) whatever the id type; 0x148080 keeps FindSound's result in EDX across the
  CgsSoundParams ctor where the game stores and reloads it.

## esc217: world/trafficsystem (whole TU): unrolled inits, walking pointers, materialised table pointers

TU 39/66 before and after (no MATCH gained or lost; 0x1A3A80's stale drift note removed, it already scores
MATCH). Report build/reports/esc217.txt; variant files build/agent_esc217/*.cpp.

- **A fully unrolled constant loop in the game is written out in the source.** ResetAll 0x1A10E0's node loop
  stores the four ring `data`/`capacity` pairs from one base pointer (`lea eax,[esi+0x64]`, stores at
  -0x1C..+0x28) with no inner counter; `for (k = 0; k < 4; k++)` stayed a loop (`mov edi,4`). Four explicit
  ring statements: 153 -> 130.
- **Parallel arrays walked with their own pointer registers = walking pointers.** The game clears the
  12 key pairs and values with `lea eax,[esi+0x34390] / lea ecx,[esi+0x343F0] / mov edx,12` and
  `add eax,8 / add ecx,4 / dec edx`; indexed `keys[i][0] / values[i]` gave `[esi+eax*8+0x34390]`.
  `int *keys, *values; ... keys += 2; values++;`: 0x1A10E0 130 -> 111, TrafficReset 0x1A1E10 167 -> 164
  (there the CLock array is walked too; a `CLock *l` loop 167).
- **`add ecx,<table>` then `mov [ecx+off],dl` (no folded displacement) after `cmp idx,0xFF` = the
  GetTrafficCar inline called inside an explicit 0xFF test.** Clear 0x1A0600: `if (self->ahead != 0xFF)
  GetTrafficCar(self->ahead)->behind = ...` plus a `laneCars = g_laneCars` local at entry (the game's EBP,
  loaded before any branch): 135 -> 105. `CTrafficCar *a = GetTrafficCar(..); if (a)` kept the null test
  (124); the plain index form folds the base into the store (106 with the local). The rest of Clear is one tie:
  ours takes `this` in ECX and the first byte (`m_path`) in AL, the game `this`=EAX and the byte in CL.
  StepLaneSpan 0x1A3470 has the same tie (span ECX vs EAX, its first use two word loads into CX/DX). Not moved
  by removing the driver's direct Clear call (KX1 knob, same score); open.
- **Loads the game issues before a pointer lookup are declared before it.** SettleOnLane 0x19F3B0 loads
  g_laneCars (spilled at once) and `cvttss2si` of pathParam before the GetTrafficPath branch; declaring `lane`
  and `i` first: 90 -> 64. The `(laneBase + lane) + i` add order did not respond to any index form
  (`(lane+laneBase)[i]`, `(laneBase+lane)[i]`, `lane[i+laneBase]`, all 64). The remaining rows are the Clear
  call (game EAX) and the Place push order.
- Tried without gain: TestEdgeBit 0x1A4150 byte-typed shift forms (42-58 vs 33); Streak 0x1A55D0
  CVec4::operator*(-1.0f) and no-`pt` forms (25-45 vs 25).
- standinaudit --conv lists 7 DIFF stand-ins (Func_111750, ForEachB, FxSub187C70, CB3TrafficVehicle::Setup,
  AddCrashedCar, UpdateTrailerPosition, CTrafficJunction::Update), all called only from the 600+-score bodies
  (SpawnOnLink, UpdateSpeed, RenderTraffic, TrafficUpdate); not fixed this session.

## esc216: render2d/sprites (2D text/icon layout): walking pointers, temp-then-copy CVec2 locals, early reads

Whole-TU session on src/cg1/render2d/sprites.cpp: 25/51 before and after (no new MATCH, none lost; harness
`--score all` per function before/after, and progress.py). Nine scores went down; report build/reports/esc216.txt.

1. **Walking corner/uv pointers.** FeTextRectsB 0x1C4FA0 and FeTextBoxRectsA 0x1C28E0 store a glyph's two corners and
   two UVs through EDX/ESI (or ESI/EBX) that the game steps by 8 between the stores (`mov [edx+8],..; add edx,8;
   mov [edx+4],..`, later `add edx,8` again). `corner[0] = ..; corner[1] = ..; corner += 2;` gives one `add 0x10`
   (fieldcheck IMM `add edx,8 | add edx,0x10`); `*corner++ = tl; *uv++ = g->uv; *corner++ = ext + tl; *uv++ = ..`
   gives the game's steps: 0x1C4FA0 215 -> 182, 0x1C28E0 367 -> 337. Splitting the increments (`corner++` after each
   store, separately) was worse (215).
2. **`font->texSize` through a temporary.** Both copy texSize to a stack CVec2 with two integer moves before the
   product (`mov eax,[edi+8]; mov [ebp-0x10],eax; ... mulss xmm0,[ebp-0x10]`). `CVec2 ts = font->texSize; CVec2 sc
   = base * ts;` reproduces it (0x1C4FA0 -> 152 with `int n = 0` declared first; 0x1C28E0 337 -> 314). FeTextRectsA
   0x1C1CB0 re-reads ctx->font for each component; the same `ts` local there gave 409-418 (no gain).
3. **Early reads before a call.** FeTextBoxRectsA loads spr->pos.x into XMM5 in its first instructions (before the
   FeWrapLine call) and computes x before the `if (*p == 0) return 0`: `float x = spr->pos.x;` at the top and
   `x = (spr->size.x - base.x * lineW) * align + x;` before the return, with `CVec2 base = *scale2 * size` (operator
   temp then copy, as the game) and the corner/uv pointers and n before the call: 314 -> 210. Its callers 0x1C2BC0
   (170 -> 163) and 0x1C3020 (216 -> 206) improved with it.
4. **Declared-then-assigned CVec2 locals.** The xf transform tail shared by DrawFeCellFitB/A 0x1C3750/0x1C3A80 and
   DrawFeCellTextXformA 0x1C3DB0: `CVec2 scaled; scaled = xf->scale * out.pos;` instead of copy-initialisation:
   114 -> 78, 114 -> 78, 147 -> 126. DrawFeCellTextFit 0x1C4030 got worse with it (228 -> 234) and keeps the
   copy-initialised form. DrawFeIconAnchored 0x1C4510: `CVec2 off, at;` declared up front, then `at = ..; off = ..;`:
   40 -> 34 (off before at: 118). In 0x1C3750 the same up-front `off, at` gave 94 alone and cancelled the `scaled`
   gain when combined (94): measure each form per function.
5. **Commutative load order follows the declaration of the locals.** SetupTextBox 0x1C2790's loop sum loads
   `p->scale` then adds `p->size` in the game. The source `(p->size + p->scale) + boxH` or its swap give the same
   (wrong) order; declaring `float scale = height / p->size;` before `float boxH = 0.0f - p->scale;` gives the
   game's (81 -> 79; the prologue stays the game's schedule). Same family as esc205 item 4 (parameter order). Not
   enough elsewhere: SetupAnchoredRect 0x1C32C0 (pivot/size products) did not move with any statement order or
   with the CVec2 helper forms (Vec2/ctor/component stores: 24-62); swapping the two register parameters' names in
   the definition (same mangled name, so only a test) gave pivot=ECX as in the game but size=EDX (22).
6. **Ruled out.** InitPoolView2D 0x1C17F0: the real CPool::Init body (math/spheretree) as the driver stand-in changes
   no score in the TU; computing `layers * 0x60 + 0x10` into a local before the call is forwarded past it (42 in
   every form). FeWrapLine 0x1C1060: chained `*cursor = *next = text` (15), cursor-first (22), result locals at the
   returns (18-40). DrawFeIcon 0x1C4320: one-expression, `at` reuse and Vec2 forms of both products (36-64).

## esc218: vehicle/playercarphysics: stand-in conventions, then UpdatePlayerControls 803 -> 447

Report build/reports/esc218.txt. TU 29/58 before and after (no MATCH gained or lost); TU score sum 18423 -> 17922.

1. **standinaudit --conv DIFF rows fixed** (scores from `harness.py --score all`):
   - Func_106720 0x106720 (car=EAX, n=ECX in the game; the opaque stand-in used n after a call, so ESI): the
     matched leaf body of src/vehicle/rigidbody.cpp copied into harness/vehicle/playercarphysics.standins.cpp
     (R6h). 0x109EA0 949 -> 889, 0x122D00 927 -> 869. **Side effect:** the draft 0x123FD0 (its caller) then took
     `this` in EAX (the game: on the stack, ret 8), so Refresh 0x11FC10 called it with `mov eax,esi` instead of
     `push esi` and lost its MATCH. `CONV_STACK_THIS()` in 0x123FD0 restores Refresh. A large draft's convention
     drifts with its callees' bodies: pin the game's convention in the draft when its callers are MATCHes.
   - CGearbox::Step 0x121560 (this=ESI, boost=EDI direct): the stand-in used `this` once, so it went to the stack
     (ret 0x10). `this` used three times and boost twice after the calls gives ESI/EDI, **but only with `this`
     first in each group**; boost-first in each group gave `push edi; mov edi,eax` (boost arriving in EAX). Use
     order inside the group, not only the count, decides between direct and copied (0x11BE50 503 -> 495).
   - QueryB 0x19D360 this EAX -> ECX (shift count; 0x11F890 425 -> 417); Func_10ED30 0x10ED30 EAX/ECX -> ECX/EDX
     (forwarded to a pinned `__fastcall` sink).
   - Benign rows: IntersectSegmentTriangle (+8 offsets = the stand-in's own `push ecx`), BreakerAddCar (+4 = a
     push), SetCarMatrix (car passes through EDX to the fastcall sink unread; the tail `jmp` reads as noreturn).
2. **UpdatePlayerControls 0x118410, 803 -> 447**, one cause at a time:
   - retslot rows: `uq.v = UnpackQuat(..).v` (EAX read), `const CMatrix *m = &q.ToMatrix()` then row copies (both
     ToMatrix sites), `const CVec4 *turned = &TransformDirection(rot, vel)` then `m_B0.x = turned->x` (the game's
     `mov ecx,[eax]` dword copies), `vel.v = m_B0.v` (803 -> 758 -> 671, then 541 -> 502).
   - **Clamp threading.** The game's `if (Button17() > 0.1f)` keeps `comiss v,one; jbe; movaps v,one; comiss
     v,k`; ours with `v = Value(17); if (v > 1) v = 1; if (v > 0.1f)` jumps from the clamp straight to the `or`
     (the optimiser knows 1 > 0.1). A ternary clamp and the .rdata const object g_k3A69C4 for 0.1 (folded by LTCG
     in the harness: the driver defines it with an initialiser) changed nothing. Calling the clamp through an
     inline helper's return blocks the threading: Button16 (header inline) and copies of CPad::Button17/18
     (0x21080/0x210E0, LTCG-expanded here but called out of line by 0x117F90, so the TU has `PadButton17/18`
     forceinline copies). 671 -> 650.
   - `maxss` then `minss` through three stack slots = core/maths.h `ClampF(x, lo, hi)`, both clamps (541, 447).
   - Smaller: twoPlayerCrash as one bool expression with `hold = false` declared first (the game stores hold's
     0 before the session test), the replay arm first with the shared clearMark tail last, `char hold` (the
     game's `hold = m_4AC3` is a plain byte copy, no setne), `car->m_racer` re-read after the pad reads (no spill
     of a racer local), AddAward's argument is `(signed char)racer[0x19BC]` (a wrong field: the pseudo-C hid it;
     the old source passed m_27D0), memset of all 0x20 bytes of CCarControls (8 stores), `>= 8`,
     `boost < 5.0f` (was `<= 5 && != 5`), Abs(steer) + Abs(aux) load order, the packed `want = Vec4Add(fwd * st,
     want * ax)` and `t = Vec4Add(m_B0, want * (two ? 0.25f : 0.15f))` (the game's load1 in each ternary arm).
   - Left: frame 0x124 vs ours smaller (the game keeps separate slots for the matrix/quaternion temporaries), the
     st/ax stores before the products (a named product temporary: same), the row[3] save before `*m_matrix *= rot`
     (the game's `add eax,0x20`), scratch regalloc.
3. Not attempted this session: the score-1..54 near-misses (0x119C00 1, 0x1177B0 6, 0x11A8F0 6, 0x11FE90 10,
   0x11FC60 14, 0x117520 17); their NONMATCHING notes already list 8-40 tried forms each.

## esc219: fx/effectsmanager (crash effects): stand-in `this` homes, register params after stack ones, an x87 fold

Whole-TU session, 17 -> 19/54 MATCH (progress.py --no-map --force corona before/after, no MATCH lost); summed score
of the changed functions -258 (build/agent_esc219/scores_before.txt / scores_after.txt). Report build/reports/esc219.txt.

1. **Stand-ins that keep `this` in a callee-saved register starve the caller's register params.** FxUpdatePoints
   0x181900 (game car=EAX, pts=EDI direct, fx on the stack) took pts on the stack in every earlier attempt
   (declaration orders, cast locals: no change). Its two callees' stand-ins were the cause (standinaudit --conv
   DIFF rows): SFxCarRows::Func18A170 (game this=ECX, ours ESI) and CTrackAudio::Func_14D580 (game this=ECX/car=ESI,
   ours ESI/EDI). With `this` read only before the stand-in's first call, as a shift count
   (`g_s4 = g_s4 << (int)this;`, R6h recipe 3), and car used twice after calls, both arrive as in the game and
   0x181900 130 -> MATCH; its callers FxCrashUpdate 0x180520 53 -> 13 and UpdateEffects 0x1803C0 35 -> 15. The same
   shift-count form fixed Func_14D2C0 (this was on the stack) and Func_14E960 (cue EDX -> ECX): -3 / -1.
2. **CONV_STACK on a reference parameter pins nothing.** `CONV_STACK(pos)` with `const CVec4 &pos` takes the
   referent's address, so CTrail::AddPoint 0x365D0's stand-in moved pos into EDX and dropped the unused `this`
   (ret 0xC, game ret 0x10; standinaudit DIFF:ret). CONV_STACK_ASM(pos/vel) plus one use of `this`: ret 0x10,
   0x17FFF0 134 -> 118, 0x182CB0 356 -> 345 (0x182920 +3). Grep stand-ins for CONV_STACK of `&` params.
3. **Register params declared after the stack params (esc210 rule) solved a scratch-register tie.** FxSub188600
   0x188600 (arg=ESI, vel2=ECX, tbl=EAX, p/vel1/h/f/flag on the stack): with `(arg, vel2, tbl, p, vel1, ...)` the
   stack pointer vel1 loaded at entry took ECX and vel2 EDX; nine declaration orders scored in one batch
   (`#define FXSUB_PARAMS` knob over the 4 call sites + header): `(arg, p, vel1, vel2, tbl, h, f, flag)` = MATCH,
   (arg, tbl, p, vel1, vel2, ...) and two others also 0 for 0x188600 but cost FxImpact 0x184AD0 +5. esc152 put
   TriProject 0x130700 down to the same unsolved tie: try moving its register param after the stack pointer param.
4. **Argument set-up order (R9) for FxUpdatePoints.** Both callers set up pts (EDI) before car (EAX): declaring
   `(fx, car, pts)` (first-declared register param set up last) gave 0x180520 8 -> 2 and 0x1803C0 15 -> 9, after
   plain `dmg`/`pts` locals replaced the `struct { dmg; pts; }` frame trick (13 -> 8).
5. **x87 `x * c + c` is factored.** FxSpawnImpact 0x182920's `(float)Int() * scale * 0.25f + 0.25f` compiled to
   `fadd 1.0; fmul 0.25` ((x + 1) * c); the game has `fmul 0.25; fadd 0.25`. Two statements
   (`s = x * 0.25f; s = s + 0.25f;`) keep the game's form (211 -> 206); LerpF(0.25f, 0.5f, r) 214. fieldcheck's FLOAT
   row (0.25 vs 1) is the sign.
6. **A .rdata object, not a literal:** UpdateEffects reads 0.1f from 0x3A69C4 (g_k3A69C4, defined in
   harness/fx/effectsmanager.rdata.nogl.cpp); the remaining compare shape (both operands in registers) did not move.
7. Not moved: FxImpact 0x184AD0 (3: the game's VelocityAt return slot is vel2's slot; dropping CONV_STACK of vel2 /
   up in FxSpawnImpact, CONV_STACK_ASM in FxGlassSpray183140, the matched VelocityAt body as stand-in: no change),
   FxCrashUpdate (2: frame 0x10 vs 0xC, a spare 4 bytes; a non-aligned driver helper, local orders: no change),
   CStreak::AddSegment's pos (game EDX; ours ECX whatever the stand-in body: shift-count this, fastcall sink first),
   Func_14D0F0 this=ESI (stand-in with two uses after calls: 0x185360 +7, reverted).

## esc220: the last unannotated starts; FeDrawListBar 0xF9850 (a select of two globals becomes cmov)

Of the 17 game starts without a `// FUNCTION:` (build/unattempted.py, Ghidra's build/map/functions.csv minus the
annotations), 15 are not functions (now in config/not_functions.txt): 12 aligned addresses inside a vetted
function, each right after an instruction whose last byte is 0xCC (`mulss/subss/addss xmm1,xmm4`, `mov [ebp-0x34],r`,
`mov cl,ah`) or mid-instruction (0x109D50 inside `imul ecx,ecx,0x1CC`), and 3 unaligned case labels after a `ret 0x10`
inside an OnMessage switch, reached only from its jump table (0x6B9C9/0x6BA19 in 0x6B920's table at 0x6BBFC,
0x6D41E in 0x6D360's at 0x6D488). Six of the containing functions already MATCH over the whole range
(0x48430, 0x6D360, 0xBF5F0, 0xD44D0, 0x109D20, 0x1C0680), which is the proof. 0x11000 is the compiler-generated
`` `vector constructor iterator' `` (no source); it must stay out of not_functions.txt because tools/finallink.py
uses that list to drop starts. ctxpack's "EXTENT: ... lies inside" line flags all of these.

The one real function, FeDrawListBar 0xF9850 (listbar.cpp, a CFeSpriteDef draw callback), went 370 -> 40:
1. **A `?:` choosing between two globals becomes `cmov`.** `Set2DTexture((flags & 4) ? g_A : g_B)` built as
   `mov esi,[A]; test ecx,ecx; cmove esi,[B]`; the game has `mov esi,[A]; jne; mov esi,[B]`. Calling
   `Set2DTexture(g_A)` in one arm of an if/else and `Set2DTexture(g_B)` in the other gives the game's branch: the
   two inlined bodies are merged after the select (69 -> 40). So VC 7.1 does emit `cmovcc` from C (a
   pointer-valued select of two plain loads); esc18's "never emits cmov" holds for int min/max, and a `cmov` is
   not on its own a hand-asm fingerprint.
2. **The same inside a forceinline helper:** `const CVec2 &b = endCap ? endB : midB;` compiled to address
   selection (`mov eax, offset`, then loads through EAX); the game repeats the loads of the globals in each arm.
   An if/else around the stores (one per-column helper called in each arm) matches the shape (185 -> 108).
3. Writing each x into its `pts[i].x` and reading the next from there (`pts[4].x = mid + pts[2].x`) beat
   x1..x4 locals (108 -> 69). The rest is register choice in the x-column block (left XMM2 vs the game's XMM3).

## esc221: TriProject's entry tie (register param after the stack param), an SSE intrinsic compare

Follow-ups to esc219; +2 MATCH (MeshClosest 0x1309F0, SFxCrashCarEx::UpdateEffects 0x1803C0). Report build/reports/esc221.txt.

1. **The esc152 tie is the esc219 one: declare the register param after the stack pointer it ties with.** TriProject
   0x130700 (game n=EAX, v2=EDX, v1=ESI, out=EDI, p/v0/maxSq on the stack; the stack v0 is loaded into ECX at entry)
   was declared (v1, v2, n, out, p, v0, maxSq) and took v0 -> EAX, n -> ECX. Eleven orders scored in one batch (a
   `TRIP_P(...)` macro over the declaration, definition and the one call, `/DTRIP_ORDER=k` through
   `harness.py --flags ... --score all`; build/agent_esc221/o0..o11.txt): every order with n (or all the register
   params) after v0 gives the game's entry (82 -> 78). The orders differ only in the caller: MeshClosest 0x1309F0 is 3
   for (p, v0, v1, v2, n, out, maxSq), (p, v0, maxSq, v1, v2, n, out) and (v1, v2, p, v0, n, out, maxSq) (kept: the
   smallest change), 5-9 for the others. The relative order of the stack params (p, v0, maxSq) is kept in all.
   Method: knob macros + `--flags "<project flags> /DKNOB=k"` score any number of signature orders without
   touching the variants tool, which only swaps one definition.
2. **Loop-step order picks the scratch register of a spilled pointer.** MeshClosest's last 3 (the spilled `normal`
   reloaded and stepped in EDX, game ECX) went with `tri += 3; normal++;` instead of `normal++; tri += 3;`: MATCH.
3. **A `comiss` with both operands in registers is an SSE intrinsic compare.** UpdateEffects' final
   `racer->m_16c4 < 0.1f` (game `movss xmm0,[m_16c4]; movss xmm1,[k]; comiss xmm1,xmm0; jbe`) stayed at
   `movss xmm0,[k]; comiss xmm0,[m_16c4]` under every C form (float locals, `k > x`, `!(x >= k)`, Less helpers: 9-10).
   `_mm_comigt_ss(_mm_set_ss(k), _mm_set_ss(x))` is the game's code (9 -> MATCH): `_mm_set_ss` loads each value
   into a register (x first, right to left), comigt(a, b) = `comiss a, b`. `_mm_load_ss(&x)` operands kept the
   addresses in registers (`add eax,0x16c4; mov ecx,k; movss xmm1,[ecx]`, 12); `_mm_set_ps1` 9. Candidate elsewhere:
   net/snapshothandlers 0xFDE90 (its note: entry compare `comiss xmm1,xmm0` with both loaded).
4. Not moved: TriProject's remaining 78 (the 0.333 constant is loaded before the vertex sum, whose second add sinks to
   the mulps; b gets XMM2 where the game reuses a's XMM3, so the two `out->v = a/b; return true` tails are not
   merged; goto/nested shared-pt tails 82, `a = b` reuse 78, sum in a CVec4 object 82 (puts the constant after the
   adds but shifts registers)); FxImpact 0x184AD0 (3: the return temp of both VelocityAt calls sits at 0x50, the game's
   at vel2's 0x40; `.v` copies, an `__m128` local, a static inline `*out = c->VelocityAt(q)` helper: 3; per-call
   blocks with a named temp 12); FxCrashUpdate 0x180520 (2: our frame has 4 spare bytes; callsiteaudit --padshape
   only covers the reverse case; `int i` hoisted, dmg assigned after pts, no wheel local: 2-3).

## esc222: carstats, C_vt_003AC150 (online flow step), gameobj: a byte-array clear loop

Whole-TU sessions on three TUs. MATCH counts before/after (progress.py --no-map --force, per function compared):
carstats 11/18 -> 11/18, C_vt_003AC150 8/16 -> 11/16, gameobj 46/53 -> 46/53; no MATCH lost. Report
build/reports/esc222.txt; variant files build/agent_esc222/*.txt.

1. **A constant byte loop is the source of two dword zero stores.** OnMessage 0x6A7C0, Enter1 0x6AC10 and
   Func_6AE80 0x6AE80 clear +0x20..+0x27 with `xor eax,eax; mov [edi+0x20],eax; mov [edi+0x24],eax` and reuse the
   same EAX zero as the next loop's counter. Every earlier form missed: `m_20 = m_24 = 0` / `int i = 0; m_20 = i;`
   (6AE80: the vtable load then lands in EAX, score 2), memset(&m_20, 0, 8) (stores through `lea ecx,[edi+0x20]`,
   which also shifts the loop's alignment padding so the game's `jmp` over it disappears: 12 / 27), u64 and
   struct-copy zeros (17-34). The field is the per-player "sent" byte array the TU already indexed through a
   `SENT(n)` macro (`this + 0x20 + n`): declared `unsigned char m_sent[8]` and cleared by
   `for (int k = 0; k < 8; k++) m_sent[k] = 0;`, all three MATCH. VC 7.1 turns the 8-step byte loop into two dword
   stores of a zero it shares with the following code; the memset intrinsic computes the base address first.
   Sign: a pair of dword zero stores whose zero is reused by a loop counter, plus an indexed byte use of the same
   range elsewhere.
2. **The same clear in Enter0 0x6AAC0 does not carry over.** There the game zeroes the pair with ECX and keeps a
   second zero in EBX for the m_4D byte stores, m_mode stores, pushes and compares that follow; with the byte loop
   ours gives the ECX pair but no EBX zero at all (every later 0 an immediate, the `push ecx` pad gone: 17 -> 92).
   The two int stores stay (17). Open: some later zero use the game has that we lack.
3. **A one-float struct by value is a pin-free stack float param, but did not fix the operand order.**
   UpdateFlash 0xC12A0 (game `movss xmm2,[eax+0xF4]; addss xmm2,[ebp+8]`, ours loads dt first): `struct
   FeFrameTime { float t; }` by value keeps dt in its stack slot without CONV_STACK, yet the order is the same (6),
   so the earlier "the pin causes it" suspicion is wrong. Reverted.
4. **A ctor's `this` cannot be moved off EAX by its stand-in body.** CLoadQueue::CLoadQueue 0x11030 (game this=EDX,
   standinaudit DIFF): a pinned `__fastcall` sink called first with `this` as its 2nd argument still built
   `mov edx,eax` at entry. The ctor's implicit `return this` is the suspect (core/loadqueue.cpp's own note says the
   same); Init 0x15A60's `lea edx` row stays.
5. Not moved: CB3Game::Init 0x15A60's id store order (idHi/idLo members 18, member hi + aliased lo 17, the
   aliased u64 13 kept); Func_C07E0 0xC07E0 (row0 product local, camera pointer first: 20); the CFeLobby::SlotIndex
   stand-in (game this=ECX, slot=EAX, leaf) corrected with a shift-count `this`, no score change in the TU.

## esc223: environment, strikeout, score (no new MATCH; 0x197040 31 -> 27, a real stack-role bug in 0x197680)

Three whole-TU sessions (world/environment 10/17, hud/awardmessage 13/23, score/score 54/73, all unchanged).

1. **A re-test after a failed inner condition = one `&&` condition per arm, not nested ifs.** CalculateScoreForTakedowns
   0x197040: when the game's `me->kind == 2` test fails it jumps to `cmp ecx,2` (the victim's kind compared again), so
   the source is `if (victim->kind == 0 && me->kind == 2) A; else if (victim->kind == 2 && me->kind == 0) B;`; the
   nested `if (v == 0) { if (me == 2) A; } else if (v == 2) {...}` form skips the re-test and keeps the kind in EAX
   (game ECX). Together with dropping a `float stamp = *fp` copy (with it the window add flips to
   `movss [g]; addss [eax]`), 31 -> 27. Left: the entry schedule (numRacers into EAX before the pushes; the racer
   table offset formed against p, `sub ecx,ebp`, ours against the times pointer). A member-array overlay or a raw
   index of the times array is 67 (everything indexed off EBX, as esc114 found).
2. **Read the pushes before trusting the declared stack roles.** RegisterNetworkSlam 0x197680 dereferences its FIRST
   stack argument at +0xC8 (`mov edx,[esp+8]` after one push) and pushes the second; our body dereferenced the
   declared 4th parameter (the second stack slot) and passed the 3rd through. The net callers (0x102A86..) push the
   progress pointer last, as `(int)&progress, 0` in networkplayer.cpp says. Fixed in score.cpp with the old types
   kept for that caller (`int other, CRaceProgress *value`); the stack slots now equal the game, score 18 (register
   roles only). Reordering SlamImpl to (other, arg, mine, flag) gives the game's push order and flag=EAX but puts
   racer in ECX, not EDX (22); the real types, locals, a float value, and a member function with an unused `this` all
   keep ECX. The game loads the value slot into ECX at entry (as TradingPaint 0x1976D0 does), which our build never
   schedules that early.
3. **Sensitive to the stand-in: the SpawnFlare callers.** SpawnSunFlare 0x189150, SpawnFlareA 0x188EE0, SpawnFlareB
   0x188F80 and DrawEffectsAndFlare 0x189040 all differ only in where the entry address (`shl; add this; ... add 0xB0`)
   and the pos.w store are scheduled. The scheduling follows how the SpawnFlare (0x32DC0) stand-in reads its
   blocks. When it also read pos's four dwords, the scores went 33/50/8/42 (from 33/33/31/26). Reading both blocks
   as `__m128`, like the real SetupFlareA, gave 63/61/23/71. Both are reverted. Per lensflare.cpp, the real
   function's EAX block (our `pos`) is the colour times 128 and its EDI block (our `colour`) is the direction, so
   the two names in environment.cpp are swapped. A faithful stand-in (or the real SetupFlareA once it matches) is
   the next step for all four.
4. **SinCosVec2's stand-in needs its XMM clobber helper.** StrikeIconSpinIn 0x56300 (6, the 0.5/t reload order
   after the call): without `XmmBusy8()` it scores 69, with `g_fp()` 45, and with an inline-asm subset clobber 108.
   The game's caller reloads XMM5-7 after a callee that only writes XMM0, so the real 0x486E0 must look clobber-all
   to LTCG for some other reason. Not resolved.
5. Not moved: ScoreTakedownEvent 0x197A20 (6; the [0x590]/[0xC] load order: an SCount struct pointer, `++c[2]` in
   the compare and a time store after the counters were 6/6/20, a streak local 28); StrikeIconHold 0x56570 (23,
   stack-slot permutation: a CVec2 scale vector 59, size declared before c 23); CB3HUDPrimaryMessage::Init 0x54630 (49:
   an icon-set helper as a local class static 86, tail stores through an icon pointer 67).

## esc225: vehicle C_vt_003B1108 and traffic C_vt_003B1188 (Mat3Mul is a COMDAT; 0x1084E0's register params)

vehicle 19 -> 20/31 (+0x108EF0), TU score 3238 -> 3052; traffic 17/28 unchanged (3952 -> 3972, all in the
0x126520 draft). Harness: `harness.py ... --score all` before/after each change, compared per function.

1. **Mat3Mul 0x109040 is an out-of-line inline (COMDAT).** Its body uses XMM0-6 only, but the game's callers keep
   nothing in XMM across it: Func_109270 0x109270 materialises 0.0/1.0 at entry and reloads them after the calls
   (`xorps xmm0,xmm0`, `movss xmm2,[1.0]`), where ours kept them in XMM7/XMM1 across the plain function. Marking
   the src definition `inline __declspec(noinline)` (esc172/esc174/esc207) keeps 0x109040 MATCH and gives
   0x109270 73 -> 19 (-> 14 with m_20c/m_208 written before the m_150 vector store) and 0x10A490 365 -> 339. In
   the traffic harness a COMDAT stand-in with the real body cost 0x121D70 MATCH (48) and 0x121EB0 16 -> 42, so the
   old plain stand-in with `__asm xorps xmm7,xmm7` stays there (the stand-in shape is per harness; R6f esc41).
2. **0x1084E0's three register params (0x108EF0 28 -> MATCH).** The box test is called from 0x108EF0's aligned
   body (the CMatrix product copied into `prod` as four `__m128` rows), so by R11 it got only two register params
   (`a` on the stack). Calling it through a `static __forceinline` wrapper with no aligned object (esc44) needs
   inlining depth: the region was `#pragma inline_depth(0)` (to keep the transforms and the matrix product out of
   line), where a forceinline wrapper is not expanded; `inline_depth(1)` expands the wrapper and still leaves
   TransformPoint/TransformDirection/operator* out of line. Then the last two stack-slot rows were R9: the game sets
   up ECX=c (`[ebp+0x10]`) before EDX=b (`[ebp+8]`), so the declaration is `(a, b, c, s1, pt, dir)`, not
   `(a, c, b, ...)` (include/vehicle/vehiclesim.h; entitytable.cpp's one call and stand-in swapped with it, surfaces
   scores unchanged).
3. **standinaudit --conv rows fixed.** CVehicle::SetVelocity 0xFFC80: the clobber stand-in built plain with a stack
   slot; the game's is an aligned leaf calling the NormaliseLength COMDAT: the matched body from
   src/net/networkplayer.cpp plus harness/common/normaliselength.h (0x1084E0 1766 -> 1753, no other change).
   TriangleBoxTest 0x1B1050 (b=ECX, a=EDX, box=EDI, aligned): ECX by a shift count, EDX by the pinned `__fastcall`
   sink's second argument, box=EDI by giving a later local (the first call's result, used three times) ESI, and a
   CVec4 copy for the `and esp`: Func_1073E0 0x1073E0 287 -> 235 (car in EBX, list in ESI like the game), 229 with a
   `const CVec4 &mp = m_matrix->row[3]` reference for the position copy (the game's `add eax,0x30`).
   Orthonormalise 0xFF270 (traffic): matrix=ESI in an aligned frame now (was stack); 0x122270 603 -> 597, 0x126520
   1057 -> 1083 (a far draft; kept for the right convention).
4. Not moved: the Mat3Mul result-slot sharing in 0x109190/0x121EB0 (the game's two products share one result slot,
   frame 0x98; a forceinline `Mat3MulTo(d, a, b)` helper 39, block scopes 31, `const CMat3 *t = &Mat3Mul(..)` 31,
   a `.row[0].v =` partial read 50); the MaxF result slots of 0x121F80 (the inlined MaxF params share 0xC/0x10 in
   both builds, only the three results ascend in ours and descend in the game); 0x1073E0 do-while under a count
   guard (333).

## esc226: esc223's merge items (+5 MATCH: RegisterNetworkSlam 0x197680 and the four SpawnFlare callers)

1. **RegisterNetworkSlam retyped.** include/score/scoreprogress.h, score.cpp, the net calls in 0x102810
   (src/net/networkplayer.cpp) and harness/net/networkplayer.shunt.cpp now all use the real declaration
   `(bool flag, CRacer *racer, CRaceProgress *other, int value)` (the same as RegisterNetworkTradingPaint). No
   function changed (score, C_vt_003AC6E8, gamemodes/crashmode/013, net/snapshothandlers rebuilt and compared per function).
2. **A forwarder's register roles can belong to its callee's declaration.** 0x197680 kept racer=EAX/flag=EDX
   (game flag=EAX/racer=EDX, score 18) under all 12 orders of its own declaration that keep the stack order
   (knob macro, `--score all`; the mangled names changed, the code did not). Knobbing the callee SlamImpl
   0x1989A0 instead (its register param `mine` at each of the 4 positions, the stack params other/arg/flag in
   order): (other, arg, flag, mine) 18, (mine, other, arg, flag) 29, (other, arg, mine, flag) 22,
   **(other, mine, arg, flag) 5**: the game's roles and schedule, but `value` became an ECX register param
   (ret 4). `CONV_STACK(value)`, the pin RegisterNetworkTradingPaint 0x1976D0 already has, then MATCHes.
   The callee's declaration order decides the order its arguments are evaluated in the forwarder, which decides
   which forwarder param is consumed first and so which register it is given. Func_197BE0 (the other SlamImpl
   caller) kept its MATCH. Note on parallel knob sweeps: harness.py's build dir is named after the first case
   file, so parallel runs need distinct copies (build/agent_esc226/knob.sh copies score.cpp per job); a manual
   run into the same dir raced a sweep and printed a false MATCH.
3. **A stand-in whose reads drive the caller's schedule: copy the real body.** SpawnSunFlare 0x189150,
   SpawnFlareA 0x188EE0, SpawnFlareB 0x188F80, DrawEffectsAndFlare 0x189040 (33/33/31/26) differed only in
   where the entry address (`shl ecx,6; add ecx,eax` early, `add ecx,0xb0` late) and pos.w (held in XMM0 past
   the pushes) were scheduled. With the environment driver's SpawnFlare a copy of SetupFlareA 0x32DC0
   (lensflare.cpp) with driver-local globals and TransformDirection called out of line through a noinline
   wrapper (the game calls 0x31330; inlined, the copy took `dir` on the stack and `colour` in EDX, 56/54/35/58),
   the stand-in's convention became the game's (colour EAX -> ESI, dir EDI pushed to the transform) and the
   scores 31/29/0/26; then indexing `m_entries[m_130]` directly (SpawnFlareB's form, no `const CEnvEntry *e`
   local) MATCHed the other three. Controls: the old dword-reading stand-in 41/39/31/35 with the direct form; a
   minimal faithful-read stand-in (out-of-line transform of dir, `*colour * height` stored when r.z > 0.01)
   17/17/17/34. So the whole body (its frame, aligned locals, clobbers) mattered, not only the reads.
4. **Names.** SpawnFlare's parameters are now SetupFlareA's (`dir` in EDI, `colour` in EAX, then height and
   size). The callers pass the entry's `m_color` as `dir` (transformed by the view matrix) and the
   `m_sunDir` block (w = the entry's m_30) as `colour` (scaled by 128 into g_flareSunA), so one of
   CEnvEntry::m_color / CEnvironment::m_sunDir is probably misnamed. The B3_MVP wrapper `SpawnFlare` in
   lensflare.cpp maps its first parameter to SetupFlareA's `a`, the reverse of the game (merge item).

## esc224: register params after the stack params, tree-wide (the order among them: EAX last)

Sweep of the esc210/esc219/esc221 rule. +1 MATCH (C_vt_003AB5D8::Init 0xE2880), three functions down, no MATCH
lost (progress.py before/after). Report build/reports/esc224.txt.

**Finding candidates mechanically** (build/agent_esc224/mixconv.py, ~4 min tree-wide, a tool candidate): for every
`// FUNCTION:` target of every src TU with a progress.py harness build (build/harness/src__<tu>/case.dll + map),
run `convprobe.analyse` on the original and on our build; keep the targets whose ORIGINAL convention has both
register inputs (`reg_in`) and stack argument slots (`arg_slots`), and print those whose register set, ret or slots
differ from ours (152 rows, 115 NONMATCHING, 2026-10-18). The useful class is "same number of scratch register
params, different registers" (game EAX/ECX, ours ECX/EDX or EAX/EDX), and "one register short, one stack slot
extra". Then score each candidate's signature orders with a knob macro over the declaration, the definition,
every call and every stand-in definition (`#define X_ARGS(a, b, c) ...` per `X_K` value), building with
`harness.py first.cpp <tu files> --flags "<flags> -DX_K=k" --score all` (a per-k empty first file gives each build
its own directory, so the values run in parallel: build/agent_esc224/knob.py). Use `-D`, not `/D`, in an
environment variable: MSYS rewrote `/DX_K=1` and every value silently built the default. Give the FUNCTION line an
explicit symbol while the knob is in the definition (the symbol hint reads up to the last `(`, i.e. `X_ARGS`).

**The order rule, sharpened.** With the register params declared after all the stack params, the *later*-declared
scratch param takes the *lower* register (last = EAX, the one before = ECX); every case so far agrees:
- C_vt_003AB5D8::Init 0xE2880 (game this/anchor stack, list=EAX, pivot=ECX, height=XMM0, ret 8): (pivot, list,
  anchor, height) 57 (list=ECX, pivot on the stack); (anchor, pivot, list, height) 12; (anchor, list, pivot, height)
  23. The last 12 was `m_step -= perEntry * 10.0f; thumb = 10.0f;` where the game re-reads m_step after the store:
  `thumb = 10.0f; m_step -= perEntry * thumb;` = MATCH. Its 12 call sites (9 TUs) and 9 stand-ins re-ordered,
  every caller TU's per-function scores unchanged.
- CFeSpriteDef::SetupAnchoredRect 0x1C32C0 (this/data/anchor/colour stack, size=EAX, pivot=ECX): (pivot, size,
  data, anchor, colour) 24 (size=EDX); (data, anchor, colour, pivot, size) and (data, anchor, pivot, size, colour)
  2; with size before pivot 17. Left: the y product's operands (game pivot.y*size.y, ours size.y*pivot.y while x
  agrees; `*size * *pivot`, component forms, copies: 2-55).
- FeDrawScaledText 0xCF640 (text=EAX, scale=ECX, pos/style stack): (text, scale, pos, style) 121 (text=EDX);
  (pos, style, text, scale) 99 (text=ECX, scale=EAX: exactly swapped); (pos, style, scale, text) 78 = the game's
  entry, callers 0xCF510 110->106, 0xCF820 196->186.
- esc219 FxSub188600 (..., vel2=ECX, tbl=EAX, ...) and esc221 TriProject (..., v2=EDX, n=EAX, ...) also have the
  EAX param after the ECX/EDX one.
Callee-saved register params follow R3's reverse order already (esc210 AILaneLerp node/out).

**When it does nothing.** All orders scoring the same means the register comes from the body, not the
declaration; stop there: CB3PostEventComponent::Func_E47B0 0xE47B0 (6 orders, 42), LayoutSlantedText 0x4E960 (ECX/EDX in
every order: EAX is busy in the body), BuildUiStrip 0x1C0430 (5 orders, 135: the `and esp,-8` frame first),
FxGlassSpray183140 0x183140 (4 orders, 244), BuildRouteFrame 0x19F030 (6 orders, 126-130), ClipSegmentsByPlane
0x10C220 (5 orders, 160: its `n = 0` result holds EAX at entry). For the last one the order still helped the
caller: (dst, src, plane, count) took ClipSegmentsToPlanes 0x10C0D0 113 -> 59 (kept).

**SSE compare (esc221 rule) at net/snapshothandlers HandlePeerList 0xFDE90: not the source.** `_mm_comige_ss(_mm_set_ss(D98),
_mm_set_ss(DE4))` gives the game's two loads and `comiss xmm1,xmm0`, but the `__m128` temporaries make the frame
16-aligned (`push ebp; and esp,-16`: 24 -> 126; inside a `static __forceinline` helper 144). UpdateEffects 0x1803C0
was already an aligned frame, so the rule holds only where the game function realigns. Reverted.

Other candidates from the scan, not tried (a ready list for batch agents): KeyLookupSeg 0x1756E0 (fastcall, game
EDX, ours EAX), BuildLangDir 0x1CC130 (ESI vs EBX), CNetClockSync::Update 0x1B8960 (EDI vs EBX), CVehicle 0x126D40 /
0x18BF70 (ESI vs EBX), StepLaneSpan 0x1A3470 (EAX vs ECX), PickOffset 0x1A6680 (EDI vs EAX), and the
one-register-short class: 0xC3E90, 0x3C0D0, 0x53ED0, 0x1BF130, 0x103660, 0x1824C0, 0x12FA40, 0x3AAD0, 0x1084E0,
0xB7A30, 0xECB60 (game one more register param than ours; try the register params last, EAX last).

**tools/mixconv.py (the scan, promoted from the esc224 scratch script; ~30 s tree-wide).** `python tools/mixconv.py
[--tu S] [--va 0x..] [--untried] [--all]` reads progress.py's harness builds (run progress.py first; it never
builds), keeps every src target whose original convention has register inputs and stack slots and differs from
ours, and writes build/reports/mixconv.tsv: VA, name, TU, status, harness score, class (`scratch` same register
count in other registers, `short` game one register param more than ours, `saved` callee-saved swap, `other`),
`tried` (the NONMATCHING note mentions esc224 or a parameter/declaration-order attempt: batches skip these), the
game's and our register sets and stack-slot counts, the current declaration (CONV_STACK params listed), the
esc224 shape (N stack params first, then the register params declared EDX, ECX, EAX: the later-declared scratch
param takes the lower register) and a template labelling the current order that way. The template only guesses
which parameter is which register (not recoverable from the code); score the real permutations with the knob
method above. 2026-10-18: 143 differing, 110 NONMATCHING, 80 untried (scratch 18, short 20, saved 7, other 35).

## esc228: the mixconv untried rows: most are not declaration-order cases

Ten untried mixconv rows worked (scratch 3, short 5, saved 2), lowest score first. No new MATCH; scores down:
SetupBoostFx 0x179FD0 79 -> 31, CSkeleton::DrawDebug 0x156D50 139 -> 53, CShapeParticlePool::AddParticle 0x3C0D0
116 -> 114, CNetClockSync::Update 0x1B8960 80 -> 78. Report build/reports/esc228.txt.

**Triage before knobbing.** The esc224 lever needs two or more *scratch* register params whose roles can swap.
mixconv's class does not check that, and 8 of the 10 rows had nothing to permute:
- the differing register is `this` (short/saved: Func_C3E90 0xC3E90 EBX, CB3HUDPos::Init 0x53ED0 EBX,
  DodgeBehind 0x1A9600 ESI, CSkeleton::DrawDebug 0x156D50 ESI) or the function's only register param
  (KeyLookupSeg 0x1756E0 EDX, ReactToRacers 0x1A9170 EAX vs ESI, CNetClockSync::Update 0x1B8960 EDI, Func_D0860
  0xD0860 EDX). Knobbing them confirms it: KeyLookupSeg fastcall/(idx, ctx, seg)/(seg, idx, ctx) 118/121/121,
  CB3HUDPos::Init 4 orders (stack first, anchor/flags in both orders, register params first) all 206.
- In these rows the register comes from three places, check them in order:
  1. **a value live across a call needs a callee-saved home.** ComputeBoostFx 0x179C90 (game racer=EDI) looked
     the car up once at the top, `g_playerSlots[racer->progress.slot].car`; the game does it after each
     `q.ToMatrix()` call (`call 0x13D10; movsx eax,[edi+0x19BC]`), so racer is used after a call and takes
     EDI. Moving the lookup into both arms took its caller SetupBoostFx 73 -> 31 (racer=EAX copied to EDI, view
     forwarded in EBX, as the game).
  2. **the caller's convention** (R3f/R7d): Func_C3E90's this=EBX is the stdcall stack param of its only caller
     0xC3D00 (the game pushes w at 0xC3781; ours gets w in EDI). `PIN_FUNC(Func_C3D00)` in the driver gives the
     stack param (0xC36F0 450 -> 415, 0xC3D00 125 -> 115) but 0xC3E90 then realigns (`and esp,-8`) and still
     takes this on the stack (107 -> 151): reverted. Func_D0860's this=EBX/textId=EDX is Func_D0890's EBX
     `this` passed through; ours pushes it because D0890 (925) takes this on the stack.
  3. **the body** (copies, re-reads): KeyLookupSeg's seg is forwarded to KeyNodeFlags' EDX and idx is loaded
     into EAX first; DodgeBehind keeps m_route in ESI (re-reading it is neutral) and has an early return.
- Where the game's register param set is one register *longer* (short) because `this` is direct, look at the
  caller's alignment context (R7d) before anything in the declaration.

**When the order does move it**, it is small but in the esc224 direction: ComputeBoostFx (bar, view, racer, fx,
flow) with the stack param first and the scratch flow last = 73 for the caller against 79 for flow first (8
orders; the function itself 344 in all); AddParticle (colour, size, time, height, spin, vel, pos) 114 in every
stack-first order against 116 (pos stays on the stack in all: the game copies pos.x through EBX and y/z through
XMM, interleaved with the bounce maths). Both kept; callers (effectsmanager.cpp 0x1834E0, render/addshape driver, corona
stand-in) re-ordered; no MATCH lost.

**Body fixes found on the way** (not convention):
- `CMatrix view; view = x.ToMatrix();` when the game builds the result in a temporary and copies four
  `movaps` rows into the local; `CMatrix view = x.ToMatrix();` constructs in place (DrawDebug 95 -> 53).
- Two colour locals stored in the other order = declare them in the game's store order (DrawDebug).
- A `_mm_sub_ps/_mm_mul_ps` + `d.x + d.y + d.z` range test where the game has the `shufps 0x39` horizontal add
  through `lea edx,[esp+N]; movss [edx]` = `Vec4Sub(a, b)` + `d.Dot(d)` (DrawDebug 139 -> 95).
- A count loop with `test bl,bl; jbe` = `for (unsigned n = count; n > 0; n--)` over a pointer (an indexed
  `for (unsigned i = 0; i < count; i++)` unrolls by four: CNetClockSync::Update 80 -> 78, 189).
- `t * -0.55f + 1.0f` against the game's `mulss [-0.55]; addss xmm2(1.0)` = LerpF(1.0f, 0.45f, t) (score-neutral
  in ComputeBoostFx, but the game's -0.55/-0.00999999 constants are a lerp's).

## esc231: physics/partdamage round 2 and ai/aiavoidance: a store through a second base pointer orders the stores around it

Report build/reports/esc231.txt (docs/research/batches/esc231.md). +1 MATCH (ResetAIDriver 0x1705F0); physics/partdamage
25/58 unchanged, ai/aiavoidance 10/20 -> 11/20.

1. **A store through a sub-object pointer is a scheduling barrier for the stores of its parent.** ResetAIDriver
   0x1705F0 makes nine pointer stores into the driver (`[esi+0x21a0]`, `[esi+0x2160]`, ..., and planner+0 as `[edi]`
   after `lea edi,[esi+0x1a00]`) and then calls ResetModelState(self=EAX). The game sets up `mov eax,esi` before
   all nine stores; ours put it after the fourth, `*(void **)planner = planner`. With that store written self-based
   (`raw[0x1A00 / 4] = planner`, same base as the other eight, distinct displacements) the scheduler sees nine
   disjoint stores and hoists the copy above them: MATCH. c2 still emits the zero-displacement store as `[edi]`
   (the planner register it already has), so the instruction text does not show which base the source used.
   Signature: a register copy (call argument, return value) that rises past only the stores AFTER one particular
   store = that store's base pointer may alias the others; write it through the same base. sv81_04's all-planner
   form (24) had the same effect but moved the homes.
2. **Wrong fields found by fieldcheck.** SpawnDebrisPiece 0x12FA40 read `anchorA.y - anchorB.y`; the game reads
   +0xE88/+0xE98 (`.z`), 307 -> 305. AIAddSweptBox 0x16D420's span clamps (fieldcheck IMM rows `cmp esi,0x100` vs
   `cmp eax,0xff`, `add edi,0x80` vs `add esi,0x7f`) are `x = (int)(..) + 0x80; if (x >= 0)`, `lo < 0x100`,
   `lo--; hi++;`, `if (hi >= 0x100) hi = 0xFF;` (the draft folded the +0x80 into +0x7F/+0x81): 1789 -> 1745.
3. **ModelPartMatrix by value reproduces 0x1318F0's dead `add eax,0x30` but loses the EBX slot.** Declaring 0x128680
   `CMatrix ModelPartMatrix(int part)` (it does return through a hidden slot in EBX) and writing the caller
   `m_050 = ModelPartMatrix(2).row[3];` gives the game's `movaps xmm0,[eax+0x30]; add eax,0x30` (esc182's
   reference-into-the-returned-temporary rule), but the hidden slot is then pushed (`push edx`), PartProbeExtents and
   ModelPartMatrix lose their MATCH (25 -> 23/58) and 0x1318F0 goes 14 -> 54. This is the same open problem as
   LookBasis 0xBFB50 and MakeBasis 0x121C00 (a hidden CMatrix return slot that the game passes in EBX, ours always
   on the stack); reverted. Solving the hidden-slot-in-EBX convention would fix 0x1318F0, the LookBasis stand-in
   (standinaudit DIFF, 2 NONMATCHING callers 0x1293D0/0x12B390) and carstats' 0xBFB50.
4. **GetChannelRisk 0x16FCD0 confirms esc133.** Separate `*a = 0; *b = 0; *c = 0;` stores (or `*c = *b = *a = 0`)
   give the game's store order (a, b, c) and registers, but swap the two MaxF spill homes (9); the chain `*a = *b =
   *c = 0` (c stored first) keeps the homes and swaps the store registers (6). Kept 6.
5. Not moved: CalcRiskOfPosition 0x16FB50 (43): frac written inline after the dot (`(d / len - (m_444 - m_44c) /
   m_444)`) is still hoisted above the dot's store to `d`; the game keeps the store first, so its d was not a
   provably-local float (open). SpawnDebrisPiece's c (game ECX) with esc224's order (ten stack params, then c,
   damage) sent damage to the stack as well (no gain). A shift-count KeyNodeFlags stand-in (to get the game's
   node=ECX) put node on the stack (1789 -> 1753 relative to the clamp fix's 1745).

## esc232: a hidden CMatrix return slot in EBX = every caller goes through a `return f(..)` forceinline forwarder

Report build/reports/esc232.txt (docs/research/batches/esc232.md); labs build/agent_esc232/lab1..lab16.cpp (each a
self-contained harness case on LookBasis 0xBFB50's body; `python tools/harness.py <lab> --show`).

**Symptom.** A function returning a CMatrix (16-aligned) by value takes its two vectors in EAX/ECX and the hidden
return slot directly in EBX, never saving EBX (LookBasis 0xBFB50, MakeBasis 0x121C00, ModelPartMatrix 0x128680:
convprobe `regs[eax ecx ebx]`, caller `lea ebx,[esp+N]; call`). Ours: `push ebx; mov ebx,[ebp+8]` and a pushed slot.

**What decides it (labs, same LookBasis body each time, only the callers vary):**
| lab | call form | slot |
|---|---|---|
| lab1 | `g = LookBasis(a, b)` in a noinline helper | pushed (23 = src) |
| lab8 | `new (&g) CMatrix(LookBasis(a, b))` (no temporary: the caller just `push <global>`) | pushed |
| lab15 | `CMatrix m = LookBasis(a, b); g = m;` (slot read, not EAX) | pushed |
| lab14 | `__declspec(noinline) CMatrix Fwd(a, b) { return LookBasis(a, b); }` | pushed |
| lab12 | `static __forceinline CMatrix Fwd(a, b) { return LookBasis(a, b); }`, callers `g = Fwd(a, b)` | **EBX, MATCH** |
| lab13 | lab12 + CamLookAt (CVec4 locals, `and esp`) calling `CMatrix m = Fwd(dir, *up)`, not under inline_depth(0), game thresholds | **LookBasis and CamLookAt MATCH** |
| lab16 V1 | `static __forceinline CVec4 Row3(a, b) { return LookBasis(a, b).row[3]; }` | EBX, the caller reads EAX |
| lab2 | explicit `CMatrix *f(CMatrix *out, ..)` + memcpy, callers pass `&global` | EBX (any parameter position) |
| lab10/11 | the same explicit form called from the aligned CamLookAt | pushed |
| lab9 | 64-byte `struct { float f[16]; }` by value, same body shape: EBX; `__declspec(align(16))` copy of it: pushed; explicit `SA16 *out`: EBX |

So the slot of a by-value 16-aligned result goes to EBX only when the call is written inside an inlined
(`__forceinline`) function that itself returns by value: a plain `return f(..)` forwarder is the clean form. Any
one direct call in the module (harness or final link) pushes the slot for every caller, so the forwarder has to be
used everywhere, and it must really inline (no `#pragma inline_depth(0)` at the call site; the game thresholds
`/d2:"-inlT56 -inlfcsw20"` keep CVec4::Normalise out of line without it, lab13). A 4-aligned struct of the same size
does not need this (lab9), nor does the slot in EAX (CVec4 returns, R3). The forwarder reads the result from the
slot after the call, never through EAX (esc179): all 8 game LookBasis call sites read the slot (`mov esi,ebx`,
`movaps xmm0,[esp+N]`), none EAX, which fits.

**Applied.** include/core/basis.h declares LookBasis/MakeBasis and the forwarders LookBasisCall/MakeBasisCall
(MakeBasis already matched through carbody.cpp's local forwarder, esc44; it moved to the header so that
physics/partdamage's 0x12B390 uses it too). Every call site now uses them: LookBasis 0xBFB50 and CamLookAt 0xBFBE0
MATCH (carstats 11 -> 13); 0x1293D0 98 -> 18, 0x12B390 1348 -> 1311, 0x15F0A0 154 -> 143, 0x15F270 255 -> 217,
0x18E3E0 234 -> 211, 0x159750 229 -> 215 (tryfn variants, old vs new call form); no MATCH lost.

**Open: EBX slot AND an EAX read (0x1318F0).** The game reads ModelPartMatrix's result through EAX with a dead
`add eax,0x30` (esc182: a reference into the returned temporary) and still passes the slot in EBX, from an aligned
frame with two separate 0x40 temporaries. By-value ModelPartMatrix: through the forwarder it keeps EBX and MATCH
but the caller reads the slot (24 vs 14 for the explicit-out form); `CVec4 f() { return ModelPartMatrix(p).row[3]; }`
(lab16 V1's shape) gives EAX + EBX but its temporaries cost PartProbeExtents 0x131780 its EBX `out` (94; `__m128`
return: 33); a void forceinline helper `*dst = ModelPartMatrix(p).row[3]` pushes the slot (44). All reverted; the
explicit `CMatrix *ModelPartMatrix(CMatrix *out, int)` form (14) stays.

## esc234: render2d/sprites: an earlier int copy of `p->y` flips the y half of a later `*p * *q`

SetupAnchoredRect 0x1C32C0 was at score 2 (esc224) with every instruction in place except the y product: the game
loads pivot.y and multiplies by size.y (`movss xmm0,[ecx+4]; mulss xmm0,[eax+4]`), ours the other way round, while
the x half matched. Source operand order had no effect (`*pivot * *size`, `*size * *pivot`, an asymmetric
`r.y = b.y * a.y` helper, a pointer-taking helper: all 2): VC orders the two memory operands of a commutative
float op by its own value numbering, not by the source. What flipped it was the statement before: the pivot copy
into m_28/m_2C was written as two int copies, `*(int *)&m_28 = *(const int *)pivot; *((int *)&m_28 + 1) =
*((const int *)pivot + 1);`. The second one creates the `pivot+4` leaf early, and a leaf seen before goes to the
memory-operand side of the later `mulss`. Writing the copy as one struct copy, `*(CVec2 *)&m_28 = *pivot;` (the
same two `mov edi,[ecx]` / `mov edi,[ecx+4]` pairs in the output), creates no float leaf and the function MATCHes.

Lab (build/agent_esc234/lab1.cpp, plain /O2 compile, `o->pos = *a * *b`): with nothing before, both halves load
`a` first, also when the source says `*b * *a` (f1, f8); an int copy of `a[1]` (f2) or a float read of `a->y` (f5)
before it makes only the y half load `b` first; an int copy of `a[0]` (f3) or of `b[1]` (f4) changes nothing.

Rule: when one component of a CVec2 product/sum loads its operands in the other order than the game and no
source operand order moves it, look for an earlier read of that component's address (an int/raw copy of the same
pointer's `+4`, a float read of `p->y`) and make it a struct copy (or drop it) — or, in reverse, add one where the
game flips. Not the cause in DrawFeIconAnchored 0x1C4510 / DrawFeIcon 0x1C4320 / DrawFeCellFitB 0x1C3750 (their
flipped component follows an earlier operator* over the same struct member, which the source needs; a forceinline
SetupRect-like placement helper with pointer or reference params did not change it: 34-45).

Also found: FeDrawAnchoredRect 0x1C35B0 keeps no separate `x` (pos.x is stored before the cell callback and
reloaded after it) and advances the row's cell base by `cols` after the inner loop (`add [ebp+0xc], esi` with
esi = cols*12, executed even when the inner loop is skipped: `cells[base + c]` with `base += cols`); the game's
block shape, the rest is register roles (ctx EDI vs ours ESI).

## esc235: C_vt_003AB500 (row widget): a dead CVec2 for top-of-frame bools, R11 through the driver

Whole-TU session on src/frontend/widgets/postevent.cpp (37/61 at start).

1. **Plain locals at the top of a W-class EBP frame = CONV_ALIGN_OBJ().** Func_E5270 0xE5270: the game has
   `push ebp; mov ebp,esp; sub esp,0x14` (no `and esp`) with the two bools passed by address at [ebp-4] / [ebp-8]
   and the spilled flag/spr/textId below them, and pushes the bools to 0xE4990 as dwords. An
   `__declspec(align(8))` {b,a} pair struct reproduced the EBP frame but placed the pair under the spills (frame
   0x1c, 16 stack-slot rows); align(4), an int pair, a union with a double, plain bools, and plain bools +
   CONV_ALIGN_NEED (a double) all compiled an ESP frame (93). Plain bools + CONV_ALIGN_OBJ() (a dead CVec2: the
   function's own aligned object, but no slot) gives the EBP frame with the bools on top: MATCH (with the
   `spr2 = 0; if (D4D) spr2 = ..; if (!spr2) {..} else E4990(..)` arm order of esc202's 0xE6200). The old note's
   blame (callee conventions of 0xE4340/0xE4410) was stale: both had matched since esc196.
2. **R11 is transitive through the harness driver.** Func_E47B0 0xE47B0 (game uv=EAX, index=ECX, this=EDX,
   slot on the stack, ret 4, frame 0x1c) built with uv on the stack (ret 8, frame 0x18), and esc224 found every
   declaration order equal (42): a body/context cause. The driver's ProviderE47B0 (ALIGN_PROVIDER) was called
   from AlignedHelper (FE_ALIGNED_FRAME), so the aligned object two levels up limited it to two register params.
   Moving the provider call into HarnessEntry: 42 -> 38; also calling it from E6F60 (the game's only caller, an
   `and esp,-16` body) through a `static __forceinline` wrapper (esc44) with no aligned object: 15, ret 4 and the
   game's 0x1c frame (the extra unused [ebp-4] slot follows the third register param). Either half alone is not
   enough. Left: the three scratch registers are rotated (ours this=ECX, index=EAX, uv=EDX); a free __stdcall
   form in two declaration orders kept uv in EDX.
3. **A materialised null arm (`xor eax,eax; jmp`) = an inline helper with `if (!p) return 0;`.** Func_E4A30's
   inlined CGt2dFrame::AddChild: the free-list take written as its own `__forceinline` helper returning 0 early
   (FeBlockTake) gives the game's null arm (85 -> 71); an if/else null arm inside one function folds it away.
4. CONV_ALIGN16_OBJ() at the top of Func_E7640 0xE7640 gives the game's `and esp,-16` (205 -> 184); in a static
   inline helper the dead CVec4 vanished (205). The game's mode test is a switch lowering with case 0 explicit
   (`sub ecx,0; je C0; dec ecx; je C1; dec ecx; jne C0`, C0 = default, placed last); every switch source order
   compiled the same (184, MSVC reorders cases), an if/else-if chain scored 161.

## esc237: render2d/batch2d (2D library) round 3: two store-order (alias) causes

Whole-TU session on src/cg1/render2d/batch2d.cpp: 22 -> 25 of 35 (+0x1C58A0 CFeCamera::SetupScaled,
+0x1C7C90 Draw2DStrip, +0x1C7710 Draw2DTexturedStrip); no match lost (progress.py render2d/batch2d). Both causes are
about what VC's optimizer believes a store may alias; the scheduler then keeps or moves the stores and loads
around it. The esc234 rule (an earlier component read flips one half of a later CVec2 product) was checked on
the TU's flipped-operand functions (Draw2DPool 0x1C6500, DrawFeColouredQuad 0x1C7EC0): no such earlier read there.

1. **`CONV_STACK(p)` takes `&p`, so every store through a pointer may write `p` itself.** SetupScaled 0x1C58A0
   (score 16, the game's Setup twin 0x1C57C0 MATCHes from the same statements) stored the owner/flag fields
   (+0x30/+0x34) after the invSize.y copy; the game interleaves them between the .x and .y copies, as Setup does.
   The only difference from Setup was `CONV_STACK(out)` (Setup's `out` is a register param). With `&out` escaped
   into the pin pointer, a store through `out` may overwrite `out`, and VC keeps the stores that use `out` as
   their base ahead of such a store; `CONV_STACK_ASM(out)` (the dead `__asm mov eax, out` pin, include/core/conv.h)
   keeps `out` on the stack without taking its address: 16 -> MATCH. An `int`-typed owner store with
   CONV_STACK(out) stays at 16 (the alias is not type-based); dropping the pin entirely moves `out` into a register
   (54). Not the cause in Draw2DFlatRects 0x1C75C0 / Draw2DStrip 0x1C7C90 (origin/count pins: unchanged).
   Rule: when a pinned pointer param is the base of several stores and the game orders those stores differently,
   pin it with CONV_STACK_ASM instead of CONV_STACK. src/ has 506 CONV_STACK uses in 106 files: a cheap sweep
   for NONMATCHING functions whose diff is a store order.
2. **A struct copy between two elements of the same global array, `a[i] = a[i - 1]`, lets VC disambiguate every
   load from every store (same symbol, constant distance) and hoist the last load above the previous store; the
   game kept every load after the store before it, which is what a copy through a named pointer gives:**
   `const C2DVertex *prev = &g_2dVerts[used - 1]; g_2dVerts[used] = *prev;`. Draw2DStrip 0x1C7C90 6 -> MATCH,
   Draw2DTexturedStrip 0x1C7710 6 -> MATCH (the last `mov edx,[edx+0x14]` now follows the `[+0x10]` store),
   DrawFeColouredQuad 0x1C7EC0 72 -> 60. memcpy and `C2DVertex *d = &g_2dVerts[used]; *d = d[-1];` stayed at 6
   (and esc156's `j[0] = j[-1]` was worse): the source side must be a separate pointer variable. Look for it
   wherever a game copy loop of load/store pairs has one load scheduled a slot early in ours.

Also measured (not applied, merge items): DrawFeColouredQuad 0x1C7EC0 declared `(origin, corners, count,
colours)` (corners stays the EAX register param, the stack order is unchanged) gives the game's origin-first
`addss` in the join and loop x (60 -> 54, both in-TU callers 0x1C6020/0x1C61A0 kept), the same declaration-order
effect as Draw2DStrip/Draw2DTexturedStrip (esc205/esc209); the callers in six other TUs must swap with it.
CFeTexDict::Alloc 0x1C6850 MATCHes in this harness as `Alloc(int layer, int parent)` (attempt log 15/16, a
definition-only swap, so it needs the declaration and every call site).

## esc236: C_vt_003AB4D0 (picker): driver escapes alias, R11 forwarders down a chain

Whole-TU session on src/frontend/widgets/satnav.cpp (19 -> 20/45; report build/reports/esc236.txt).

1. **A driver escape of a write-only global is unfaithful.** 0xDD850 stores 0 to g_fe4A1D68 (0x4A1D68; the only
   game reference). The driver listed `&g_fe4A1D68` in g_drvEscapeDD850, so c2 had to assume `this+0x252` might
   be that float and kept the store above the loop guard `cmp word [esi+0x252],dx`; the game stores between the
   compare and the `jbe`. Without the escape: 12 -> 6. Escape only globals whose reads would otherwise fold.
2. **M5 holds for a stack parameter.** The last 6: game `movss xmm0,[ebp+8]; addss xmm0,[esi+0x70c]` (dt
   first). `dt + timer`, `timer + dt`, `timer += dt`, `v = dt; v += timer`, `dt += timer; timer = dt`, a copy
   local, a second lvalue form (23), an early return: all load the timer first. `*(MATCH_VOLATILE float *)&dt
   + timer`: MATCH.
3. **R11 forwarders reach down a chain.** E1F10 -> E0250 -> E0740. The game: E0250 `push ebx; mov ebx,[ebp+8]`
   (this on the stack, dt XMM0, ret 4), E0740 this=EBX direct. Ours: E0740's this on the stack, E0250 this=ESI.
   Moving the CVec2 locals of E0250, E1F10 or Slot0's CVec4 into `__forceinline` helpers changed nothing, and
   neither did a const g_layoutBoxes storage. Calling E0740 from E0250 through `static __forceinline void
   PickE0740(w) { w->Func_E0740(); }` gave E0740 EBX direct (300 -> 281) and E0250 the game's EBX home; the same
   forwarder for E1F10's call of E0250 plus CONV_STACK_THIS() and a new local for `timer - start` (reassigning
   dt kept dt on the stack: ret 8) gave the game's split (101 -> 54). The driver's extra CallE0250/CallE0740
   sites (the game has one caller each) were dropped first (E1F10 134 -> 123).
4. **`q = CVec2(q.x + w, q.y)`**: the game builds the temporary at [ebp-0x14]/[ebp-0x10] and copies it as two
   dwords into q's own slot before passing &q; a second named CVec2 v skipped the copy (54 -> 41).
5. FeSlotSlideFrom 0xD6980 is callee-pop (`ret 4`) in the game; a free function built caller-pop (`add esp,0x14`
   merged at the call sites). `__stdcall`: E0250 41 -> 36, E0080, DF960, D6980 each -3/-4.
6. Left in E0250 (36): `u * kPickScale` and `q.x + w` load in the other order (game: the spilled u / q.x
   first). `*(MATCH_VOLATILE float *)&q.x + w` gives 17 but not a MATCH, so it is not kept; for u, `k * u`,
   `u *= k`, `ClampF() * k`, a reference and a volatile read (43) all fail.

## The source file split and link order decide a caller's call order (demo_ltcg main, ground truth)

Found on `build/xdk_test_titles/demo_ltcg` (our own LTCG test title, so the real sources and link order are known;
2026-10-22). decompdecomp's agents spent ~200 attempts on its `main()` (0x117F0) with the whole unit in one .cpp.
Their C was right; the file layout was what they could not reproduce.

- `total += RunFrame(1.0f / 60.0f) + ScoreA(i) + ScoreB(total);` The original calls RunFrame, ScoreA, ScoreB (in
  source order) and keeps RunFrame's result in EDX across ScoreA (0x11830-0x11858). The mismatching builds call
  ScoreA, ScoreB, RunFrame, or ScoreA, RunFrame, ScoreB, and hold the partial sum in EDI. That is 104-105 of 112
  instructions.
- The real sources (math, logic, ltcgx, main.cpp; logic.cpp defines ScoreA/ScoreB at its top) were linked
  harness-style (DLL, /NODEFAULTLIB, /FORCE:UNRESOLVED, a HarnessEntry calling main):
  - In the original order, main.cpp last: 112/112.
  - main.cpp first: 104.
  - All four files #included into one .cpp, in any of three orders: 104-105.
  - ScoreA/ScoreB moved into their own file:
    - linked before the rest (in one file with main): 112;
    - linked after it: 104.
- The project's own unit gives 112 as three files: ScoreA/ScoreB, then everything up to 0x11640, then SpawnParticles,
  RunFrame and main. It also gives 112 as two files: ScoreA/ScoreB at the top of the first, and the main file last.
  - Linking the main file first, or keeping it in one file with the rest: 104-105.
  - Every other function still matches in that layout.
  - Two more changes were needed:
    - main lost its three unused `int` parameters, which went from 104 to 105 once the files were split;
    - SpawnParticles and RunFrame became `static`.
- Not causes (each tested with no change):
  - the names (the real sources renamed to `func_<va>`: 112 / 104, the same as before);
  - the harness driver's extra unused function;
  - the non-/GL XDK stand-ins and support.lib;
  - where the data is defined (g_particles and g_timeScale in their own file, before or after);
  - main's statement shapes;
  - literal versus global float constants in RunFrame;
  - Clampf's parameter order.
- Lesson: when a caller's call order or result homes won't match and every callee matches, the original's split
  into source files and its link order are candidates. One unit per .cpp can't express them. In this harness, a
  function's file and the object order of its callers' and callees' files are part of the context.
- The fork's xbox branch now has this (2026-10-22):
  - A unit's code can also live in `src/auto/<unit>.<part>.cpp`.
  - Each file is its own /GL object in the harness link, in the order of a `// LINK-ORDER:` line in the unit's source.
  - Through that build, the scratch copy of the project matches 33/33.
- A header can matter too, in the same experiment:
  - The hand-written main part matched only once it had `#include "math.h"`, as the unit's file did.
  - `<stdio.h>` in its place: 105.
  - The XDK's math.h has no pragma beyond `pack`, only declarations and inline overloads.
  - So when moving code into a part, keep the includes it had.

## esc321: SIB base/index order follows CSE, not the address form (2026-11-02)

The esc316 "skip class" (five rows whose only difference is `[a+b+d]` vs `[b+a+d]`) was probed with one-factor labs
(research/esc321_sib/cse_order.cpp; scratch labs build/agent_esc321/lab1..lab5.cpp). Pointer operand = a field of
`this` (`m_pose`), index = an int found by a search loop. What decides the order:

- A **named pointer local** (`P *pose = m_pose; pose->st[i]`) is the *index*: `[i + pose]` (lab1 L1-L8: declaration
  order of pose/i/model, member array vs byte-pointer form, break vs no-break loop, i from a global: all the same).
- The **same field read again** (`m_pose->st[i]`) that the optimiser CSEs into the earlier load's register is the
  *base*: `[pose + i]`, with the same instructions otherwise (lab1 L9/LA/LB, cse_order `Cse`).
- MSVC only CSEs it if the first load sits in an IR block with **no store before it in that block**: a store through
  the pointer earlier in the same block makes every later read a fresh reload (`Kill`). An `if`, a `goto L; L:` or a
  **static inline helper holding the stores** starts a new block and the CSE (and the base order) comes back (`Br`,
  `Lbl`, `Inl`). Dead loads (`(void)m_pose;`, unused locals) count for nothing. A store in the *same* block as the
  read also blocks it; put the store in an inline helper and pass the read as its argument (0x1298B0 `SetPartH`).
- A **fresh reload** (not CSE'd) is the base when the function has no earlier load of the field (R1), the index when an
  earlier load before the enclosing `if` was killed by a call (R2, R9), and the base again when that earlier load is
  inside the arm (R8). This is the same family as esc46_sib's branch-context finding (0x119C00); no code-neutral
  rewrite of the two-level condition flips it (lab5: body pointer locals, `k = i` copies, indexed store, x local,
  early return: all `[ps + i]`).

Applied: **0x1298B0 5 -> 2**: the two `mats[35/34].y` stores in `SetFlapY(this, y)` (block boundary), the first
block's state/height reads through `m_pose`/`m_model` (CSE'd into EDI/EAX as in the game) and the height store in
`SetPartH(m_pose, off, model-read * ratio)`. Left: the 0x7B0 lea of both blocks (m_model reloaded after the store;
game `[m_model + off]`, ours `[off + m_model]`; reference locals, MulM/MulM2 helpers, `0x7B0 + off`, an mm local
tried). Not moved, with the factors ruled out: 0x12BEB0 (fresh reload wanted index-first: explicit loop, inline
state accessor, pose local after idx, `j = idx`, `idx;` then assign, CPartFx-typed field, result-local search
helper, dead earlier loads; all 1 or worse), 0x119C00 (label before the loop, x local, ps call in place; all 1),
0xE6F60 (v60/v64 named locals with the other operand a load, both orders; all 1: v60 is the CSE generator there).

## foldaudit.py: folded and split harness callees (esc330, 2026-11-02)

esc326 (0x74C60: three virtual Release stand-ins with no definition) and esc328 (0x71000: two stand-ins with the body
`{ g_ssClob(); }`) found the same hidden cost: two DIFFERENT game callees or globals map to ONE address in our
harness DLL. Undefined symbols all land at the image base under `/FORCE:UNRESOLVED`; identical stand-in bodies are
merged by the linker's identical-COMDAT folding (the map then lists several symbols at one address). The harness masks
image addresses and only checks the mapping is 1:1 (`mapping_conflicts`), and only *prints* the conflict when every
instruction already agrees, so in a near-miss it is invisible; `harness.score` still charges SCORE_MAPPING (2) per
conflict string.

`python tools/foldaudit.py [--tu S ..] [--va 0x.. ..] [--kind FOLD|SPLIT] [--min-conf hi] [-v]` reads the last
harness builds progress.py left (no compile; ~80 s tree-wide), aligns each NONMATCHING function exactly as
`harness.score` does (its Levenshtein traceback; difflib above 600k cells) and collects the (game, ours) address pairs
of the aligned zero-cost rows, split into CALL (call/jmp targets) and DATA. It writes build/reports/foldaudit.tsv:
`FOLD` = several game addresses -> one of ours, flagged `unres` (ours is in the /FORCE:UNRESOLVED range: define the
symbol), `icf` (our map has several symbols at that address: give the stand-ins distinct bodies) or `-` (one of our
symbols really stands for two game objects: a wrong callee/global, or alignment noise); `SPLIT` = one game address ->
several of ours (a pool literal the game shares that we emit twice, `g_k3B168C` next to `__real@3f800000`, is the
common one; original vtables reused by several classes are skipped as in mapping_conflicts). `conf hi` = each folded
member maps only to that address (lo rows are mostly two different `call`s aligned against each other in a heavily
different function). Both sides are named (symbols.csv, nearest symbol + offset for data; every map symbol at ours).
The score column is harness.score's (mapping penalty included); `other` counts the rows differing beyond registers.

First run: 964 NONMATCHING functions, 186 hi findings in 124 functions (FOLD/CALL icf 34, unres 23, `-` 8;
FOLD/DATA unres 25, icf 1, `-` 33; SPLIT/CALL 26, SPLIT/DATA 36). Fixed (harness only, no MATCH lost in the TU):
0x17F7E0 (9 unresolved effect-pass callees), 0x21790 13 -> 11, 0xFC710 (DirtySock Voip* in a new .voip.nogl.cpp),
0x141D0 18 -> 12 (g_vecX/Y/Z/Origin), 0xBEC10 49 -> 45, 0xBCBA0 56 -> 52, 0x149B30 54 -> 52, 0xA86D0 77 -> 75,
0x4AE40 108 -> 106, 0x27DE0 271 -> 257, 0x284E0 190 -> 176, 0x2B690 90 -> 88 (shared onlinemodeglobals.v02.standins.h),
0x1B58E0 256 -> 254, 0x1A9C50 221 -> 215, 0x1AE340 278 -> 249, 0x1AE6F0 409 -> 401, 0xE4E10 198 -> 194,
0x1891F0 289 -> 279, 0xD9860 136 -> 134. tools/harness.py's CRT helper stubs (`_allmul`, `_alldiv`, ... all
`ret 16`) now differ too.

**How to unfold: change the sink ADDRESS, not the arithmetic.** In entitymgr.world.cpp, `g_wdB = (int)this + 1` in
the ResetAll stand-in (to separate it from ResetAIDriver/Construct) changed the *caller* 0x1A9C50's code (221 -> 299,
frame `sub esp,0x24` -> `0x14`; `+ 2` in ResetAIDriver 325; `__declspec(noinline)` did not restore it, so it is not
inlining). The same separation through a different sink global (`g_wdD = (int)this`) gave 221 -> 219 with nothing else
moving. A stand-in's body (its register use) feeds the caller's LTCG code generation; its sink address does not.
For a `{ g_fp(); }` body add a constant store to a distinct sink (`g_envFold[k] = 0; g_fp();`). For an unresolved
callee write a definition with the game's shape (a leaf stays a leaf: 0xE4E10's FindTrackIndex/FindVehicleIndex are
table scans; DirtySock/RenderWare/XDK go in a `.nogl.cpp`); for unresolved data, a dynamic-init const
(`const CVec4 g_vecX = CVec4(_mm_set_ps(..))`) keeps LTCG from folding the value. Leave unresolved data alone where
the driver records that defining it cost (netsession.drv.cpp g_net478928/468924/g_timeStep).

**esc335 follow-up (2026-11-02).**
- *Stale caseN.obj hide unresolved symbols from a relink.* esc333 saw flow/crasheventtitle's 0x66C40 call 0x10000000 while
  "a relink without /FORCE:UNRESOLVED succeeds". The calls are real unresolved symbols (19: SetState, FindState,
  FindEvent, CgsIDFromString, Func_74940, g_widgetMgr, g_eventRequest, ...; crasheventtitle.drv.cpp has
  `// HARNESS-LINK: /FORCE:UNRESOLVED`, which resolves every one to the image base). The relink globbed `case*.obj` in
  build/harness/src__frontend__flow__crasheventtitle/, which still holds a case2.obj from 2026-10-31 (an older, larger file
  set: harness.py never deletes surplus objects) that defines them. harness.py links only the objects of the current
  file set, so its build is right; only scratch relinks are fooled. build/agent_esc335/unres.py links exactly
  `progress.tu_files` many caseN.obj (race/incamerastate: 2 "unresolved" by the glob, 20 really). foldaudit reads the
  dll/map and is not affected.
- *SPLIT/DATA pool rows: one form per constant per function.* The game's float reads come from exactly one address
  per value in a function, so either every use is the literal (pool, `__real@`) or every use is the g_k object:
  0x109560 `1.0f / Sqrt` next to two `g_k3B168C[0]` reads (8 -> 6), 0x17FFF0 0.8 = the named .rdata object 0x3A5600
  (outside the pool 0x3B1684-0x3B2354, so g_k3A5600 in both uses) and 0.5 = pool 0x3B1684 (literal in both uses;
  g_k everywhere and literals everywhere scored the same 36, from 40). Where the SPLIT row's two values differ
  (0xEFC60 `1.0 | 12.0`, 0x82350 `1.0 | 32.0`, 0x585B0 `0.5 | 7.0`) it is alignment noise of a scheduling/slot
  difference, not a constant problem: 0xEFC60 was slot sharing (two SetImage calls, each needing its own block-scoped
  size/pivot/pos: 78 -> MATCH).
- Unresolved 2D-library callees/globals defined (render/textsprites 0xF7C20 1030 -> 1001, 0xF6DC0 1355 -> 1324; render/flarevertices
  0xF8B90 746 -> 706; frontend/render/boxsprite 0xF9CE0 1245 -> 1186; race/playerflow 0x1674B0 502 -> 494; flow/twoplayer 0x6BC40
  678 -> 651; C_vt_003A9398 0x168380 1088 -> 1080, data only). Defining C_vt_003AB4C8's 8 unresolved symbols changed
  no score (reverted).

## esc334: global counter reads, inline-call evaluation order, early field stores (2026-11-02)

- **Read the global, not a local copy, where the game reloads it.** 0x1C7EC0 DrawFeColouredQuad: the game loads
  g_2dBatchCount at the loop top (`mov ecx,[0x4a1b9c]; cmp ecx,0x100`) and again right after the flush arm's
  `mov [0x4a1b9c],2`, and loads it after the join's colour store. The source had `unsigned used = g_2dBatchCount;`
  refreshed after every update; MSVC forwards the local and the reloads disappear (45). Reading the global in the
  loop test, in `&g_2dVerts[g_2dBatchCount]` and in the first `n = MinU(count, 256 - g_2dBatchCount)` gives every
  reload: 45 -> 2. Keeping `used` for any one of them (end of the loop, or n) gives 114: one surviving local
  re-homes the whole loop. Compare the game first: 0x1C81C0 in the same TU keeps the count in ESI and does need the
  local. The 2 left: the game advances colours (`add esi,0x10`) before v; every source order that emits that
  order moves colours to EBX (10-11).
- **An inline helper call is evaluated before the rest of its expression.** 0xE6B70: the game computes
  `ref = m_00->size.x + m_00->pos.x` before the centre `m_10[0]->size.x * 0.5f + pos.x` of `a = centre - ref`,
  but the plain expression (and a `ref` local, which is sunk) evaluates the deeper left operand first.
  `centre - FeRightEdge(m_00)` with a static inline helper gives the game's order (37 -> 33). Use the helper in the
  one operand the game evaluates out of order; the second argument, whose order already matched, stays plain.
- **An early field store the game repeats as a re-read is real.** 0x27250 OnRacerResult: the game clears
  bar->m_full (`mov [eax+0x50],dl`) right after SetRaceResult and then tests m_full (re-read from memory, because
  the store went through a different pointer). The old source cleared m_full at the end with m_55: a behaviour bug.
  With the store moved, an `opp` local for both arms (no reload inside an arm) and `fill <= 0.0f` for the
  game's `comiss 0,fill; jb`: 46 -> 20.
- Regressions noted, not fixed: 0x4BFC0 CB3HUDBoostBar::Init scores 42 where the same function source scored 25
  on 2026-10-18 (byte store of the message level now emitted after spr/next); something in the TU context changed
  in between (include/hud/hudwidget.h 11-01, the drv/flames stand-ins 11-02 are candidates). Solved in esc336
  (below): esc230's forceinline CreateNode view.

## esc336: score regressions bisected (esc305 un-escapes, esc230 forceinline view) (2026-11-02)

A tree-wide scoreall in the evening vs the morning's (build/reports/scores_1102am.tsv) showed 14 NONMATCHING
functions worse. `python tools/scorebisect.py <good> tu:va ...` bisects first-parent commits per TU with the
CURRENT tools/harness.py on each commit's src/include/harness/config (`git archive` into a scratch tree,
`B3_SRC_ROOT`), on the same file set as build/scoreall.py, so tool changes drop out and only source changes are
bisected (~7 steps x 35-90 s per TU, four TUs in parallel; no worktrees, no checkout).

- 12 of the 13 bisected regressions are esc305 (60336c74), which removed driver escapes of DIRECT-RW globals
  (loaded and stored directly by the game, address never taken) and was checked only against MATCH losses.
  Re-escaping restored the morning score in every one: 0x2EF90 142 -> 56 (g_blurTune, g_blurEffectsOn),
  0x7C210 571 -> 535, 0x116520 123 -> 88, 0x18EF10 54 -> 20 (g_hudTagHeight), 0xB7E60 278 -> 245,
  0x137F50 21 -> 6 and 0x13B480 954 -> 931 (g_valueDB), 0xECB60 93 -> 80, 0xC9460 76 -> 63, 0x13EA20 241 -> 232,
  0x33740 639 -> 630, 0x1888F0 228 -> 225. The escape stands for the reads and writes in the TUs the harness
  doesn't build, not for address-taking: an un-escaped global that only this TU's functions touch lets LTCG
  schedule (and keep in registers) loads and stores the real program can't. DIRECT-RW is therefore a hint, not a
  rule: un-escape only where the TU's NONMATCHING scores do not get worse (scoreall/harness --score all before
  and after), not just where no MATCH is lost.
- Escapes trade between functions of one TU. 0xC9460 wanted 12 g_fe_5707xx escaped, but g_fe_570798 alone costs
  0xC8F10 17 -> 25: escape the other 6 it reads (63 and 17). In C_vt_003AB4D0, g_fe4A1D50 escaped gives 0xDAED0
  456 -> 449 but 0xDB4E0 1409 -> 1437 (esc305 had made 0xDB4E0 better by 33), so it stays un-escaped.
- 0x4BFC0 CB3HUDBoostBar::Init 42 -> 25 (bisected over 373 commits to esc230, 2f3b56ba): esc230 turned
  CSpriteLayer::CreateNode(const CVec2 &, const CVec2 &, const CVec4 &) into a `__forceinline` view that calls
  CGt2dFrame::AddChildAt(&pos, &scale, &colour) (final-link trap fix). The extra inline level moved the byte store
  of the message level after the spr/next stores in five inlined InitBoostMsg blocks. Calling
  `((CGt2dFrame *)layer)->AddChildAt(&m_slidePos, &m_root->size, &white2)` directly restores 25 (the scratch tree
  with the out-of-line reference CreateNode also gives 25). Same family as esc230's own SetImage/SetText note:
  a forceinline reference-to-pointer forwarder view is not neutral for its caller; call the real member.
- 0x4DA90 HudResetSigns 154 -> 200 is esc309's behaviour fix (six zero stores the draft missed): kept.

## esc346: xmmclobber.py (callee clobber sets, game vs our stand-ins)

`python tools/xmmclobber.py [--tu S ..] [--va 0x.. ..] [--callee 0x..] [--gp] [--lib] [--top N] [--all]` (~8 s
tree-wide, no compile; reads build/progress.json and the last harness builds build/harness/src__*/case.dll +
case.map, as fieldcheck.py). For every NONMATCHING target it pairs the game caller's direct callees with our
build's (by name, then the leftovers by order of first appearance), computes each callee's transitive write set
over XMM0-7 + EAX/ECX/EDX (capstone regs_access over the body, plus its direct callees; an indirect call, a callee
outside the LTCG regions or a cycle = ALL), and the XMM1-7 registers the caller keeps live across each call
(read after the call before written, straight-line to the next branch). Output build/reports/xmmclobber.tsv:
verdict FEWER (our stand-in writes fewer XMM than the game's callee), MORE (writes more: usually an opaque g_fp()
stand-in for an LTCG-known leaf), `!` when the caller's live-across count differs in the predicted direction.
Callees outside the LTCG regions are dropped (verdict LIB, `--lib` keeps them).

**Evidence that LTCG tracks exact XMM write sets.** Over all 22,357 direct call sites in the game's LTCG regions,
82 callees have an XMM1-7 value live across one of their calls; for 80 the register is outside the callee's
computed write set (e.g. 0x13C60 dot product writes XMM0-2, callers keep XMM3+; 0x1A4540 with fsin/fcos keeps
XMM6 live in its caller), and the 2 exceptions (0x53AA0, 0x1E94C0) are ALL only by the tool's conservative rule
(an indirect call inside). So the game's register allocation around a call follows the callee's real set, and
x87 transcendentals in the callee do not make it opaque. Scratch: build/agent_esc346/live.py.

**What fixing the rows gives (esc346, 11 stand-ins tried).** Making a stand-in's set equal to the game's is
neutral most of the time (vehiclemodel Func_10A960 +XMM1, corona CTrail::AddPoint +XMM5, surfaces Clear, traffic/trafficvehicle
Clear: 0 change; surfaces VelocityAt +XMM3/4: 0x113960 -19 / 0x1121f0 +20). Kept wins: trafficmodels ParamAt
0x19E160 g_fp2() -> CLOB_XMM1/2/ECX/EDX: 0x1A6070 287 -> 256; C_vt_003AB500 CSfxPlayer cues plain -> opaque call
(the game's call 0x141010 = ALL): 0xE8BC0 1293 -> 1272; playercarrumble VelocityAt +XMM3/4: 0x11AEF0 400 -> 392;
ai/aiavoidance CRoadSeg::Point and C_vt_003AB4D0 GetTrackValue -3 each. Losses: replacing an opaque call by register-only
clobbers drops its "any global may change" effect, which callers of a game callee that WRITES memory need:
SUiPanel::Init 0x1C0520 (TU +62) and SetupTextBox 0x1C2790 (0xC2FC0 187 -> 204), both reverted. So a MORE row is
only fixable when the game callee is a non-writing leaf (standinaudit --leaf `nowrite`); a FEWER row whose game set
is ALL wants an opaque call (CALLS-PLAIN, esc172). A `!` live-across difference often comes from a hoisted
constant (0x1A6B40 keeps a zero in XMM2 from before the call; ours rematerialises it) rather than the clobber set.

**esc344's BlendEnvSun is not a clobber-set case.** The game's SinCosVec2 0x486E0 writes only XMM0 (x87 fsin/fcos,
movss through a stack slot); the game spills `extra` at 0x189CDE because it reuses XMM2 for the deg->rad constant
0x3A1248 before the call, not because the callee clobbers XMM2. The tool lists the LEAF_CLOBBER stand-in as MORE
(ALL vs XMM0). esc344's 67 -> 13 came from something else LEAF_CLOBBER changes (it makes the stand-in non-trivial
to schedule around); do not generalise it as "LEAF_CLOBBER every leaf".

Single-register clobber macros CLOB_XMM0()..CLOB_XMM7(), CLOB_ECX(), CLOB_EDX() are in harness/common/leafclob.h
(compose exactly the game_set column).

## unresaudit.py: unresolved symbols in harness links (esc350, 2026-11-03)

`python tools/unresaudit.py [tu-substr ...] [--jobs 6] [--live] [--va 0x..]` -> build/reports/unresaudit.tsv
(~1 min tree-wide at 8 jobs; a filtered run replaces only its TUs' rows). Under `// HARNESS-LINK: /FORCE:UNRESOLVED`
(108 harness files) an unresolved symbol links to the image base 0x10000000 and LTCG compiles the call as an opaque
cdecl external call: register params of the real callee go on the stack, a leaf's preserved registers are not known,
and all such symbols share one address (mapping penalties in the score). The tool relinks only the TU's current
caseN.obj (stale objects from older, larger file sets stay in build/harness/ and hid symbols from esc333's scratch
relinks, esc335), with no recompiling: link A (/OPT:NOREF) gives the unresolved list and every definition in the file
set; link B (the harness's own flags) gives each unresolved symbol its own stub (`/ALTERNATENAME:sym=_unres_N` to a
non-/GL stub object) so every reference left after LTCG inlining is attributed to the function containing it.
Columns: class MANGLE (the file set defines the same qualified name with another decoration; detail = class/struct,
const, callconv, linkage, types), MANGLE-X (only another src TU defines that name, decorated differently), MISSING
(hint = TUs whose file sets define it, `(src)` = that TU's own source); kind CODE/DATA; live (referenced in the built
code after LTCG); nonmatching/matching (the TU's targets that reference it), other (stand-ins, drivers); game_conv
(the game callee's convention from convprobe, and LEAF).

First tree-wide run (2026-11-03, 522 TUs): 437 rows in 52 TUs; MANGLE 2 (both DATA), MANGLE-X 0, MISSING CODE live
118 / dead 90, MISSING DATA live 127 / dead 100. Declarations agree tree-wide apart from the two MANGLE rows
(render/lensflare's g_playerCar: include/fx/effectsmanager.h says `class CCarEntity;`, every other header `struct`; shadow's
harness `unsigned long` vs src RwUInt32 = unsigned int). After esc350: 391 rows, CODE live 98, DATA live 103.

**What a fix gives (esc350, 13 TUs).** An unresolved callee whose game convention is all-stack and non-leaf
(RwCameraEndUpdate 0x1D9280, the CRT _stricmp, CSfxPlayer::Func_141700) is already what /FORCE gives: defining it
was neutral every time (radialblur, C_vt_003AB578, surfaces). Defining unresolved DATA was neutral or -2 (render/buttonsprite
0xF2570 495 -> 493, render2d/sprites, loadscreen, render/lensflare g_frameTime, C_vt_003AB538). The wins are callees with a
register convention or a leaf body: C_vt_003ABF1C 0x8C920 607 -> 585 (five callees: CFeFade::Reset this=EAX,
SetText EAX/ECX + stack, Open, Func_D4700 EDX + stack, Refresh EDI; all five call sites now as the game's),
race/incamerastate 0x168380 1080 -> 1045 (TestFlag ESI/ECX, LeaveSubState ESI/EDI, SetState EDI + stack, Setup,
Start, StartTakeLoop EDI, ArmTimer leaf, PlayMenuLoop), C_vt_003AB538 0xD0890 906 -> 882 (SetupPanelEx real body,
ESI/ECX/EDX + 3 stack), hud/crashcombo 0x4E450 751 -> 740 (NextEntry and MeasureFontAdvance real leaf bodies:
font=EDI, text=EDX as the game). A leaf stand-in can also cost: audio/trackaudio CFeVoicePool::Acquire (leaf, this=ECX +
stack) as a call-free stand-in took 0x14B600 151 -> 153 (register pressure elsewhere; reverted). So: sort the tsv by
game_conv, take rows with `regs[...]` or LEAF first, and copy an existing stand-in from the TU named in `hint`.
The MANGLE fixes (render/lensflare, shadow) were neutral: both are DATA.

## esc352: standinaudit --conv attribution fixes; float params kept on the stack by `(int)f`

Report build/reports/esc352.txt. esc351 found online_003's SetupFontText stand-in taking `text` in EBX (game
0x1C1B20: this=ESI, font=EAX, height=XMM2, 5 stack args, ret 0x14) with no `--conv` row. The convention
comparison was right; the stand-in -> VA attribution was wrong in three ways:
1. `// 0x1C1B20 CFeSpriteDef::SetupFontText: ...` sat above the static MeasureFontText helper, so the VA went to
   the helper (a false DIFF with no callers) and the real stand-in, whose own line has no address, was NOVA.
2. Only the one line directly above a definition was read: widget_standins.h's `// 0x1C1B20 ...` /
   `// The real body.` block lost the address.
3. decl_vas read only one-line declarations with a trailing `// 0x...`: the class-member form in
   include/frontend/feicons.h (a `// 0x1C1B20 ...` comment block above a two-line declaration inside
   `struct CFeSpriteDef`) was never seen, and members were never keyed `Class::name`.
Fix (tools/standinaudit.py `standin_va`, shared by `--conv` and `--leaf`; tests tools/test_standinaudit.py):
the definition line, the line directly above (any address, as before), then higher lines of the contiguous
`//` block that start with `// 0x`; an address followed by this function's own name wins; an address followed
by the name of ANOTHER function defined in the same file is skipped and given to that function (a `Utf8Sink`
under `// 0x1B2C60 Utf8ToUnicode:` now yields to the Utf8ToUnicode wrapper defined below it, which is the real
stand-in); decl_vas reads comment blocks above (multi-line) declarations, `// 0xA / 0xB` above two adjacent
declarations gives one address each, and members are keyed `Class::name`. NOVA rows now carry nm_callers too
(63 NOVA stand-ins called by a NONMATCHING target, mostly XDK/CRT/RW stubs). Totals before -> after
(same builds): DIFF 1526 -> 1581, SAME 5069 -> 5451, NOVA 7665 -> 6013, INLINED 3675 -> 4761; DIFF with a
NONMATCHING caller 261 -> 281 (57 old DIFF rows were mis-attributed sinks/helpers, 33 new ones were hidden).
Still not covered: a stand-in inside an inactive `#ifdef` block of a shared header shows as INLINED.

Measured stand-in fixes (harness --score all per TU, MATCH counts unchanged):
- A float parameter the stand-in only uses as `(int)f` stays on the STACK: VC compiles the conversion as
  `cvttss2si r, [esp+k]`, a single memory-operand use (R2), so LTCG never gives it an XMM register. Write a
  register use, `(int)(f * f)`, and keep it before the stand-in's opaque call: C_vt_003AB5D8::Init 0xE2880
  height=XMM0 in accountdetails.dob.cpp 0x8F580 838 -> 654, C_vt_003ABE74 0xA9D10 384 -> 379, C_vt_003ABE7C 0x9CB60
  777 -> 770; FormatTime 0x63FD0 seconds=XMM0 in screens/posteventpage 0x88CF0 530 -> 513 (screens/groupboard: 741 -> 747,
  reverted); CVehicle::Func_1204C0 t=XMM0 in score.fold.cpp 6162 -> 6148 (TU).
- A stand-in whose game function calls only a leaf must not call g_fp(): the opaque call clobbers every XMM,
  so callers lose the values the game keeps across it. widgets/recordlist's SetupFontText (height on the stack,
  ret 0x18; esc127 kept it as best) replaced by render2d/sprites's body over a leaf 0x1C0F50: convention SAME,
  TU 3954 -> 3811 (0xE9DA0 601 -> 557, 0xEB5E0 238 -> 142). An XmmBusy2 form (height XMM2) that still called
  g_suClob() scored 4120. C_vt_003AB530: text on the stack (widget_standins.h opt-in FE_FONTTEXT_TEXTSTACK)
  0xC5B20 1224 -> 1129, SetupStyledTextB as render2d/sprites's body 0xC6720 2253 -> 2213.
- Not every convention fix pays: the same game bodies in vehicle/cartags (SetupStyledText/B, conv SAME) cost
  2184 -> 2198, and textpanel_stubs.h's SetupFontText game body cost C_vt_003ABE74's 0xAA2F0 MATCH. Measure
  per TU; keep the comment in the stand-in.
- Scoring pitfall: in Git Bash an environment variable holding an MSVC flag (`XFLAGS=/DFOO`) is path-converted
  when Python starts, so `--flags "$XFLAGS"` silently drops the define; set MSYS_NO_PATHCONV=1 for the whole
  command or toggle the variant in the source.

## esc358: stand-in sink forms that decide register params (2026-11-03)

- The esc333/esc335 `*.fold.cpp` stand-ins outside gameobj/score/playercarrumble (C_vt_003AB5D0, render_004,
  render/flarevertices, render_010, race/playerflow, flow/twoplayer) were all already SAME in `standinaudit --conv`: esc335 wrote them
  from the game shapes. Nothing to fix there.
- A volatile read-modify-write sink (`g_tagSink += (int)this + (int)other;`) takes EAX as its scratch at entry,
  so LTCG moves the register params up to ECX/EDX. A plain store to a distinct sink, or reads through the
  pointers (`g_x = (int)(rects->x + colour->x + origin->x) + count;`, boxsprite.fold.cpp's form), gives the
  game's EAX/ECX: vehicle/cartags CRaceProgress::EitherMet 0x1941C0, CScoreCombo::CurrentEvent 0x19A030,
  Draw2DFlatRects 0x1C75C0 all SAME, 0x18EA50 282 -> 276 (harness/vehicle/cartags.tag.cpp).
- A game callee that never writes a register param does not save it (CVehicleModelSet::UpdateLights 0x18BF70:
  this=ESI, no `push esi`). A stand-in doing `(int)this + 4` writes the register and pushes it; write member
  reads after the calls instead. With the player param loaded at entry this gave EDI (0x1AE340 242 -> 233);
  storing player after the calls gave the game's ESI but 249: keep the better one.
- A `__stdcall` stand-in without PIN_FUNC is still re-conventioned by LTCG: Func_110280 came out bank=EAX until
  CONV_STACK(bank) (0x1A9C50 215 -> 209, 0x1AE340 -> 233 with UpdateLights and DrawResultTags).
- Non-monotone again (esc356): CEnvironment::Update 0x188D70 as a copy of its src body gave the game's this=EBX
  but CB3World::Update 0x1AA720 181 -> 205; UpdateViewBlock unpinned was inlined into a far-off draft (neutral).
- CFlowTimer::Start 0x15D090 (playerflow.drv.cpp): copying the game opening (five stores, switch on mode, this read
  after a call) moved mode ECX -> EAX and `this` to ESI (0x167150 125 -> 120); i170 stays EDX (game ECX) with
  `__asm mov edx` dead asm and an edx:eax-returning call both neutral.
- standinaudit attribution: a placeholder name with an address suffix (`Func_2A140`) now maps to that address
  before prose addresses in the comment line above it (onlinemodeglobals.v02.standins.h cited callers 0x27DE0, ...);
  tools/test_standinaudit.py test_hex_suffix_name_beats_prose_caller.

## constset.py, constdiff.py, deadscan.py, driftnotes.py: constant, dead-copy and drift leads (esc349/esc345, tools in esc360)

esc349 audited the decompdecomp-imported bodies with three scratch scripts; esc360 made them committed, read-only
tools (paths through tools/repo_paths.py, tests in tools/test_constscan.py) and rewrote esc345's drift script.

- `tools/constset.py [VA ..] [--tu S] [--vas-from F.json]`: per NONMATCHING function, the float values its float
  instructions read from absolute addresses, game (.rdata 0x380000-0x3B2360 only) vs our last harness build
  (read-only DLL sections), as value multisets regardless of alignment -> build/reports/constset.tsv
  (game_only / ours_only / count_diff). It is a lead list, not a bug list: of esc349's 31 rows on the imported
  set none was a bug (inlined helpers carry their own constants, `c/128` compiles to `*0.0078125` where the game
  divides by a 128 splat (0x367C0), a `.data` g_k global holds the same value (0x154800)). Rows go stale as
  sources change (esc351: the vehicle/entitytable rows were from old builds): re-run it on current builds first.
  2026-11-03 tree-wide: 125 functions (~1 s, no compile).
- `tools/constdiff.py <rev> [..] | --revs-file F [--va ..] [--changed-only]`: for each FUNCTION body a commit
  changed, float literals / g_k<addr> pool values / integer literals before vs after (git history only). Use it
  after an import or a large rewrite to see whether a constant was dropped (esc349's 35 import commits: 165 bodies
  with a changed constant set, e.g. 0x169D70's dropped AbsInt, restored in esc345; 0xFF270/0x103660 moved 65536 and
  1/65536 between each other).
- `tools/deadscan.py [tu-substr ..] [--va ..] [--kinds all]`: text heuristics for DEAD-COPY (a struct local only
  ever stored into: the 0x2F380 / 0x35A80 behaviour bugs), TAIL-STORE (last use is a member store), BOOLIDX
  (`[(bool)3]`, 0x10EFB0) and, with `--kinds all`, UNUSED. Most rows are fine: 0x135350 (the game copies too,
  rep movsd 0x135462), 0x3D690 (the address escapes), 0x313E0 (a deliberate named store), 0x163630 (Hermite: the
  dead copy is what MATCHes, see its PORT note). 2026-11-03: 8 DEAD-COPY, 9 TAIL-STORE, 0 BOOLIDX.
- `tools/driftnotes.py [--min 5] [--scores F] [--all] [-v]`: NONMATCHING functions whose scores.tsv score is
  worse than the LATEST score their own annotation records. The esc345 script took the minimum of every number
  after `best` or `->` in the annotation and the description below it, so 49 rows were mostly false: a state
  sequence in the description (`0 -> 1 -> 2 -> 4`, 0x175B10), diff-line counts (`diff lines 317 -> 309`, 0xD0890;
  `3401 -> 3372 diff lines`, 0x1434E0), another function's score (`0x15F10 559 -> 557`, `Func_166DA0 costs it
  31 -> 54`), never-landed variants (`measured with /DXBL_POLLAUTH_DRAFT ...: 244 -> 85`, 0x96520; `best score 0
  with header change`, 0x340E0), an older best superseded by a later note (0x509B0 `best score 7` then `(score
  15)`), and above all a scores.tsv older than the note (the escalation that wrote `74 -> 28` ran after the
  scoring run). Now: only the NONMATCHING parenthetical is read; the latest event wins (highest escNNN tag before
  it, then position: notes are sometimes prepended, `(NONMATCHING esc344 68 -> 10: ... best score 68)` 0x53A10);
  unit words, other addresses and unlanded-variant words (would, if, /D, reverted, worse, lost, instead, costs) in
  the same `;` clause drop an event; functions whose TU (src + harness files) is newer than the scores file are
  skipped (`--all` shows them as STALE) and MATCHes too. On 2026-11-03 against the 2026-11-02 18:43 scores.tsv all
  31 remaining rows were STALE (0 live); against the ai/ part of the running scoreall (`--scores
  build/scoreall_partial.json`) 0 rows. Cannot tell: a best measured against a stand-in later made faithful
  (esc345: such a best doesn't count) or a never-landed variant described without one of the marker words.

## esc367: drift list triage; the opaque 1.0 pool read g_k3B168C[0] (2026-11-03)

Of the 11 functions driftnotes/scores.tsv listed as worse than their note, re-measuring and `scorebisect.py` found:
- 5 stale scores.tsv rows (copied from the 11-02 run): 0x80290, 0x7C210, 0xA16E0, 0xE7A70, 0xE8A70 were at their notes.
- 2 old-metric notes: scorebisect's good commit scored the same as HEAD (0x1645A0 104 at b2727769, whose note's
  "154 -> 44" were diff-line counts; 0x4F220 113 at eeaa4bb3, the wave-4 "103 -> 80").
- 2 bests measured against stand-ins later made faithful: 0x182920 206 -> 213 at 2c80462e (esc248's leaf
  CTrail::AddPoint 0x365D0, opaque call removed; xmmclobber shows no clobber-set difference), 0xE68F0 130 -> 145 at
  e92ec5c5 (esc242's dst=EAX IntToWStr).
- 1 documented trade: 0x113890 68 -> 74 at 2d6a0f27 (esc348; 0x114730 192 -> 159).
- 1 real drift: 0xE6320 182 -> 262 at e92ec5c5. esc240/esc242's decompdecomp bodies read 1.0 through the incomplete
  array `g_k3B168C[0]` (include/core/rdataconst.h; needed by SetupVehicleIcon 0xF9320). In C_vt_003AB500 the literal
  is better everywhere: `const float one = 1.0f` in 0xE6320 (221 -> 182), 0xE5570 (404 -> 378), 0xE7A70 (43 -> 41),
  FeAddChildRow's six stores (0xE68F0 145 -> 120), TU 3118 -> 3026, 44 MATCH kept. In other TUs the swap was neutral
  (players 0x15BD10, corona 0x17FFF0) or worse (C_vt_003B1108 0x109BB0 42 -> 43), so it is per function: the opaque
  read keeps the load where the source puts it (useful when the game reloads it late, 0xF9320), the literal lets
  LTCG hoist and share it. Every other g_k3B168C use is in a MATCHing function.

## esc368: shared result slot = out-pointer callee (2026-11-03)

- **Symptom.** A function making two calls to a struct-returning callee (hidden slot in EAX) has a frame one struct
  smaller in the game, and both calls pass the same `lea eax,[esp+k]` slot; ours gives the second call a new slot
  (CInertiaView::Init 0x121EB0: frame 0x9c vs 0xcc; CVehicle::Func_109190: 0x98 vs 0xc8). VC7.1 never shares the
  temporaries of two by-value returns, and a named `t = F(..)` adds a temp + copy (31-54 in earlier tries).
- **Cause.** The callee is an out-pointer API like RwMatrixMultiply: `CMat3 *Mat3Mul(CMat3 *out, const CMat3 &a,
  const CMat3 &b)` (out=EAX, a=EDX, b on the stack, returns out). The caller passes one named `t` to both calls and
  reads the result through the returned pointer (`m_world = *Mat3Mul(&t, m_local, rt)`: the game's `movaps xmm0,[eax]`
  copies after the call). Sites that read the result from the stack keep `CMat3 t; Mat3Mul(&t, ..); x = t;`
  (the old `CMat3 t = Mat3Mul(..)` code, same bytes: ResetPartRecord 0x121D70 and 0x109D20-style sites kept MATCH).
- **Callee body.** The game's 0x109040 builds a local and copies it out with `rep movsd` (implicit struct copy).
  `*out = result` through CMat3's member operator= let the compiler promote `result` to registers (MATCH -> 89);
  `memcpy(out, &result, sizeof(CMat3))` keeps the MATCH.
- **Results.** 0x121EB0 6 -> MATCH (plus routing the row[2].x zero store through the second pointer copy `row2`,
  which puts the b store before it), 0x109190 10 -> 6, 0x10A490 135 -> 133 (`t = *Mat3Mul(&tmp, d, rt); w =
  *Mat3Mul(&tmp, r, t);` with one shared tmp; writing straight into t/w 199). 0x109560 keeps its t/t2 form (a shared
  t there 6 -> 251). traffic/carbody 17 -> 18 MATCH, vehicle/rigidbody 24 kept.
- **Look for it elsewhere.** Any NONMATCHING caller whose game frame is exactly one returned struct smaller and
  whose calls share one hidden slot (`retslot.py` "eax" reads after the call fit the out-pointer form too).

## esc370: read-only callees keep the caller's loads across the call (2026-11-03)

- **Symptom.** CPlayerCar::FUN_10EFB0 0x10EFB0 (score 15): the game loads `m_matrix` into EDI, passes
  `lea eax,[edi+0x30]` to WorldSectionAt 0x1AD4A0 and later reads `[edi+0x30]`; ours CSE'd the address
  `&mat->row[3]` into EDI. More than 30 source forms (notes of four agents, plus `_mm_sub_ps`, by-value row,
  char-pointer argument casts in esc370) all stayed at 15 or got worse; re-reading `m_matrix` after the call: 61.
- **Cause.** The game's WorldSectionAt (src/world/entitymgr.cpp) only reads memory (it calls BlockContains, which
  only reads too). LTCG sees that, so a `m_matrix` load after the call is CSE'd with the one before it. The CSE
  comes too late to merge the two `+0x30` address computations, so the argument keeps its own `lea` and the
  second use folds `[edi+0x30]`. The harness stand-in wrote memory (`g_clob(...)`), so the re-read had to reload.
- **Fix.** A read-only stand-in (`if (!stream[0x44]) return -1; ... if (pos->x < b[0] && b[2] < pos->z) return slot;`,
  no stores, no opaque calls), and the source reads `m_matrix` again after the call:
  `if (0 > WorldSectionAt(&g_worldStreams[0], &m_matrix->row[3])) return false; ... CMatrix *mat = m_matrix;`.
  MATCH; vehicle/networkcarphysics 12/13 -> 13/13, no other score changed.
- **Elsewhere.** WorldSectionAt stand-ins that wrote memory also sat in audio/proximityaudio (caller 0x155FD0 170) and
  race/crashcamera (0x1659A0 1206): read-only there is neutral (kept as the faithful form). playercarrumble and vehicle/aicarphysics
  already had read-only stand-ins. Other candidates: any stand-in whose game function has no stores and only
  read-only callees (hash/lookup/test functions: ValueDBMakeKey, BlockContains, Find-style searches) while its
  NONMATCHING caller reloads, or fails to keep, a member or global across the call. standinaudit `--leaf` does not
  check this yet (a "READ-ONLY game callee, writing stand-in" class would be the tool version).

## esc372: rocallee.py (read-only callee audit) and what read-only stand-ins are worth (2026-11-03)

- **Tool.** `python tools/rocallee.py [--tu S ..] [--va 0x.. ..] [--callee 0x.. ..] [--all]` (static, ~10 s
  tree-wide; tests `tools/test_rocallee.py`, 20). For every NONMATCHING function with a harness build it pairs the
  game's direct callees with ours (xmmclobber's pairing: name, then order) and decides per side whether the callee
  writes memory, transitively: a store not based on esp / a frame ebp / a register loaded by `lea r,[esp+k]` is a
  write; so is an indirect call, a callee outside the LTCG regions, a *.nogl.cpp / support.lib / crt_ function on
  our side, or a cycle. Compiler-emitted CRT helpers (`_ftol2`, `_CI*`, `_all*`/`_aull*`) count as pure. Statuses:
  READONLY-WRITES (game read-only, ours writes: the esc370 kind), WRITES-READONLY (the reverse). Column
  `reloads_game/ours` counts kept-address loads (absolute or callee-saved base, no index) read in the 24
  instructions before a call to the callee and read again after it; `!` marks rows where ours reloads more across a
  READONLY-WRITES callee (or fewer across a WRITES-READONLY one). Function ends come from the vetted start list, not
  Ghidra's sizes (functions.csv gives 0x1C0680 UiListExtent 80 bytes of 0x110 and hid its out-pointer stores;
  xmmclobber.py uses those sizes as end hints and may have the same blind spot).
- **First run** (953 NONMATCHING functions): READONLY-WRITES 87, WRITES-READONLY 24, SAME-RO 232, SAME-W 3292.
  Only 2 READONLY-WRITES rows carry `!`, both bad pairings (0x125CF0 against an unresolved 0x10000000 call,
  HudFontTextWidth paired with Func_D1830). Almost every row has equal reload counts: the caller has nothing to
  keep across the call, so the stand-in's write is invisible to it.
- **Measured** (harness `--score all` on the TU, A/B with a `/D` knob):
  - neutral: flow/awards (all nine read-only callees as copies of their matched bodies: NextList0-6, FindGoalSlot,
    FindCarOfClass, GetCarId; 0x64BD0/0x655A0/0x65BF0 stay 15, a register choice), statkeys FindTrackIndex
    (0xB4B10 3), playercarrumble TimeSinceMarkC (0x117F90 14), C_vt_003A93D0 FindVehicleIndex (0x15A790 12),
    race/playerflow CFlowTimer::Elapsed with a store-free ECX pin (0x167BF0 19), hud/crashstyle CTexDict::Find with a sink
    store (0x4F020 115);
  - worse: physics/partdamage SignedAngleAbout read-only (0x129D00 37 -> 95, and four MATCHes lost: 0x129FF0, 0x12B280,
    0x12BEB0 1 -> 9, 0x12D310), worldstream RacerSection read-only (0x19CF20 62 -> 79). Both made-up read-only
    bodies changed the stand-in's register convention: that, not the read-only property, is what moved the callers;
  - mixed: physics/partdamage CRandom::Float as the matched writing body (0x12C860 1021 -> 1017, 0x12E4D0 654 -> 657);
  - better: race/playerflow AcquireSlot 0x160690 (game writes the slot and calls 0x160840; our leaf was read-only): one
    sink store, 0x1674B0 494 -> 493.
- **Rule.** Fix a stand-in's read/write property only when the caller shows the signature (a load the game keeps
  across the call that ours reloads, or the reverse: rocallee's `!`, or esc370's CSE'd address), and only with a
  body that keeps the stand-in's current convention (check with `standinaudit --conv` afterwards). As a blanket
  change it is neutral at best: 11 measured, 1 marginal gain.

## esc374: a "void" function's constant in EAX is its return value; float params of stand-ins (2026-11-03)

- **Return value.** CEventRequest::Reset 0x5E6C0 stores one zero constant and one constant 1 everywhere. The game
  keeps 0 in EDX and 1 in EAX (`mov eax,1; mov [ecx+0x20],eax; ... mov byte [ecx+0x171],al`); every void
  source form gave 0=EAX, 1=EDX (89 after a dozen forms: one/zero locals, bool field stores). The 1 is in EAX
  because it is the return value: `bool Reset()` ending `return true;` gives 0=EDX/1=EAX (89 -> 20), and the
  rest was store order in one loop (20 -> MATCH). The only caller (0x14760 CB3FrontEnd::Reset) ignores the
  result, so nothing at the call site shows it. Signature: a function whose callers never read EAX, where a
  constant the body also stores sits in EAX up to the `ret`. Declaration, src and the feloadtask stand-in
  changed together (the caller still MATCHes).
- **Float param of a stand-in via a float sink.** The OnlineTermsShow 0xA52F0 driver's SetHelp stand-in wrote
  `g_onlSink[22] = (int)width` after its CVec2: width stayed a stack push (`push 0x42a00000`; game `movss
  xmm0,[0x3b17e4]`). Storing it to a float global as the FIRST statement, before the CVec2 (the form
  gamebrowser.activate.cpp already had), gives XMM0: 89 -> 80. The rest was source: a text-heap pointer read
  into a local, its member store after the screen globals (`text = g_feTextHeap; g_feTextHeap += 0x12; ...;
  m_04 = text`, 80 -> 14), and the tail stores in the game's order (14 -> MATCH).
- **Dead spill residue (not confirmed).** InitSpriteView 0x1C6660 spills `totalSize - poolBytes` into a dead
  argument slot and never reads it. Passing it as an extra argument the callee ignores (a dead-argument
  residue) does not reproduce it: LTCG drops the argument, the computation and totalSize itself, and changes
  the convention (90 -> 107).

## esc376: a guarded int-returning accessor widens the compare and re-weights registers (2026-11-03)

- **GetRegionCourseStatus 0x158400 (94 -> MATCH).** The game reads the profile's per-event result with
  `movsx eax, byte [esi+ebp+0x386]; test eax,eax; jg`, keeps `profile` in EBP and spills `best` to a stack
  slot. Ours (a `signed char &` accessor, or an `int` one without a guard) compared the byte (`test al,al`),
  put `best` in EBX and reloaded `profile` from the stack at each use. The matching form is the MATCHing
  sibling's accessor, C_vt_003AB4D0's ProfileEntryState (0xD80E0): `static __forceinline int
  EventResult(profile, e) { if (e == -1) return 3; return ((signed char *)profile)[0x386 + e]; }`, used for
  both tests (`!(r > 0)` and `r != 3`), replacing the separate `HasWonEvent` (with its own -1 test) and the
  explicit `e != -1 &&`. The guard's -1 test threads into IsEventLocked's (the game's `cmp esi,-1; je won`
  ahead of the lock test), the int return keeps the compare at 32 bits, and the changed use weights move
  `profile` into EBP: 94 -> 23. The last 23 were the compare spelling: `r < 1` gives `cmp eax,1; jge`,
  `!(r > 0)` gives `test eax,eax; jg`; swapping the arms instead (won arm first) reorders the blocks (110).
- **Negative results, recorded so they are not repeated:**
  - 0x111750 as a `CEntityTable` member (`this` = mgr, declared last by R9) builds exactly as the
    `__stdcall (racer, mgr, other, zero)` free function: racer still on the stack, table in EDI (93). The
    game's tail store order (the g_slotPairs store before the g_flowCars load) is worse (100).
  - 0xCE080: `Func_CF0D0(yes, m_page.type, m_page.index = 8)` (an assignment expression as the argument)
    builds the same as a store plus a read (96); MSVC forwards the constant either way. The game's third arm
    forwards the shared constant 1 from EAX (`mov edx,eax`) while arms 1/2 store the immediate and reload it,
    so the forwarded value has to be in a register already.
  - 0xE3980 (93 -> 90): `int rowLayer = layer + 1;` declared before the count guard gives the game's early
    `lea eax,[edi+1]`, but ours still hoists `rowLayer*16 + 4` where the game hoists only `rowLayer*16` (its
    `lea esi,[esi+edx+4]` in the loop). A local FreeInline copy computing the layer through a pointer helper,
    or with an unsigned layer, does not change it. The same unfolded `+k` shows in 0xF0910 (C_vt_003AB4C8).

## esc375: an aligned grand-caller behind a "wrong" stand-in register, duplicated tails, kept dead stores (2026-11-03)

Report build/reports/esc375.txt. 2 MATCH (0x7B7C0, 0xA2640), 0x14E510 88 -> 6, 0x14B600 150 -> 8,
0x14DDF0 427 -> 329, 0x81140 cause found (harness-only).

- **A stand-in register that no body fixes = an aligned ancestor (esc57).** FindSound 0x1C9E50 (game: this=EAX,
  id=EBX, flags pushed, ret 4) came out id=EDI with audio/trackaudio's own stand-in body and id on the stack with the
  shared real-shaped body; esc374 and earlier sessions tried body shapes (after-loop uses, the esc328 recipe:
  id went to the stack). The shared body's allocation already put id in EBX (`push ebx; mov ebx,[esp+8]`):
  only the register-PARAM decision was missing, the esc57 signature. The ancestor was 0x14E960 (its own
  `CVec4 pos` copy) calling 0x14E510, which calls FindSound. Removing the driver's call to 0x14E960 does NOT
  test this (the target is still compiled and still an ancestor in the call graph): use the esc44 wrapper.
  `static __forceinline void CueStart(ta, idx, pos, t) { ta->Func_14E510(idx, pos, 0, t); }` in 0x14E960 gave
  FindSound its exact game convention; the wrapper also freed 0x14E510's `this` from the R11 limit (it went to
  EDX and cost 0x14E960 its MATCH: 167), so `CONV_STACK_THIS()` in 0x14E510 keeps the game's this-on-the-stack
  (esc66's pin). Result: 0x14E960 still MATCH, 0x14E510 88 -> 8, 0x14DDF0 427 -> 329.
- **Constant registers are counted before tails merge (0x7B7C0 MATCH).** The game keeps 0 in EBX and 4 in EDI
  through a screen poll (`sub eax,edi` switch, `mov [phase],edi`, `cmp byte [x],bl`); the source's single
  fall-through tail had too few uses. Writing the back-out tail twice (default arm `if (MenuBack) BackOut();`
  and `case 5: BackOut();`, BackOut a forceinline helper) doubles the counted uses and LTCG still merges the two
  identical tails into one. Three copies (also in case 4) did not merge (87).
- **A dead store the game keeps = two expression trees for one address (0x14B600 162 -> 8).** The game stores
  the 0x520/0x524 seed pair twice (`0x02B9D6F8:FD462907`, then `0x24B04:FFFDB4FB`), high word first. Plain
  Fld stores (or a u64 store) lose the first pair to dead-store elimination; the first pair through
  `int *seed = &Fld<int>(this, 0x520); seed[1] = hi; seed[0] = lo;` and the second through Fld keeps both
  (both pairs through `seed`: dropped again, 71). Same family as esc314/esc332: MSVC only folds what it sees
  as the same expression. The 0x514/0x518 zero with its own `xor edx,edx` was esc222's 8-byte loop clear.
- **Float multiply chains: a local fixes the operand order (0x14E510 8 -> 6).** The game multiplies
  `(float)u * g_breakerRandScale * m[0x7B0] * level` in that order; ours multiplied [0x7B0] first whatever the
  source order. `float r = (float)(unsigned)m_randA * g_breakerRandScale;` then `r * m7B0 * level` gives the
  game's order. Not general: the same split in BoostFlameSide0 0x496E0 (`span = (g*2+1)*inv9; step = span*sx`)
  went 90 -> 110 (reverted).
- **Out-of-line operator= per site (0xA2640 MATCH).** The game's SetRowLabel calls CVec4::operator= 0x116A0
  for four colour copies and expands two, while its inlined copy in RebuildList 0xA3460 expands all of them.
  The four go through the existing inline_depth(0) wrapper OnlineCopyColour, now `__forceinline` (a plain
  `static inline` left one site as an out-of-line OnlineCopyColour call: 17); RebuildList's constant-false call
  is written out with plain copies (LobbySetRowLabelOff), else 0xA3460 399 -> 467.
- **0x81140 (harness-only).** Without the Play stand-in's ALIGN_NEED, Slot0 MATCHes but Func_81320 realigns
  itself; in our link 0x81320 is aligned only when Slot0 aligns too, although Show 0x81090 (aligned, pads)
  is its other caller. The game's Slot0 (vtable-only) neither aligns nor realigns while 0x81320 keeps its pad.
  A vtable-free driver (storage alias + `g_screen.C_vt_003AC03C::Slot0()`) gives the game's frame but
  this=ESI direct (28). Open: a way to give a vtable-only target the game's ECX without the vtable.

## esc377: index a global array at each use; re-derive a pointer after an opaque copy (2026-11-03)

- **Global array element: index, don't take a pointer.** ApplyCarPose 0x1014F0 read two fields of one
  traffic driver: the game addresses each access as `[id*0x180 + abs+off]` (`test byte [edx+0x626124],2`,
  `mov ebx,[edx+0x62611C]`), ours materialised the element once (`add eax,0x...; test [eax+0x174]`) from
  `CB3TrafficVehicle *d = &g_trafficDrivers[id]; d->m_174 ... d->m_16c`. Writing
  `g_trafficDrivers[id].m_174` / `.m_16c` at each use: 66 -> 39 (the register allocation of the whole body
  followed). Signature: the game's displacement is the array's absolute address plus the field offset; ours
  has an `add reg, imm32` and small displacements.
- **A pointer the game recomputes after a copy call.** Same function: the ring slot is written with an
  out-of-line operator= (0x101700), then used again for Func_FFDD0. The game computes `&rings[count]` for the
  copy (into EAX), reloads count after the call and recomputes the pointer into EBX; ours kept one `ring`
  pointer in EBX across the call. Source: `rings[count] = pair;` then `SMatPair *ring = &rings[count];
  count += 1;` (96 -> 66).
- **Repeated guards are separate if-chains.** Func_E0740 0xE0740 tests `entry == -1` twice (status, then
  locked, each with its own isVehicle branch); one merged if/else chain assigning both is 272, two chains 255.
- **Stores through the argument pointer.** Func_77DC0 0x77DC0 stores the list's pos and count through EDI,
  the register it pushes as Setup's list argument: a `CFeListPos *list = &v->list;` local used for the stores
  and the call (96 -> 83).
- **Negative results.** The (layer<<4)+4 hoist family (0xEEFD0, 0xE3980, 0xF0910, 0xEE490): grouping the list
  pointer as `(char *)&m_layers->blocks + layer * 16` still hoists the +4 (0xEEFD0 14 -> 16). CMatrix::Rotation
  0x11900: the scalar of `(...) * t` through a by-value helper param (so its slot outlives the 1.0f copy): identical.
  Open 0xB9620 and DrawFeButtonSprite 0xF2220 share a layout signature: same frame (sub esp,0x44, and esp,-16),
  but the game's lowest local slot is 8 higher (0x18 vs 0x10) as if an untouched 8-byte slot sat at the bottom.
  In 0xB9620, declaring the aligned colour at function scope fixes the spills but grows the frame to 0x54 (61,
  not kept); per-case V2 locals 76 (not kept); a dead `V2 pad` is removed entirely. 0x77DC0 also has a dead
  `mov al,[0x57BD1E]` (the only read of that byte in the XBE) before Func_D4700's pushes: an argument LTCG
  dropped, not reproduced.

## esc378: "the game never uses its bottom 8 stack bytes" = we have 8 bytes of locals too many (2026-11-03)

esc377's signature (same `sub esp,0x44` + `and esp,-16`, but every game local 8 higher than ours and the game's
lowest slot 0x18 where ours is 0x10) is NOT an untouched game slot. MSVC rounds the local area so ESP is
16-aligned after the register pushes; a function whose live locals need 8 bytes fewer gets the same frame with 8
more bytes of padding at the bottom (with three pushes: locals start at [esp+0xC]; game 0x18..0x50 = 0x38 bytes
used, ours 0x10..0x50 = 0x40). So find the 8 bytes OUR function keeps live that the game shares:

- an address-taken array/struct at function scope that the game overlaps with earlier operator temps: declare it
  in an inner block after the math that feeds it. DrawFeButtonSprite 0xF2220: `CVec2 corners[2]` in a block
  after the inset math lets the game's operator return temps at 0x18/0x1C share corners' slot (97 -> 34); then
  `(diff * scaled) * 0.5f` (the first-loaded operand takes the lower slot, 0x28) 34 -> 17.
- a duplicate local the game reuses: Open 0xB9620's marker sprite stores (0,0) into pos's slot again, so a
  separate `mpos` was the 8 extra bytes (98 -> 64). Making every V2 case-local instead (104) shifts everything 8
  LOWER again: the function-scope trio is real.
- SUiPanel::Init 0x1C0520 (ext at the game's lowest slot [esp+8], ours [esp+0x10]): the game's `off` lives in
  memory because it goes through the CVec2 operators (`CVec2 off = *scale * ext; m_origin = *origin - off;`, not
  component constructors); with m_count/m_list before the inv divides and the clock's tickTime after m_newRate,
  92 -> 8.

Check: count the bytes between the frame's local base ([esp + 4*pushes]) and the lowest slot on each side; the
side with the larger gap uses fewer bytes. Negative results: MSVC does not lay out a scope's V2 locals in
declaration order (0xB9620 case 3/6 orders: identical); an aligned local at function scope grows the frame
(0x44 -> 0x54); renaming the args of one call (pos/pivot) changes nothing. 0x14E510's last 6 points (m_randA
store one instruction later) did not move with: level after the rand step, a one-expression rand step,
ClampF inlined into level.

## esc379: which asm Lerp form, GPR CVec4 copies, an if/else of two constants that hoists calls (2026-11-03)

**The asm Lerp form follows the call site.** core/vec4.h's Lerp goes through `pa`/`pb` pointer locals (the HUD
form: both addresses spilled to stack slots and reloaded). hud/stylisedtext2d.cpp's LerpDirect names the reference
parameters directly in the asm. When `a` is `seg->from` at offset 0 of a stack parameter, the direct form makes
`mov esi, a` read the parameter's own slot (`mov esi,[ebp+8]`) and spills only b's computed address (`seg+0x10`,
stored to a slot shared with a dead local). The pointer-local form adds one dword slot, which in an aligned frame
costs 16 bytes and moves every CVec4 slot. Sign in the game: `mov reg,[ebp+8]` twice around the Lerp, once for
`add reg,0x10` (b) and once straight into ESI. math/intersection (one static LerpDirect, four call sites):
- CastSegmentMesh 0x1B26F0: frame 0xf4 -> 0xe4, as in the game; 101 -> 108 on its own (slots reshuffled), 55 with the copy fix below;
- CastSegmentFloatMeshNearest 0x1B1370 211 -> 190, CastSegmentFloatMesh 0x1B1780 518 -> 459, 0x1B24A0 105 -> 94
  (all three had the "unsolved slot layout" note).
Other TUs that call Lerp with a stack-parameter operand and have a slot-layout note are worth the same swap.

**A CVec4 copied with four GPR dword moves.** 0x1B26F0 copies the Lerp result into the hit block with
`mov ecx,[t+4]; mov eax,[t]; mov edx,[t+8]; ... mov [d+4],ecx; mov [d],eax; mov eax,[t+0xc]; ...`. Results:
`memcpy(&h.point, &point, sizeof(CVec4))` 108 -> 55; a `struct { int d[4]; }` copy: also 55 (same code);
memberwise `h.point.x = point.x; ...` 125; CVec4::operator= (movaps) 101. Copying the result straight from
the Lerp (`h.point = LerpDirect(...)` after the normal) 177. The out->point copies in 0x1B1370/0x1B24A0 did not
change with memcpy (those games use movaps there), so decide per site from the game's copy instructions.

**An if/else of two constants into one member is if-converted, and that changes the enclosing if.**
COnlineScreen3ABE04::Activate 0x977D0: `if (m_mode == 0) m_list.count = 7; else m_list.count = 8;` became
`xor ebx,ebx; cmp; setne bl; add ebx,7`. With the else arm now one basic block, the identical `SetHelp(&help,
80.0f, &help.list, 0)` calls of both arms of the outer `if (m_mode == 1)` had their argument pushes (and the
XMM0 load) hoisted above the outer test, which in turn put a zero in EDX. The game keeps a branch diamond for the
7/8 store and the pushes per arm. `short count = 8; if (m_mode == 0) count = 7; m_list.count = count;` brings
both back (102 -> 93). Did not help: storing one arm through a `CFeListPos *` local (102).

Negative results: 0x1ADA40's DrawCubeBlocks inner loop (the game reloads the block pointer and counts after the
`counts[type] != 0` test, in all four inner loops of 0x1ADD60 too; ours CSEs counts into EBX and spills an
induction variable): unsigned test, `bool all` local, `m` local (115), a forceinline helper taking blk/type/all
(101 each). 0x100950: NetStampOf(now) wrap helper 99 (no change), stamp-before-type 100. 0x102610: a hoisted
m_numPlayers local (the game's `mov edi,[count]`) 105, since sp still lands in EAX instead of EBP.

## esc380: asm that names a parameter pins it to the stack; the out-of-line Lerp's convention (2026-11-03)

**Site census.** build/agent_esc380/allsites.py finds every inlined asm Lerp in the game (`movaps xmm0,[edi];
subps xmm0,[esi]`, 109 sites) and classifies the two loads before it: 94 SLOT/SLOT, 7 a=PARAM b=SLOT
(`mov esi,[ebp+N]`), 5 a=SLOT b=IMM, 2 a=PARAM b=IMM, 1 PARAM/PARAM (the out-of-line copy 0x340E0). A PARAM or
IMM operand rules out vec4.h's pointer-local Lerp (it always spills, even constant globals: the HUD MATCHes);
it is the direct form (LerpDirect: math/intersection, hud/stylisedtext2d, now C_vt_003AB368 0x4A740 588 -> 583), except 0xE8A70,
whose `a` is a constant global yet spilled while `b` is an immediate: a third form, LerpSpillA (`const CVec4
*pa = &a; mov esi, pa; mov edi, b`, file-local in C_vt_003AB500). SLOT/SLOT sites (two computed addresses)
look the same in both forms. All other NONMATCHING Lerp users in src/ are SLOT/SLOT in the game; hud/stylisedtext2d
0x5B670/0x5C380 (lines 160/162), hud/hudscore 0x57FA0, C_vt_003AB530 0xC6720, render/streaks 0x34130, hud_010 0x542D0
call the out-of-line 0x340E0 instead. DrawScrapes 0x453F0 (not in src/ yet) has an a=PARAM site at 0x4567C.

**Why 0x340E0 takes a and b on the stack.** Our COMDAT copy of vec4.h's Lerp took `a` in ECX (or `b`, when
only `a` was pinned), so every caller's push sequence differed. Two ways to force the stack:
- escaping `&Lerp` in a driver: true cdecl, the caller also pushes the result slot (0xE8A70 20 -> 19, wrong shape);
- inline asm naming the parameters: `if (0) { __asm mov eax, a }` and the same for `b` (CONV_STACK_ASM's form)
  in vec4.h's Lerp: stack a/b and the result slot still in EAX, which is the game's shape. 0xE8A70 20 -> MATCH.
So the game's stack parameters come from asm that reads them, which agrees with the direct form matching the
copy's body (render_007 note, sv57_02). The copy itself goes 19 -> 22: pinned parameters are no longer
coalesced with pa/pb (`mov ecx,[ebp+0xc]; mov edx,[ebp+8]` + two stores before the asm); the game reads the
slots straight into ESI/EDI. A pointer-parameter LerpP behind the reference Lerp (asm names its own pointer
params) lost hud/laptimer 0x51970's MATCH (164) and made 0xE8A70 97: not the game's form either.

A/B of the pin (harness --score all, same tree, only vec4.h toggled): 0xE8A70 20 -> 0, 0x542D0 261 -> 231,
0x34130 1776 -> 1754, 0x5B670 1866 -> 1842, 0x57FA0 344 -> 339, 0xC6720 2213 -> 2205; worse: 0xC24E0 47 -> 97
(every local one slot lower), 0x170260 211 -> 233, 0x5C380 611 -> 621, 0x58F80 1282 -> 1287, 0x340E0 19 -> 22;
net -19 and one MATCH. progress.py over all 25 TUs that expand Lerp: no MATCH lost. Open: a form that both pins
and coalesces (the game's 0x340E0) without folding the inlined HUD constants.

## esc381: a lerp written out vs LerpF, a second seed pointer, per-arm format calls (2026-11-03)

**A store that sits one slot late behind an x87 multiply: the lerp is maths.h's LerpF.** CTrackAudio::Func_14E510
(0x14E510) stores the stepped generator `m_randA` after the level's `fmul [frac]`. Ours stored it before the fmul (2
"moved" rows, score 6). Three esc375/378 attempts on the generator step changed nothing. The fix is on the float
side: `float level = LerpF(a, b, frac);` (core/maths.h: `float d = (b - a) * t; return d + a;`, two statements)
in place of the written-out `(b - a) * frac + a`. It gives the same instructions, but the two-statement body moves the
integer store below the fmul: MATCH. The hand split `level = (b - a) * frac; level += a;` also MATCHes;
`a + (b - a) * frac` and a ClampF result local do not. So where a game function interleaves an integer store with
an x87/SSE lerp one slot differently from ours, and the source has an open-coded `(b - a) * t + a`, try LerpF
first. In the other direction, 0x150480 keeps its one-expression lerp and MATCHes, so this is not a blanket rewrite.

**Two dead-then-live store pairs to one member pair: one pointer per pair.** CAudioGame1150::Func_14B600 (0x14B600)
seeds the generator twice in a row (the first pair is dead, but the game keeps it; esc375 got it back by storing
the first pair through `int *seed`). The second pair through `Fld`, through the named members or as `unsigned`
always scheduled the bool-store `xor eax,eax` one pair early (8). A second pointer `int *seed2 = &t->m_randA;
seed2[1] = ..; seed2[0] = ..;` gives the game's order: 8 -> 1. The first pair through the members instead: 87.
This looks like an inlined two-statement seeding helper called twice. Left (1): CFeStreamVoice::Open's (0x1CB6C0) last
argument is EDI in the game and ESI in our stand-in. Two stand-in bodies (the real body's shape with `this` used
before and after the calls: c on the stack, 30; path kept live to the end: 2) were worse. The real body passes c on in EAX to 0x1CBD50,
so a real-body copy with stand-ins for its callees is the next step.

**A shared format call that drifted back in.** Func_615D0 (0x615D0, raceresults.cpp): esc170 had measured per-arm
WStrFormat calls at 104. The source later went back to one shared call after `if (flagB) fmt = ..; else fmt = ..;`,
which hoists the common `fmt = block->m_04` above the branch (`mov ebx,[esi+4]` before the test). With
the later fixes in place, per-arm calls with a fmt local in each arm give 91 -> 60. The game pushes each arm's
arguments and cross-jumps into the shared `lea edi; xor ebx,ebx; push edi; call` tail. Left: fmt in EBX where
the game has EBP. No change from fmt at block or function scope, the WStrFormat1 wrapper, or a dst local (105).

**Commutative operand order is not the written order (0xF2220).** In DrawFeButtonSprite the second corner pair's
sums came out the same (17) with every written operand order (`size + pos`, `inset + pos`, a `const CVec2 &`
alias). Component constructors `CVec2(pos.x + inset.x, inset.y + pos.y)` fixed that pair's x order but flipped the
first pair's sum and the earlier `size * scale` product (28). So the emitted order of commutative SSE operands follows
something that covers the whole function (expression/value numbering), not the operands of one expression. Don't
spend variants on swapping `a + b` to `b + a`. Change which expressions exist instead.

**0x1C0520 (SUiPanel::Init).** The `m_list` store sinks below the two divides whenever it follows the `m_count`
store in the source (run/count/list 8, run/list/count 8, count/run/list 11). Stored before `m_running = true` it
stays in the store run, one slot early (7; same with count/list/run and list/count/run).

## esc382: real callee body plus stand-ins for its callees; a wrong pushed argument (2026-11-03)

**0x14B600 MATCH (audio/trackaudio).** The last difference was CFeStreamVoice::Open (0x1CB6C0): the game passes its
last argument `c` in EDI, our shaped stand-in took it in ESI (two more shaped bodies in esc381 scored 30 and 2).
The real body, reconstructed from the game's disassembly, went into harness/audio/trackaudio.p314.cpp in two steps:
- The real body alone, its callees left undefined (unresolved member calls get the plain thiscall, this=ECX):
  c came in EDI, but `this` came in ESI where the game has EAX (0x14B600 22). The body keeps `this` in ESI
  across its calls, and nothing told LTCG that the callees want ESI.
- Adding stand-ins for the body's own callees with the game's conventions: 0x1CB5B0 and 0x1CBB50 (this=ESI,
  stack params, ret 8), 0x1CBBC0 (this=ESI, remaining=EAX, value on the stack, ret 4), 0x1CBD50 (this=ECX,
  a=EAX). Each this=ESI stand-in uses `this` before and after its opaque call (esc359). Open then took
  this=EAX, path=ECX, c=EDI: 0x14B600 MATCH, and 0x150E80 (another Open caller) 110 -> 22. audio/trackaudio
  `--score all` went from 39 to 40 matched, with no function worse.

So esc373's "copy the real body" works only when the body's own callees have their conventions too. Without
them, LTCG fits the body's registers around plain-thiscall calls, and the body's convention moves.

**0xCA3A0 (C_vt_003AB4C0) 102 -> 61: a behaviour bug.** The second `Func_CA700` call was `(1, false)`; the game
pushes `1` then `0`, so the call is `(0, true)`: pos 0, last = true (the right-hand money box). Both arguments
were wrong, and the diff showed only two `!i` push rows among 100 points of scheduling noise. The fix was worth
39 points by itself (shifted jump offsets, plus the `(two != 0) + 1` byte: test/setne/inc). Read the pushed
immediates of every call in a big diff before chasing scheduling.

Also measured, no gain: the text-heap bump `mov ecx,eax; add eax,0x20` (ours `lea`) is not decided by the
source form. `member = heap; heap += 16` reloads the global after the member store (66), a post-increment
through a 32-byte element pointer gives the same 66, and an in-place `h += 16` local gives the t0 code (61).
An AddChild that stores the size through n before the block advance moves the pos zeros after the size stores (104).

**0x164AD0 (race/crashcamera) stays 105.** The game reads the car-kind byte separately in each of the two guards (a
re-test of `live` between them, so the second read is not dominated by the first). Writing the kind test
inline in both guards, with an unsigned char second read, or as `if (live) {...}` then `live || !racer`, gives
129: our compiler hoists the load above the branch and CSEs it. A noinline LengthOf wrapper for the
out-of-line CVec4::Length gave the same 105.

**0x7CF30 (screens/newprofile), analysis only.** The game merges (cross-jumps) state 10's prompt-bar tail into state
5's because `mov edx, imm` (D4700's `c`) comes before `push this` at both sites. Ours always pushes `this`
first, so the two tails differ at the `mov edx` and are not merged. The game itself orders these either way
(0x646A0: `push this` then `mov edx, esi`).

## esc383: the out-of-line Lerp is its own noinline function (2026-11-03)

**One header inline, two shapes.** The game's ~95 inlined asm Lerps spill both addresses to stack slots even for
constant globals. Only vec4.h's pointer-local form (`pa = &a; mov esi, pa`) does that; the direct form folds a
constant into `mov esi, imm` and loses 6 inlined MATCHes (esc175). The out-of-line copy 0x340E0 needs the
direct form instead: stack a/b, the result slot in EAX, and `mov esi,[ebp+8]; mov edi,[ebp+0xc]`.
- Plain pointer-local Lerp: LTCG passes `a` in ECX (19).
- esc380's dead `__asm mov eax, a/b` pin: stack a/b, but `a`/`b` are now asm-referenced, so pa/pb are separate
  memory locals copied from the slots (`mov ecx,[ebp+0xc]; mov edx,[ebp+8]` + two stores: 22). The pin also
  moved two inlined users one slot (0xC24E0 47 -> 97, 0x170260 211 -> 233).
- Fix: the 19 game call sites of 0x340E0 call `LerpCall`, an `inline __declspec(noinline)` copy of the direct
  form in vec4.h, and Lerp loses the pin. 0x340E0 MATCH (render/streaks's TARGET is now ?LerpCall@@...), 0xE8A70
  still MATCH, 0xC24E0 back to 47, 0x170260 211, 0x5C380 621 -> 615, 0x58F80 1287 -> 1282. 0x542D0, 0x34130,
  0x5B670, 0x57FA0 and 0xC6720 keep esc380's gains, because their call pushes depend only on the copy's
  convention. Harness --score all over the 27 TUs that expand Lerp, plus progress.py on 24 of them: no MATCH lost.
- Without noinline, VC inlines the smaller direct form at the call sites (0xE8A70 0 -> 97: sv23_05 saw the
  same when it changed the header). The game's out-of-line sites probably come from the inliner's budget in
  big callers; a separate noinline function is the source form we can reproduce.
- The driver stand-ins `Vec4LerpPlain` (carstats 0xC0960, C_vt_003AA0C4 0x15D340) had the same body and are
  now LerpCall calls (carstats score unchanged; 0x15D340 121).

**LTCG does not inline asm functions across modules.** Experiment: Lerp declared non-inline in a scratch
vec4.h (`/I` ahead of include/) and defined with the direct-form body in a separate /GL object. hud/laptimer's
0x51970 then calls it out of line (255, 41 instructions missing). So the game's inlined copies did not come from
a non-inline definition that link-time code generation inlined.

**Leftovers measured (no change).** 0xC24E0: the first lerp loop's `st == 1` fold (ours folds COL(1)/COL(2)
into `lea esi,[ebx+0x80/0x90]`, the game computes `(st+7)<<4` from ESI) stays with `*sp == 1` in the test and
the indices (47), from/to references computed before the test (47), and `switch (st) { case 1: }` (45, `dec esi`
instead of `cmp esi,1`, still folded). 0x1014F0: Unpack's parameter order (tag, out2, msg, out1), which mirrors
the game's set-up order out1/msg/out2, emits the same code (39), and so does dropping the driver's second
Unpack call site. 0x615D0: swapping the flagB arms is 99 (was 60).

## esc384: unread aggregate params survive LTCG; float expressions get reassociated; a re-read member pointer (2026-11-03)

- **A pushed argument the callee never reads = an aggregate by-value parameter.** Both game callers of
  Func_197F90 (0x1987CE, 0x198B23) push a third argument (`push eax` ... `add esp,4`, caller-pop) that the body
  (regs EAX/ECX) never touches. With `int arg` LTCG drops the parameter and the push. With a one-int POD
  `struct SMeetArg { int v; }` passed by value it stays: the push and `add esp,4` come back and 0x197F90 still
  MATCHes (TradingPaintImpl 0x1987A0 105 -> 103; then a `char *combo = pa + 0x124` local whose +0x148 read
  is the game's 0x26C test, plus an rb local: 81). A converting constructor `SMeetArg(int)` is wrong: the
  argument is built in place in the slot (`mov eax,esp; mov [eax],ecx`, 175). Callers write `SMeetArg m = { arg };`.
  Contrast with the esc dead-spill note above (InitSpriteView 0x1C6660): a scalar extra argument is dropped.
- **Our compiler reassociates float chains written as one expression.** `alpha * 0.5f + 0.5f` came out as
  (alpha + 1.0) * 0.5 (addss with a 1.0 constant, then mulss 0.5); the game multiplies and adds with one 0.5
  register. Two statements (`k = alpha * 0.5f; k = k + 0.5f;`) keep a*c + c (DrawBoostSprite 0x49E40 104 -> 94).
  `sideA * 2.0f * u * spr->size.x + pos.x` came out as size.x * sideA * u * 2; the game keeps left to right.
  Three statements `xa = sideA * 2.0f; xa = xa * u; x = xa * size.x + pos.x` give the game's order
  (StrikePipDrawFar 0x54D90 103 -> 85; two or four statements are worse, 112-130). When a diff shows the same
  float operands in another order, or a constant the game never loads, split the chain at the point where the game
  starts a new register.
- **A `mov ecx,eax` copy of a state value tested against several constants = re-reads through the member pointer.**
  0x150E80: `int state = s->state; if (state == 1 || s->state == 4 || s->state == 0)` CSEs everything into EAX.
  The game tests 1 on EAX and 4/0 on a copy in ECX: the 4/0 tests read `At<CStreamVoice *>(0x884)->state`
  again (through the member, not the local `s`): 22 -> MATCH. Not it: an inline helper taking the state (22),
  `state` for all three (22), a switch (195).
- **Negative: a store that sinks.** SUiPanel::Init 0x1C0520: a member store of a register param (`m_list = list`,
  EDI) placed after a char store (g_uiClock.m_running) sinks below every later non-aliasing store, down to the next
  load through a param pointer; placed before the char store it stays put. The game has it after the char store and
  not sunk; no source order reproduces that (7 tries, 8-26).

## esc385: per-arm copies that tail-merge pick the constant register; header-row tables (2026-11-03)

- **A merged tail written once costs its constant uses.** C_vt_003AB5C0::Slot0 0xCBA80: the game keeps 0 in EDX for
  the whole function (`xor edx,edx; cmp al,dl` on the first bool, `cmp byte [m_31],dl`, `mov [m_30],dl`, palette
  store), ours hoisted 3 (`mov edx,3; cmp eax,edx` on the switch bound, m_30/m_31 = 3 through dl). The game's
  step-image swap (texture, palette 0, size) sits in one block after two arms (`if (m_31 == 0) {..} else if (m_31 < 0)
  {..}`); we wrote it once after the arms. Written out in BOTH arms (each with its own `CVec2 sz(w, h)`, a
  `CFeImageCtx *` over +0x20 for texture/palette, `m_10->size = sz`), the copies tail-merge into the game's single
  block but count their zero twice, which tips the register to 0: 105 -> 76 (the CVec2 local alone, written once:
  the size moves through int stack round trips as in the game) -> MATCH. Same lever as esc375 (counted before tails
  merge), here on a goto-shaped join: a `goto place` / shared-tail in our source is a hint that the original
  duplicated it.
- **Rows of a table with header rows: loop over the table index.** Func_B1EA0 0xB1EA0: the game's row loop tests
  `lea eax,[shown+2]; cmp eax,2` and keeps `shown+2-2` as the trip count. The screen's row tables (cells +0x40
  stride 0x190, texts +0xB10 stride 0x14, callbacks +0xD38 stride 0x3C, icons +0xBA0 stride 0x20) have two header
  rows, and the leaderboard fills rows 2..shown+1: `for (row = 2; row < shown + 2; row++, first++)` with each
  base written from the table start (`self + 0x90 + row * 0x190` etc.), not a 0-based row with the third row's
  address folded in: 105 -> 79. `first++` in the for header rather than the body end: 75 -> 23 (it moves the
  first-store to after the pointer increments, as the game). An if-chain the game ends with `cmp edi,4; jne` is
  `else if (col == 4)`, not `else` (79 -> 75). Declaration order of the pointer locals sets the setup order
  (texts first = cells set up first: 23 -> 19). Left: the order of the strength-reduced pointer increments.
- **Behaviour fix: a truncating local.** SyncSnapshotToSession 0x2AF10 read the snapshot's f18 into an
  `unsigned short` local (movzx word) where the game compares and stores the dword at 0x64B2A0: now `int`
  (106 -> 108; correct code first). A session array walked by pointer locals while the global is indexed by i
  gives the game's `[eax*8 + abs]` indexing (ours otherwise strength-reduces the global to a pointer difference
  from the session pointer), but added an EBX zero register: 150, reverted.
- **Negative.** AILanePoint 0x175390: the game re-reads lane->m_track and g_roadSegs[id].m_track after each store to
  pt/link/next (they behave as address-taken); `next` written through a forceinline out-pointer helper: 125 and it
  broke the MATCHing caller AILaneOffset 0x1754B0 (a convention change in the callee), reverted. Set2DScissor
  0x1C8510: rect stores in the game's x1, x2, y1, y2 order 115, `volatile int zero` (the game's cmovl from a memory
  zero) 123; kept 108.

## esc386: a loop's separate down-counter, re-read tests that block constant propagation, first-use XMM params

- **Separate down-counter (`dec eax; jne` on a stack slot) next to an index the body uses as a value** (CInput::Poll
  0x21A50: the port is pushed for Open and indexes active[]): write the loop with its own counter,
  `int port = 0; for (int n = kNumPads; n != 0; n--, port++)`; a plain `for (port < 4)` compares the index
  (`cmp ebx,4; jl`) and keeps it in a register. 81 -> 25.
- **A redundant test the game keeps** (`cmp eax,2; jne; test eax,eax; je; cmp [esi+4],eax`) where ours folds it and
  compares against the constant (`cmp [esi+4],2`): the later tests re-read the member (`state == 2 &&
  ports[port].state != 0 && dev->m_type == ports[port].state`). The load is CSE'd into the same register, but the
  constant known from `state == 2` is not propagated into the other expression. 25 -> 6 (same family as esc384's
  re-read through the member).
- **A member read once into a callee-saved register before a virtual call** and used after it (`[edi+ebx*4+0x80]`
  after Close()): a local (`int dp = devices[port].port;`), not a re-read after the call. 102 -> 81.
- **Real-body stand-in for a stack-`this` callee.** PollDevices 0x1B57E0 takes `this` on the stack and returns
  `ret 4`; Poll's `push edi` before the call is that argument, not a callee-save (Poll's epilogue pops only
  ESI/EBP/EBX). The old stand-in (g_fp3() + member reads) took this=ESI, and LTCG moved Poll's own `this` to EAX.
  Copying the matched body (src/cg1/input/pad.cpp) into the stand-ins, with the XInput library functions as native
  stdcall stand-ins in `harness/input/padassignment.xinput.nogl.cpp`, gives Poll this=EDI: 111 -> 102.
- **A float param the game passes in XMMn that ours pushes: use it in the callee's first statement.**
  BoostFlameEdge 0x48C00 (x in XMM2 per convprobe; ours pushed it as a 4th stack dword): `float x6 = x * 6.0f;`
  as the first statement, its later use reads x6. The caller DrawBoostFlames 0x4AE40 went 106 -> 71 (three pushes
  + `movss xmm2,[ebp+0xc]` as the game); the callee itself 956 -> 971 (net -20; both NONMATCHING). Same idea as
  esc374's first-statement store, for a real body.
- **Statement order for FindListener 0x1CA270:** reading `pos` after the set pointers gives the game's loaded count
  (ECX) and other (ESI): 109 -> 90; the distances summed in statements: 88.
- **Negative.** 0x3FA20: two locals for gm+0x580 (the game's two slots) 138-148, worse than 103. 0x1632E0: pointer
  or byte-offset index forms for the inlined BlendKeys 113, base pointer read first 108 (not kept). 0x1B24A0,
  0x1C35B0, 0x4AE40 slot roles: declaration orders change nothing or get worse.

## esc387: masked global addresses hide wrong fields; loads before aliasing stores; `ready || m` stores (2026-11-03)

- **The harness masks absolute data addresses, so a read of the wrong field of a global scores 0.** C_vt_003ABE3C::Slot0
  0x87DE0 switched on `g_frontEndRequest.m_1c` (+0x1C, 0x463C94); the game reads `[0x463D40]` (+0xC8). The diff showed
  the switch rows as equal (`mov eax,[0x463d40]` | `mov eax,[0x10033f34]`). Check each absolute operand of a
  NONMATCHING function against the game by its offset from the symbol base (`xbedis.py`), not with the diff; datacheck
  only runs on MATCHes. A neighbour in the same TU (line 228, `+0xC4`) already read the field by offset, which was the hint.
  Behaviour fix, no score change.
- **A narrow param the caller pushes as a full dword load is an `int` param.** The game's only call of SetArrow 0xC8BF0
  loads `mov edx,[0x463c90]; push edx`; with `short value` ours zero-extends a word (`xor edx,edx; mov dx,[..]`). With
  `int value` (body `Raw<short>(0x24) = (short)value`) the callee still matches (C_vt_003AB490 7/13 MATCH unchanged).
- **One store fed by `mov al,1` / `xor al,al` arms joined by jumps** (the true arm falls into the `mov al,1` of the
  `||` test) = `bool ready = a && !b; dst = ready || m;`, not an if/else that stores in each arm (118) nor `m != 0`
  through a char read (setne, 121): 0x87DE0 115 -> 100.
- **Loads the game issues before stores through a possibly aliasing pointer come first in the source.** C_vt_003AB580::Setup
  0xCD350 reads left/top (and adds 1.0) before it zeroes `bar->u/v` (bar is a pointer loaded from memory, so the
  stores could alias the rect), and divides for texScale after: declaring `CVec2 barTop(v->left, v->top + 1.0f)` and the
  two zero stores before `texScale` gives 111 -> 80 (barTop then texScale before the stores 99; texScale first 119).
- **A small constant-trip loop the game unrolls:** call a `__forceinline` per-iteration helper four times, and pass it the
  one temporary the game reuses (CLightRig::GetShaderLighting 0x1C8F70: the ambient/sun CVec4 reused for each light keeps
  the game's two slots, frame 0x2c; a fresh CVec4 per light shares its slot with the lane copy, frame 0x1c, 132): 114 -> 111.
- **Negative.** 0xB1EA0: explicit row pointers advanced in the for header 213, cells at row scope 23 (19 kept).
  0x19AAC0: the cross product's two mulps as separate intrinsic statements is identical (statement order of intrinsics
  does not steer the scheduler); lift after the cross 135. 0x3C0D0: moving `p` below the disc maths (124) or the
  pos/vel copies above it (128) does not bring pos into EAX. 0x1C8F70: a by-value MakeColour(r, g, b, a) helper 287;
  memcpy for the CVec4 -> SColour4 copies identical.

## esc388: explicit pointer walks fix increment order; stdcall stack params kept; jump-threaded flag tests (2026-11-03)

- **Increment order of a loop's pointers = the source's.** CInput::Poll 0x21A50 (6 -> MATCH): the loop over ports
  (0x20 each), active (4) and devices (0x120) written with an index (`ports[port]`, `devices[port]`, `active[port]`)
  leaves the strength-reduced pointers to the compiler, which increments them in the reverse of first use; eight
  declaration orders and loop forms all stayed at 6 (esc386). Writing the walks as pointers advanced in the for
  header (`CPadPort *p = ports; CPadDevice **a = active; CPadDevice *d = devices; for (...; n--, port++, a++, d++, p++)`)
  gives exactly that increment order (`inc [port]; add ebx,4; add esi,0x120; add ebp,0x20`), and the declaration order
  sets the initialisation order (p, a, d -> `mov ebp,edi; mov [esp+10],ebx; lea esi,[edi+0x98]`). With only d/p as
  pointers (active still indexed) the increments came out right but `active`'s init moved: 8.
  Contrast esc385's 0xB1EA0 (explicit row pointers 213): use pointers when the game's increments are all `add reg,size`
  in a block at the loop bottom, an index when it scales `[idx*size+base]` at each use.
- **A stdcall function the game keeps on the stack while all its callers are visible.** PlaceVoice 0x1CA9A0
  (ret 8, both params loaded from the stack; two game callers 0x13F525/0x15921E, no pointer to it in the XBE): our
  harness's one call gave `place` EBX (standinaudit DIFF regs+ret) and shifted every slot. Two driver call sites with a
  stack CSoundParams still gave EBX; taking `&PlaceVoice` in the driver (R1) keeps the declared stdcall: 111 -> 75.
  The game's reason is unknown (an address taken somewhere outside our view, or a caller outside LTCG); the harness
  context only has to reproduce the convention.
- **A flag tested twice, the other compare first = `if (x >= 0 && !flag) ...; if (!flag) {...}`.** PlaceVoice's tail:
  the game does `comiss m_volume; mov al,[gainSet]; jb L; test al,al; jne end; store; jmp past; L: test al,al; jne end`.
  That is jump threading of two consecutive `if`s on the same flag; `if (!flag) { if (x >= 0) store; ... }` tests the
  flag once, first: 75 -> 49. Declaring the bool first (`bool gainSet = false;` above the group-level loads) gave the
  float temp the game's dead-arg slot (voice's [esp+0x38]): 49 -> 44.
- **Negative.** 0x1C0520: `g_k3B168C[0] / ext.x` with running/count/list gets the game's store order, but the
  aliasing read then lands after the stores (18); a `one = g_k3B168C[0]` local read early: 8 (the register-valued
  m_list store sinks to the first possibly-aliasing read, *scale). 0x393C0: hoisting `g_currentView->m_target` to
  the top of case 2 changes nothing (the root is the shared `push ecx` of case 2 + default). 0x1C5500:
  `style->shadow * shadow` 115. 0xFF830: rel in an inner block 119; `&(m * b)` through a pointer 127.

## esc389: fieldcheck.py ABSFIELD / ABSSYM: wrong globals behind masked addresses (2026-11-03)

harness.py masks every image address, so a NONMATCHING function that reads the wrong field of a global, the wrong
element of a global array or another global entirely scores exactly like the right one (esc387: 0x87DE0). The check
already existed as `datacheck.py --nonmatching` (esc308, WRONG kind; esc387's "datacheck only runs on MATCHes" is
not right), but nobody ran it: build/reports/datacheck_nm.tsv was header-only. It is now part of fieldcheck.py, which
the workflow does run.

- **How it resolves both sides.** Ours: the harness map's nearest data symbol at or below the operand
  (datacheck.Image.resolve), and that symbol's game address from datacheck.expected_addresses (symbols.csv +
  `// 0x...` comments in src/ and include/). The TU's own src file overrides the tree-wide map; its drivers only
  fill names the map lacks (a driver's `CRaceState g_raceState; // 0x0073A1D0-ish` moved the real 0x73A184 and
  produced 8 false rows in 0x118410/0x1AB820). The game's: the nearest known object at or below its operand. Same
  object, other offset = ABSFIELD; another object = ABSSYM. Memory operands with no base (an index is allowed) and
  immediate addresses (`push abs`, `mov ecx, abs`, `cmp edi, abs`) are both compared.
- **Five behaviour bugs in one pass, all score-neutral** (as expected: the addresses are masked):
  0x87600 (screens/posteventpage) switched on `g_frontEndRequest.m_1c` (0x463C94); the game reads 0x463C9C (+0x24), and is
  that address's only reader. 0x136610 (vehicleaudio) added the +0.24 pitch to voices `m_name[0]`/`m_name[2]`; the
  game compares `cmp edi,0x479DB0` / `cmp edi,0x479E70` = m_name[0]/[3] (the pointer walks +0x40 to 0x479EB0 =
  m_name[4]). 0x72600 (screens/messagescreen) and 0x72810 (C_vt_003ABEDC) read `g_promptButtons[0]`, 0x932B0 (C_vt_003ABF94)
  `[4]`; the game reads 0x3EBCD0/0x3EBCD4 = [7] (the call is `SetPromptTexts(7, ...)`, which was the hint).
  0x50A70 (C_vt_003AB374) read `g_hudBarTexture`, which hudbar.h declares at 0x46093C ("hud_element01") and
  letterboxwidget.h re-declared for 0x464658; the game reads 0x464658. letterboxwidget.h now names it
  g_feTexture464658 (the front end's name for it).
- **A wrong array index moves every field of the element by the same delta.** The first version of the tool hid
  findings sharing a delta as `shift` (a mis-annotated object); that hid all three g_promptButtons bugs (two rows of
  +0x38 each). `shift` is a visible label now.
- **False-positive classes the tool now suppresses** (counts over 939 NONMATCHING functions, --all):
  1. Multi-declarator lines `extern float a, b, c; // 0xA / 0xB / 0xC` parsed as one name with the first address
     (g_fe_56EBB8 = 0x56EB58): one address per declarator or none.
  2. Function-local and file statics: LTCG maps list no statics, so ours resolves to the previous symbol + offset
     (g_hudFontTextDraw+0x84 for a static near 0x54F7B0). Class `static` (hidden): a large offset into an object of
     unknown size far from the game's operand, or a game object the TU defines that our map does not name. 167 rows.
  3. A const object vs the LTCG pool with the same value (8 bytes compared for an immediate address: the
     function-local `static const CgsID kLoopSoundId` of 0x151B70 vs 0x39CB38), and rows that already carry a FLOAT
     finding (g_k3A1248 vs 360.0): dropped.
  4. Exchanged accesses (the existing multiset `swap` test, keyed on the game address each side stands for). On rows
     with identical registers a source swap is a 2-cycle (the row where the game uses our object is aligned with one
     where ours uses the game's); anything else is alignment drift over a run of similar accesses (0x13B480's table of
     `mov [esi], &field` stores: 40 rows one field apart). Two exchanged rows with the same register operand within 6
     instructions are one commutative order (0x6BC40's sum of eight globals into ebx; 0x115130's x87 `fmul [A]` /
     `fmul [B]`), and so is a game access of our object within 3 instructions (0xA0BF0's `add` of two globals whose
     partner our map names g_netSession.m_numPlayers). ~1190 rows.
  5. Induction-variable anchors: an immediate pointer into the same object whose base-relative accesses reach the
     same addresses (0x1643B0 anchors the contact walk on e[1], the game on e[0]): `ea-same` (anchor_same: the
     effective addresses through the loaded register over the next 60 instructions overlap by half). 17 rows. Unproven
     anchors remain visible (0x1839E0 g_fxHitSlots+0xC, 0x13DE10 g_engineLayerCfg+0x28, 0x8BFF0/0x8B440's -4 anchors).
- **What is left visible** (36 rows before the fixes): each row's detail ends with `[new]` (neither side's object
  occurs on the other side: every real bug above had it, or `shift`), `[both]`, or which side has the other's. The
  remaining rows are mispairings in functions scoring 150-1200 and the unproven anchors/loop bounds above.
- Tests: tools/test_fieldcheck.py (23 cases: declaration parsing, verdicts, operands, anchors, post-pass).

## esc391: alignment-free set views find what the paired checks mispair (2026-11-03)

The paired checks (datacheck --nonmatching STR/FLOAT/WRONG, fieldcheck ABS*) compare operands on rows the diff aligns.
In long or badly aligned functions they mispair (datacheck's 60 `hi` STR rows were registration lists shifted by one
row), and a real difference on a row the diff doesn't pair is never seen. Comparing per function as SETS, regardless of
alignment, cut both: two new modes, each a few seconds and no compile.

- `python tools/constset.py --str`: string literals any instruction addresses (`push`/`mov reg,imm`/`[abs]`), game
  vs ours, as multisets -> build/reports/constset_str.tsv. 17 functions; 3 behaviour bugs (wide literals):
  0xAEE30 and 0x81BB0 copied `L"--"` where the game copies `L"---"` (0x394570 / 0x3913F8); 0xEAC60 copied `L"$ "` and
  `L"--"` where the game copies `L"$ -"` (0x3985FC) and `L"--:--:--"` (0x3985E8). The rest: named externs standing for
  a literal (`g_name3B1268` = "Ghost car", writable in the harness so not compared), static tables vs immediates
  (0xCE2B0), loop end pointers that happen to point at a string (0x17EE00), immediates that are arithmetic (0x22F60).
- `python tools/fieldcheck.py --absset [--loose]`: per function and per OUR object, the `[abs]` offsets only one side
  touches (game addresses attributed to every object of ours whose span contains them, so a nested name in the game
  map does not split the comparison) -> build/reports/absset.tsv. Strict (both sides have an offset the other lacks):
  10 rows over 939 functions; 0xE12D0 tested/set g_sfx.m_busy (+0x69) where the game uses +0x6A (0x4115CA). The rest
  are `movaps` vector reads (ours per component +4/+8/+C) and harness storage aliases (g_menuFlowStorage). `--loose`
  (one-sided, 637 rows) is a lead list: 0x636D0 stored `g_game.feLocalPlayer` (0x4D537C, which the game only tests)
  where the game stores 0x4D5380 (`fe2E1E0`, mov [0x4D5380],eax at 0x63A18): fixed.
- constset (floats) re-run: 0x42BC0 compared against the literal 1.52590219e-05f (bits 0x37800080) where the game
  reads the named const 2^-16 at 0x384208 (g_k384208): fixed. Other float rows were folds the source already writes
  out (`1.0f + 0.8f`, `10.0f * 10.0f`, `kPi - quarter`), reciprocal forms (x/2 vs x*0.5) and inlined callees.
- The fieldcheck `static` class (169 rows): sampled ~45 rows in 20 functions, all file/function-local statics placed
  after a global in our DLL (0xD0150 s_textWindow, 0xC4AC0 s_barBoxParams, 0xF2570 s_chevronScale, the 0x50A70/0x50F60
  letterbox statics), strength-reduced pointer differences (0x197040: `0x739CD0 - p` = racers - 0x4D8) or exchanged
  pairs. No bug: the class stays hidden.
- The visible ABS rows esc389 left: 0x1839E0 (g_fxHitSlots: ours biases the walk pointer +0xC, game +0; same table),
  0x13DE10 (cfg->m_cfg: ours +0x20 bias), 0x8B440 / 0x8BFF0 (-4 bias on two pointers), 0x189D50 (the loop bound
  0x41A7AC = g_fxFireSpawnKinds end + 0x14 bias; ours end + 8 lands on the next harness object) - all induction
  biases, not bugs. 0xF9CE0 / 0xFB900 g_feBoxPts / g_2dCorners: the same address set on both sides (absset is quiet),
  mispairs.
- Limits: absmap drops our operands more than 0x400 into an object of unknown size (g_game is 0x2E000+), so a g_game
  field store shows as game-only in `--loose` only; 0x636D0 was found that way.

## esc390: CVec4 member stores pin float evaluation order; re-read fields through element pointers (2026-11-03)

Four MATCHes (0x121F80, 0x109BB0, 0x1D4C0 and, via twins, the pair rule), three NONMATCHING improved.

- **A CVec4 local's member stores keep float statements in source order.** SetPartInertia 0x121F80 and its twin
  CVehicle::Func_109BB0 compute three inverse inertias `1/((yy+zz)*m*0.5)`, `1/((xx+zz)*..)`, `1/((xx+yy)*..)` and pass
  them as (xmm0, xmm1, stack). With three plain float locals LTCG canonicalises the statements (esc332: any order,
  inline or not, gives the same code) and computes the stack argument first; the game computes the first argument
  first. The original stores the first two into a CVec4 (`inv.x = ..; inv.y = ..;`, the third stays a float) and calls
  `Init(inv.x, inv.y, c)`: the member stores fix the a, b, c order, and the CVec4 is the `and esp,-16` frame the old
  source faked with a dead `CVec4`. All three in the CVec4 (inv.z too) spills inv.z through memory (score 40); a
  plain-struct or float[3] `inv` gives the wrong slots (68). The MaxF (inline-asm) result slots follow the order of
  the square statements: `z2, y2`, then `x2` declared after `inv.x` gives the game's x/y/z = +0x1C/+0x18/+0x14 and its
  late `x2` load (scores 45 -> 21 -> MATCH; 0x109BB0 42 -> MATCH with the same form). 0x10A490 has the same MaxF slot
  symptom and is the next candidate.
- **A dead `add reg, idx` next to a folded `[base+idx+disp]` load = an element pointer whose field the source re-reads.**
  Profile_1D4C0 0x1D4C0 (119 -> MATCH): the game loads `mov esi,[eax+ebp+0x34]` then `add eax,ebp` (dead: eax is
  overwritten two instructions later) in the event loop, and `add eax,ebx; mov eax,[eax+0x34]` (unfolded) in the
  vehicle loop. Source: `SUnlockEntry *e = &vehicles[i];` with `e->info->id` and `e->info->track` written at each use;
  the second read is CSE'd away (FindEvent is read-only under LTCG; VehicleSlot is inline) but the materialised `e`
  stays. A single `info` local, or `e` with an `info` local, folds the address (119).
- **A `this` expression read before the other arguments is a local.** 0x178E10 reads `seg->m_track` before the node
  argument of `track->GetSplineIndices(node, idx)`; arguments evaluate right to left and `this` last, so the game's
  order needs `CRoadTrack *track = racer->m_seg->m_track;` above the call (119 -> 65, AILaneOffset 0x1754B0 kept).
- **Behaviour fix, 0x1B8390 CNetSession duplicate filter:** the game initialises the candidate slot to -1 (`or ebx,-1;
  mov [esp+4],ebx` - the slot later reloaded as `found`), our draft to 0, so a sequence match of another type reused
  slot 0. With `cand = -1` and the type test written twice (`if (type match) {stamp checks}` then `if (type match)
  cand = i; found = cand;`) the game's re-test `cmp ebp,ebx` and spilled cand/i appear: 119 -> 55.
- **Stand-in that drops a register `this`:** the C_vt_003ABFD4 driver's CB3Game::IsShowingReplay never read `this`,
  so LTCG dropped it and the caller lost `mov eax,0x4A71A0` (harness conv verdict DIFF). A read of the game's first
  field (+0x2E1D0) gives the EAX `this` back: 0x828F0 115 -> 106.
- Negative: render2d/sprites twins 0x1C4750/0x1C4850 (score 2, one scratch register in the case-3 pushes): case order,
  `case 2: case 1:`, `default:` fall-through and an if-chain do not move it (2 or 42). MergeScores 0x1E8D0 (88): `r`
  at function scope (identical), `j < 5 && r != 2` loop condition (125), equality-first with CompareValue (118),
  do-while with a pointer (115). 0x178E10: c0/e0 declaration order and member expressions in place of pointer locals
  are identical (65). Note that `variants.py` prints differing-line counts, not scores: read the score from its
  saved `build/variants/<tu>/*.out` (`diff: score` above the target's line).

## esc393: fieldcheck.py --args (constant call arguments); the esc391 leads closed (2026-11-04)

A correctness round over the leads esc391 left, plus a new check for wrong constant arguments.

- **`python tools/fieldcheck.py --args`** (tests: `tools/test_fieldcheck.py` class Args). For each NONMATCHING function
  with a harness DLL: the direct E8 calls of both sides, our targets mapped to game VAs by name (symbols.csv and the
  TU's annotations, through `retslot.resolve`), paired per callee in order, only for callees with the same number of
  sites on both sides. Per site the constants set up in the 16 straight-line instructions before the call: `push imm`
  (up to the callee's ret-N argument count) and the closest register immediates (`mov r,imm`, `mov r8,imm`,
  `xor r,r`, `or r,-1`), with image addresses masked. The windows of every `jmp` that lands inside the call's window
  are pooled in (tail-merged arms `push a; jmp L; ... push b; L: call`), and pushes and register immediates are
  pooled together, so a stand-in whose convention differs (stack vs registers: D3DDevice_CreateSurface2 in
  0x1A9C50/0x40B90) still compares. Sites whose constant set also occurs on the other side are dropped (block order:
  0x1839E0 switch arms). Reported: both sides have a constant the other lacks, or, with equal constants and an equal
  push count, a position holds two different constants (the `order` row: esc382's `(1,false)` for `(0,true)`).
  Output build/reports/argcheck.tsv, about a minute tree-wide.
- Result at HEAD: 929 functions, 12 rows in 5 functions, no bug. False-positive classes: callee-saved registers the
  game reuses across consecutive calls (render/lensflare 0x33740 BlurSlotSet: ESI/EDI not reloaded when the value repeats),
  a register constant that is not an argument (0xC1BD0 `xor ebx,ebx` kept for byte stores), callee sites inlined or
  merged differently (0xB7A30 SetPromptText), `_chkstk` sizes (frame size), and a value ours computes where the game
  pushes the folded constant (0xEFF90 `labelBits` = 68.0f bits; 0xE1CA0 `-g_k3A69B4` = -0.2f, now written `-0.2f`,
  score unchanged 164). A one-sided mode (either side has an extra constant) gave 185 rows in 109 functions, all
  sampled rows window artefacts (constants pushed more than 16 instructions before the call, or our harness address
  range swallowing a sound-id dword 0x12F79E00: our image range is now base + 16 MB); not exposed as an option.
- **Dead temporaries look like missing constants.** constset's game-only floats in 0x186E70 (2500.0: `if (lensq <=
  2500) s = sqrtss(lensq)` stored to [esp+0x1C] and overwritten by the loop counter at 0x18703E) and 0x185360 (-1.0:
  `Clamp(0 - dot(car+0x170, row0), -1, 1)` stored to [esp+0xC] and never read, 0x185DC1) are dead computations the
  game keeps because they go through address-taken temporaries (the `lea r,[esp+k]; movss [r],x` pattern): matching
  leads (add the dead helper call), not behaviour bugs.
- **Writable statics vs literals.** 0x171E30 CalculateSteerAngle: the game's 2.4/8.1 slew limits are function statics
  with a guard word (0x754B2C bits 1/2) initialised at first call from .rdata (0x3895AC, 0x3A2AB0), and its gains
  are .data globals (0x41A508/0x41A50C/0x41A510, never written elsewhere); ours has constant-initialised statics and
  `static const` gains. Same values, so not a bug; a matching lead (dynamic initialiser, non-const globals).
- constset --str at HEAD (14 functions): no bug. Classes: a writable global standing for a literal (profile/records
  0x1EFE0/0x1F450 g_defaultRecordName L"#@|^" at .data 0x3C83D4; 0x1AA100), float-valued .data variables whose bytes
  read as text when the game stores their address (vehicleaudio 0x137F50 'ff&?' = &g_vehicleSoundTwoPlayerSelf
  0.65f, 0x13B480, 0xBCBA0, 0x7C210 [0x4036A4], 0x5FD30), the documented ellipsis literal of 0x1C4030, immediates
  vs a static table (0xCE2B0).

## esc392: `#pragma inline_depth` switches per statement; asm AbsInt; explicit `return 0` pops (2026-11-04)

1. **`#pragma inline_depth` takes effect at the statement it precedes, inside a function body.** BuildRouteFrame
   0x19F030 calls CVec4::Normalise 0x11640 out of line three times but expands operator*(float), Vec4Add and
   Vec4Cross. The old source ran the whole function at inline_depth(0) and hand-wrote the header inlines (120: the
   hand copies use one float local per term, the game's inlined `float t = s` copies share one slot). Writing
   `#pragma inline_depth()` before the vector statements and `#pragma inline_depth(0)` before each
   `row.Normalise();` gives both at once: 120 -> 9. The same trick under GetFrame's inline_depth(0) region
   (`#pragma inline_depth(1)` / call / `#pragma inline_depth(0)`) expands a `static __forceinline` wrapper there,
   which esc44 said needed depth 1 for the whole caller.
2. **R11 through the wrapper.** BuildRouteFrame's five params came out as ecx/edx/esi + two stack slots (w on the
   stack; with w declared last, a went to the stack: always exactly two scratch registers = R11). GetFrame
   0x19FFA0 has CVec4 locals. Calling through `static __forceinline BuildRouteFrameAt(...)` (no aligned object)
   gave the game's w=EAX, b=ECX, a=EDX, out=ESI, ref pushed (conv SAME), 9 -> 12 (then the cross product); GetFrame
   611 -> 602. A `CVec4 *up = &out->row[1]; *up = Vec4Cross(..); up->Normalise();` put the `lea ebx,[esi+0x10]`
   where the game has it: MATCH (variants b2first / inlineexpr with open-coded shuffles also matched).
3. **asm AbsInt signature.** `mov [esp+a],eax; mov eax,[esp+a]; cdq; xor eax,edx; sub eax,edx; mov [esp+b],eax;
   mov eax,[esp+b]` with members re-read from memory after the switch on the result = core/maths.h's inline-asm
   AbsInt, not `abs()` (the asm block also stops the compiler caching +0x5A/+0xC across it, and gives the smaller
   frame). CB3ScrollVSelectComponent::Func_E3140 0xE3140: `switch (AbsInt(delta))` 120 -> 51, then
   `float y = (float)row * ..` declared before `delta` -> MATCH (its note had tried volatile reads for the same
   effect).
4. **An explicit `return 0` for an empty free list.** The game's inlined CGt2dFrame::AddChild copies in
   0xEF170 read `cmp eax,ebx; jne pop; xor eax,eax; jmp stores`: the list head was compared with a zero REGISTER,
   so the compiler does not know EAX is 0 on the empty path and materialises the helper's `return 0`. A pop
   helper `if (!block) return 0; ...; return block;` reproduces it (121 -> 89); the out-of-line 0x1C1530 (compared
   with `test eax,eax`) keeps the one-path form. Also measured: declaring Func_EF170 `bool` (`mov al,1` at its end,
   esc374) 89 -> 85, not applied (header + 10 harness stand-ins).
5. **CKey::Tangent's form for open-coded copies.** BuildTangents 0x163870's two end keys are the same one-sided
   Hermite tangent as CKey::Tangent 0x163D60 (MATCH since esc337); writing both in that function's exact form
   (`d *= 3.0f; CVec4 q = d; CVec4 r; r = DivSplat(q, dt); float h = 0.5f; __m128 hv = _mm_load1_ps(&h); ...`)
   took 121 -> 33 (esc371: a function that expands a known callee takes the callee's source form).
6. Not reproduced: 0xB4930's two g_sfx.Play calls stay separate in the game (ours cross-jumps the common push
   suffix); a real-body Func_141440 is not inlined under /Ob1 and a `static inline` helper changed nothing.
   0x1C8870's twice-loaded `-0.5f` memory operand: CVec2 operator*, `-0.5f * x`, `-half`, late sy all equal or worse.

## esc394: byte-offset indexing, sums rebuilt from spilled sums, bool parameter widening, provider realign (2026-11-04)

Seven 121-124 near-misses; five moved a lot, none matched (harness evidence only).

1. **`shl reg,k` then `[reg + abs]` is a byte-offset form.** When the game computes an element's address as
   `lea ecx,[eax+eax*2]; shl ecx,2; mov al,[ecx+0x4191b8]` (or `shl eax,2; movsx edx,[eax+0x39f860]`), the source
   computed a byte offset once and added each field to it; a plain `arr[i].f` gives a scaled `[eax*4+abs]`
   or a `lea edx,[edx*4+abs]` entry pointer. Write `int off = i * sizeof(T); *(T2 *)((char *)arr + off + f)`
   (math/intersection-style helpers: C_vt_003AB4D0's LayoutPointOff). 0xDF6E0 28 -> 16 (LayoutPointOff for the
   layout point), 0x13F840 124 -> 102 (the scanned SStreamGroupDef; the compares against `best`/`worst` keep
   the indexed form, so it is per access, not per array). Not kept in 0x13F840: the new body took `set` in
   EDX instead of EAX, and its caller UpdateStreamGroupMask 0x13F610 lost its MATCH (`mov edx,ebx` before the
   call). Re-score the whole TU after a body change in a callee with register params.
2. **A sum the game rebuilds from another spilled sum is written that way.** 0xDF6E0 frees blocks of layers
   layer, +1, +2, +3, +10; the game spills +2 and +10 and gets +3 as `mov edx,[ebp-4]; shl edx,4;
   [edx+eax+0x10]`, i.e. `layer2 + 1`. Writing `layer2 + 1` instead of `layer + 3` frees `layer` after the
   second block (the game reuses ESI) and also fixed the order the two spills are computed in (121 -> 28).
3. **Bool parameters declared int widen at the call site; an alternatename cannot undo it.** OpenCarShow
   0x717B0 was declared with `int isTeam, int flag, int one`; the game's callers push IsTeamEvent's AL
   unextended (0x66B4C) and the flag from a byte slot read back as a dword, and the body reads `one` as a byte
   (0x717E5). Our call sites emitted `movzx` for both, and the driver's bool-typed body bound through
   `/alternatename` did not help (the caller's IR is built from the declaration). Header now `bool`:
   0x66AC0 124 -> 38. Signature: `movzx ecx, al; push ecx` where the game has `push eax` after a bool call.
4. **`and esp,-8` with no local in a virtual = R7b provider realign.** 0x72810 Slot0 had a dead
   CONV_ALIGN_OBJ (it gave a `push ecx` local, not the realign) and only SetHelp was NEED. alignscan names
   only callees with a visible aligned frame (SetHelp ebp8); the game's other callees may hold a deleted
   double. ALIGN_NEED in four stand-ins (SetHelp, Func_CCC90, Release, MenuBack) gave the game's
   `push ebp; mov ebp,esp; and esp,-8` with EBP as a general register, and SetHelp got help=EBX back (the
   convention verdict turned SAME): 122 -> 34, then 32 with g_textBank escaped.
5. **A loop's trailing peeled step reads the loop's own index.** 0x1B0C80 falls into the last edge with
   `xor edx,edx` when the loop is skipped and reloads n-1 from a slot otherwise: the tail reads `src[i]` with
   `i` declared outside the for, not `src[n - 1]`; `(d > w) ? 0 : 1` gives the game's arm order (fallthrough =
   0), and an explicit `s++` src walk took 76 -> 51 (123 -> 51 total).
6. Not reproduced: 0x778D0 keeps `true` in EBX live to `mov al,bl`, so Func_CB5F0 takes this=ESI (the game:
   EBX is the zero, dead after `push ebx`); 0x13F840's src walk folded into `out + (src0 - out0)` (both
   strides 8; for-header increments in the game's order helped 95 -> 90 but kept the fold); 0x72810's
   g_textBank load hoisted above the `held` test (the game loads it per arm in ECX/EAX); 0xDF6E0's
   LayoutBase result coalesced into the EBX zero register.

## esc395: guarded accessors keep element pointers unfolded; asm on a local copy; re-read call arguments (2026-11-04)

Seven targets; 0x1A03F0 MATCH, five improved (EF170 89 -> 30, 0x19A7C0 124 -> 64, 0x19D100 125 -> 82,
0x13B270 126 -> 45), 0x1C3DB0 and 0x76FD0 unchanged. No MATCH lost (per-function compare of
build/progress.json before/after over the 18 TUs re-scored).

1. **An element pointer the game builds with `add reg, imm32` and then stores through `[reg+off]`, where
   ours folds `[reg+abs+off]`, comes from a header accessor with its own sentinel check.** CTrafficRoute::Place
   0x1A03F0 writes `g_trafficCars[next].behind` three times; the game computes `lea; shl 4; add ecx,0x63DCB0;
   mov [ecx+0x44],dl` each time. trafficlight.h's `GetTrafficCar(i)` (`if (i == 0xFF) return 0; return
   &g_trafficCars[i];`) called after the explicit `if (next != 0xFF)` test gives exactly that: the
   redundant check is threaded away but the pointer stays a value (106 -> 61). A plain pointer local still
   folds (112 -> 106); `CTrafficCar *n = GetTrafficCar(x); if (n)` keeps an extra pointer `je` (76). Where the
   game computes the pointer before an intervening store (`movzx; lea; mov [esi+0x45],dl; ...; shl; add`),
   take it into a local above that store (61 -> 28). The same function: a dead `lea eax,[eax+edi*8]` after
   `entries[idx] - entries[idx-1]` = an element pointer (`e->distance - e[-1].distance`, 112 -> 106); a
   `mov edx,edi` copy of the loop start placed before an earlier branch = the loop variable declared above
   that branch (`int j = idx;` then `for (; j >= 0; j--)`, 28 -> 14); `lea eax,[ecx+ebx]; cmp byte [eax],0xff`
   = the indexed form `arr[base + j]` at both uses, not a `slot` pointer local (14 -> MATCH).
2. **Inline asm on a helper's parameter makes the caller's variable stack-homed from its definition; asm on a
   local copy inside the helper does not.** Link 0x19D100 keeps `offset` in EDI through the inner loop and
   stores it to the asm slot only in the found branch; maths.h's AbsInt (asm names `x`) merged `x` with
   `offset` and stored it at the load. A worldstream-local `AbsIntCopy` (`int t = x; __asm mov eax, t`) gave
   the game's shape (104 -> 86). Before that, a `short` flag spilled to the stack where the game keeps BL =
   `bool`, false set in the else arm after the call (125 -> 104). maths.h's AbsInt is unchanged (0xE3140 needs
   the merged form).
3. **A call argument the game reloads from a global array at the push is written as that expression.**
   UpdateRacerSounds 0x13B270 pushes `mov edx,[esi*4+0x73A1A8]` (g_raceState.racers[i]) for Set's first
   argument; passing the `racer` local kept it live in a callee-saved register, which pushed EBX and hoisted
   the constant 1 into it for three compares. `slot->Set((int)g_raceState.racers[i], ...)`: 113 -> 45. Same
   function: the game reads the 2^-16 pool const (`g_k384208`, not a literal) and a `x * 0.5f + 0.5f` the
   compiler reassociated (esc384) split as `f = (..) * 0.5f; (f + 0.5f) * layer` (126 -> 113).
4. **Variables in a nested block after a statement's temporary share its slot.** DrawShadow 0x19A7C0's frame
   was 0x20 too big: the game puts the LookAt result temp at the same slot as the two CMoveSegments. Moving the
   segments (and the call) into an inner `{ }` block after the `m2 = LookAt(...)` statements gave frame 0xbc
   (120 -> 87). Also: `strength * 2.0f * (10.0f / 3.0f)` folds to one multiply; the game's two `mulss` need
   `s2 = strength * 2.0f;` as its own statement (124 -> 120); MinF argument order follows the game's slot
   order (`MinF(age * 0.8f, 1.0f)`).
5. EF170 (merge item from esc392): the bool return with every stand-in changed gave 89 -> 85; `text =
   g_feTextHeap; g_feTextHeap += 6;` (the game's `mov eax,ecx; add ecx,0xc`) 85 -> 45; `i++` before `item++`
   45 -> 30.
6. Not reproduced: 0x1C3DB0 has every local 0x10 higher than ours and the pivot pointer in callee-saved EBX
   (a 16-byte object we lack, esc378 class; `CVec4 tint;` then assign 137); 0x13B270's
   `comiss xmm6(eps),[abs]; jae` (ours loads the Abs slot: `g_k384208 < Abs(..)` still compiles as `abs > eps`).

## esc396: two index forms of one element; store order keeps a load in its arm (2026-11-04)

1. **Undistributed vs distributed index (BuildTangents 0x163870, 33 -> MATCH).** The game's last-key block
   reads through `lea ecx,[eax+eax*2-3]; shl ecx,4; add ecx,esi` (index (n-1)*3 computed as one value, then
   `[ecx+esi-0x30]`, `[ecx+esi]`, `[ecx-0x20]`, `[ecx-0x10]`) and then stores through a freshly built
   `lea edx,[eax+eax*2]; shl edx,4; [edx+esi-0x20]` (the -1 folded into the displacement). Every pointer
   form (`last = &k[m_964-1]`, `k + m_964 - 1`, `k + (m_964 - 1)`) and the store through `k[m_964-1]` alone
   gave one distributed base for everything (33). Source that matches:
   ```cpp
   int j = m_964 - 1;
   CVec4 d = Vec4Sub(k[j].pos, k[j - 1].pos);   // ... DivSplat(q, k[j - 1].dt), k[j - 1].tan
   k[m_964 - 1].tan = r;
   ```
   Rule: an index local keeps its own `-1` inside the scaled multiply (`lea [n+n*2-3]`); an index expression
   written inline is distributed into the displacement. When the game shows both shapes for the same element,
   write both forms.
2. **Store order decides whether a common load is hoisted (C_vt_003ABEDC::Slot0 0x72810, 32 -> 27).** Both
   arms of `if (held)` start with `g_textBank` (game: ECX in one arm, EAX in the other); ours loaded it once
   above the `je`. The game's arm-1 store order is `mov word [list.pos],bx; mov [text],eax`. Reading the
   string into a local and storing `list.pos` before `text` keeps the load in each arm; pos-first without
   the local scores 34 (the old 32 had the hoist), the local with text-first 32. Left: a whole-body register
   rotation (this ESI/EBP).
3. **A faithful clobber set is not always the lever.** 0x66AC0's IsTeamEvent stand-in clobbered ECX
   (xmmclobber GP row); the src body (EAX only) left the caller at 38. Kept as the more faithful stand-in.
4. Negative results (in the notes): 0xDF6E0 LayoutBase coalesced with the EBX zero (base local, init-0
   switch, pos read first: 16-18); 0xB1EA0 texts IV always set up before cells whatever the declaration
   scope or order (23-58); 0x1014F0 msg wrapper / inline args / late CONV_STACK all 39; 0xF2220 compound
   assignment corners (104).

## esc397: jump tails that hide statements; inlined AddChild + double reset; per-statement inline_depth for raw-SSE bodies (2026-11-04)

Eight 128-133 near-misses; six moved, none matched (harness evidence only), one behaviour fix.

1. **A switch arm that jumps into another arm's call tail runs that arm's following statements too.** 0x76FD0
   ForceCompletion case 1 ends `push 5 / push 2; jmp 0x77019`, and 0x77019 is case 0's `call Retire;
   mov cx,[esi+0x1c]; mov [g_block73B8A0],cx; jmp end`: case 1 also stores the entered position after Retire.
   Our source left the store out (behaviour bug); adding it put `menu` in ESI for cases 0/1 (the store needs it
   after the call) and made both cases the same instructions (128 -> 119). When the game's arms share a tail,
   read the whole tail before deciding which statements belong to an arm.
2. **The inlined CGt2dFrame::AddChild in a widget's set-up is followed by a second reset through the member.**
   0xBD180 allocates its preview node from g_feTexDict.m_textureId's block list in place: the parent link at
   +0x48 first, the eight pos/size/colour stores, the member store, then the same eight stores again through the
   member (`ResetSprite(spr); m_x = spr; ResetSprite(m_x);`, as C_vt_003AB560's Func_BAB00 / C_vt_003AB480).
   The link uses the `CFeBlock *u = list->used; if (!u) block->next = u; else {..}` form. 128 -> 78 -> 63.
3. **A char stack parameter the caller passes as a raw dword is an int.** SetVariant(char) made the caller
   zero-extend (`xor ecx,ecx; mov cl,al; push ecx`); the game pushes EAX straight from an int field and the
   callee stores the low byte. `SetVariant(int)` + `(char)variant` in the body: SetVariant 0xBE1B0 still MATCH.
4. **A header-inline rewrite of a raw-SSE body under a file-wide `#pragma inline_depth(0)`.** CTrafficAxle::Follow
   0x19DFD0 (133 -> 67): Vec4Add/Vec4Sub/operator*(float) and a `float t = s; _mm_div_ps(v, _mm_load1_ps(&t))`
   helper at inline_depth(), `#pragma inline_depth(0)` before each Normalise/Dot/Length (esc392). The game's
   q1 then stays in BX and the point loads follow. `CVec4 pos = m_pos` is a memberwise copy (four integer moves):
   assign `.v` instead. `pos -= tgt` was called out of line (83).
5. **Arms that end with the same store of different values: one variable assigned in each arm, the store after.**
   0x6A480's racer loop stores msg[11] from EDX at the join of the kind 0 / kind 1 arms (tail-merged); `sent =
   out;` / `sent = outB;` then `msg[11] = sent;` gave 129 -> 97.
6. **A local the game keeps alone in a 16-byte slot with an unused 8 bytes after it.** DrawFeIconBox 0xED280:
   the placed position at +0x70 (+0x78 unused) next to white at +0x80. Assigning `at` apart from its
   declaration gave the game's pivot-first product (130 -> 121); at + white as the pos/colour of one
   SFeIconRect local put both at the game's offsets (96), but the game reuses at's slot for the Vec4Min result,
   so the real source has a plain CVec2 there; the tint product still lands at +0x90 (game +0x20).
7. Negative results (in the notes): 0xF1DB0's up-counting `cmp 9` loop counter (indexed for: still dec/jne);
   0x6A480 FindSlotInline early-return form (135-148); 0x1CC910 `g_streamBaseVolume * level` split or
   `freq * (base * level)` (both 156, the game multiplies base, level, freq in order); 0xD3060 not attempted.

## esc398: a register argument reloaded from the wrong spill; CVec2 locals end and-esp frames; if/else byte stores (2026-11-04)

1. **A "callee-saved home swap" can be one wrong register argument (behaviour fix).** 0xDD9C0 (SatNav teardown)
   scored 129 with 59 regalloc rows that read as "the game keeps the zero in EBX and layer+0x10 in EBP, ours the
   reverse". The game's `mov ebp,[esp+0x10]; mov ecx,ebp` before the 0x248 Free reloads the spill slot that the
   prologue filled with `lea ecx,[eax+0x13]` (l13), so that Free takes layer+0x13; ours passed l10, which kept l10
   live in a callee-saved register and swapped every home after it. Fixing the argument gave MATCH. Before tuning a
   regalloc-heavy function, follow each register argument the game reloads from a stack slot back to the
   instruction that filled that slot (the prologue's `lea`/`mov` of the local) and compare it with ours.
   fieldcheck --args only checks constants; register arguments need this by hand.
2. **A float pair local as CVec2 removes the `and esp,-8`.** BuildUiStrip 0x1C0430 (entry-aligned EBP frame in the
   game, `ebp8`): the normal as `CVec2 n(0 - dy, dx)` scaled in place (`n.x *= inv; n.y *= inv; n.x *= t;
   n.y *= t;`, thickness halved in place) instead of float nx/ny/ox/oy gave the game's frame, the count-slot
   reuse for the Sqrt input and xmm3 thickness (135 -> 76). `1.0f` instead of `g_k3B168C[0]` hoists the constant
   into XMM5 as the game (the incomplete extern array is re-read after every store). CONV_STACK(count/uvs) and
   segs indexed (`segs[i].x`) with corners walked as `*corners++` and `uvs += 2` at the end of the body gave the
   game's eax/ecx/xmm3 + two stack params (44). Header pointer walks (69-87) and all-index forms (76-78) were worse.
3. **A byte the game stores in two arms (`jge; mov [eax],0x26; jmp; mov [eax],0x1a`) is an if/else with the store
   in each arm**, not `x = c ? a : b` (which became setge/dec/and/add). The ternary's extra register also hoisted
   the zero into EBX and pushed one more callee-saved register, which explained the `sub esp,0x28` vs 0x2c "frame"
   difference (0x11BC60 134 -> 58; `CVec4 *pos = &m->row[3]` for the q copy 58 -> 46).
4. **Matrix temporaries the game puts in one slot = one variable reused for the results.** 0x10A490: d (the
   diagonal), the first product and the second product all live at esp+0x30 in the game. `d = *Mat3Mul(&tmp, d,
   rt); d = *Mat3Mul(&tmp, r, d);` gives the game's 0xEC frame (ours 0x11C) but scores 196 (r and tmp slots swap);
   no declaration order changed that. Open lead.
5. **Negative results.** 0xB1190: the real out-of-line CFeListPos::Prev in the driver is called, not inlined, by
   our harness (171), so the game's re-read of view->pos after the inlined decrement stays open; `int count = total`
   before the Up store reproduces the re-read but reorders the adds and stores (129). 0xC0230: dead-asm pinned
   helper params or local copies, and `const float &` copies, all 155; SSE scalar intrinsics on the param
   addresses 122 (kept). 0x178B80 not attempted (long convention history in its note).

## esc399: re-read globals are escaped; by-value helper params hold a global across a call; per-call CVec2 scopes (2026-11-04)

1. **A global the game re-reads after unrelated stores is address-escaped.** C_vt_003AB498::Setup 0xD0150 reads
   s_border (0x407B00/0x407B04, `{16,16}`) four times, once after each store through m_clip (`subss xmm1,[0x407b00]`
   after `mov [eax],ecx`); ours loaded both floats once into XMM2/XMM3. LTCG keeps a global in a register across a
   store through a pointer only when it can prove the address never escapes. Making s_border non-static alone
   changed nothing (138); adding a driver array `void *volatile g_w498BorderEscape[] = { &s_border };` gave the
   game's reloads (138 -> 92; Release/ScrollDown/ScrollUp/PlaceCursor stay MATCH). The XBE has no data pointer
   to 0x407B00 (dword search), so where the game's escape comes from is open: the coordinator should check the
   function in ltcgfull. The reverse case (the game hoists globals into XMM across a loop of stores, ours
   reloads) means something in our build escapes them (0xEAA10's note).
2. **A global held in a callee-saved register across a virtual call = a by-value inline helper parameter.**
   HandleJoinInfo 0xFDBA0: the game loads g_73B938 into EDI before `call [edx+0xec]` (AddScore(-f98)) and pushes
   EDI for the next AddScore. The C order `AddScore(-f98); AddScore(g_73B938);` must re-read it after the
   virtual call. `static __forceinline void ModeMoveScore(int sub, int add)` evaluates both arguments first.
   With one `CRacerEndBlock *e = RACER() + 0x16d0` pointer for `ns->m_44 += e->f98 - g_73B938` (folds to
   `[racer+0x1768]`) and the second f98 read (`add eax,0x16d0` kept, `[eax+0x98]` after the store), 114 -> 97.
3. **Stand-in conventions from the real body's register use (esc382 again).** 0x198250's stand-in came out
   this=EAX, then ESI. The real body keeps `other` (computed from racer) in ESI across a second virtual call, so
   LTCG leaves `this` in the callers' EDI. A stand-in with that shape (opaque call, `other` from racer, a second
   call, then the swap) gives EDI. ApplyPendingProfile 0x61E00: the real body with ProfileAdd (ESI/EDI + 2 stack),
   ApplyProfile (EAX) and RefreshMenuLists (stack) stand-ins gives req=EBX, delta=EDI. Together 138 -> 131.
4. **Per-call CVec2 scopes for repeated constant arguments.** 0xCB5F0's two SetImage calls both pass an (80,40)
   size. The game stores 80/40 again into a fresh slot for the second call, keeps 80/40/s_icon_x/s_textY in
   xmm2/3/4/1 across the first call (SetImage is an XMM leaf) and re-reads s_barW. The fix: `float iconX =
   s_icon_x, iconY = s_textY;` and each call in its own block with its own `CVec2 imgSize(80,40), imgPos(..)`
   (136 -> 108 for the first form, 102 with the second call scoped too).
5. **Frame slots ignore declaration order.** On top of 4, five declaration orders (size/uv/pos in the second
   image block, textPos before the colours, col after the float locals) all produced exactly the same slots
   (102). Don't spend variants on declaration order to move a local's slot. Scoping and sharing do change it:
   one shared CVec4 for both colours 110, the second block unscoped 108.
6. **`int j = n - 1` (esc396) in CSkid::AddPoint 0x3B430, 138 -> 43.** The game's `dec eax; shl eax,5; mov edi,eax`
   and `add eax,-2; shl eax,5` are index locals j/k. The side stores through skids.h's CopyXYZ give the game's
   `lea eax,[edx+eax+0x10]` and then +4/+8. Left: ours spills &pts[j] from the `last` read for the straight-path
   store (the game recomputes `[edi+ebx]`). An alias `q = pts` for the store changed nothing.

