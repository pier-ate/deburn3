# Matching notes: src/audio/layeredloop.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

Per-layer tuning (0x0040F798-0x0040F7E4, zero in the XBE; nothing in the game writes them).
(q35x) They lie inside g_soundMgr (0x40B310-0x411E78), behind its random generator; they were ten arrays of their own.

## 0x00152400 CLayeredLoop::UpdateLayer

FUNCTION: 0x00152400 (j1a 23 -> MATCH: `life` in a local between pitch and gain (every float row the game's, f38m), and the fade
reset written once per arm of a layer test, which breaks the this / layer tie. Older notes below.)
(h16a, 23 holds: as a free function taking (loop, layer) the convention is the member's, (layer, loop) swaps ESI/EDX;
with the `life` local of f38m every order gives this=EDX, layer=ESI, so the tie is not the parameter order.)
(f9c 28 -> 23: this=ESI / layer=EDX now agree. `(m_volume * gain) * LifeScale()` gives the game's
m_volume * gain first (unparenthesised VC built life * m_volume). Left: the game computes life * 0.04 into XMM4
before the sample-rate branch (between the pitch and gain products) and multiplies by it last; ours converts
m_life after the branch and multiplies by the 0.04 literal from memory. Worse: a named `float life =
LifeScale()` after gain / before pitch (45) or between pitch and gain (35), the volume statement before the
frequency (92), `gain *= LifeScale()` (62), the scale written out `((float)m_life * 0.04f)` (29).)
(f38m, 23 holds: with `float life = LifeScale();` between pitch and gain and `(m_volume * gain) * life` EVERY
float row is the game's (life in XMM4 before the branch, the rate in XMM5); the 35 rows left are only
this/layer exchanged again (ours this=EDX, layer=ESI). So the body is that form and the open point is the
ESI/EDX tie of the two parameters. Same 35: life spelled out, const, two statements, three volume statements, a
volume local, an if/else for the rate, a slot pointer in the fail arm, a voice local before SetParams. Worse:
life before in (74) / bend (50) / pitch (45), after gain (45), a rate local (45), `<=` guards (55), `1 - fade`
(62), member-wise or cast pos copies (64-85).)
(h4h, 23 holds after 1231 generated forms: the rate, volume, fades and SetParams repeated in both layer arms, the
fail arm once per test, ramp / lerp helpers, a named life, clamp results in locals, every order of the five values.)
(older: this/layer swapped: the game has this=ESI, layer=EDX (kept across the out-of-line CgsSoundParams ctor), ours this=EDX, layer=ESI; the rest lines up but for one mulss xmm1 schedule. tried: <= guard, member pos copy (esc39), pos before params, if/else fail arm (worse 67), early-return fail path, sound ternary, voice slot pointer, m_voices[layer] in fail arm, life computed before gain (31 diff lines vs 33, same swap), free function UpdateLoopLayer(layer, loop) (sv83_02: identical, param order is not the lever); flags37 |= 4 before the fade stores fixed the fail-path schedule (53 -> 45); fail arm split first (45, same); slot pointer &m_voices[layer] (45); life read once (77, worse); suspect: allocation tie between this and layer across the ctor; best score 45)

j1a: the same store in both arms: VC merges them after counting uses, which gives `this` ESI and layer EDX
