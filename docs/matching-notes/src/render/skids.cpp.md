# Matching notes: src/render/skids.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

Skid points sit 8.5 cm above the contact point. (b4x) Static bytes in the game, no start-up code: core/vec4init.h.

## 0x0003B350 CSkidMgr::AddPoint

FUNCTION: 0x0003b350
Adds a point to a wheel's skid, starting a new skid when there is none of this type, the
last point is more than 1.5 frames old, or the skid is full. A full skid that is still being
laid continues into the new one from its last point.
h5b: a manager member taking the wheel's trail (like CScrapeMgr::AddPoint 0x44EF0): the caller 0x1807C0 adds
0x3A370 and pushes the manager last, after the vectors, at all three of its call sites.

## 0x0003BA10 DrawSkids

FUNCTION: 0x0003ba10  (MATCH i1b, 62 -> 0: the position is copied through a pointer local and the side vector through the
full member path; the colour components are unsigned chars from FloatToInt, packed before the side vector is scaled)
Draws one type's skids as immediate-mode triangle strips: per point, a left and a right vertex
at +-width/2 along the side vector, fading colour and width with the point's age. typeIndex is
unused (LTCG drops it; the caller still counts it, 0x3B2E7).

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

`const char *g_vehicleMaterialDir = "../export/ValueDB/VehicleMaterial/";`
0x003E7BBC (q27x: nothing reads these three)
