# Matching notes: src/app/oneplayerstage.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

The race tasks (provisional name oneplayerstage.cpp; config/tu_split.csv tu 18, 0x19FB0-0x1AF30,
vtables 0x3A9ACC and 0x3A9E5C): the single-player race task, the online race task and their
base class's shared slots. include/app/racetask.h describes the classes.

The module starts with the out-of-line copy of core/maths.h's IsNearZero (0x19FB0).
(q37x) All code reads this file's copy of the header's 1/65536 (0x00384208): its name for the other files.

`#include "net/sessionhost.h"`
IsSessionHost (esc41)

The file's own data (q37x: in front of the code, because the game has its texts behind those of the functions, and the text a file writes last comes first).
(q27x) English praise texts, four grades each for jumps, drifts, driving in the oncoming lane and near misses. Nothing reads them; the retail
game shows texts of the language file instead.

`char *g_slotData = (char *)&g_saveGame;`
0x003C838C (q31x: from profile/profiles.cpp; its readers are there and in gameobj.cpp)

## 0x0001A130 CB3OnePlayerStage::Update

The 640x480 -> screen scale as a named-result CVec2 (built at [esp+0x20] and copied out through
EAX/EDX before SetPromptText, 0x1A46D..0x1A497; esc523).

esc598: the IntToWStr call goes through a forceinline helper (esc568's wrap rule). Called directly from this
realign16 body it takes IntToWStr's dst out of EAX for the whole program (sublink string/wstring + worldtime: dst on
the stack; 64 callers, FormatDistance 0x640B0 among them); the game keeps EAX with the same frame.

The prompt's position and pivot are expression temporaries in the game (w50b: by-reference parameters, then the
address, so VC packs their slots).

## 0x0001A1E0 DrawRaceMessages

FUNCTION: 0x0001a1e0 DrawRaceMessages
h16c 49 -> MATCH: the screen scale is read whole and then scaled (`r.x = w; r.y = h; r.x *= k; r.y *= k2;`: both
conversions leave before the unit's stores, 49 -> 23), the tint is `colour * unit` (6), and RaceMsgPrompt takes the pivot
before the tint (0).
Older notes: h9c 49 unchanged, 88 forms: 46 with r.y stored before r.x in the scale
helper, not kept because the game stores x first. h5p 149 -> 49: the unit as nested by-value inlines before the sprite and the scale, `unit * colour`, RaceMsgPrompt's parameters reordered (the argument evaluation order places the temporaries), locals declared colour, msg, height. Left: the game converts m_height for the scale before it builds (1,1,1,1), so XMM0 / XMM1 trade places from there on. History: w50i 168 -> 149: the SetPromptText pos / pivot / tint as expression temporaries through RaceMsgPrompt (const-reference parameters): frame 0xB8 = the game's (was 0xD8); left: the (1,1,1,1)/255 divps is computed late (game: before the scale builder; moving the unit above `scale` 172), colour in XMM1 vs the game's XMM3; w49ai: the 0x20 frame difference is slot sharing: in the game the (1,1,1,1) temp is stored at [esp+0x10] (the arms' colour slot, rows +24B..+25D) and the 255 splat source at [esp+0x20] (shared with the scale builder), ours puts them at [esp+0x60..0x6C] / [0x38]; an explicit `{ CVec4 one; ..; unit.v = div }` block around the unit computation does not make them share (168; unit before scale 170), so sequential-block sharing is not triggered for the forceinline helpers' locals; esc523: 361 -> 180: the colour is a register value built per arm
(RaceMsgColour), scaled by (1,1,1,1)/255 into a separate `tint` object, g_worldTime read after the second CanRestart,
arm 3's `!(d < 1 && d >= 0)`, the screen scale a named-result CVec2 made before SetPromptText; left: frame 0xD8 vs 0xB8
(slot sharing of the temporaries), XMM numbering (colour XMM1 vs XMM3); esc435: colour divided by a 255 splat (divps) as the game: 398 -> 361; older: ~185 diff lines: same
branches, constants and calls; racer now arrives in EAX->ESI as in the game (field and mode re-read after the vcall, buf = {0}), frame 0xB8 (ours 0xD8: the
UTF16 buf sits at [esp+0x34], unaligned, in the game), the g_game.current load is hoisted ahead of the zeroing; not tuned;
f13b 180 -> 168: the final size products are `tmp.size * scale` (the game loads scale and multiplies by the tmp field);
unit before scale as the game orders them: 182 (the (1,1,1,1) temp still gets its own slot 0x60; in the game it
shares the arms' colour slot 0x10, the 255 shares the scale builder's 0x20 and the scale sits at 0x30/0x34))
The centred race message of player `racer`: the countdown digits (255,230,125) while the race
start time is ahead (and the mode does not use a rolling start, slot 46), text 0x4A5 fading in over
the last 1.2 s of a rolling start (50 high), and text 0x4A3 (GO) for one second after the start.
Laid out as a prompt sprite 60 high at (centre, 180) and drawn at once through its draw callback,
scaled from 640x480 to the screen.

`CVec4 colour;`
esc523: built in each arm (0x1A294, 0x1A35E, 0x1A399), scaled by (1,1,1,1)/255 at the end

esc593: the game's `and esp,-16` frame of 0x1A590 from a call-free forceinline helper, not a dead CVec4 in
the body (an __m128 holder in the whole program, esc591's 0x828F0 rule).
