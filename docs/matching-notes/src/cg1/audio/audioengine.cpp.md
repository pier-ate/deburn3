# Matching notes: src/cg1/audio/audioengine.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x001C9B30 CSoundBankList::Init

FUNCTION: 0x001c9b30
esc124: matched by writing the free/head pair through its own pointer (`fl = &list->free; fl[0]; fl[1]`):
stores through the base pointer were sunk below the guard's count load (esc107/esc110 pattern).
Sets up the bank list (this=EDI, count=EAX, effects=ECX, table=EDX): a pool of `count` 0x3B0-byte bank
nodes, each taken once to reset its state and then all returned to the free list; the owner from RW.

`SBankFree **fl = &list->free;`
esc124: the pair through its own pointer keeps both stores above

## 0x001CA270 CListenerSet::Find

FUNCTION: 0x001ca270 ?Find@CListenerSet@@QAEPAUCListenerRef@@PBM@Z
f38i 12 -> MATCH: the second listener's position pointer (otherPos) is taken right after the first copy,
before the first differences; the pointer then takes ECX (the register the first copy's z temp frees), so z is
stored before y. Read at the second copy (`d = other->m_data->m_pos`) it took EDX; one pointer reused for both
copies 8, a pointer for each declared up front 52 (f7c).
esc536 88 -> 12: ONE CVec3f d reused for both listeners, the differences in place (two locals = 90), each sum
as statements starting with y (y, x, z; any other order 64-74; one expression = 74 in every order).
esc386 109 -> 88: pos read after the set pointers and each distance summed in statements.
Picks the listener nearest to pos from the set (listener set at g_soundMgr+0x520; id is that pointer).
esc516: a COMDAT in the game (callers spill across it, 0x1CD920 / 0x1CD93D); neutral in the harness.
esc659: a member of the set, not `__fastcall FindListener(pos, id)`: unpinned LTCG then picks the game's
pos=ECX, this=EDX by itself and callers load pos before the set (0x1481A0, 0x148520). `inline` keeps the COMDAT;
this TU's two callers (0x1CD8D0, 0x1CD9F0) emit the copy the other TUs link to.

## 0x001CA350 CSoundMgr::InitEngine

FUNCTION: 0x001ca350 ?InitEngine@CSoundMgr@@QAEXPBUSSoundConfig@@@Z
esc201 (42 -> MATCH): three causes. (1) the CAudioStreamPool::Init stand-in had count on the stack (fixed in the
driver: shift-count use pins ECX; 42 -> 13); (2) the player-init words are written as config fields, both
stores before the call (`cfg->m_20 = ..; cfg->m_24 = ..; Init(&cfg->m_20)`; 13 -> 6); (3) CSoundBankList::Init
is declared (effects, count, table): the game sets EDX, EAX, then ECX (R9: right to left = last declared first);
the callee 0x1C9B30 keeps count=EAX/effects=ECX by first use.
esc106 (80 -> 42): the listener head zeroed through a this-based int pointer (not `ls`), so the game's reload
of ls->m_obj for AudioAttachEffects appears (a different base defeats store-to-load forwarding).
Brings the engine core up from the config block built by CSoundMgr::Init (this=ESI, ret 4).

`SSoundConfig *cfg = (SSoundConfig *)config;`
esc201: the player-init words written as config fields

## 0x001CA680 CAudioMgrBase::Pause

FUNCTION: 0x001ca680
The engine base's own slot 0 (CAudioMgrBase in audio/soundmgr.h, esc56): virtual, so thiscall.

## 0x001CA710 CAudioMgrBase::Resume

FUNCTION: 0x001ca710
The engine base's own slot 1 (esc56): virtual, so thiscall.

## 0x001CA9A0 PlaceVoice

FUNCTION: 0x001ca9a0
(MATCH since k1t, 10 -> 0: the driver no longer takes PlaceVoice's address, so LTCG reuses the dead argument slots as
the game does (10 -> 3); one `v` for both volume blocks, also holding the scaled value (3 -> 0). The notes below are older.)
(f9c 44 -> 10: the gain product written out in both arms (`gain * g * groupVol` / `gain * groupVol`, the form
the frequency already had) gives the game's `mulss xmm0,[g]`; `v *= g` under an if loaded g into XMM2 + movaps.
Left: 10 stack-slot rows, one swap: the game keeps gainSet in place's dead arg slot [esp+0x3c] and the
fild temp / `a` in a local; ours has the temp / `a` in the arg slot and gainSet in a new lowest local (frame
0x2c, game 0x28). No change (10): int bits / float size locals, a/b at function scope, nested volume test,
gainSet set through a `bool *` local or through inline helpers taking &gainSet; worse: flag-first or nested
`!gainSet` test (46), gainSet = false just before the m_30 test (52), if/else init (69), ternary scale (84).
f15b (10 unless noted): the game's flag byte sits at offset 0 of a DWORD slot (place's home); our bool is a
1-byte local at [esp+0xf], the top byte of a new slot. Diagnostics: a 4-byte `struct { bool set; char pad[3]; }`
flag gives 7 (groupVol moves to the game's 0xc, the flag then only swaps with a/bits: flag local 0x10, a/bits
in place's home), an inlined-helper `bool gainSet` parameter (body in a __forceinline Impl(ch, p, false), either
parameter order) gets a dword slot too but stays lowest; `int gainSet` 104; a `levels[2]` array for a/b 58; a
second read of `a` and the fsin asm written in the body with a/b as its named locals change no slot. So the
source's flag is some 4-byte-slot object and a/bits lose place's home to it; neither form kept (not plausible).)
(esc388 111 -> 44: (1) the game keeps both params on the stack (ret 8) though its two
callers are visible; our harness's single call gave `place` EBX. Two driver call sites with a stack
CSoundParams still gave EBX; the driver now takes &PlaceVoice (R1: declared stdcall kept) -> 75.
(2) `if (p->m_volume >= 0.0f && !gainSet) gain = ...; if (!gainSet) {...}` (the game's jump-threaded
double gainSet test, compare first) -> 49. (3) gainSet declared first (the float temp takes voice's
dead arg slot as in the game) -> 44. Left: gainSet sits in a local slot (game: place's dead arg slot
[esp+0x3c]) and the fild/fstp temps in arg slots (game: locals 0x14/0x10); `v *= g_audio4A1EF0` loads
g into XMM2 + movaps (game `mulss xmm0,[g]`, same as StartChannel 0x1CAE30). Tried: arm form
`v = gain * g` / else (59), `g * v` (49), gainSet before the m_30 test (86) / after groupVol (49).
Older: control flow, calls and constants match in shape; the game loads the frequency first and keeps the group level in XMM0 (only the volume spilled), shares ONE float->push temp in the dead arg slot [esp+0x38] (frame 0x28; ours 0x2c with its own temp slots); tried: !(f<0) vs f>=0 compares, level local vs inline, f built in two arms vs conditional *=, level declared first)
Re-places a playing channel from the cue's parameters: pitch, velocity, start offset, pan, channel
levels and gain on both handles (a stereo cue has a second one). (voice and place are the channel and its
CSoundParams; the declaration is the emitter code's view of the same two blocks.)

## 0x001CAE30 StartChannel

FUNCTION: 0x001cae30
(history: was NONMATCHING; dds1: clamp reads g_k3B168C[0], handleB local, Rw20BC60 stand-in unfolded from Rw20BC40; hk: ddc's clamp/min/max-distance arm shapes ported (114 -> 40); left: the game computes the volume in XMM0 with the hoisted 0.0 in XMM1 (mulss xmm0,[gain] memory operand), ours has 0.0 in XMM2 and loads gain into a register; tried: const aliases of g_audio4A1EF0/g_streamBaseVolume (ddc read them as extern const D_ objects; no change), v = v * gain; suspect: XMM allocation, best score 40; older notes: entry now equal (esc201: the serial copy `mov ecx,eax` is the inline NextChannelSerial(), 131 -> 114); left: from +0x102 the hoisted 0.0 sits in XMM1 in the game (ours XMM2), which moves the group-volume product to XMM0 and the clamp's `store 1.0; ja; store v` select; tried: serial local vs ch->serial = g++, sound+8 reloaded per call vs cached, >= 0 compares, esc201: ternary clamp `v < 0 ? 0 : (v > 1 ? 1 : v)` (114, same); best score 114)
Starts the cue `params` on the channel: detaches what the handles played, sets the pitch, gain, ranges,
velocity and start offset on both handles (a stereo cue has a second one) and leaves the channel idle.

## 0x001CB480 PoolElemInit

FUNCTION: 0x001cb480 PoolElemInit
memset on the two pairs gives the zeroing (mov eax,ebp = memset's return); the m_16c store goes
through a pointer local, which keeps it above the alloc's pushes (esc138).
Initialises a voice-pool element: effects block, tables and the two RenderWare handles.
effects=EAX, scaled=ECX, elem=ESI.

## 0x001CB5B0 CStreamVoice::Func_1CB5B0

FUNCTION: 0x001cb5b0 (esc301 MATCH: the self store as a comma expression in Rw1F9350's argument, +0x114 stored before +0x11c; earlier, esc259 27 -> 24: ddc's `int *self = &v->self; *self = v;` pointer store; left: the game computes lea eax,[esi+0x100], pushes it and stores esi through it before the field stores (ours stores through esi and pushes late); earlier: only the order of the three loads/stores from +0x130..+0x138 into +0x114/+0x118/+0x11c (game: loads 138,134,130; stores 11c first, 114 after the self store, 118 late; game pushes &self before loading handle); tried: source orders ascending, descending, game order, temporaries, field-order inline reads, static inline init helper with value params (same code), desc sub-struct pointer (57, worse); esc128: Rw1F9350 stand-in moved to a .nogl.cpp (27, no change), the request block written through an int pointer (57/68), only self through it (37), &self or handle read first (27), a second this copy (27); suspect: the game loads all three before any store, as if the stores went through a pointer the compiler could not prove distinct; best score 27)

The self link is stored inside the argument expression: the game computes &self, pushes it and
stores through it (esc301).

## 0x001CBE00 CVoicePool::Init

FUNCTION: 0x001cbe00 (MATCH, m16v 6 -> 0: m_active read through a reference behind the memset: VC then cannot tell it from the m_table store,
which gets a dependant and so goes ahead of the fill's `xor eax,eax`. Older: m5v unchanged, 21 forms: volatile store, late zeros as the fill value, equal arms 6;
BLOCK_BORDER behind the store 21-36, the length's `shr` falls behind it. i3a unchanged, 454 generated forms; f38z 36 -> 6: the table size is a named local computed from the MEMBER after its store (`v->m_count = count; int size = v->m_count << 3;`): the m_count store then stays above the shift, the shift runs in place on the dead count register (`shl edi,3; push 0; push edi`) and the release tail's ECX/EDX agree; `count << 3` in the local or `v->m_count << 3` as the argument: 36. Left: one moved row, the game stores m_table right after `mov edi,eax` and only then clears EAX for the fill (ours `xor eax,eax` first); same code from: the store inside the memset argument, a `void *t` local before / after the store, a typed table pointer, the first alloc's `bytes` / `mem` locals reused, a fill local, '\0', `* 8`, an unsigned size, a second `len` local; memset(.., size) or `count << 3` as the length 23, memset's return value stored 46. Older (36): table alloc size: game shl edi in place, ours lea eax,[edi*8]; memset/release-loop scratch regs ECX/EDX swapped; tried: node->m_next = 0 in the null arm (61->36), m_table store before memset, alloc size from m_count, memset through v->m_table; esc154: `count <<= 3` before the alloc, `count * 8` sizes, the tail with `tail->m_next` re-read for the prev link (all 36), for-loop tail through v->m_active/v->m_nodes->m_free re-reads (69); suspect: release tail is an inline list helper with a different load order; esc337: the table alloc+memset as a forceinline helper on a {count, m_20, table} view (loses TU matches), `count <<= 3` into a named tbl local, the release tail as a forceinline VoiceReleaseAll(v) (no change); the tail's ECX/EDX swap is a scratch-register tie; best score 36)
f39f (6 holds, 12 more forms): memset before the store 26, the store through a `void **` 16, a length local
ahead of the store / a `char *` copy of the table / `size` reused for the length / `v->m_table = t = alloc` 6,
memset and the alloc through TU-local inline helpers 6, an alloc-and-clear helper 25. The XBE has this
`mov edi,eax; mov [r+d],edi; xor eax,eax; rep stosd` order only here and at 0x222311 (not game code).

`int size = v->m_count << 3;`
from the member, in a named local: `shl edi,3` in place (f38z)

`SPoolNode *&active = v->m_active;`
m16v: through a reference, else the m_table store waits behind the fill's `xor eax,eax`

## 0x001CC130 BuildLangDir

FUNCTION: 0x001cc130 (MATCH, m9l 22 -> 0: strcpy written as a loop with one more use of name in it, see there. Older notes: m5v 22, 30 forms: a copy of name set in one or both arms 22, equal arms on
name[a] / name[b] 58-92; the copy written in both arms of `if ((int)name > 0)` gives the game's name ESI / mode EBX and
byte BL (45), but then the loop stands twice. h12a unchanged, 26 forms; the copy as a `name++` loop gives the game's body registers but adds `mov esi,ecx` (57-66); h2h: 22 holds over 451 generated forms (build/agent_h2h/bl.py); f38z (22 holds, scratch header copies, build/agent_f38z/mk.py): the declaration order does not set the homes: (buf, a, p4, b, name), (name, buf, a, b, p4), (p4, name, buf, a, b), (buf, a, b, p4, name) all build the same code, name EBX / mode ESI. MakeSoundPath 0x1CC260 only forwards name, so the register is chosen HERE, by this body's allocation (game: name ESI, mode EBX, a EDI with the else arm's byte read from the stack home, copy loop: difference EAX / byte BL; ours: difference in ESI, byte AL). Same code from the copy as `while ((*t++ = *s++) != 0)`, a do-while with a named char, a mode local; indexed copy loops 30 / 74. esc301 tried, all 22 or worse: declaration (buf, a, b, p4, name) in header/src/caller (22), a driver caller holding an object and a zero live across MakeSoundPath like 0x14B600 (22), d initialised to a before the helper (96), plain `else d = a` (62); registers differ: game name=ESI / mode=EBX, ours name=EBX / mode=ESI; the strcpy loop temp is BL in the game, AL here; tried: name and p4 swapped in the declaration (link fails: header decl is the merge item), the volatile re-read of a in the else arm (62 -> 22, kept), a volatile re-read also at the buf[a] store (77), a pointer name copy, a named index copy, a mode local, the strcpy as a do-while byte loop, valid-digit arm first (73); suspect: the name/mode ESI/EBX homes come from the declaration order (game order is p4 first); best score 22)
p4=EAX, name=ESI, buf/a/b on the stack (cdecl).
Copies `name` to `buf` and replaces its character at index `a` (a base-36 digit d) by a variant
digit: the count is the digit at index `b` (0 counts as 1); mode 1 = (d + 1) % count, mode 2 = a
random variant (g_rand4A1BE0) % count, else d. d > count forces mode 0. An invalid digit at `a`
writes `a` itself; an invalid one at `b` keeps d. Digits >= 36 leave the character as it is.

MATCH_VOLATILE: only this re-read of the index param matched (score 62 -> 22); tried: plain
`d = a`, a named copy of a, the same re-read also at the buf[a] store (77), pointer name copy.

## 0x001CC700 CVoice::Func_1CC700

FUNCTION: 0x001cc700 Func_1CC700 (MATCH: the game multiplies master as `master * (m_20 * base)` in the base arm, and the b3f arm is `if (!b3f) f = m_1C * g_audio4A1EF0; else f = m_1C;` (the global multiply in its own arm); the swapped-operand and `g * f` spellings scored 26)

## 0x001CC910 StartVoice

m21s (18 forms, all 17): named `static const float` constants for 1000, 1 and 0, one or two names per value, change nothing here.
FUNCTION: 0x001cc910 (t3x 17 -> 0: the zero has to be coloured before 1000.0 (key 7 against 10, tools/regorder.py), which the equal arms of the last `v->volume = 0.0f` do; history: m16v, 7 forms: the pitch floor from a constant object in a local or in equal arms 105-126; m9v unchanged, 35 forms, 17-169: 1000.0 compared from memory and assigned as a literal gives the game's XMM numbers at the
price of one reload (38, one masked row). m5v unchanged, 26 forms: only XMM numbers differ; the game ranks the 1000.0 / 1.0
constants before the zero, which has more uses in ours: fewer zero uses 20-56, equal arms 17-122. h12a unchanged, 14 forms: AssignRef on the pitch floor 22, floor helpers 22-126, zero / one locals 105; h2h 22 -> 17 (360 generated forms, build/agent_h2h/sv.py): `0.0f <= params->m_volume`, `out`
as a ternary, the output clamp and the volume store in inline helpers; the XMM1 / XMM2 tie below is what is left; f39b 34 -> 22: the output clamp writes a NEW variable in each arm (`c = 0` / `c = 1.0f; if (!(out > 1.0f)) c = out;`): the game's three stores to one slot with the 1.0 store ahead of the `ja`; an in-place clamp of `out` stores it before the first compare (34), if / else-if / else or a ternary into c 105-108, a ternary back into out 34. Left: only the XMM1 / XMM2 tie below (15 rows). f39b on the pitch floor: a `pitch` variable (three forms) 114-117, one product expression 114, `!(level > 1000)` 107, a ternary 22 (same code); f18b (34 holds; experiments build/agent_f18b/sv1.py / sv2.py): the tie is between the zero and the 1000.0 of the pitch floor, not zero and 1.0: with the `if (level <= 1000.0f)` statement removed (experiment only) the zero takes XMM1 in BOTH halves and 1.0 XMM2, as the game; removing uses of the zero (the `else v->volume = 0` arm, the `out < 0` arm) or of 1.0 changes nothing. So ours allocates the short 1000.0 web before the function-long zero web, the game the zero first. Forms of the floor tried: `1000.0f >= level` and a by-reference helper 34 (same code), `level` and `out` as one variable 34 (same code: they already share the slot), `(1000.0f < level) ? level : 1000.0f` 37, a `float floor = 1000.0f` local / a by-value helper / `!(level > 1000.0f)` 112-114 (groupVol loses XMM3). esc508 131 -> 34:`CSound *snd` local for the cue and its callback (the game does not reload params->m_sound after the v->cue store; 89), NextChannelSerial() (entry now equal; 121 alone) and the pitch product as two statements (`level = g_streamBaseVolume * level; level = level * v->frequency;`, the game's g*level*freq operand order, 34). Left: the hoisted 0.0 sits in XMM1 and 1000.0/1.0 in XMM2 in the game (ours swapped), which also changes the volume clamp's select shape, the same tie as StartChannel 0x1CAE30; escaping g_channelSerial in the driver (esc506) was +1. esc671 (34 holds): the game's out clamp is `comiss zero,out; jbe; [slot]=zero; jmp` / `comiss out,one; [slot]=one; ja; [slot]=out`, ours stores out first; a second variable for the clamped value in four forms (one-then-out, three-way if, nested ternary, `(out <= 1) ? out : 1`) scores 105-108 and `out = (out > 1.0f) ? 1.0f : out` builds the same code (34), so the select shape follows the XMM1/XMM2 tie. f16b (34 holds): a returning helper `ClampRange(out, 0.0f, 1.0f)` (`if (x < lo) return lo; if (x > hi) return hi; return x;`, also with a ternary tail) for the out clamp scores 29, but only because the post-call XMM3 reload moves before the xorps as in the game; the select shape and the XMM1/XMM2 tie stay, so it is not kept; a one-argument ClampUnit 34; the same helper on the volume clamp as well, or `const float lo/hi` locals: 112. Older note: only the entry: the game schedules the serial copy (mov ecx,eax) before the priority load and loads the sound pointer before building `looped` in ECX; zero/one constants sit in XMM1/XMM2 (ours XMM2/XMM1); everything from the frequency compare on is the same instructions; tried: serial local, serial then group, separated increment, snd local, late group loads, bool local; esc201: NextChannelSerial() as in 0x1CAE30 gives the copy but sinks the global's store (164); best score 131)
Starts the voice `voice` for the cue of `params`: pitch, volume, ranges, velocity, position and
start offset go to the voice and its RenderWare sound object; then the channel mix is reset.

t3x, matching: the equal arms emit nothing. They are three more stores of zero while the registers are given out (key 7 -> 13),
so zero gets XMM1 ahead of 1000.0 as in the game; with two of them the product groupVol * volume turns round.

## 0x001CCED0 PoolVoiceUpdate

FUNCTION: 0x001cced0 ?PoolVoiceUpdate@@ (f14 14 -> MATCH: `snd` is ONE function-scope local declared at the top and assigned in the two fade arms, not a block-scope `SPoolSoundRaw *snd = v->sound` per arm (the fade-done arm keeps its own local): the state-3 product then loads step (EAX) before volume (EDX) as the game does; also MATCH: no snd local in state 3 at all, or step read through `((SPoolVoiceRaw *)voice)->step`; still 14: volume through `v->sound->volume` with snd kept for the store, step factor written first; 37: a `unsigned char *vol` pointer. History, f10c 76 -> 14: `spill` exposed by a dead byte read (CONV_EXPOSE_BYTE) and tested itself (`spill = (flags >> 1) & 1; if (!spill)`; with a second `playing` bool the exposure did nothing): the 8-byte frame, the [esp+7] store and every block now agree; left: two loads in state 3, the game reads step into EAX before volume into EDX, ours volume first (swapped factors, int locals in the game's order, a `fade` float local, `f` in two statements: all the same code). Older: block layout: frame/stack slots, jump targets and instruction set equal but the state-3 fade block schedules loads in a different order (step/volume/priority) and the shared RwSoundSetParam tail sits at a different offset; tried: spill volatile bool, step<5 first, nested clear blocks, !(fl&0x80), single fade bool; esc201: the game frame is `sub esp,8` with a dead `mov [esp+7],dl` store of (sound flags >> 1) & 1 (ours `push ecx`, no store); CONV_ALIGN_NEED (callsiteaudit padshape `both`) leaves 76 and costs 0x1CDB70 MATCH and 0x1CC3E0 100 -> 118; MATCH_VOLATILE spill gives the frame and the store but reshapes the state-3 block (100); best score 76; esc264: ddc's 39 needs volatile spill + nested state-3 ifs + a SIGNED char copy of priority in state 1 (`char tmp1 = v->priority; if (g_audioLangC > tmp1)`, 49 here): the signed compare differs from the game's unsigned byte cmp for priority >= 0x80, it only stops VC cross-jumping the state-1 and state-3 volume/handle tails into one. With a faithful compare: unsigned char local 99, int local 83, plain bool spill 84 - not ported; esc348: the state-3 product loads volume before step (game: step*0.2 first into XMM1, then volume/255, then mulss xmm0,xmm1): `t` local before or after snd and swapped operands give the same code (76); a forceinline step helper gets the load order (70) but VC then reassociates the product to ((vol/255)*step)*0.2, and two helpers fold the constants (72): kept the plain form)
Per-frame fade of a pooled voice (voice=ESI).

## 0x001CD200 CSoundPlayer::Init

FUNCTION: 0x001cd200
esc267 (1 -> MATCH): the 16 extra frame bytes at the top are the mix-item array's: items[9] (the game fills 7),
not the dead CVec4's space; the level loop stores master before volume (the game's displacement order).
esc253 (143 -> 1) forms: RemapMixBin without a default (the game's uninitialised r), cfg.m_00 = effects after
Rw1FBE70, the unsigned chained-store level loop.
Brings the player up: the 16 one-shot channels, 24 effect handles, the 140 pool voices.

## 0x001CD620 CSoundPlayer::Update

FUNCTION: 0x001cd620
esc201 (54 -> MATCH): both loops index the element inside the body (`channel = base + i`, `voice = self + 4 +
i * 0x40`) instead of stepping a pointer in the for-increment: the game's induction pointer then anchors on
handleB (+0x20, `lea eax,[esi-0x20]` for Update) and `lea esi` follows `xor bl,bl`. The busy test is a bool
assigned in the switch (`setne al; test al,al`), case 2 continues directly (shared jne), and the keep bits
read as `(flags & 1) > 0` (test/ja).
Per-frame update of the one-shot player: refreshes the stream volumes, recycles finished
channels and voices onto their free stacks, then runs the 3D update.
this=EDI, b=XMM0, the rest on the stack.

## 0x001CD800 CVoiceSlotPool::AllocStream

FUNCTION: 0x001cd800
esc140: case 2 `continue`s on its own (its `test [esi],8; jne` is cross-jumped into the busy test's
`jne`), and the used bit is compared `<= 0` (the game's `jbe`).

## 0x001CD8D0 CSoundPlayer::Play

FUNCTION: 0x001cd8d0
Starts a one-shot voice: sounds with the distance flag that are further than their maximum
distance from the listener (and are not UI cues) are dropped; otherwise a free voice is popped
from the player's stack and started. Returns the voice (0 if none).
esc229: the member itself (game call sites set params=EDI first and this=ESI last, a member call). It was a
free PlayVoice plus an out-of-line `CSoundPlayer::Play` forwarder, which the final link kept as an extra
function that 21 harness-MATCH callers called instead of this one.

## 0x001CD9F0 CSoundPlayer::PlayLooped

`if (LengthSq(p) > 2500.0f)`
q33x: a plain number: 0x395D58 is C_vt_003AB578.cpp's constant

## 0x001CDB70 CVoiceSlotPool::SetPaused

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

`int g_unread3F7B7C = -1;`
0x003F7B7C (q38x: one more of them, which nothing reads)

`SVoiceMixBins g_voiceMixBins = {`
0x003F7B90 (q27x: only the count was here)

(q35x) 16 groups, as CAudioEngine's Init clears them (0x1CD490, `i < 16`). With 13 of them Init wrote 1.0 over the 24 bytes behind, and the music's group 13
was a float of its own that nothing ever set (g_musicVolumeScale, include/audio/musicstream.h): the music streams stayed at volume 0.

`CFeStreamBuffer *g_memHookOwner = 0;`
0x004A1ED8 (q33x: from C_vt_003AB4D0.cpp)
