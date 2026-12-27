# Matching notes: src/frontend/widgets/C_vt_003AB4F0.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

q25x: this file's krLayoutSizeY (0x0056FDE8) is external under a name of its own, because C_vt_003AC014.cpp, C_vt_003AC06C.cpp and
backgroundopen.h read it (code of this file that the game expands there) and have a krLayoutSizeY themselves. The name keeps the .bss order.

`const float krBoxY = krTitleBarHeight + krHelpBarRowHeight;`
0x0056FD0C 96 (q28x: the second term is loaded first, 0x2A2960)

## 0x000B9620 CB3BackgroundComponent::Open

FUNCTION: 0x000b9620 ?Open@CB3BackgroundComponent@@ (h15w MATCH 64 -> 0: rewritten at normal inline depth, only the colour copy
in a depth-0 helper; every case builds its own CVec2 size / pivot / anchor in a block (no function-scope vectors, no volatile
parameter), and case 0 stores the movie id inside its test. History: 64, h6w: 11 more forms, none better (without the inline_depth(0) 150-179: the game calls CVec4's operator= 0x116A0 out of line). 95.9%: every instruction and register is the
game's except the stack slots of the case-local vectors and spills (ours 8 lower; cases 3/6 and 2 reversed);
esc263: the Setup calls' `mov esi,g_feCamera` order fixed by FeCameraSetup (camera last), 126 -> 106;
this on the stack, mode on the stack, ret 8; esc377 (score 98): the game never uses [esp+0x10..0x17] (lowest
local slot 0x18: l2 spill 0x20, texId spill 0x18; case 3/6 size 0x20, pivot 0x18, anchor 0x30) while ours packs
from 0x10 (anchor 0x10), as if the game had an 8-byte slot live across the whole function that no instruction
touches. Tried: case 2's aligned colour declared at function scope (61: spills right, but frame 0x54 vs 0x44,
not kept), per-case pos/size/pivot in cases 2 and 5 (76: frame 0x44, but spills 0x18/0x14 and case 3/6 at
0x28/0x20/0x18; not kept), a dead
`V2 pad; pad.x = 0` (removed entirely, 98); esc378 98 -> 64: the "unused bottom 8 bytes" were OUR extra
local, not a game slot: case 2's marker sprite reuses pos (the game stores (0,0) into pos's slot again), so a
separate mpos was 8 bytes too many and shifted every case-local vector down. Left: case 3/6's V2 slots (game
pivot 0x18, size 0x20, anchor 0x30; ours anchor 0x18, pivot 0x20, size 0x30), case 2's colour (game 0x20,
below the function-scope trio at 0x30/0x38/0x40; ours on top) and a moved [esp+0x24] store in cases 0/1.
Tried (esc378): case 3/6 declaration orders (no slot change), colour at function scope before/after the trio
(68: frame 0x54), unaligned colour (no change), a block with its own V2s per case-2 call (61 but frame 0x54),
with FeCameraSetup's pos/pivot args renamed (no change), every V2 case-local (104: all 8 lower again);
esc383, case 3/6 only: anchor = function-scope pos (64, pos lands in the 0x28 gap), all three function-scope
(92), anchor = function-scope size with case-local size/pivot (72: size 0x20 / pivot 0x18 now the game's,
anchor 0x28 vs 0x30), anchor = function-scope pivot (69))
Opens the fader/overlay in `mode`: 0/1 a 64..352 box (over the movie when the loader mode is 0x17), fading
to 0.8 / out; 2 the full-screen movie picture plus a 10x10 marker sprite; 3/6 a plain full-screen rectangle;
5 the letterbox texture; 9 fade to 1.0/0.8; 10 the movie box fading in; 11 no sprite; others restart.

q23x: stored at once, as in the other cases. The detour over a local (i9t), needed while the size came from two exported globals, let the
link load the file's own constants in front of the call (28)

`mark->SetImage(&anchor, &pivot, &size, &colour, g_feTexture464658, &g_iconRects[0].uv0, &g_iconRects[0].uv1, 0);`
q3x: 0x5576B0 had a second name here, defined nowhere

## 0x000BA100 CB3BackgroundComponent::Update

FUNCTION: 0x000ba100 ?Update@CB3BackgroundComponent@@QAEXXZ
MATCH since esc305 un-escaped the driver's never-address-taken globals. Older notes: (4 moved:the m_38 store and the g_fe464660 load come before the push 0/uv1 lea, where the game sinks them after; the named `parent` copy local fixed the ECX-before-movsx order, 27->16; tried: store after Alloc/base/uv0/uv1/size/at end, reread m_38 for the call, tex local, uv built from globals, Start-style tmp copy+block; suspect: g_fe464660 is a member of an address-taken object, so its load is ordered after the m_38 store; best score 16)
Builds the fader's image sprite (+0x38) from the texture the front end loaded.

---- 0xBA1C0 (promoted from the mvploop84 MVP draft; this=ESI, t on the stack, ret 4) ----
The sibling of FadeTo for the loader picture: allocates its four sprites at +0x38/+0x3C/+0x40/+0x44 (layer + 2)
on first use and lays them out over g_fe464660: +0x38 the picture at (0, 0) with its original size
(width g_fe_56FD78, height g_fe_56FD20 + 1) and +0x44 a bottom strip at y = g_fe_56FDC4, both Draw2DImage; +0x3C
and +0x40 two icon quads (DrawFeQuadIcon92, texture 0x92: the game's `mov ecx,0xF96A0` at 0xBA5D0, esc406 fix;
was DrawFeQuadIcon90) at y = g_fe_56FE18 + 1 and g_fe_56FDA8 whose +0x30/+0x34 floats are
(1.0, flag) and (flag, 1.0). flag is 0 for t < 0 (every caller passes -1: OpenCarShow 0x717B0 and the other
car-show/lobby screens) and t otherwise (the t >= 0 case also rebuilds a fifth sprite at +0x48 through SetImage
with the tint g_feFade.m_colourF0.w = t; not drafted here). While this was a trap (round 83) the picture sprite kept
the loader movie's layout on the car-select screen, drawing the stale movie texture as noise over the scene.
CFeSprite::SetImage with by-reference vector arguments: the call's CVec2 values are expression temporaries.

One of the loader picture's two image sprites (the picture, the bottom strip). l1x: SetImage's body, inlined, with every
vector a temporary of the caller's argument list (105 -> 16): VC then builds uv1, uv0 and size before the first store.

`CVec2 *uv = (CVec2 *)((int *)s + 8);`
m1x: +0x20 .. +0x34 all through one pointer (16 -> 0; each on its own: 16-28)

## 0x000BA1C0 CB3BackgroundComponent::Func_BA1C0

FUNCTION: 0x000ba1c0 ?Func_BA1C0@CB3BackgroundComponent@@QAEXM@Z (MATCH, m1x 16 -> 0: LoaderImage's four field writes through one pointer; l1x 105 -> 16: every vector of the four sprites is a
temporary in the helpers' argument lists; left: the first image's `xor edx,edx; mov [eax+0x34],edx` 14 rows late (35 forms:
16 or worse); i8x 108 -> 105: the UV base named and loaded first, one use left on the global; a separate helper with its own store order per quad gives 101, not kept; i4x 137 -> 108: the UV base read from g_fe_56FD1C at each use, so all the XMM registers are the game's; left: the quads' store order and temporaries (~500 forms of the helpers: none below 108); i1x 147 -> 137: the quads' UV pairs as assigned temporaries; ~300 orders of the helpers' stores, of base / right / width and of Place's arguments leave the zero / base swap; h11w 345 -> 147: two helpers (image, quad) instead of one with a flag, `right - base` named once after the t arm, the two heights read from their globals at every use; the frame is the game's now; left: zero in XMM1 / base in XMM2 (ours swapped) and the quads' store order; older: w50b 377 -> 345: the SetImage call's five CVec2s are expression temporaries (SetImageRef: const-reference parameters, then the address) and uv0/uv1 are declared before pos/pivot/size, so the arm's slots and push order are the game's (pivot 0x8, size 0x10, uv1 0x18, pos 0x20, uv0 0x28 in the game, all +0x10 in ours); left: the game's loop counter / flag / texId share the pivot slot at the bottom of the frame and ours keeps counter+flag (one slot) and texId below the temps, 0x48 vs 0x38; tried w50b: the uv window as a CFeImageCtx-style overlay (`view->uv0 = CVec2(base, base)`, 366), uv temps through a const-ref copy helper (354), flag as `t < 0 ? 0 : t` after an `if (t >= 0)` arm (381); older: register numbering and frame: same instruction stream, but the game keeps zero/t/base/right/width in XMM1/3/2/7/6 (ours 2/4/1/3/6) and its frame is 0x38 (ours 0x48, the colour CVec4 and uv/pos temps are not packed like the game's); tried: 4 builds: Place helper with float stores, CVec2 uv0/uv1 int-copy helper, hoisted base/right/width locals, flag assigned per arm; w27d (377, no change): the game's frame is exactly colour 16 + the BA1C0Sprite temps 16 (its uv0/uv1 int-copy slots share the frame bytes of the dead texId spill [esp+0x10] and the loop counter), ours gives the four BA1C0Sprite temps their own 16 bytes (0x48); the game also computes `right - base` and the `(h + 16) * 0.0625 - base` product into XMM0/XMM4 with the zero in XMM1 and base in XMM2, i.e. 2/3 of the diff rows are the XMM number shift of that one frame/register choice)

matching (i8x): the UV base is named once; one use below still reads the global, else zero and base swap XMM homes

esc66 (esc44 wrapper): called straight from Slot0's aligned body, CB3FrontEnd::StreamReady 0x151D0's callee
CMovieFrame::Create 0x1C9200 lost EBX in the final link (tools/ebxhunt.py).

## 0x000BA6A0 CB3BackgroundComponent::Slot0

FUNCTION: 0x000ba6a0 ?Slot0@CB3BackgroundComponent@@ (harness match since h18w 6 -> 0: MovieFadeClock used twice, in the test and in the product; older: esc573 tried: the two zero stores joined under
`if (!m_66 || !m_67)` (50), nested else-if, a goto join, a `float *fade` local (all 6); permuter 600 s mix: 6. The
game keeps every 0.0f compare in XMM1 (one CSE zero) and gives the post-call store its own xorps XMM0; ours
stores the CSE zero and copies it. Earlier: esc275 8 -> 6: `float &f = m_fade` declared
inside the `m_fade >= 0` block (test still on m_fade) loads m_fade first for f*g_fe_56FDCC and f+dt like the
game; left: the post-LoadMovie join copies the stored zero into the compare register (`movaps xmm1,xmm0`)
where the game re-materialises it (`xorps xmm1,xmm1`); tried esc275: operands swapped (g*m_fade, dt+m_fade)
and *(float*)&arg in the add (canonicalised, 8), fade value local (25), `this` copy (8), reference over the
test (6) / over the zero stores (12) / mul-only (8) / separate refs for mul and add (12), `!(m_fade < 0)`
(30), `0 <= m_fade` and a const zero (6); esc263: the Setup call's `mov esi,g_feCamera` order fixed by
FeCameraSetup's camera-last declaration, 15 -> 8)
f3b (still 6, ~90 variants): grid of 63 over which of the six m_fade accesses (zero stores, >= 0 test, 0.4
compare, mul, -1 store, add) go through the reference: 6 needs mul AND add through it; the add through it is what
turns the game's second xorps into the movaps (add plain: xorps right, both operand orders wrong, 8); never both.
Also 6: m_fade = 0 / 0.0 / a static const / an inline setter, `f = f + dt`, const reference, a sub-struct pointer
(this+0x58)->time for the block or for everything, the level in a local or a lerp helper; worse: a real float
parameter (pinned thiscall helper, plain adds: 14, the movaps appears there too, so the int/float argument is not
the cause), `limit = 0` after case 1's if (33), speed initialised to 1 (30), a non-const static zero (16+).
f38k (still 6, 7 forms): the stored zero as `(float)zero` of an int local, `dt - dt`, `0.0f * 1.0f`, the call
result in a bool local stored after the zero, case 1's test as `m_fade < limit`: all 6 (VC folds each to the same
CSE zero); the zero store in front of the call 31. Both arms end in one shared tail in the game too (jmp 0xBA7CA).
Per-frame update (slot 0; the argument is the frame time as a float): fades by m_style, loads
the movie and sets the camera sprite up once it streams.

h18w: the clock taken again, not `now`: the zero after LoadMovie is then made afresh as in the game
