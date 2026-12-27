# Matching notes: src/audio/audio_r394.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

audio_r394. Part of C_vt_003AD188.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).

Sets the current listener's level and marks it changed. The dirty word is read and written through volatile (m48x, 0x13FA60 2 -> 0): the
word is then a value of its own, takes its step in the EAX / ECX / EDX rotation in each arm, and the two equal updates are joined only
after that. A plain `|=` is joined before it (2), as are a bit field, a named copy and a setter; volatile in one arm only 10 / 22.

## 0x0013FA60 C_vt_003AD188::Reset

FUNCTION: 0x0013fa60 ?Reset@C_vt_003AD188@@UAE_NH@Z (m48x 2 -> MATCH, 29 builds: the game's rotation has one step more between
the two listener loads than ours had, and leaves no code for it; see SetListenerLevel.)
Stops the listener and binds the control to a player (the flow and slot only in network races).

## 0x0013FB30 C_vt_003AD188::Update

FUNCTION: 0x0013fb30 (i3a 16 -> 0 without a source change: the harness bodies of the listener ref's SetUp / SetFront read the vector
like the game's instead of keeping its address, so the local matrix does not escape. h2h 46 -> 16: `pos += row[1] * 2.0f` written in each arm (VC merges the tails), not a shared
`fwd` added once after the if. Left: the first arm's matrix copy, [eax+0x30] loaded early and [esp+0x60] stored after the subps;
600 generated forms no lower, build/agent_h2h/ls.py. This body scores 0 in the whole-program relink of the h1 snapshot, so the rest is
the harness context: a sublink with audioengine + vehicle/* gives 15, plus render/radialblur or net/C_vt_003AC6E8 only the g_game
register is left. `HARNESS-ORDER: drv-first` and a second user of the CVec4 operators in the harness: 16; h1h (no gain, 20 forms): the game skips ECX in the scratch rotation after ToMatrix. AssignRef for the m_0c store 50, m_0c before pos 52, flow as FLOW_POS(m_flow) 51, `m = &local` first 61 / last 70, the matrix by const ref 65, time first 74, an at-vector copy 114; Vec4Sub, a ref, m->row, AssignV and a quat ref are neutral. Only register choices: the game keeps `flow` in EDX and reloads m_flow into EAX after the m_0c store, pushes the operator-=/+= operands through EDX/ECX where we use ECX/EAX, g_session via ECX; needs HARNESS-LINK /d2:"-inlT56 -inlfcsw20" in the driver so the CVec4 operators stay out of line; tried: inline_depth(0) (inlines CMatrix= and *float out of line, worse), forceinline matrix copy, statement order of m_0c/pos, typed session local)
Places the 3D-audio listener: from the camera flow's pose while it plays a fixed camera, else
behind the player's car.

`pos += local.row[1] * 2.0f;`
0x3B1688 = 2.0 (was 0.5: esc615 behaviour fix)
