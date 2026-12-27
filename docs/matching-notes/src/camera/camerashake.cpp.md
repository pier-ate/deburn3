# Matching notes: src/camera/camerashake.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x0015B6D0 C_vt_003AA118::Begin

`m_from = g_blendWaves[2].m_duration;`
q31x: these two were globals of their own at the fields' addresses

## 0x0015B750 C_vt_003AA118::Update

FUNCTION: 0x0015b750 ?Update@C_vt_003AA118@@
History (f9b 57 -> MATCH; stuck at 57 through esc530). Four levers, each needed:
(1) the pose product through a named `CMatrix r = m * q; q = r;` like the three turns: the result is read
    from its stack temporary, not through EAX (57 -> 45);
(2) the angle products rx, ry, rz written BEFORE the in-place scales, and the wave locals declared in the
    game's zero-store order (a14, a28, a20, a24, a18, a1c): the pitch product's m_to load then comes early
    and the scales use XMM4 (45 -> 11);
(3) the z shift as its own local (`shiftZ = m_to * a18`) while x, y and the m_10 push are scaled in place:
    a18 then has one reference fewer than a1c / a20, which orders the equal-count slots as the game has
    them (a18 0x18, a1c 0x1c; 11 -> 2 with (4));
(4) the scales in the order a20, a24, a18, a1c.
The local names are the game's stack slots. Not needed: an `a14 = rx` write-back. Tried on the way (105
variants): a20 scaled first (31-63), all seven `*= m_to` in place (72-84), every order of the four scales,
the m_10 add before the pose is read (45) / after FromMatrix (34), a `static __forceinline TurnMatrix`
helper for the identity + three turns (133), named locals for both a18 and a1c (9), for a1c only (5).
Advances the blend clock (frame time, or the audio clock in mode 1 of m_1C), leaves the flow's
sub-state 15 once the blend is over, otherwise sums the wave values of the current mode into three
turn angles and a shift, scales them by m_to, builds the turn matrix about its own axes and applies it
to the object's pose.

## 0x0015BC50 BlendWaveValue

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
