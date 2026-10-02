// Score combo: finishing-position awards (config/tu_split.csv tu 497, 0x199EB0-0x19A030).
#include "score/combo.h"

// FUNCTION: 0x00199eb0
// Award 0xC5 + type (types 0..2) with a value; CScoreCombo::Post inlined three times and
// tail-merged. One caller (0x25E4B, game-mode rules).
void CScoreCombo::PostAward(int type, int value)
{
    switch (type) {
    case 0:
        Post(0xC5, value, 3, false);
        break;
    case 1:
        Post(0xC6, value, 3, false);
        break;
    case 2:
        Post(0xC7, value, 3, false);
        break;
    }
}
