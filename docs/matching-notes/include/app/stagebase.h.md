# Matching notes: include/app/stagebase.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

The common base of the objects CB3Game::current runs (q30x): seven slots. The boot task (table 0x3A9154) has only these; the front-end loader
(0x3A9E7C) and the race tasks (CRaceStage, app/racetask.h) add slot 7.
