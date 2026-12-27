# Matching notes: src/eaonline/lobbytracker.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

LobbyApi* come from eaonline/lobbyapi.h (ea10e); LobbyTrackerT::pApi is untyped

## 0x0021B860 LobbyTrackerOnView

FUNCTION: 0x0021B860 _LobbyTrackerOnView (k1s 51 -> MATCH: a fifth value with a body of its own, not a label on the 'over' body. Earlier notes: only the switch compare tree differs: the game roots it at 'over' (0x6F766572, a 4-node tree 0 / 'over' / 'time' / 'uviw', 'over' sharing the -1 exit), ours roots at 'time' because VC drops a case whose body equals the default; tried: `case 'over': default:`, separate identical 'over' body; suspect: an if-chain or another default; everything after the switch is the same; best score 51.
ea18e: VC roots a 4-value tree at index 2 ('time'); the game's 'over' root is index 2 of FIVE values, so the
source had one more case with the -1 body below 'over' (dropped after the tree was built): `case 'busy':` on the
'over' body gives the game's root and upper half, but then ours lays the main path, not the -1 default, right
after the `test eax,eax` leaf (jne default vs the game's je main): 69; default-first, main inside `case 0`, a
negative extra value, 7 distinct-but-equal 'over' bodies all 51-79; ea23e: all 120 orders of the five arms
(0, 'time', 'uviw', 'over', default, build/ea23e/gen_21B860.py): 51 or worse)

## 0x0021BBA0 LobbyTrackerCreate

FUNCTION: 0x0021BBA0 _LobbyTrackerCreate (two parameters: the lobby api (stored at +0) and the column count;
the callers 0x1B9625 / 0x1BA58F push (api, 10). ea18e)
