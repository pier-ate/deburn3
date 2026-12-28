# Matching notes: src/render/trackmesh.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x00038C60 HEADER_INLINE

FUNCTION: 0x00038c60
A header inline (include/render/instancedmesh.h): the game's Setup (0x3A740) keeps `rotate` in BL
across the call, which needs the callee to be an out-of-line COMDAT copy (esc31).

## 0x00038D10 Render_Begin

FUNCTION: 0x00038d10 Render_Begin
f13c MATCH (174 -> 0, harness): the frame (0x64, no slot shared) and the dirty-list count kept in ESI across
the SetVertexShaderConstant1 call both came from the harness stand-in of 0x34F840, not from this source
(harness/render/trackmesh.d3d.cpp: keeps the data pointer, direct stores only, writes EAX/ECX); here only
`m2` moved in front of `fog` (the game stores -2.0 before the fog constant). History: esc411 and earlier
tried six declaration orders and three negation forms against the 0x54 frame.
Sets the frame's fog and light vertex-shader constants (0x78, 0x61, 0x60, 0x70) from the current
environment entry, programs the fog render states and puts stage 0 back to the draw defaults.

`CVec4 col = g_environment.m_entries[g_environment.m_130].m_sunDir;`
the sun's direction (esc656: the field was named m_color)

## 0x000393C0 CLightVolume::SetType

B3_MVP_CULL_WORKAROUND (mvp_loop19r) is OFF since mvploop24: with the camera following the car (round 20)
and the physics fixes (round 22) the light chains draw with the original's CULLMODE; see the end of SetType.
FUNCTION: 0x000393c0 ?SetType@CLightVolume@@QAEXPAH@Z (MATCH i9b 12 -> 0: only the harness was wrong, its
driver did not escape g_graphicsManager.m_currentView; the link matched already. The notes below about 12 are history)
Each case sends its own pixel-shader constant (the game cross-jumps the calls' tails); the scroll
constant is built per arm as in SetTypeB, which also puts every stack slot where the game has it.
Case 8 sets pc.w in each arm (that places the pending pop after the w load, as the game does).
Before i9b (score 12): only the load order at the top of case 2 differs: the game loads g_graphicsManager.m_currentView
(ECX) and m_target (EAX) before the 0.5f / env loads, ours after them.
f12b (108 -> 12): case 2 keeps the view target in a named local declared first and calls
`target->m_placement.ToMatrix()`; that gives the game's ECX/EAX pair, which un-rotates the scratch
registers of case 2 and the default case and restores the game's cross-jumps (cases 1/2/default join at
`push ecx`). Tried after that: `const CQuatPos *place = &...->m_placement` (18: `add eax,0x20` before the
push), a `CViewCamera *view` local as well (12, same code), `CVec4 e = env;` first with `e = e * ty->a`
later (79).
f15b (12, same code, unless noted): the target line after the c40 stores or before the CVec4 declarations,
`target` declared at function scope, the env vector named in full in case 2 instead of through `env`: the
three loads are placed by the scheduler, not by statement position. `CVec4 e = env;` after the target line
with `e *= ty->a` later: 143.
f38d (12, re-measured, no new build): cases 1/7 open with the same pair as case 2 (`movss xmm0,[const]`, then the
env vector hoisted into XMM1 behind it), so the env load is a filler behind the first constant load in every case;
in case 2 the game has the two view loads in front of that pair, ours behind it.

## 0x00039D60 SetBlurPassStates

`SConst4 blurConstants(krBlurDepthScale, 0.0f, 0.5f, -0.5f);`
esc62: the game's 0x4B7FFFF0 (0x386FD8), not 2^24

## 0x00039F60 SetTrailPassStates

 about the fraction; one word, as SLightTypeA's: esc124)

## 0x0003A740 CLightVolume::Setup

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
