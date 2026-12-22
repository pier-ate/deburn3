Batch h7a (Opus), wave h: audio, AI, camera, physics and score, next pass
(completed by the coordinator from the agent's hand-back and its notes in src/; the agent left this file unfinished)

va        | insns | status                  | attempts | note
0x128D40  | 158   | MATCH (33 -> 0)         | 43+3     | GetBoxFrom: model types 0 and 2 each get their own scale arm (merged after use counting)
0x12EBA0  | 693   | MATCH (208 -> 0)        | same     | the same GetBoxFrom change (68), then the five boxes' names, which decide their slots
0x174740  | -     | MATCH (50 -> 0)         | -        | CRoadSeg::Point: this entry read as PTS[node] at each use, only the next one through a pointer
0x1B24A0  | 159   | NONMATCHING 82 -> 46    | ~2300    | out->u stored next to last, second / bestT declared last
0x16AAC0  | 219   | NONMATCHING 22 -> 1     | ~3000    | both risks subtracted per arm of `corner`; left: which of two equal bail-out blocks one ja uses
0x171E30  | 388   | NONMATCHING 96 -> 72    | ~160     | every rate arm stores its own m_9c0
0x146530  | -     | NONMATCHING 90 -> 69    | ~250     | `base` computed in the measuring block (the game stores it and then overwrites it), exposed with t
not reached: 0x12E4D0, 0x16C4B0, 0x173790, 0x176AF0, 0x169540, 0x1AFC90, 0x1AF980

RULE: write equal statements once per arm: VC merges them only after counting uses, which moves registers.
It worked on 4 functions (0x128D40, 0x174740, 0x16AAC0, 0x171E30) and was worse or neutral on 4 others.

CHECKED BY THE COORDINATOR: relink of build/ltcgfull_h6 with the five changed objects: the 3 MATCHes hold there, 0 lost in the 5 TUs.
Behaviour bugs: none found.
Changed files: src/physics/physics_002.cpp, src/ai/ai_005.cpp, src/ai/ai_016.cpp, src/cg1/math/math_001.cpp, src/audio/audio_014.cpp
