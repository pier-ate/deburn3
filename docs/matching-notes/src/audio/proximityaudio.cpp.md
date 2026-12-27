# Matching notes: src/audio/proximityaudio.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x00155FD0 CProximityAudio::Update

FUNCTION: 0x00155fd0 ?Update@CProximityAudio@@QAEXXZ (MATCH k2a 6 -> 0: the racer pointer is walked (racer++ in the for clause) and only
the stream is indexed; with both indexed VC sets the spilled stream pointer before EDI. h9a 34 -> 6: `reach` is a
const reference bound to the scaled direction, a plain CVec4 gives 34. f9c 58 -> 34, see below)
(f9c 58 -> 34: (1) seg[0] is loaded with `_mm_load_ps` (58 -> 37): an intrinsic load is a different IL op from
the `pos->v` reads of the two ray adds, so VC keeps the game's two loads of *pos (one for the seg[0] copy, one
shared by the adds) instead of one; the reverse (operator= for seg[0], `_mm_load_ps` in both adds) is also 37.
(2) a `CWorldStream *ws` local declared before rv (37 -> 34: the loop-end stream advance uses EDX as the game).
Left: the game loads *pos for the first add after the dirA * 20 product and dirB after the 0.1 scale (ours
hoists both loads above the temp stores), XMM1/XMM2 follow; the entry sets EDI before the stream slot (ours
after). No change: a Vec4Sum(a, b) reference helper, named `ahead` / `side` products, seg[1] through CVec4(m);
worse: operator= for seg[0] with any add form (55-58), a `CVec4 t = *pos; t += ..` temp (173), a named dirA
copy (201), pos computed first with rv derived from it (113), ws declared after rv / at its first use (37).
f42g, no change (34): the Query 0x1AF980 stand-in reading through `a` instead of keeping it (ptrescape
ESCAPES-OURS row), a named `__m128 pv = pos->v` after a named dirA product with a named 0.1 scale. The pos
load position follows the register: the game's splat of 20.0 takes XMM0, so pos (XMM0) loads after the mulps.)
(esc509 170 -> 102: a named `const CVec4 *pos = &rv->pos` local used for WorldSectionAt, the ray adds and both p copies makes LTCG strength-reduce on the position pointer (edi = racer+0x40, car at [edi+0x2400]) as the game; seg[0] = rv->pos or *pos: same; left: frame 0x114 vs 0x104 (hit 0x10 higher in the game), the game re-loads *pos for the first ray add after the 20.0f temp store (ours CSEs one load) and loads dirB later; older: logic, calls, SSE ops and the block layout follow the game (174 of ~200 lines differ only through the induction base: the game strength-reduces on the racer+0x40 position pointer (edi, the WorldSectionAt arg) with the car at [edi+0x2400], ours bases on the active byte (raw offsets) or on the car field (SRacerView); also frame 0x104 vs 0x114; tried: raw byte pointer, SRacerView struct; not tried: named CVec4 *pos local as the base, separate seg temporaries)
(h4h, 34 holds after 925 generated forms: ten ways to write the scaled add, copy forms of *pos, pos as pointer /
reference / member, the scale factor in a local, the stream pointer's place, every order of the segment statements.)
Per-frame proximity whoosh (this on the stack, ret 4): for every local racer fast enough (25+) it casts
a short ray from the car (ahead along its velocity, scaled by the slot car's speed factor) into the
world; a hit on an ordinary surface starts the whoosh once (debounced through m_nextTime) and
remembers the time, no hit after a hit plays it once more if the last hit is more than half a second old.

`const CRacer *racer = g_raceState.racerPool;`
walked, not indexed: its start value is set before the stream's (k2a)

`const CVec4 &reach = rv->dirA * 20.0f;`
h9a: bound to a reference, not a value (34)

## 0x00156300 CProximityAudio::PlaySound

FUNCTION: 0x00156300
esc504: MATCH with an explicit `params.m_looped = false` after the position (the constructor's m_looped store is
then dead, so m_46 is stored first, as the game); reordering the shared constructor instead lost 30 MATCHes in 10
audio TUs. History: esc502 39 -> 2: PlaySound is an inline candidate (`inline`, still emitted out of line for Update's two call sites, as in the game), so the aligned Update 0x155FD0 no longer re-homes FindSound's EBX id (esc500): FindSound conv SAME (16), then the game's store order volume, x, y, z, priority, maxDistance (2); left: the CSoundParams constructor's m_46/m_looped byte stores in the other order ([esp+0x56] first in the game; shared header, ~110 users, not changed). Earlier: the harness FindSound stand-in re-homed its EBX id param on the stack, so PlaySound pushed the id and saved no EBX; tried: soundcore-shaped FindSound/Play stand-ins 52->48, no CVec4 locals in the driver, dropping the Update call; suspect: alignment class of PlaySound or the Play stand-in re-homes EBX, try including the real FindSound 0x1C9E50 body; best score 48; esc264: ddc's statement order (priority, volume, maxDistance, y, z, x; pitch * range) 48 -> 39; the harness FindSound takes id in EDI (game EBX); no change from: the real 0x1C9E50 body as the stand-in, a second FindSound caller, a use of id after the loop (ddc); ddc's own 37 stores m_priority to a dead copy, not portable)
(older note: the game passes the sound id to FindSound in EBX (flags pushed) and Play gets this=ESI,
params=EDI.)
Position in EAX; volume and pitch on the stack. `this` is unused, so LTCG drops it, but the
method keeps thiscall's callee-pop (ret 8).
