# Matching notes: src/frontend/screens/movieupdate.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

esc66 (esc44 wrapper): called straight from Slot0's aligned body, CB3FrontEnd::StreamReady 0x151D0's callee
CMovieFrame::Create 0x1C9200 (via 0x1C92C0) lost EBX in the final link (tools/ebxhunt.py).

esc593 (esc577's sublink fix): called straight from Slot0's aligned body, CSfxPlayer::Func_141440 carried the
aligned context down to FindSound 0x1C9E50, which lost its EBX id in the whole program (keep-ddmin culprit on
the C_vt_003AD188 path, esc591).

esc680: the accept test as a forwarding inline (esc500 case 2, as NoticeAccept in playvideo.cpp, esc504).
Written in Slot0, an aligned holder, the ButtonAPressed call re-homes 0x179D0's edge (game EBX) to the stack in the
whole program (`ebxhunt hunt --ltcgfull 0x179d0:ebx`: this object alone), which also broke its callers 0x25050
and 0x26D30 (`push 1` for the game's `mov bl,1`). esc502 measured this helper at 93 -> 103 in this harness.

The fader set-up's deleted 16-byte object (the `and esp,-16` frame of Slot0; the sibling notice screen
0x871D0 gets it from its FeFaderBegin helper). Call-free, so the callees keep their register parameters (esc311).

## 0x000787C0 C_vt_003ABEFC::Slot0

FUNCTION: 0x000787c0 ?Slot0@C_vt_003ABEFC@@UAEXXZ (f43d 67 -> MATCH: (a) the inlined SetMode(3) is CMusicPlayer::SetModeReread
(musicplayer.h; 67 -> 19); (b) the camera vectors are the sibling 0x871D0's three CVec2 locals declared size, pivot, anchor
(the game's slots anchor +0x18, size +0x20, pivot +0x28 and its store order), not an align(16) CFeRect + offset; the
`and esp,-16` frame comes from MovieFaderFrame's deleted 16-byte object. f43f (whole-program link 8 -> MATCH, harness
MATCH kept): the four leave stores of the close arm sit inside EACH result arm with the flag first, as in the sibling
0x871D0 (the game's `cmp [ebx+4],edi` in front of the hoisted stores; f42l's rule). History: w25d 103 -> 67: (1) the driver's CB3BackgroundComponent::Close stand-in was `m_active = false;
m_handle = 0`, which made the caller's `m_active = false` before it a dead store (and put the later zero stores through a
`xor dl,dl` register); the real 0xBA990 reads +8 and writes +0x65..+0x67 only, so the stand-in is opaque (reads m_layer, calls
g_efOp) and the game's immediate `mov byte [m_active], 0` before the call is back (103 -> 75); (2) the camera rect set up as
`r.max.x = g_feBackgroundWidth; offset = {0,0}; r.min.x = 0; r.max.y = 352; r.min.y = 64` (the game's store order, 0x78A0E..) 75 -> 67;
separate CVec2f locals instead of CFeRect lose the `and esp` frame (301). Left: the inlined SetMode(3) copies the old mode to ESI
(`mov esi,eax` / `lea eax,[esi-1]`, musicplayer.h: merge item), the three camera locals' slots (game: r at +0x18, offset at +0x28;
ours offset below r). Before w25d: annotated as matching but the harness differs (drift check 2026-10-04; never matched at its last edit, tools/driftbisect.py); esc281: g_feFade.m_result = 0 before the m_b38 copy, 146 -> 140; esc502 tried: `MenuAccept(0) || ButtonAPressed(true, 0)` in a static __forceinline helper gives ButtonAPressed 0x179D0 the game's edge=EBX (conv SAME, and the game's `mov [esp+0x18],ebx` this spill appears) but 93 -> 103 (the case-1 fader stores then go through a `xor dl,dl` zero register); a plain `inline` helper was not expanded (111); not kept)
esc209: CFeCamera::Setup re-declared (out, anchor, colour, pivot, size) and its stand-in given the real body
(this=ESI, size=ECX, pivot=EDI): 167 -> 151.
Older: frame and block structure match; register allocation differs (this in ESI not EBX, the SetMode "restarted" flag in BL not a stack slot), most likely because the stand-ins for the loader, widget and music callees do not get the game's conventions
Per-frame update: 0 load the movie, 1 fade in, 2 play until skipped or done, 3/4 leave.

f43f: the four leave stores inside each arm, the flag first (see the note above the function)

`g_feFade.m_result = 0;`
first (esc281: the game stores it between the m_b38 load and its store)
