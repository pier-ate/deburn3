# Matching notes: src/track/championshipchallenge.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`#define g_seriesPoints (g_seriesPointTab - 1)`
b7x: places count from 1; 0x3A49E0 itself is a float constant

## 0x0002D300 SeriesAbort

The same body as the race-task base's virtual slot 6: ICF folds it into SeriesAbort, but callers pass
`this` in ECX (a virtual keeps thiscall although the base vtable is discarded; esc56/esc227).

## 0x0002D5B0 CSeries::LoadStage

FUNCTION: 0x0002d5b0
Starts loading the given stage of the series: fills the link setup with the stage's track and event,
builds the track's gamedata path and switches the menu flow and game to the loading state.
esc131: matches since the track list is the member g_game.trackList (one base symbol with
g_game.current); as a separate global g_trackList the 8 was folded into every offset instead of
the original's `add ecx,8` (score 20).

## 0x0002D6C0 CSeries::Score

FUNCTION: 0x0002d6c0 ?Score@CSeries@@QAEXXZ
ddc/esc241: matches with the sort loop walking a pointer into m_order and the points read into
locals before the compare, and no `n < 2` early return (was score 89).
Adds the stage's points, then re-sorts the running order (bubble sort, most points first;
ties keep human racers ahead).
