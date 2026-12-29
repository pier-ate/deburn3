# Matching notes: src/world/eventdata.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x0018B250 CB3GameData::Prepare

FUNCTION: 0x0018b250 ?Prepare@CB3GameData@@ (h14c: the path count of case 13 is a field of g_world
too; as a global of its own it did not alias e->splines in the whole-program link (39 there). h13c 47 -> MATCH: AddSlot called once per arm of an if / else-if chain, its stores
in ascending order (the merge turns them round). h12c 140 -> 47: case 15 writes the road segments and the pickup
state through g_world (SWorldPickupView): the segment loop and the eight stores above it are equal now.
h9c 140 unchanged:`e->trackData = e->splines; e->trackData += size;`
scores 127 but stores twice where the game stores once, so it is not used; 26 forms of the road-segment loop (inline setters,
pointer walks, g_pickupState escaped) and of the slot block change nothing. w16c 208 -> 140: case 11's end pointer: `char *end = g_trafficSystem; if (b58B) end += A; else end += B; e->splines = end;` (the game loads the traffic pointer before the branch and stores once after it: 208 -> 155); one function-scope `int i` for the three case-0x17 table loops (the game's loop counter and offset slots [esp+0x10]/[esp+0x14] are shared by all three: 155 -> 140, stack-slot rows 13 -> 0); left: the road-segment loop re-reads g_pickupState[1] in the game (an int-typed store, escaping: no change) and that shifts the register choices of the eight g_pickupState stores above it (game eax/ecx/edx rotation); the last loop keeps `or dl,0xff` (m_0A = -1) and plain in BL in the game, ESI = byte offset, EBP = counter (a `signed char none = -1` local is propagated; stmtsweep: 138 by moving `s->rec = rec`, not kept); esc662 254 -> 208: case 5's loop bound written `((int *)e->lock)[0x98]` (re-read through e each pass; the id is then hoisted by the compiler); an `__int64 id` local 257, with the new bound 307, compare reversed 266, `ids` pointer 271; esc523 377 -> 254: id compared as __int64 (offset now in the game's
slot), ptrs[] filled by an unrolled loop (e->data re-read per store), one whole Seek/Read call per b58B arm (common
prefix hoisted), `int n = 0; if (lock) n = ..` presets; left: case 5 hoists id (ebx/eax) and re-reads e->lock per pass,
case 11 splines = traffic + size (traffic loaded first), road-seg loop re-reads g_pickupState[1] (escaping it: no change),
a 0xFF byte kept in DL; esc440 378 -> 377: idLo/idHi read into locals before the case-5 search loop (the game hoists both into EBX/EAX); left: the game keeps offset's 0 in a stack slot ([esp+0x14], reloaded on the not-found exit) and walks `lea ecx,[tab+8]` re-reading e->lock->count through e each pass; earlier: frame 0xc vs 8 (game keeps flag bytes/loop counters in stack slots); case 5 table-search loop reloads m_560 per iteration and hoists idLo/idHi in the game; tried: seek as __int64, case order, offset=0 removal, e0/e4 order)

esc662: the bound re-reads e->lock each pass (mov ebp,[edi+0x560]; cmp edx,[ebp+0x260]); with
it the compiler hoists the id into EBX/EAX as the game does.

esc523: 64-bit compare (mov ebp,[ecx]; cmp ebp,ebx; .. 0x18B390)

esc523: one whole call per arm; the compiler hoists the common e->file / vtable / push 0
above the branch (0x18B542, 0x18B596)

`char *end = (char *)*(int *)&g_trafficSystem;`
w16c: loaded before the branch, one store after it (0x18B3A9..0x18B3DD)

`int i;`
w16c: one counter for the three table loops (the game's slots [esp+0x10] / [esp+0x14] are shared)

`int n = 0;`
esc523: preset before the test (xor eax,eax 0x18B8C6)

## 0x0018BF50 CB3GameData::IsIdle

(q38x) The same two vectors as in fx/effectsmanager.cpp, so of a header both files include: factors of a pseudo-random function by the look of them
(8388608 is 2^23, the first float without a fraction). Nothing reads them.
