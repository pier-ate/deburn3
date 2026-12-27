# Matching notes: src/camera/C_vt_003A94FC.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

C_vt_003A94FC: the game's source file of row 441 of config/xcu/header_profiles.csv. Part of cameratuning.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).

## 0x0015EF20 CChaseState::Setup

FUNCTION: 0x0015ef20 ?Setup@CChaseState@@QAEXHH@Z
(esc300 3 -> MATCH: the last ECX/EAX pair was the &pos temp; a `CShotLiveEye *live = car->m_live;` local
and `&live->m_pos` in the call give the game's `mov ecx,[ecx+0x204]; add ecx,0x30`. Older note: convention (this=EBX, slot=EAX, mode=EDX), registers (idx=ESI, lane=EDI), blocks and branches match; the compiler schedules the idx*5 computation after the table loads (game: before) and uses ECX-first/DL-temp in the segment tests; tried: ternary vs if for the 90/35 pitch, member vs free function, goto vs flag for the corner result, declaration order of idx/lane; esc148 79 -> 71: the corner walk decrements its counter first (ClearAhead's `count--` at the top, `while (n != 0)`), so `add ecx,0xffff` sits before the cmp as in the game; the corner decision as a __forceinline bool helper scored 108; hk6_05: seg local vs lane->m_table->m_segs[idx] re-read at each test, is5 local, m_5c store before the pitch, if-statements for the pitch (88), o-based table reload: all 71 or worse; suspect: the game does not hoist the [lane+4]/[table+8] table load above the mode test, ours CSEs it into a pre-branch load (edx) and the idx*5 temp lands in EAX not EDX; esc254 from ddc 71 -> 20: no `c` copy (plain member stores), lane read before idx straight through car->m_key, if/else pitch, seg after the pitch, pos local, the corner walk re-reading lane->m_table each test; esc297 20 -> 3: a `found` flag set in the loop (break) and `if (!found) inner = d > 0.5f; else inner = 0.5f > d;` after it gives the game's cross-jump direction (the found tail owns the shared jbe/mov al,1; a ternary, `if (found)` first, or goto found all keep 20); left: ECX/EAX for the dead &pos temp (pos inline in the call 20, pos declared before the seg tests 23, seg local vs re-read, inner declared earlier: all 3); best score 3)
Sets the chase camera up behind racer `slot`: mode 0/1/2 pick the pitch (90 / 0 / 90 or 35) and which side
of the lane the camera swings to (the lane's corner direction one segment ahead decides).

## 0x0015F0A0 C_vt_003A94FC::V02

FUNCTION: 0x0015f0a0
h3g: 16 -> MATCH with AILaneRight2 0x1744F0 taking (view, node, out) instead of (node, view, out).
h1g: the eye is row 3 of the pose matrix itself (`pose.row[3] = TransformPoint(..)`, the game's slot 0x80 inside the
matrix at 0x50), not a CVec4 q: with no block scopes that gives the game's frame (63 -> 30). car and live are read
before out->m_10 is written. The look-at point is its own vector (`at`; 24 -> 17), `rise` is named (row.y + h operand
order), and the pose's position comes from the LookBasis copy r, not from the matrix GetQuat reads (17 -> 16).
The last 16 were the spill of car: the game loads m_drv into ECX and spills EAX after it. Tried for it, no change: a CShotSubject local, a view / node local, live declared before its load, the 60.0f named
(31), car re-read from g_slotCars (57).
Enter (slot 2): the orbit camera's first pose. Same maths as Update but the basis is built facing along the
lane (AILaneRight2 + Emit), there is no ground snap and no Place; mvploop86: with this a trap the takedown
camera (CFlowTimer::Apply -> state Enter) kept a zero pose and the screen went white.

## 0x0015F270 C_vt_003A94FC::Update

FUNCTION: 0x0015f270 ?Update@C_vt_003A94FC@@ (h16a MATCH, 35 -> 0: the eye height raised in place through `float &y = eye.y` (12: the same
`y += h` on a plain local or on eye.y itself is still 35), and the real WorldSectionAt loop in the driver, unpinned (0))
History, before h16a: 35, in the whole-program link 23; the stand-in without its pin on pos cost 0x1630D0 / 0x1631E0 /
0x162A90 their match.
h3g (35 unchanged, about 50 forms): the snap result named or bound to a const reference 68-70, one variable shared by
at / d / off 35-37, y summed in a local before the store 34 (not used). The driver's WorldSectionAt stand-in without its
pin on pos: 25, but 0x162A90 / 0x1630D0 / 0x1631E0 lose their matches, also when CallSnap passes caller locals. Left: SnapToGroundShort's result has its own
slot in the game (frame 0x114, ours 0x104) and the eye.y + h operand order.
h1g: V02's levers (see there): `pose.row[3]` is the eye, `at` its own vector, the position from r; the sin / cos pair
is a new vector `off`, and the distance is p.Length(). Left: SnapToGroundShort's return slot (the game gives it its
own 0x10 at 0xd0, ours shares 0x20 with the other vectors: frame 0x114 vs 0x104), the this / car / rise spill order
(44 / 4c / 48, ours 48 / 44 / 48), `eye.y + h` (ours h + eye.y). Tried, no change: y / h / lim / rise named or not,
a pos reference, `at` declared first, m_stream result through a CVec4 (70), v[2] for the vectors (93).
Orbits the followed car: the camera sits on a circle (angle m_50, radius m_64, height m_60) around the
car's eye point, snapped onto the ground, and looks at the car; the shot's pose goes to `out`.

`float &y = eye.y;`
h16a: raised in place through a reference
