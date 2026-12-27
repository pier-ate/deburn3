# Matching notes: src/audio/playerengine.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

C_vt_003AD130. Part of vehicleaudio.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).

The file's own data (q37x: in front of the code, as its texts stand behind those of the functions in the game).

`const char *g_engineMiscCfg = "../export/ValueDB/Sound/Misc.cfg";`
0x003EC06C (q27x: this copy of the two names is not read)

## 0x00136160 CVehicleAudio::Stop

FUNCTION: 0x00136160
esc85: the m_decel zero stores sit above the vtable load for Release() only when made through the
CEngineDecel pointer of an inline helper (esc83 rule, reverse direction).
Stops the car's voices and releases the deceleration bank, the layers and the sound slot.

## 0x00136460 CVehicleAudio::Release

The surface byte of a wheel record (+0xB0) as the game declares it: an 8-bit bitfield (esc557; w19c: the switch in
0x13DE10 reads it the same way, `movzx; and 0xff`).

Surfaces with no engine slip effect (table 0x136C2C/byte map 0x136C34 in 0x136610). A predicate the game
inlines: as a switch in the caller the zero arm is laid out first, the game puts it after the slip arm (esc557).

## 0x00136610 CVehicleAudio::UpdateEngine

FUNCTION: 0x00136610 (NONMATCHING 28; k1a unchanged, 8 wrappers of the bank lookup (bank before the id, references): 28 or 88; i3a unchanged, 127 generated forms; h12a unchanged, 9 forms: bank sound from a helper / local / wrapper 28, `i > 1` first 40; h9a 68 -> 28: the no-slip test indexes the wheel table with `i & 1` again instead of
`w` (the game reloads the pointer; ~120 climbed forms, nothing else of them counts; left: the first `push 1` of the second
sound choice and an ECX/EDX rotation after it); h6a 99 -> 68: the wheel's kind and the curve evaluation as inline helpers (94 with one of them;
~70 climbed forms). Before: f19a 192 -> 99, see the f19a note below; esc435: the pitch factor is 0x3B1BE4 = -0.14999998 = (0.85f - 1.0f), not -0.15f, and a named product keeps mulss [k] + addss 1.0: 281 -> 259 (the -0.15 note below is resolved); esc389 BEHAVIOUR FIX: the +0.24 pitch goes to voices m_name[0] and m_name[3] (the game compares 0x479DB0 / 0x479E70), not [2]; score 281 unchanged. structure, frame (0xc4) and prologue match; game keeps kind in ESI and the name pointer in memory, ours swaps them, the two step globals load into XMM5/XMM4 where ours uses XMM4/XMM5, and the -0.15 factor is a memory operand in the game but a hoisted XMM4 here; tried: pointer vs index loop, unrolled curve arms, signed pointer compares, per-component position copy, id access through the voice pointer; esc429: the game reads the surface kind as `xor edx,edx; mov dl,[eax+0xb0]; and edx,0xff`, the 0xB3 flag into DL then `test dl,dl`, and the switch as `movzx; and eax,0xff`; `((const char *)w)[0xB0] & 0xFF` and unsigned char kind/on locals both compile identically to ours, 281)
esc557: 259 -> 192 (222 with the bitfield, 213 with the clamp into its own local `c` (the game's three paths
leave the value in XMM0 for one add), 192 with the no-slip switch as an inlined bool predicate in an if/else);
left: the loop index/name slots (game i at [esp+0x1c], name 0x18) and the two step globals in XMM5/XMM4
(ours XMM4/XMM5). The wheel's surface kind (+0xB0) is an 8-bit bitfield in an unsigned short unit: the
game reads it as `xor edx,edx; mov dl,[w+0xb0]; and edx,0xff` (and `movzx; and 0xff` for the switch); a
plain unsigned char, `& 0xFF`, an unsigned char/char :8 bitfield or an inline (unsigned char) helper all
give a bare movzx (259), `unsigned int kind : 8` a dword load + and (242).
f19a 192 -> 99 (312 instructions as the game): (1) the sound lookup is two FindBankSound calls in an if/else
(the game pushes the bank in each arm and hoists `push 1`), in both voice branches: 137; with the row store
first and the position read through `const CVec4 *p = &pos[w]`: 122; (2) the loop is an index loop (the
signed pointer compares are VC's strength reduction of `i <= 1` / `i == 0 || i == 3` / `i < 4`): 114, and
i's slot is the game's; (3) `float stepRight = g_engineStepRight` read into a local before pos[] gives the
game's XMM5/XMM4 (103; the forward step as a local alone changes nothing), volume product before the pitch
product 101, volScale declared before pitchScale 99 (their slots). Left: w in EAX and the wheel pointer in
ECX (game ECX/EAX), row in EDX (game EAX), the row store scheduled after the position copy. Tried: no `w`
local (`i & 1` written out), unsigned w, `sel` initialised from the kind directly: no change; a `wheel`
pointer local 118; `sel = flag ? kind : 0` 202; latch order name, i, vp in the old pointer loop 123.
f20a (99, unchanged; 40 variants): every remaining row is one decision: the loop's first value (i reloaded
and masked = w) takes ECX in the game and EAX in ours; row (EAX / EDX), the old voice (EDX / ECX), the bank
loads and the row store's position (the game stores row right before EAX is reused for the pos pointer)
follow from it. w stays in EAX whatever is done to it: `i % 2`, `w = i; w &= 1`, `(i & 1) != 0`, a function-
scope w, `for (int i = 0, w; ..)`, w declared after the kind / flag reads (99), a `wheels + w` pointer (99 /
134), `CVoice **vp` / `char *name` locals at the loop top (199 / 99), `i != 4` (102), `unsigned i` (232),
the flag test removed or the switch replaced by one compare (diagnostics: still EAX), extra integer
temporaries before the loop (diagnostic: the pre-loop rotation does not reach the loop), the row store
moved before the products or after the pos pointer (same code), `pos[w].x` without p (114).
Drives the four engine-sound voices (two per wheel pair): the smoothed wheel slip picks the pitch
and volume scales, the wheel's surface kind picks the sound and its response curve (racer=EAX,
this on the stack).

f19a: an index loop; VC strength-reduces m_name[i] to a walking pointer and turns `i <= 1`, `i == 0 ||
i == 3` and `i < 4` into (signed) compares of that pointer with m_name[1] / [0] / [3] / [4], as the game has.

h9a: indexed with `i & 1` again: the game reloads the wheel pointer here (68 -> 28).

`if (i == 0 || i == 3)`
esc389: the game compares the name pointer with 0x479DB0 / 0x479E70

The game pushes the bank in each arm of the sound choice (two calls sharing their tail), in both
branches (f19a: one call with a `?:` argument selects EAX only, 192 -> 137).

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
