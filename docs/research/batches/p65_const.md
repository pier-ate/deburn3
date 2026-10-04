p65_const report

va        | size  | status        | attempts | note
0x155900  | 0x28e | NONMATCHING   | 2 | CMusicStream::Update: game keeps zero in EBP over the switch; ours hoists &m_packetStatus[0] into EBP and uses immediates. Tried for-loop packet search (compiler unrolled it, worse; reverted). Source unchanged.
0x135900  | 0x137 | NONMATCHING   | 2 | CVehicleAudioAI::Update: pure ECX/EDX swap (game zero=ECX, loop ptr/wheels=EDX). Tried numLocal local, loop pointer hoisted before the guard: no change.
0x7a030   | 0x186 | NONMATCHING   | 0 | C_vt_003ABE2C::Activate: no new attempt; game has NO zero register because the item loop uses EBX/EBP as temps (ours reloads xor ebx,ebx inside the loop = split live range). Left as is.
0xccc90   | 0x265 | NONMATCHING   | 2 | Func_CCC90: ours puts the zero in EBX because the first store m_active=0 is a byte use (byte uses need EBX); game has EDI and an immediate byte store. Tried char locals for the 0x60 / m_active tests and a volatile m_active store: still EBX.
0x19a10   | 0x596 | NONMATCHING   | 4 | CMenuInput::Update: found the real cause (see rules): game calls CPadRepeat::Update out of line for the 5 repeating sites and expands the 4 non-repeating (rep[23..26]) inline. Reproduced the split (header change below); remaining: pad lands on the stack (EBP) instead of EDI so no EBX zero register. With all 9 sites noinline pad lands in EBX instead.
0x32ca0   | 0xdb  | MATCH         | 2 | InitFlareQuad: move g_flareTex=0 / g_flareArg=0 to the top of the function.

New matching rules
- A zero use in the function's entry stretch (even a store that the original scheduled much later) pulls the zero register for the whole body, which changes which scratch registers the other temporaries get (0x32CA0: zero stores written first gives temps ECX/EDX, zero EAX; written last gave temps EAX/ECX). If the game's temporaries avoid a register that is only loaded with a constant late, move that constant's first use to the top of the source.
- A byte store/compare of the constant pins the zero register to EBX (byte-capable callee-saved); a game zero in EDI/EBP means the constant was never used as a byte (0xCCC90: the byte m_active=0 store is the obstacle).
- Out-of-line vs inline header-inline callee per call site (0x19A10): inlining of an `inline` member under /Ob1 differs per site (constant arg folded -> smaller body -> inlined). Reproduce with `__declspec(noinline) Update()` forwarding to a `__forceinline UpdateBody()` and call UpdateBody on the sites the game expands. `#pragma inline_depth(0)` also kills __forceinline (CPad::Value became a call), so it cannot be used around a body that needs other inlines.

Split corrections: none.

Merge items (include/)
- include/game/input.h CPadRepeat: Update is now `__declspec(noinline) void Update(...) { UpdateBody(...); }` plus new `__forceinline void UpdateBody(...)` holding the original body. Only src/game/game_009.cpp uses CPadRepeat (grep'd src, include, harness).

symbols.csv rows: none.

Context pack gaps
- 0x19A10: pack did not say the game inlines 4 of the 9 CPadRepeat::Update sites (visible only as `cmp word [edx+0x142],bx`); a per-callee "called out of line at N of M sites" line would have found this at once.
- 0x155900 / 0x7A030 / 0xCCC90: a "which register holds the zero in the original and how many uses it has" summary would save time.
- tryfn.py prints every function in the TU before the target's summary line; the target's diff is the block just above its own "0x... name: differs" line.
