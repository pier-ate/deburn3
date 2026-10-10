// The end of the crash summary (0x17BBC0), split out of src/fx/fx_001.cpp (config/tu_split.csv tu 479,
// 0x17A8B0-0x17C0F0) only because fx_001 was being edited by a concurrent matching round (mvploop77).
// MERGE ITEM: move this function into fx_001.cpp, after CFxSlot::Expire 0x17BB60.
#include "fx/fxtypes.h"
#include "score/combo.h"

template <class T> static inline T &FxEndAt(void *base, int off) { return *(T *)((char *)base + off); }

// FUNCTION: 0x0017bbc0
// FxCrashSummaryEnd (fx=ECX; called once by the summary step 0x17AF50 when +0x119 ends it). Picks the
// one score event that names the whole crash and posts it to the owner's combo (racer+0x11F4); only for
// human racers (CRaceProgress::kind == 0). The summary's per-orientation tallies: +0x19C int[7]
// half-turn counts, +0x204 float[7] slide distances; +0x170 int[3] the per-axis turn counts.
// Keeps fx_001's placeholder name Func_17BBC0 (its caller 0x17AF50 declares it so); MERGE ITEM: rename
// to FxCrashSummaryEnd together with that declaration.
void Func_17BBC0(char *fx)
{
    CRacer *owner = FxEndAt<CRacer *>(fx, 0x224);
    if (owner->progress.kind != 0)
        return;
    FxEndAt<int>(fx, 0x178) /= 2;

    // The orientation with the longest slide and the one with the most half-turns.
    const float *slide = &FxEndAt<float>(fx, 0x204);
    const int *turns = &FxEndAt<int>(fx, 0x19C);
    float bestSlide = 0.0f;
    int slideDir = 0;
    int bestTurns = 0;
    int turnDir = 0;
    for (int i = 0; i < 7; i++) {
        if (slide[i] > bestSlide) {
            bestSlide = slide[i];
            slideDir = i;
        }
        if (turns[i] > bestTurns) {
            bestTurns = turns[i];
            turnDir = i;
        }
    }

    // The axis that turned most (first) and the runner-up (second); "close" when the runner-up turned
    // at least twice and within a third of the leader.
    const int *axis = &FxEndAt<int>(fx, 0x170);
    int first = -1;
    int second = -1;
    int most = 0;
    for (int a = 0; a < 3; a++) {
        if (axis[a] >= most) {
            second = first;
            most = axis[a];
            first = a;
        }
    }
    bool close = false;
    if (second != -1 && axis[second] >= 2 && axis[first] - axis[second] <= axis[first] / 3)
        close = true;
    // Read through fx, not `axis`: the game reloads +0x170 here (through `axis[0]` the compiler keeps the
    // loop's load in EDI and the slide index loses EBP; mvploop77 variants).
    bool half = FxEndAt<int>(fx, 0x1B8) >= FxEndAt<int>(fx, 0x170) / 2;

    int ev = SCOREEVENT_NONE;
    if (FxEndAt<bool>(fx, 0x11B))
        ev = 0x1D;
    else if (FxEndAt<int>(fx, 0x33C) >= 3)
        ev = 0x1C;
    else if (FxEndAt<int>(fx, 0x340) >= 5)
        ev = 0x1B;
    else if (FxEndAt<int>(fx, 0x344) >= 3)
        ev = 0x1A;
    else if (FxEndAt<float>(fx, 0x1D4) > 15.0f && FxEndAt<int>(fx, 0x1D0) != 0) {
        switch (FxEndAt<int>(fx, 0x1D0)) {
        case 1: ev = 0x19; break;
        case 2: ev = 0x15; break;
        case 3: ev = 0x18; break;
        case 4: ev = 0x17; break;
        case 5:
        case 6: ev = 0x16; break;
        }
    } else if (slideDir != 0 && slideDir != 3 && slideDir != 4 && slide[slideDir] > 50.0f) {
        switch (slideDir) {
        case 1: ev = 0x13; break;
        case 2: ev = 0x12; break;
        case 5:
        case 6: ev = 0x14; break;
        }
    } else if (turnDir == 2 && turns[2] * 180 >= 540)
        ev = 0x11;
    else if (FxEndAt<float>(fx, 0x1C8) > 3.5f)
        ev = 0xD;
    else if (first != -1 && axis[first] >= 2) {
        if (!close) {
            if (axis[first] < 3) {
                switch (first) {
                case 0: ev = half ? 0xB : 9; break;
                case 1: ev = 0xC; break;
                case 2: ev = 8; break;
                }
            } else {
                switch (first) {
                case 0: ev = half ? 0xB : 0xA; break;
                case 1: ev = 0xC; break;
                case 2: ev = 7; break;
                }
            }
        } else if (first == 2) {
            ev = second == 0 ? (half ? 0xF : 0xE) : 0x10;
        } else if (second == 2) {
            ev = first == 0 ? (half ? 0xF : 0xE) : 0x10;
        }
    } else if (FxEndAt<bool>(fx, 0x11C))
        ev = 1;
    else if (FxEndAt<int>(fx, 0x330) > 0) {
        char *hit = FxEndAt<char *>(fx, 0x230);
        switch (FxEndAt<signed char>(hit, 0x215)) {
        case 1:
        case 2:
        case 3:
            ev = 0;
            break;
        case 4:
        case 5:
            switch (FxEndAt<int>(hit, 0x2420)) {
            case 1: ev = 2; break;
            case 2: ev = 3; break;
            case 3: ev = 3; break;
            case 4: ev = 4; break;
            case 5: ev = 5; break;
            case 11: ev = 6; break;
            }
            break;
        }
    }
    if (ev != SCOREEVENT_NONE)
        ((CScoreCombo *)((char *)owner + 0x11F4))->ScoreEvent(ev);
}
