# Matching notes: include/app/racetask.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

slot 1, 0x00017450 (base, game/gameobj.cpp): starts the race the task was set up for. In no
vtable of the image (esc56 dead base-class virtual): the five overrides call it qualified
(`CStageBase::Prepare()`), which is what keeps its `this` in ECX in the whole-program link (esc681).

b7x: the two views' cameras are places in the graphics manager, not objects of their own

0x00179FD0 SetupBoostFx (score/boostfx, score/boostfx.h): racer=EAX, view=EBX, fx on the stack (cdecl).
Declared (view, racer, fx) (esc101): the game's call sites set up EAX before EBX (tools/argorder.py).
The race tasks pass the view camera and the boost effect block; this is that call.

`CB3World() {}`
(q34x) puts g_world into LTCG's block of start-up objects, as in the game

`char m_members[0x144388];`
(b6x) the whole object: names for its places are IN_OBJECT macros (core/inobject.h)
