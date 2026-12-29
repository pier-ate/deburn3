# Matching notes: src/assets/trainingfilms.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

assets/trainingfilms: a source file of the game between hull.cpp and vehiclelist.cpp of which nothing is left but the two movie lengths of
core/consts/frametime.h (start-up segment 401, 0x2BED20 and 0x2BED40). It has no header constants in .rdata, so no row in
config/xcu/header_profiles.csv (q25x; the name is ours).
(q37x) Every other file with core/consts/frametime.h has the frame time too (0.0333667); this one has only the two lengths, so they were plain numbers here.
