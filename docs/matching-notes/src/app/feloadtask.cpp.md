# Matching notes: src/app/feloadtask.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`#include "frontend/widgetmgr.h"`
g_widgetMgr.m_w60C0.m_slotB (the lobby cursor; esc71)

The file's own data (q37x: in front of the code; its texts 0x3A8428-0x3A8470 are the first the file writes, those of its functions lie in front of them).

## 0x00014760 CB3FrontEnd::Reset

CMusicPlayer::SetMode (audio/musicplayer.h) as Start inlines it: the game forwards the just-stored
mode here (no `m_mode == 4` test on the paths with no call after the store), so it goes through a
plain view of m_mode, not the header's volatile one (which Stop and StopMovie need). (ddc's form, esc245)

## 0x00014860 CB3FrontEnd::Start

FUNCTION: 0x00014860 ?Start@CB3FrontEnd@@
(formerly not matching: the body was already right; four callees (0x19AE10, 0x17450, 0xFD710, 0xFD720) had no
stand-in, so they all resolved to one address in the harness; esc272 added them to feloadtask.stop.cpp)
Front-end loader start (virtual slot 1): status table mode 0, stop the sounds, then the steps
(+0x238) 1..0xC: the buffers for Data/Frontend.txd and Data/stagehed.bin, the environment,
the bloom, the music player and the SFX banks; then the online lobby hookup, the menu flow's first
state, the race task start and the view. Returns true when the front end can run.

## 0x00014C80 CB3FrontEnd::Update

FUNCTION: 0x00014c80 ?Update@CB3FrontEnd@@
(esc123: the game's `mov eax,[..]; test eax,eax; je; mov ecx,eax` vcalls = the member read twice,
test and call (a reference here); a pointer local loads ECX directly.)

## 0x00014FB0 CB3FrontEnd::LoadMovie

FUNCTION: 0x00014fb0 ?LoadMovie@CB3FrontEnd@@
f13b 136 -> MATCH: each of the four Open / Play calls has its own `if (!..) return false;` (the game tests
AL and returns after each call; a shared `bool ok` tested once merged them and moved the EDI save).
Opens the soundtrack of the current movie (voice or stream) and sets its volume from the music
and sfx percentages. Returns false only when the engine refuses to open it.

Points an empty buffer at `base` (esc82: an inlined helper; its `size` argument is read before the
pointer stores, as in the game).

## 0x000151D0 CB3FrontEnd::StreamReady

`MATCH_VOLATILE int h;`
MATCH_VOLATILE: only form found (plain loses MATCH 0x151D0 and two callers' MATCHes in this TU)

Fades a stream voice out (state 5, RenderWare stream state 1) unless it is already stopping, releases it
to the voice pool and forgets it (the same idiom as audio/trackaudio's ReleaseStream).
esc678: __forceinline (the whole-program link called an out-of-line copy from StopMovie 0x152E0; the game
has none).

## 0x00015500 CB3FrontEnd::Slot7

(q38x) A size, 7 / 20 by 7 / 30, that game/gameobj.cpp has too; nothing reads it.
