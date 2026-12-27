/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/src/pipe/p2/p2resort.c: a radix exchange sort of records by an unsigned key. It splits by
 * one bit of the key at a time down to groups of five and finishes with an insertion sort over the whole.
 */
#include "renderware/rxpipe.h"

// GLOBAL: 0x0036D380
static const char rcsid[] = "@@(#)$Id: //RenderWare/RW36Active/rwsdk/src/pipe/p2/p2resort.c#1 $";

#define MINPARTITION 5          /* a group of this many or less is left to the insertion sort */

typedef struct RxSortRange {
    RwUInt8 *lo, *hi;
    RwUInt32 mask;
} RxSortRange;

#define KEYOF(record, keyOffset) (*(RwUInt32 *)((RwUInt32)(record) + (keyOffset)))

/* the records are whole words */
#define SWAPRECORDS(a, b, size)                             \
    do {                                                    \
        RwUInt32 *_a = (RwUInt32 *)(a);                     \
        RwUInt32 *_b = (RwUInt32 *)(b);                     \
        RwUInt32 _n;                                        \
                                                            \
        for (_n = (size); _n >= sizeof(RwUInt32); _n -= sizeof(RwUInt32)) { \
            RwUInt32 _t = *_b;                              \
                                                            \
            *_b++ = *_a;                                    \
            *_a++ = _t;                                     \
        }                                                   \
    } while (0)

// FUNCTION: 0x001ECDF0
static void _repartition(RwUInt8 *lo, RwUInt8 *hi, RwUInt32 size, RwUInt32 keyOffset, RwUInt32 mask)
{
    RxSortRange stack[32];
    RxSortRange *top;

    stack[0].lo = lo;
    stack[0].hi = hi;
    stack[0].mask = mask;
    top = &stack[1];
    do {
        top--;
        lo = top->lo;
        hi = top->hi;
        mask = top->mask;
        for (;;) {
            RwUInt8 *start = lo;
            RwUInt8 *end = hi;

            do {
                while (!(KEYOF(lo, keyOffset) & mask)) {
                    lo += size;
                    if (lo > hi) {
                        goto done;
                    }
                }
                while (KEYOF(hi, keyOffset) & mask) {
                    hi -= size;
                    if (lo > hi) {
                        goto done;
                    }
                }
                SWAPRECORDS(lo, hi, size);
                lo += size;
                hi -= size;
            } while (lo <= hi);
        done:
            mask >>= 1;
            if (!mask) {
                break;
            }
            hi += size;
            if (end >= hi + size * MINPARTITION) {
                top->lo = hi;
                top->hi = end;
                top->mask = mask;
                top++;
            }
            hi = lo - size;
            lo = start;
            if (hi < start + size * MINPARTITION) {
                break;
            }
        }
    } while (top != &stack[0]);
}

/* the smallest key stands in front, so the search needs no test for the start (the name is a guess) */
// FUNCTION: 0x001ECF10
static void _insertionSort(RwUInt8 *base, RwUInt32 numEntries, RwUInt32 size, RwUInt32 keyOffset)
{
    RwUInt8 *record = base;

    while (record += size, --numEntries != 0) {
        RwUInt32 key = KEYOF(record, keyOffset);
        RwUInt8 *prev = record;

        while (prev -= size, KEYOF(prev, keyOffset) > key) {
            SWAPRECORDS(prev, prev + size, size);
        }
    }
}

// FUNCTION: 0x001ECF90
// NONMATCHING: the same size, but EBX and EBP are exchanged (key offset, smallest key), and the swap loop counts with the other record's
// pointer. Tried: about 2,300 spellings of the swap, the search loop, the reads of the keys and the order and scope of the variables.
void _rx_rxRadixExchangeSort(RwUInt8 *base, RwUInt32 numEntries, RwUInt32 entrySize, RwUInt32 keyOffset,
                             RwUInt32 keyLowerBound, RwUInt32 keyUpperBound)
{
    if (base != NULL && keyOffset + sizeof(RwUInt32) <= entrySize && keyLowerBound < keyUpperBound) {
        if (numEntries > MINPARTITION) {
            RwInt32 topBit;

            if (keyUpperBound != 0) {
                topBit = 0;
                while ((keyUpperBound >>= 1) != 0) {
                    topBit++;
                }
            } else {
                topBit = -1;
            }
            _repartition(base, base + (numEntries - 1) * entrySize, entrySize, keyOffset, 1 << topBit);
        }
        if (numEntries > 1) {
            RwUInt32 i, smallest, smallestKey, key;

            i = MINPARTITION - 1;
            if (numEntries - 1 < i) {
                i = numEntries - 1;
            }
            smallest = i;
            smallestKey = *(RwUInt32 *)(base + i * entrySize + keyOffset);
            i--;
            do {
                key = *(RwUInt32 *)(base + i * entrySize + keyOffset);
                if (key < smallestKey) {
                    smallestKey = key;
                    smallest = i;
                }
            } while (i-- != 0);
            if (smallest != 0) {
                RwUInt32 *b = (RwUInt32 *)(base + smallest * entrySize);
                RwUInt32 *a = (RwUInt32 *)base;
                RwUInt32 n;

                for (n = entrySize; n >= sizeof(RwUInt32); n -= sizeof(RwUInt32)) {
                    key = *a;
                    *a = *b;
                    *b = key;
                    a++;
                    b++;
                }
            }
            _insertionSort(base, numEntries, entrySize, keyOffset);
        }
    }
}
